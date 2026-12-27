// Biocycles FX (meme code, BIOCYCLES_FX=1) : le son de la piste passe tel quel sans chaine, et traverse les effets charges.
//   DROZ_VST3_ESSAI=<chemin d'un effet .vst3, ex. Droz Modele> ./build-tests/fx
#include "PluginProcessor.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

static int tests = 0, echecs = 0;
static void verifie (bool ok, const juce::String& quoi)
{
    ++tests;
    if (! ok) { ++echecs; std::printf ("ECHEC : %s\n", quoi.toRawUTF8()); }
    else std::printf ("ok : %s\n", quoi.toRawUTF8());
}

static double rms (const juce::AudioBuffer<float>& b)
{
    double s = 0; for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) s += b.getSample (c, i) * b.getSample (c, i);
    return std::sqrt (s / (b.getNumChannels() * b.getNumSamples()));
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    static_assert (variante::fx, "fx.cpp se compile avec BIOCYCLES_FX=1");
    PluginProcessor p;
    verifie (p.getTotalNumInputChannels() == 2 && p.getTotalNumOutputChannels() == 2, "FX : entree et sortie stereo");
    p.prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> b (2, 512), ref (2, 512); juce::MidiBuffer m;
    auto remplir = [&] { for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) ref.setSample (c, i, 0.5f * std::sin (0.05f * i + c)); b.makeCopyOf (ref); };
    remplir(); p.processBlock (b, m);
    float ecart = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) ecart = std::max (ecart, std::abs (b.getSample (c, i) - ref.getSample (c, i)));
    verifie (ecart == 0.0f, "FX sans chaine : le son passe tel quel");

    if (const char* chemin = getenv ("DROZ_VST3_ESSAI"))
    {
        juce::String erreur; p.releaseResources(); p.prepareToPlay (48000.0, 512);
        const bool ok = p.hote.chargerFichier (0, juce::File (juce::String::fromUTF8 (chemin)), erreur);
        verifie (ok, "FX : un effet se charge dans l'emplacement 1 (" + erreur + ")");
        if (ok)
        {
            for (int k = 0; k < 4; ++k) { remplir(); p.processBlock (b, m); }
            verifie (rms (b) > 0.05, "FX avec un effet : le son de la piste traverse la chaine (rms " + juce::String (rms (b), 3) + ")");
            auto* q = p.hote.instance (0)->getParameters()[0];
            q->setValue (0.0f);
            for (int k = 0; k < 8; ++k) { remplir(); p.processBlock (b, m); }
            const double bas = rms (b);
            q->setValue (1.0f);
            for (int k = 0; k < 8; ++k) { remplir(); p.processBlock (b, m); }
            const double haut = rms (b);
            verifie (haut > bas * 1.5, "FX : le reglage de l'effet change le son (" + juce::String (bas, 3) + " -> " + juce::String (haut, 3) + ")");
            // Map : la courbe 1 pilote le reglage de l'effet.
            q->beginChangeGesture(); q->endChangeGesture();
            const int t = p.mapper (p.hote.toucheEmplacement.load(), p.hote.toucheParametre.load());
            verifie (t == 0, "FX : Map donne le reglage de l'effet a la courbe 1");
            p.hote.retirer (0);
            remplir(); p.processBlock (b, m);
            ecart = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) ecart = std::max (ecart, std::abs (b.getSample (c, i) - ref.getSample (c, i)));
            verifie (ecart == 0.0f, "FX : effet retire, le son repasse tel quel");
        }
    }
    else
        std::printf ("(chaine non testee : DROZ_VST3_ESSAI=<chemin d'un effet .vst3>)\n");
    // 0.18.1 : un plugin a sorties separees (plus de canaux que la chaine) ecrivait hors du tampon et faisait planter l'hote
    if (const char* chemin = getenv ("DROZ_VST3_SORTIES"))
    {
        juce::String erreur;
        verifie (p.hote.chargerFichier (0, juce::File (juce::String::fromUTF8 (chemin)), erreur), "FX : un plugin a sorties separees se charge (" + erreur + ")");
        if (auto* i = p.hote.instance (0))
        {
            const auto canaux = [i] { return juce::jmax (i->getTotalNumInputChannels(), i->getTotalNumOutputChannels()); };
            verifie (canaux() <= Hote::maxCanaux, "FX : il tient dans la chaine (" + juce::String (canaux()) + " canaux)");
            for (int k = 0; k < 50; ++k) { remplir(); p.processBlock (b, m); }
            p.releaseResources(); p.prepareToPlay (96000.0, 512);
            verifie (canaux() <= Hote::maxCanaux, "FX : et toujours apres un changement de frequence");
            for (int k = 0; k < 50; ++k) { remplir(); p.processBlock (b, m); }
        }
    }
    else
        std::printf ("(sorties separees non testees : DROZ_VST3_SORTIES=<Droz Drum Machine.vst3>)\n");
    std::printf ("%d verifications, %d echec(s)\n", tests, echecs);
    return echecs ? 1 : 0;
}
