// Ouvre CCB Shaper sans DAW, verifie la mise en page et fait des captures PNG :
// taille de base (x2), tiroir ouvert, chaque style du generateur, presets,
// grille triolet, tailles minimale / maximale, reouverture et taille retrouvee.
//
//   ShaperSnapshot <dossier>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ui/ShaperPanel.h"
#include "core/FactoryBank.h"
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

/** Tete de lecture factice : 120 BPM, lecture en cours. */
struct FakeHead : public juce::AudioPlayHead
{
    double ppq = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setIsPlaying (true);
        p.setBpm (120.0);
        p.setPpqPosition (ppq);
        return p;
    }
};

/** Accords en dents de scie avec une basse qui pulse. */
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
            for (int c = 0; c < b.getNumChannels(); ++c)
                b.setSample (c, i, (float) (0.45 * env * v));
            t += 1.0 / fs;
        }
    }
};
}

/** Gestes souris simules sur la grille (zone d'edition, vide au depart),
    puis STORE / rappel et x2 / ÷2. */
void testGestures (CCBShaperProcessor& proc, shaper::ShaperPanel& panel)
{
    using namespace shaper;
    auto& grid = panel.screen.grid;
    proc.setActiveSlot (editIndex);
    auto& store = proc.getStore();
    store.set (editIndex, FactoryBank::empty());
    const auto b = grid.getLocalBounds().toFloat();
    auto plot = b.withTrimmedBottom ((float) GridView::stripHeight + 4.0f).reduced (1.0f, 8.0f);
    const float sw = plot.getWidth() / 16.0f;
    auto at = [&] (float step, float level) { return juce::Point<float> (plot.getX() + step * sw, plot.getBottom() - level * plot.getHeight()); };
    auto src = juce::Desktop::getInstance().getMainMouseSource();
    auto ev = [&] (juce::Point<float> p, juce::ModifierKeys m, juce::Point<float> down, bool dragged)
    {
        const auto now = juce::Time::getCurrentTime();
        return juce::MouseEvent (src, p, m, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &grid, &grid, now, down, now, 1, dragged);
    };
    auto gesture = [&] (std::vector<juce::Point<float>> path, int extraMods)
    {
        const juce::ModifierKeys m (juce::ModifierKeys::leftButtonModifier | extraMods);
        grid.mouseDown (ev (path.front(), m, path.front(), false));
        for (size_t i = 1; i < path.size(); ++i) grid.mouseDrag (ev (path[i], m, path.front(), true));
        grid.mouseUp (ev (path.back(), juce::ModifierKeys (extraMods), path.front(), path.size() > 1));
    };
    auto stepOf = [&] (int i) -> const Step& { return store.editPattern().steps[(size_t) i]; };

    gesture ({ at (0.5f, 0.5f) }, 0);
    check (stepOf (0).points.size() == 3 && std::abs (stepOf (0).evaluate (0.5f) - 0.5f) < 1e-4f, "clic : ajoute un point snappe (50 %)");

    gesture ({ at (2.5f, 0.26f), at (3.5f, 0.26f), at (4.5f, 0.24f), at (5.5f, 0.25f) }, juce::ModifierKeys::shiftModifier);
    bool flat = true;
    for (int i = 2; i <= 5; ++i) flat = flat && std::abs (stepOf (i).evaluate (0.3f) - 0.25f) < 1e-4f && stepOf (i).points.size() == 2;
    check (flat, "Maj + glisser : marches a 25 % sur 4 pas");

    gesture ({ at (6.5f, 1.0f), at (7.5f, 1.0f) }, juce::ModifierKeys::commandModifier);
    check (stepOf (6).evaluate (0.0f) < 0.01f && stepOf (6).evaluate (0.5f) > 0.99f && stepOf (7).evaluate (1.0f) < 0.01f,
           "Ctrl + glisser : triangles");

    gesture ({ at (8.2f, 0.8f), at (9.2f, 0.8f), at (10.2f, 0.8f) }, juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier);
    check (stepOf (9).evaluate (0.0f) > 0.79f && stepOf (9).evaluate (1.0f) < 0.01f, "Ctrl + Maj + glisser vers la droite : rampes descendantes");
    gesture ({ at (14.5f, 0.6f), at (13.5f, 0.6f) }, juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier);
    check (stepOf (13).evaluate (0.0f) > 0.59f && stepOf (13).evaluate (1.0f) < 0.01f, "Ctrl + Maj vers la gauche : toujours descendantes");

    const float before = stepOf (6).evaluate (0.25f);
    gesture ({ at (6.25f, 0.5f), at (6.25f, 0.6f), at (6.25f, 0.8f) }, juce::ModifierKeys::altModifier);
    check (stepOf (6).evaluate (0.25f) > before + 0.05f, "Alt + glisser vers le haut : le segment se bombe");

    const auto beforeUndo = store.editPattern();
    store.undo();
    check (store.editPattern() != beforeUndo && std::abs (stepOf (6).evaluate (0.25f) - before) < 1e-4f, "Annuler : revient avant le dernier geste");
    store.redo();

    // Double-clic : tous les points se suppriment, bords compris
    auto dbl = [&] (juce::Point<float> p)
    {
        const juce::ModifierKeys m (juce::ModifierKeys::leftButtonModifier);
        grid.mouseDown (ev (p, m, p, false));
        grid.mouseUp (ev (p, {}, p, false));
        grid.mouseDoubleClick (ev (p, m, p, false));
    };
    dbl (at (0.5f, 0.5f));
    check (stepOf (0).points.size() == 2 && stepOf (0).evaluate (0.5f) > 0.99f, "double-clic : supprime un point du milieu");
    dbl (at (6.5f, 1.0f));                       // sommet du triangle -> 2 points restants
    dbl (at (6.0f + 0.02f, 0.0f));               // bord de debut d'un pas a 2 points -> plat
    check (stepOf (6).points.size() == 2 && std::abs (stepOf (6).evaluate (0.2f) - stepOf (6).evaluate (0.8f)) < 1e-4f,
           "double-clic sur un bord (pas a 2 points) : le pas devient plat");
    dbl (at (7.0f + 0.02f, 0.0f));               // triangle du pas 7 : bord de debut supprime
    check (stepOf (7).evaluate (0.0f) > 0.99f && stepOf (7).evaluate (1.0f) < 0.01f,
           "double-clic sur le bord de debut : le pas commence au niveau du point suivant");

    // Bande du bas : ratchet (ligne du haut) et verrou (ligne du bas)
    const auto strip = b.withTrimmedTop (b.getHeight() - (float) GridView::stripHeight);
    gesture ({ { plot.getX() + 11.5f * sw, strip.getY() + 4.0f } }, 0);
    gesture ({ { plot.getX() + 12.5f * sw, strip.getBottom() - 4.0f } }, 0);
    check (stepOf (11).ratchet == 2 && stepOf (12).locked, "bande : ratchet x2 et verrou au clic");

    // Selection au rectangle puis suppression : pas entierement selectionnes -> silence
    gesture ({ at (1.9f, 0.9f), at (3.0f, 0.5f), at (4.1f, -0.02f) }, 0);
    check (grid.hasSelection(), "glisser dans le vide : selection");
    grid.deleteSelection();
    check (! stepOf (2).isOn() && ! stepOf (3).isOn(), "Suppr : la selection devient silence");

    // Decaler tout le pattern d'un pas
    const auto ref = store.editPattern();
    grid.shiftSteps (1);
    check (store.editPattern().steps[1] == ref.steps[0] && store.editPattern().steps[0] == ref.steps[15], "decaler d'un pas a droite (rotation)");
    grid.mirrorSteps();
    grid.mirrorSteps();
    bool mirrorOk = true;
    for (int i = 0; i < 16; ++i)
        for (float x = 0.05f; x < 1.0f; x += 0.1f)
            mirrorOk = mirrorOk && std::abs (store.editPattern().steps[(size_t) i].evaluate (x) - ref.steps[(size_t) ((i + 15) % 16)].evaluate (x)) < 1e-3f;
    check (mirrorOk, "symetriser deux fois : retour a l'identique (courbes comprises)");

    grid.setGridMode (GridMode::triplet);
    check (store.editPattern().numSteps == 24 && store.editPattern().grid == GridMode::triplet, "passage en triolet : 16 x 1/16 -> 24 x 1/16T (meme duree)");
    store.undo();
    check (store.editPattern().grid == GridMode::binary && store.editPattern().numSteps == 16, "annuler le passage en triolet");

    // x2 / ÷2 : la resolution change, le dessin non
    const auto drawn = store.editPattern();
    panel.screen.changeSpeed (-1);
    check (store.editPattern().rate == Rate::r1_32 && store.editPattern().steps == drawn.steps, "x2 : 1/16 -> 1/32, dessin intact");
    panel.screen.changeSpeed (-1);
    check (store.editPattern().rate == Rate::r1_32, "x2 : limite 1/32");
    panel.screen.changeSpeed (1);
    panel.screen.changeSpeed (1);
    check (store.editPattern().rate == Rate::r1_8, "÷2 deux fois : 1/32 -> 1/8");
    store.undo(); store.undo(); store.undo();
    check (store.editPattern().rate == Rate::r1_16, "annuler x2 / ÷2");

    // STORE puis slot 4, puis rappel
    const auto toStore = store.editPattern();
    panel.slots.slotClicked (4);
    check (! store.isFilled (4), "clic sur un slot vide sans STORE : rien");
    // armer STORE comme un clic sur le bouton
    for (auto* c : panel.slots.getChildren())
        if (auto* b = dynamic_cast<juce::TextButton*> (c); b != nullptr && b->getButtonText() == "STORE")
        {
            b->setToggleState (true, juce::dontSendNotification);
            b->onClick();
        }
    check (panel.slots.isStoreArmed(), "STORE arme");
    panel.slots.slotClicked (4);
    check (store.isFilled (4) && store.get (4) == toStore && ! panel.slots.isStoreArmed(), "STORE puis 4 : pattern range, STORE desarme");
    store.set (editIndex, FactoryBank::empty());
    panel.slots.slotClicked (4);
    check (store.editPattern() == toStore && proc.getActiveSlot() == editIndex, "clic sur le slot 4 : recharge dans l'edition");
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captures");
    dir.createDirectory();
    constexpr int W = ccb::uiBaseWidth, H = ccb::uiBaseHeight;

    auto proc = std::make_unique<CCBShaperProcessor>();
    FakeHead head;
    proc->setPlayHead (&head);
    const double fs = 48000.0;
    const int bs = 512;
    proc->setRateAndBufferSizeDetails (fs, bs);
    proc->prepareToPlay (fs, bs);
    juce::AudioBuffer<float> buf (2, bs);
    juce::MidiBuffer midi;
    Player player;
    auto feed = [&] (int blocks)
    {
        for (int i = 0; i < blocks; ++i)
        {
            player.fill (buf, fs);
            proc->processBlock (buf, midi);
            head.ppq += bs / fs * 2.0;
        }
    };
    feed (200);   // plus d'une mesure : l'audio en fond est rempli

    {
        auto ed = std::make_unique<CCBShaperEditor> (*proc);
        auto& panel = dynamic_cast<shaper::ShaperPanel&> (ed->getPanel());
        auto animate = [&] (int frames) { for (int i = 0; i < frames; ++i) { feed (3); ed->step (1.0f / 30.0f); } };

        check (ed->getWidth() == W && ed->getHeight() == H, "taille par defaut");
        const auto problems = panel.findLayoutProblems();
        for (const auto& p : problems) std::printf ("    - %s\n", p.toRawUTF8());
        check (problems.isEmpty(), "mise en page sans chevauchement");

        animate (20);
        save (*ed, dir.getChildFile ("shaper_1000x600.png"), 2.0f);

        panel.setDrawerOpenImmediately (true);
        animate (2);
        save (*ed, dir.getChildFile ("shaper_tiroir.png"), 1.0f);
        panel.setDrawerOpenImmediately (false);

        // Chaque style du generateur (slot 2)
        proc->setActiveSlot (shaper::editIndex);
        auto* style = proc->getState().getParameter (CCBShaperProcessor::IDs::style);
        for (int s = 0; s < shaper::Generator::numStyles; ++s)
        {
            style->setValueNotifyingHost (style->convertTo0to1 ((float) s));
            panel.randomize();
            animate (6);
            save (*ed, dir.getChildFile ("shaper_style" + juce::String (s) + "_"
                                         + shaper::Generator::styleNames()[s].toLowerCase() + ".png"), 1.0f);
        }

        // Quelques presets, dont triolet et ratchets
        for (auto name : { "Trance gate classique", "Gate triolet", "Stutter fin de mesure", "Glitch 1", "Souffle 1 mesure" })
            for (const auto& e : shaper::FactoryBank::entries())
                if (e.name == juce::String::fromUTF8 (name))
                {
                    proc->getStore().set (shaper::editIndex, e.pattern);
                    animate (6);
                    save (*ed, dir.getChildFile ("shaper_preset_" + e.name.toLowerCase().replaceCharacter (' ', '_') + ".png"), 1.0f);
                }

        testGestures (*proc, panel);
        animate (4);
        save (*ed, dir.getChildFile ("shaper_gestes.png"), 1.0f);

        // Selection + verrous
        panel.screen.grid.selectAll();
        proc->getStore().beginEdit();
        proc->getStore().edit().steps[2].locked = true;
        proc->getStore().edit().steps[3].locked = true;
        proc->getStore().commit();
        // Quelques slots ranges (miniatures), le slot 2 entendu
        for (int k : { 1, 2, 3, 5 })
        {
            proc->generate();
            proc->getStore().storeTo (k);
        }
        proc->setActiveSlot (2);
        animate (4);
        save (*ed, dir.getChildFile ("shaper_selection.png"), 1.0f);

        ed->setSize (W * 6 / 10, H * 6 / 10);
        check (ed->getWidth() == W * 6 / 10, "taille minimale");
        animate (2);
        save (*ed, dir.getChildFile ("shaper_min.png"), 1.0f);
        ed->setSize (W * 25 / 10, H * 25 / 10);
        check (ed->getWidth() == W * 25 / 10, "taille maximale");
        animate (2);
        save (*ed, dir.getChildFile ("shaper_max.png"), 0.5f);
        ed->setSize (1400, 840);
    }

    // Reouverture apres rechargement : taille et patterns
    juce::MemoryBlock state;
    proc->getStateInformation (state);
    auto proc2 = std::make_unique<CCBShaperProcessor>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor());
        check (ed->getWidth() == 1400 && ed->getHeight() == 840, "taille retrouvee apres rechargement");
        check (proc2->getStore().get (1).numSteps == proc->getStore().get (1).numSteps && proc2->getActiveSlot() == proc->getActiveSlot(), "patterns recharges");
    }

    proc->setPlayHead (nullptr);
    std::printf ("\n%s\n", failures == 0 ? "Interface OK" : "Interface : ECHECS");
    return failures == 0 ? 0 : 1;
}
