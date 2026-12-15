// Droz Snare : tests du plugin entier.
//   - l'ecran (apercu) et l'export sonnent exactement comme le coup joue par l'hote ;
//   - un projet se rouvre alors que le fichier d'origine du sample a ete efface ;
//   - charge : 7 layers + master, doubles-croches rapides ;
//   - avec un dossier en argument : ecrit les rendus WAV des trois exemples (sec et traite).
#include "PluginProcessor.h"
#include "modele/Apercu.h"

#include <chrono>
#include <cstdio>

namespace
{
int echecs = 0;

void verifier (bool ok, const char* quoi, const juce::String& detail = {})
{
    std::printf ("  %s  %s %s\n", ok ? "OK    " : "ECHEC ", quoi, detail.toRawUTF8());
    if (! ok)
        ++echecs;
}

double dB (double x) { return 20.0 * std::log10 (std::max (1.0e-12, x)); }

/** Joue une note a `offset` et rend `n` echantillons par blocs de `bloc`. */
juce::AudioBuffer<float> jouer (PluginProcessor& p, int n, int bloc, int offset = 0, float vel = 1.0f)
{
    juce::AudioBuffer<float> sortie (2, n), b (2, bloc);
    for (int pos = 0; pos < n; pos += bloc)
    {
        const int k = std::min (bloc, n - pos);
        b.setSize (2, k, false, false, true);
        juce::MidiBuffer midi;
        if (offset >= pos && offset < pos + k)
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, vel), offset - pos);
        p.processBlock (b, midi);
        for (int c = 0; c < 2; ++c)
            sortie.copyFrom (c, pos, b, c, 0, k);
    }
    return sortie;
}

double ecartMax (const juce::AudioBuffer<float>& a, int debutA, const juce::AudioBuffer<float>& b, int debutB, int n)
{
    double m = 0.0;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < n; ++i)
            if (debutA + i < a.getNumSamples() && debutB + i < b.getNumSamples())
                m = std::max (m, (double) std::abs (a.getSample (c, debutA + i) - b.getSample (c, debutB + i)));
    return m;
}

int premierNonNul (const juce::AudioBuffer<float>& b)
{
    for (int i = 0; i < b.getNumSamples(); ++i)
        if (std::abs (b.getSample (0, i)) > 1.0e-4f || std::abs (b.getSample (1, i)) > 1.0e-4f)
            return i;
    return -1;
}

void ecrireWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    auto flux = std::make_unique<juce::FileOutputStream> (f);
    if (! flux->openedOk())
        return;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (flux.get(), sr, 2, 24, {}, 0));
    if (w == nullptr)
        return;
    flux.release();
    w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

std::unique_ptr<PluginProcessor> nouveau (double sr = 48000.0, int bloc = 512)
{
    auto p = std::make_unique<PluginProcessor>();
    p->setPlayConfigDetails (0, 2, sr, bloc);
    p->prepareToPlay (sr, bloc);
    return p;
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juce;
    const double sr = 48000.0;
    const juce::File dossierRendus = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File();
    if (dossierRendus != juce::File())
        dossierRendus.createDirectory();
    const char* nomsFichiers[] { "1-bout-a-bout", "2-superpose", "3-mixte" };

    std::printf ("Ecran et export = son joue\n");
    for (int k = 0; k < 3; ++k)
    {
        auto p = nouveau (sr, 333);
        p->modele->chargerExemple (k);
        p->modele->setApercuActif (true);
        p->modele->demanderApercu();

        // coup joue par l'hote, decale dans un bloc de taille bizarre
        const int offset = 1000;
        const auto joue = jouer (*p, static_cast<int> (sr * 3.0), 333, offset);
        const int debut = premierNonNul (joue);

        // export : le meme coup, rendu hors temps reel
        const auto exporte = p->modele->rendreExport();
        const int debutExport = premierNonNul (exporte);
        const int n = std::min (exporte.getNumSamples() - debutExport, joue.getNumSamples() - debut);
        const double e1 = ecartMax (joue, debut, exporte, debutExport, n);
        verifier (debut >= offset && e1 < 1.0e-4, nomsFichiers[k],
                  "export : " + juce::String (exporte.getNumSamples() / sr, 2) + " s, ecart " + juce::String (dB (e1), 1) + " dB");

        // ecran : attendre l'apercu (calcule dans un autre fil)
        std::shared_ptr<const snare::ResultatApercu> a;
        for (int t = 0; t < 400 && (a == nullptr || a->mix.empty()); ++t)
        {
            juce::Thread::sleep (5);
            a = p->modele->apercu();
        }
        double e2 = 1.0;
        if (a != nullptr && ! a->mix.empty())
        {
            e2 = 0.0;
            for (size_t i = 0; i < a->mix.size() && offset + (int) i < joue.getNumSamples(); ++i)
                e2 = std::max (e2, (double) std::abs (a->mix[i] - 0.5f * (joue.getSample (0, offset + (int) i) + joue.getSample (1, offset + (int) i))));
        }
        verifier (e2 < 1.0e-4, "  ecran (forme d'onde du resultat)", "ecart " + juce::String (dB (e2), 1) + " dB");

        if (dossierRendus != juce::File())
        {
            const auto prm = p->modele->lireParams();
            auto m = p->modele->construire();
            if (prm.parts)
                snare::Moteur::mesurerRho (prm, m, sr);
            auto sec = snare::rendreSnare (prm, m, p->modele->lireMaster(), sr, 0, true, false);
            snare::retirerSilenceDebut (sec);
            ecrireWav (dossierRendus.getChildFile (juce::String (nomsFichiers[k]) + "-sec.wav"), sec, sr);
            ecrireWav (dossierRendus.getChildFile (juce::String (nomsFichiers[k]) + "-traite.wav"), exporte, sr);
        }
    }

    std::printf ("Taille de bloc\n");
    {
        juce::AudioBuffer<float> ref;
        bool memes = true;
        for (int bloc : { 16, 17, 64, 333, 2048 })
        {
            auto p = nouveau (sr, bloc);
            p->modele->chargerExemple (2);
            p->apvts.getParameter ("jeu_var")->setValueNotifyingHost (1.0f);
            p->apvts.getParameter ("l1_vvol")->setValueNotifyingHost (0.5f);
            p->apvts.getParameter ("l2_vpitch")->setValueNotifyingHost (0.5f);
            const auto b = jouer (*p, 48000, bloc, 777, 0.8f);
            if (ref.getNumSamples() == 0)
                ref = b;
            else
                memes = memes && ecartMax (ref, 0, b, 0, 48000) == 0.0;
        }
        verifier (memes, "blocs de 16 a 2048, micro-variations allumees : rendu identique au bit pres");
    }

    std::printf ("Projet rouvert sans le fichier d'origine\n");
    {
        // un sample "utilisateur" fabrique ici, ecrit dans un fichier temporaire puis efface
        const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("droz-snare-test-source.wav");
        {
            juce::AudioBuffer<float> b (2, 24000);
            juce::Random r (7);
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const float env = std::exp (-i / 2400.0f);
                const float v = env * (0.6f * std::sin (i * 0.04f) + 0.3f * (r.nextFloat() * 2.0f - 1.0f));
                b.setSample (0, i, i < 200 ? 0.0f : v);
                b.setSample (1, i, i < 200 ? 0.0f : 0.9f * v);
            }
            ecrireWav (f, b, 44100.0);
        }
        auto p = nouveau();
        const bool charge = p->modele->chargerFichier (1, f);
        const auto avant = jouer (*p, 48000, 512, 10);
        juce::MemoryBlock etat;
        p->getStateInformation (etat);
        f.deleteFile();

        auto q = nouveau();
        q->setStateInformation (etat.getData(), (int) etat.getSize());
        const auto apres = jouer (*q, 48000, 512, 10);
        const double e = ecartMax (avant, 0, apres, 0, 48000);
        verifier (charge && ! f.existsAsFile() && e < 1.0e-5, "le son est identique apres reouverture",
                  "(etat " + juce::String ((int) etat.getSize() / 1024) + " Ko, ecart " + juce::String (dB (e), 1) + " dB)");

        // etat illisible : rien ne casse
        const char n[] = "pas un etat";
        q->setStateInformation (n, sizeof (n));
        const auto encore = jouer (*q, 4800, 512, 10);
        verifier (premierNonNul (encore) >= 0, "etat illisible ignore, le plugin joue toujours");
    }

    std::printf ("Charge\n");
    {
        auto p = nouveau (sr, 128);
        p->modele->chargerExemple (2);
        for (int k = 0; k < snare::nbSamples; ++k)
            if (p->modele->etat().l[k].ech == nullptr)
                p->modele->chargerEch (k, snare::Bibliotheque::chargerIntegre (k, p->modele->decodeur).ech, "test");
        for (auto id : { "mst_tr_on", "mst_eq_on", "mst_sat_on", "mst_cmp_on", "mst_rev_on", "mst_clp_on", "jeu_queues" })
            p->apvts.getParameter (id)->setValueNotifyingHost (1.0f);
        // doubles-croches a 180 BPM pendant 10 s, blocs de 128
        const int n = static_cast<int> (sr * 10.0), bloc = 128, pas = static_cast<int> (sr * 60.0 / 180.0 / 4.0);
        juce::AudioBuffer<float> b (2, bloc);
        const auto t0 = std::chrono::steady_clock::now();
        float crete = 0.0f;
        bool fini = true;
        for (int pos = 0; pos < n; pos += bloc)
        {
            juce::MidiBuffer midi;
            for (int i = 0; i < bloc; ++i)
                if ((pos + i) % pas == 0)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.4f + 0.6f * (((pos + i) / pas) % 4 == 0)), i);
            p->processBlock (b, midi);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < bloc; ++i)
                {
                    fini = fini && std::isfinite (b.getSample (c, i));
                    crete = std::max (crete, std::abs (b.getSample (c, i)));
                }
        }
        const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        verifier (fini && crete <= 0.97f && s / 10.0 < 0.25, "7 layers + master, doubles-croches a 180 BPM",
                  juce::String (100.0 * s / 10.0, 2) + " % d'un coeur, crete " + juce::String (dB (crete), 1) + " dBFS");
    }

    std::printf ("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
