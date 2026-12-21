// Tests du plugin Oreille entier : le son passe tel quel, Cosmogony recoit les mesures. Renvoie 0 si tout passe.
#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cstdio>

namespace
{
int echecs = 0;
void verifier (bool ok, const char* quoi, double v = 0.0)
{
    std::printf ("  %s  %s (%.3f)\n", ok ? "OK    " : "ECHEC ", quoi, v);
    if (! ok)
        ++echecs;
}

void capturer (juce::Component& c, const char* nom)
{
    const char* dossier = std::getenv ("OREILLE_CAPTURES");
    if (dossier == nullptr)
        return;
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
    juce::File f (juce::File (juce::String::fromUTF8 (dossier)).getChildFile (nom));
    f.deleteFile();
    juce::FileOutputStream o (f);
    juce::PNGImageFormat().writeImageToStream (img, o);
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    namespace ec = droz::boson::ecoute;
    auto p = std::make_unique<PluginProcessor>();
    p->setPlayConfigDetails (2, 2, 48000.0, 512);
    p->prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> b (2, 512), ref (2, 512);
    juce::MidiBuffer midi;
    double ecart = 0.0;
    for (int k = 0; k < 200; ++k)
    {
        for (int i = 0; i < 512; ++i)
        {
            const double t = (k * 512 + i) / 48000.0;
            const float x = (float) (0.3 * std::sin (2 * 3.14159265 * 220 * t) + 0.12 * std::sin (2 * 3.14159265 * 330 * t));
            b.setSample (0, i, x);
            b.setSample (1, i, -x * 0.5f);
        }
        ref.makeCopyOf (b);
        p->processBlock (b, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i)
                ecart = std::max (ecart, (double) std::abs (b.getSample (c, i) - ref.getSample (c, i)));
    }
    verifier (ecart == 0.0, "le son passe tel quel, a l'echantillon pres", ecart);
    p->publierMaintenant();
    p->processBlock (b, midi);
    auto cosmo = std::make_unique<ec::Zone>();
    std::array<ec::VueMusicien, ec::maxMusiciens> vues;
    const int n = cosmo->lister (vues, (uint64_t) juce::Time::getMillisecondCounter() + 1);
    bool trouve = false;
    for (int i = 0; i < n; ++i)
        if (vues[(size_t) i].instance == p->instancePresence())
        {
            trouve = true;
            verifier (vues[(size_t) i].m.energie > 0.3f && vues[(size_t) i].m.numero > 0, "Cosmogony recoit l'energie", vues[(size_t) i].m.energie);
        }
    verifier (trouve, "Cosmogony voit ce musicien");
    // Ecoute coupee : il disparait
    if (auto* prm = p->apvts.getParameter ("ecoute"))
        prm->setValueNotifyingHost (0.0f);
    p->processBlock (b, midi);
    bool encore = false;
    const int n2 = cosmo->lister (vues, (uint64_t) juce::Time::getMillisecondCounter() + 1);
    for (int i = 0; i < n2; ++i)
        encore |= vues[(size_t) i].instance == p->instancePresence();
    verifier (! encore, "Ecoute coupee : Cosmogony ne le voit plus");
    if (auto* prm = p->apvts.getParameter ("ecoute"))
        prm->setValueNotifyingHost (1.0f);
    // Capture de l'interface
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        ed->setSize (560, 380);
        capturer (*ed, "oreille-0.2.png");
    }
    p.reset();
    std::printf ("%s\n", echecs == 0 ? "oreille plugin : tout passe" : "oreille plugin : ECHEC");
    return echecs == 0 ? 0 : 1;
}
