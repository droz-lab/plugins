// Ouvre un plugin CCB sans DAW et verifie son interface (gabarit commun) :
//   - aucun chevauchement entre les elements de facade, tiroir qui tient en hauteur ;
//   - captures PNG : taille de base, tiroir ouvert, chaque mode, taille minimale et maximale ;
//   - l'interface s'ouvre, se rouvre et retrouve sa taille apres rechargement ;
//   - un etat corrompu ne fait pas planter.
//
//   CCB<Nom>Snapshot <dossier>              captures et verifications
//   CCB<Nom>Snapshot --etat <dossier>       rechargement d'un etat d'avant la refonte (StateFixture.h)
//
// Le plugin est choisi a la compilation (tests/CMakeLists.txt) : CCB_SNAP_PROCESSOR,
// CCB_SNAP_EDITOR, CCB_SNAP_PREFIX (debut des noms de fichiers), CCB_SNAP_MODE (parametre
// des icones de mode, capture pour chaque valeur).
#include "StateFixture.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::printf ("[%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
    if (! ok) ++failures;
}

bool save (juce::Component& c, const juce::File& f, float scale)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    f.deleteFile();
    juce::FileOutputStream out (f);
    return juce::PNGImageFormat().writeImageToStream (img, out);
}

/** Un synthe simple qui joue (accords en dents de scie + basse qui pulse) : les ecrans vivent. */
struct Player
{
    double phase[4] {}, t = 0.0;
    const double freqs[4] = { 110.0, 220.0, 277.18, 329.63 };

    void fill (juce::AudioBuffer<float>& b, double fs)
    {
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double env = 0.35 + 0.65 * std::exp (-std::fmod (t, 0.5) * 6.0);
            double v = 0.0;
            for (int k = 0; k < 4; ++k)
            {
                phase[k] = std::fmod (phase[k] + freqs[k] / fs, 1.0);
                v += (2.0 * phase[k] - 1.0) * (k == 0 ? 0.5 : 0.18);
            }
            const float s = (float) (0.45 * env * v);
            for (int c = 0; c < b.getNumChannels(); ++c)
                b.setSample (c, i, s);
            t += 1.0 / fs;
        }
    }
};
}

int main (int argc, char** argv)
{
    if (argc > 1 && juce::String (argv[1]) == "--etat")
        return ccbtest::stateFixtureMain<CCB_SNAP_PROCESSOR> (argc, argv);

    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captures");
    dir.createDirectory();
    const juce::String prefix (CCB_SNAP_PREFIX);
    constexpr int W = ccb::uiBaseWidth, H = ccb::uiBaseHeight;

    auto proc = std::make_unique<CCB_SNAP_PROCESSOR>();
    const double fs = 48000.0;
    proc->setRateAndBufferSizeDetails (fs, 512);
    proc->prepareToPlay (fs, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    Player player;
    auto feed = [&] (int blocks) { for (int i = 0; i < blocks; ++i) { player.fill (buf, fs); proc->processBlock (buf, midi); } };
    feed (40);

    {
        auto ed = std::make_unique<CCB_SNAP_EDITOR> (*proc);
        auto& panel = ed->getPanel();
        auto animate = [&] (int frames) { for (int i = 0; i < frames; ++i) { feed (3); ed->step (1.0f / 30.0f); } };

        check (ed->getWidth() == W && ed->getHeight() == H,
               "taille par defaut " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
        check (! panel.isDrawerOpen(), "tiroir ferme par defaut");

        const auto problems = panel.findLayoutProblems();
        for (const auto& p : problems)
            std::printf ("    - %s\n", p.toRawUTF8());
        check (problems.isEmpty(), "mise en page sans chevauchement (" + juce::String (problems.size()) + " probleme(s))");

        animate (30);
        save (*ed, dir.getChildFile (prefix + "_1000x600.png"), 2.0f);

        panel.setDrawerOpenImmediately (true);
        animate (2);
        save (*ed, dir.getChildFile (prefix + "_tiroir.png"), 1.0f);
        panel.setDrawerOpenImmediately (false);

        // Chaque mode (icones de l'en-tete)
        if (auto* mp = proc->getState().getParameter (CCB_SNAP_MODE))
        {
            const int n = juce::jmin (5, mp->getNumSteps());
            for (int m = 0; m < n; ++m)
            {
                mp->setValueNotifyingHost (mp->convertTo0to1 ((float) m));
                animate (12);
                save (*ed, dir.getChildFile (prefix + "_mode" + juce::String (m) + ".png"), 1.0f);
            }
            mp->setValueNotifyingHost (mp->getDefaultValue());
        }

        // Tailles extremes : tout est mis a l'echelle d'un bloc, ratio garde
        ed->setSize (W * 6 / 10, H * 6 / 10);
        check (ed->getWidth() == W * 6 / 10 && ed->getHeight() == H * 6 / 10,
               "taille minimale " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
        animate (2);
        save (*ed, dir.getChildFile (prefix + "_min.png"), 1.0f);
        ed->setSize (W * 25 / 10, H * 25 / 10);
        check (ed->getWidth() == W * 25 / 10 && ed->getHeight() == H * 25 / 10,
               "taille maximale " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
        animate (2);
        save (*ed, dir.getChildFile (prefix + "_max.png"), 0.5f);
        check (panel.findLayoutProblems().isEmpty(), "mise en page identique a la taille maximale");

        ed->setSize (1400, 840);
    }

    // Sauvegarde, nouvelle instance, rechargement : la taille doit revenir
    juce::MemoryBlock state;
    proc->getStateInformation (state);
    auto proc2 = std::make_unique<CCB_SNAP_PROCESSOR>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor());
        check (ed->getWidth() == 1400 && ed->getHeight() == 840,
               "taille retrouvee apres rechargement : " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
    }
    for (int i = 0; i < 5; ++i) { std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor()); }
    check (true, "interface ouverte et refermee 5 fois");

    const char junk[] = "pas un etat valide";
    proc2->setStateInformation (junk, (int) sizeof (junk));
    check (true, "etat corrompu ignore sans plantage");

    std::printf ("%s : %d echec(s)\n", JucePlugin_Name, failures);
    return failures == 0 ? 0 : 1;
}
