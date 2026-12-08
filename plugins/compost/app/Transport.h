// Etape BC (CHAINE-7.md) : le transport interne de l'application autonome. Sans hote, c'est lui qui donne au plugin sa
// position (lecture, tempo, mesure) et qui fait tourner processBlock sur la carte son. Sans fenetre : les tests le
// pilotent directement (tests/routage_tests.cpp, "application").
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <atomic>
#include <cmath>

namespace compost_app
{

/** Position et tempo, lus par le plugin comme ceux d'un hote. Fil de message : lancer, arreter, regler le tempo et la
    mesure (des atomiques). Fil audio : avancer, et getPosition (appele par le plugin dans processBlock). */
class Transport final : public juce::AudioPlayHead
{
public:
    static constexpr double tempoMin = 30.0, tempoMax = 300.0, tempoDefaut = 120.0;

    void lancer() noexcept { demande.store (1); }
    void arreter() noexcept { demande.store (2); } // arret : retour au debut, comme la barre d'espace d'un DAW
    bool enLecture() const noexcept { return lecture.load(); }
    void reglerTempo (double bpm) noexcept { tempo.store (juce::jlimit (tempoMin, tempoMax, std::isfinite (bpm) ? bpm : tempoDefaut)); }
    double tempoCourant() const noexcept { return tempo.load(); }
    void reglerMesure (int numerateur, int denominateur) noexcept
    {
        numerateur = juce::jlimit (1, 32, numerateur);
        denominateur = denominateur == 2 || denominateur == 8 || denominateur == 16 ? denominateur : 4;
        signature.store ((numerateur << 8) | denominateur);
    }
    int numerateur() const noexcept { return signature.load() >> 8; }
    int denominateur() const noexcept { return signature.load() & 0xff; }
    double positionNoires() const noexcept { return ppqVu.load(); } // pour l'affichage

    // Fil audio, au debut de chaque bloc : prend les demandes de l'interface.
    void debutDeBloc() noexcept
    {
        const int d = demande.exchange (0);
        if (d == 1 && ! lecture.load())
        {
            ppq = 0.0;
            echantillons = 0;
            lecture.store (true);
        }
        else if (d == 2)
        {
            lecture.store (false);
            ppq = 0.0;
            echantillons = 0;
        }
        bpmBloc = tempo.load();
        signatureBloc = signature.load();
        ppqVu.store (ppq);
    }
    // Fil audio, a la fin du bloc : la position avance du bloc joue, au tempo du bloc.
    void finDeBloc (int nombre, double frequence) noexcept
    {
        if (lecture.load() && frequence > 0.0)
        {
            ppq += static_cast<double> (nombre) * bpmBloc / (60.0 * frequence);
            echantillons += nombre;
        }
    }

    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        const int num = signatureBloc >> 8, den = signatureBloc & 0xff;
        const double mesure = 4.0 * num / den;
        p.setIsPlaying (lecture.load());
        p.setBpm (bpmBloc);
        p.setPpqPosition (ppq);
        p.setPpqPositionOfLastBarStart (std::floor (ppq / mesure + 1.0e-9) * mesure);
        p.setTimeSignature (TimeSignature { num, den });
        p.setTimeInSamples (echantillons);
        return p;
    }

private:
    std::atomic<int> demande { 0 }; // 1 : lancer, 2 : arreter
    std::atomic<bool> lecture { false };
    std::atomic<double> tempo { tempoDefaut };
    std::atomic<int> signature { (4 << 8) | 4 };
    std::atomic<double> ppqVu { 0.0 };
    // Fil audio seulement.
    double ppq = 0.0, bpmBloc = tempoDefaut;
    int signatureBloc = (4 << 8) | 4;
    juce::int64 echantillons = 0;
};

/** Fait tourner le plugin sur la carte son : le transport comme position, l'Ecoute (le temoin du plugin) comme son. La
    sortie MIDI du plugin part vers un port du systeme par son option "port MIDI" (PortVirtuel : file sans allocation,
    envoi sur un autre fil). Aucune allocation dans le rappel audio : tampons reserves a l'ouverture de la carte. */
class Moteur final : public juce::AudioIODeviceCallback
{
public:
    Moteur (juce::AudioProcessor& p, Transport& t) : plugin (p), transport (t) { plugin.setPlayHead (&transport); }
    ~Moteur() override { plugin.setPlayHead (nullptr); }

    void preparer (double frequenceVoulue, int bloc)
    {
        frequence = frequenceVoulue > 0.0 ? frequenceVoulue : 48000.0;
        blocMax = juce::jmax (16, bloc);
        tampon.setSize (2, blocMax, false, true, false);
        midi.ensureSize (8192);
        plugin.setPlayConfigDetails (0, 2, frequence, blocMax);
        plugin.setNonRealtime (false);
        plugin.prepareToPlay (frequence, blocMax);
        pret.store (true);
    }

    void audioDeviceAboutToStart (juce::AudioIODevice* carte) override
    {
        if (carte != nullptr)
            preparer (carte->getCurrentSampleRate(), carte->getCurrentBufferSizeSamples());
    }
    void audioDeviceStopped() override
    {
        pret.store (false);
        plugin.releaseResources();
    }

    void audioDeviceIOCallbackWithContext (const float* const*, int, float* const* sorties, int nbSorties, int nombre,
                                           const juce::AudioIODeviceCallbackContext&) override
    {
        juce::ScopedNoDenormals sansDenormaux;
        for (int c = 0; c < nbSorties; ++c)
            if (sorties[c] != nullptr)
                juce::FloatVectorOperations::clear (sorties[c], nombre);
        if (! pret.load())
            return;
        // Un bloc plus grand que prevu (carte qui change en route) : decoupe, jamais d'allocation.
        int fait = 0;
        while (fait < nombre)
        {
            const int n = juce::jmin (blocMax, nombre - fait);
            bloc (n);
            for (int c = 0; c < nbSorties; ++c)
                if (sorties[c] != nullptr)
                    juce::FloatVectorOperations::copy (sorties[c] + fait, tampon.getReadPointer (juce::jmin (c, 1)), n);
            fait += n;
        }
    }

    // Un bloc : position, plugin, avance. Aussi appele par les tests (sans carte son).
    void bloc (int n) noexcept
    {
        transport.debutDeBloc();
        tampon.setSize (2, n, false, false, true);
        tampon.clear();
        midi.clear();
        {
            const juce::ScopedLock verrou (plugin.getCallbackLock());
            if (plugin.isSuspended())
                tampon.clear();
            else
                plugin.processBlock (tampon, midi);
        }
        transport.finDeBloc (n, frequence);
    }
    const juce::MidiBuffer& dernierMidi() const noexcept { return midi; } // tests
    const juce::AudioBuffer<float>& dernierSon() const noexcept { return tampon; } // tests

private:
    juce::AudioProcessor& plugin;
    Transport& transport;
    std::atomic<bool> pret { false };
    double frequence = 48000.0;
    int blocMax = 512;
    juce::AudioBuffer<float> tampon;
    juce::MidiBuffer midi;
};

} // namespace compost_app
