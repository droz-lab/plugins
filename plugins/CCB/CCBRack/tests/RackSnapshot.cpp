// Ouvre CCB Rack sans DAW et verifie son interface :
//   - vue d'ensemble sans chevauchement, chaque vue detaillee sans chevauchement ;
//   - captures PNG : vue d'ensemble, EQ et Multiband deplies, grand pad XY, chaque vue detaillee,
//     tailles minimale et maximale ;
//   - glisser-deposer simule, reouverture, taille retrouvee, etat corrompu.
//
//   CCBRackSnapshot <dossier>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ui/panels/CompScreen.h"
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

struct Player
{
    double phase[4] {}, t = 0.0;
    const double freqs[4] = { 110.0, 220.0, 277.18, 329.63 };
    void fill (juce::AudioBuffer<float>& b, double fs)
    {
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const double env = 0.35 + 0.65 * std::exp (-std::fmod (t, 0.5) * 6.0);
            double v = 0.0, w = 0.0;
            for (int k = 0; k < 4; ++k)
            {
                phase[k] = std::fmod (phase[k] + freqs[k] / fs, 1.0);
                v += (2.0 * phase[k] - 1.0) * (k == 0 ? 0.5 : 0.18);
                // canal droit : accords legerement decales (un peu d'image stereo)
                w += (2.0 * std::fmod (phase[k] + (k == 0 ? 0.0 : 0.17 * k), 1.0) - 1.0) * (k == 0 ? 0.5 : 0.18);
            }
            b.setSample (0, i, (float) (0.45 * env * v));
            if (b.getNumChannels() > 1) b.setSample (1, i, (float) (0.45 * env * w));
            t += 1.0 / fs;
        }
    }
};
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captures");
    dir.createDirectory();
    constexpr int W = ccb::RackView::baseWidth, H = ccb::RackView::baseHeight;

    auto proc = std::make_unique<CCBRackProcessor>();
    const double fs = 48000.0;
    proc->setRateAndBufferSizeDetails (fs, 512);
    proc->prepareToPlay (fs, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    Player player;
    auto feed = [&] (int blocks) { for (int i = 0; i < blocks; ++i) { player.fill (buf, fs); proc->processBlock (buf, midi); } };
    feed (60);

    {
        auto ed = std::make_unique<CCBRackEditor> (*proc);
        auto& view = ed->getView();
        auto animate = [&] (int frames) { for (int i = 0; i < frames; ++i) { feed (3); view.step(); } };

        check (ed->getWidth() == W && ed->getHeight() == H, "taille par defaut " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
        const auto problems = view.findLayoutProblems();
        for (const auto& p : problems) std::printf ("    - %s\n", p.toRawUTF8());
        check (problems.isEmpty(), "vue d'ensemble sans chevauchement (" + juce::String (problems.size()) + " probleme(s))");

        animate (30);
        save (*ed, dir.getChildFile ("ccb_rack_overview.png"), 1.5f);

        view.toggleUtility (ccb::RackSlot::eq1);
        animate (3);
        save (*ed, dir.getChildFile ("ccb_rack_eq.png"), 1.0f);
        view.toggleUtility (ccb::RackSlot::multiband);
        animate (3);
        save (*ed, dir.getChildFile ("ccb_rack_multiband.png"), 1.0f);
        view.toggleUtility (ccb::RackSlot::multiband);

        // Glisser-deposer simule a la souris : la Tape tiree tout a droite, par son nom.
        // (Comme JUCE, la position d'appui est recalculee dans le repere de la tranche
        // qui se deplace : c'est ce qui bloquait les modules.)
        {
            auto& console = view.getConsole();
            auto* strip = view.getStrip (ccb::RackSlot::tape);
            auto src = juce::Desktop::getInstance().getMainMouseSource();
            const auto downConsole = strip->getPosition().toFloat() + juce::Point<float> (40.0f, 12.0f);
            const auto t0 = juce::Time::getCurrentTime();
            auto ev = [&] (juce::Point<float> consolePos, bool dragged)
            {
                const auto origin = strip->getPosition().toFloat();
                return juce::MouseEvent (src, consolePos - origin, {}, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, strip, strip, t0,
                                         downConsole - origin, t0, 1, dragged);
            };
            strip->mouseDown (ev (downConsole, false));
            for (int k = 1; k <= 30; ++k)
                strip->mouseDrag (ev (downConsole + juce::Point<float> ((float) k * 15.0f, 0.0f), true));
            // Capture en plein geste : les autres modules se sont deja ranges (apercu)
            for (auto* c : console.getChildren()) juce::Desktop::getInstance().getAnimator().cancelAnimation (c, true);
            save (*ed, dir.getChildFile ("ccb_rack_glisser.png"), 1.0f);
            for (int k = 31; k <= 60; ++k)
                strip->mouseDrag (ev (downConsole + juce::Point<float> ((float) k * 15.0f, 0.0f), true));
            const int reached = strip->getX();
            strip->mouseUp (ev (downConsole + juce::Point<float> (900.0f, 0.0f), true));
            for (auto* c : console.getChildren()) juce::Desktop::getInstance().getAnimator().cancelAnimation (c, true);
            animate (2);
            int tapeIndex = 0;
            const auto order = proc->getController().getOrder();
            for (int i = 0; i < ccb::numRackSlots; ++i) if (order[(size_t) i] == ccb::RackSlot::tape) tapeIndex = i;
            check (reached > 700 && tapeIndex >= 8, "glisser-deposer a la souris : la Tape suit la souris (x = "
                       + juce::String (reached) + ") et arrive en position " + juce::String (tapeIndex));
            juce::ignoreUnused (console);
            proc->getController().setOrder (ccb::RackEngine::defaultOrder());
            animate (2);
        }

        // LFO : la main du LFO 1 glissee sur le Feedback du Delay, molette pendant le survol
        {
            auto& strip = view.getColumn().getLfoStrip (0);
            auto& hand = strip.hand;
            ccb::CCBKnob* target = nullptr;
            std::function<void (juce::Component&)> find = [&] (juce::Component& c)
            {
                for (auto* ch : c.getChildren())
                {
                    if (auto* k = dynamic_cast<ccb::CCBKnob*> (ch))
                        if (k->getParameter() != nullptr && k->getParameter()->getParameterID() == "dly_feedback") target = k;
                    find (*ch);
                }
            };
            find (view);
            check (target != nullptr, "potard Feedback du Delay trouve");
            auto src = juce::Desktop::getInstance().getMainMouseSource();
            const auto t0 = juce::Time::getCurrentTime();
            const auto handDown = juce::Point<float> (10.0f, 10.0f);
            auto ev = [&] (juce::Point<float> viewPos, juce::ModifierKeys mods)
            {
                const auto local = hand.getLocalPoint (&view, viewPos);
                return juce::MouseEvent (src, local, mods, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &hand, &hand, t0, handDown, t0, 1, true);
            };
            const auto handView = view.getLocalPoint (&hand, handDown);
            const auto knobView = view.getLocalArea (target, target->getLocalBounds()).getCentre().toFloat();
            hand.mouseDown (ev (handView, {}));
            for (int k = 1; k <= 20; ++k)
                hand.mouseDrag (ev (handView + (knobView - handView) * ((float) k / 20.0f), {}));
            juce::MouseWheelDetails w {}; w.deltaY = 0.5f; w.isReversed = false;
            hand.mouseWheelMove (ev (knobView, {}), w);       // plage : +50 % -> +55 %
            animate (2);
            save (*ed, dir.getChildFile ("ccb_rack_lfo_apercu.png"), 1.0f);
            {
                // Le survol est reconnu aussi sur le bord du potard (pas seulement au centre)
                const auto box = view.getLocalArea (&target->slider, target->slider.getLocalBounds());
                check (view.modulatableKnobAt (box.getCentre()) == target && view.modulatableKnobAt (box.getTopRight() + juce::Point<int> (-3, 3)) == target
                           && proc->getController().getAssignments().empty(),
                       "apercu au survol : potard reconnu, rien n'est encore enregistre");
            }
            hand.mouseUp (ev (knobView, {}));
            const auto& as = proc->getController().getAssignments();
            check (as.size() == 1 && as[0].paramID == "dly_feedback" && ! as[0].bipolar && as[0].amount > 0.5f,
                   "LFO 1 glisse sur le Feedback du Delay (plage " + juce::String (as.empty() ? 0.0f : as[0].amount, 2) + ", unipolaire)");
            // Bipolaire avec Maj, sur le Drive de la Tape
            ccb::CCBKnob* drive = nullptr;
            std::function<void (juce::Component&)> find2 = [&] (juce::Component& c)
            {
                for (auto* ch : c.getChildren())
                {
                    if (auto* k = dynamic_cast<ccb::CCBKnob*> (ch))
                        if (k->getParameter() != nullptr && k->getParameter()->getParameterID() == "tape_drive") drive = k;
                    find2 (*ch);
                }
            };
            find2 (view);
            auto& hand2 = view.getColumn().getLfoStrip (1).hand;
            auto ev2 = [&] (juce::Point<float> viewPos, juce::ModifierKeys mods)
            {
                return juce::MouseEvent (src, hand2.getLocalPoint (&view, viewPos), mods, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &hand2, &hand2, t0, handDown, t0, 1, true);
            };
            const auto h2 = view.getLocalPoint (&hand2, handDown);
            const auto d2 = view.getLocalArea (drive, drive->getLocalBounds()).getCentre().toFloat();
            hand2.mouseDown (ev2 (h2, {}));
            for (int k = 1; k <= 20; ++k) hand2.mouseDrag (ev2 (h2 + (d2 - h2) * ((float) k / 20.0f), juce::ModifierKeys::shiftModifier));
            hand2.mouseUp (ev2 (d2, juce::ModifierKeys::shiftModifier));
            check (as.size() == 2 && as[1].paramID == "tape_drive" && as[1].bipolar, "LFO 2 avec Maj : affectation bipolaire sur le Drive de la Tape");
            animate (20);
            save (*ed, dir.getChildFile ("ccb_rack_lfo_affecte.png"), 1.0f);
            {
                // Un anneau au-dessus de chaque potard module : molette = plage, double-clic = supprimer
                const auto& rings = view.getModRings();
                ccb::RackModRing* overDrive = nullptr;
                for (auto& r : rings) if (r->getAssignment() == 1) overDrive = r.get();
                const auto box = view.getLocalArea (&drive->slider, drive->slider.getLocalBounds());
                check (rings.size() == 2 && overDrive != nullptr && overDrive->isVisible()
                           && overDrive->getBottom() <= box.getY() + 6 && overDrive->getX() >= box.getX() && overDrive->getRight() <= box.getRight() + 6,
                       "anneau d'affectation au-dessus du potard module (" + juce::String ((int) rings.size()) + " anneaux)");
                if (overDrive != nullptr)
                {
                    const float before = proc->getController().getAssignments()[1].amount;
                    const auto c = overDrive->getLocalBounds().getCentre().toFloat();
                    juce::MouseEvent me (src, c, {}, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, overDrive, overDrive, t0, c, t0, 1, false);
                    juce::MouseWheelDetails wd {}; wd.deltaY = 1.0f;
                    overDrive->mouseWheelMove (me, wd);
                    overDrive->mouseDown (me);
                    juce::MouseEvent up (src, c + juce::Point<float> (0.0f, -12.0f), {}, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, overDrive, overDrive, t0, c, t0, 1, true);
                    overDrive->mouseDrag (up);
                    overDrive->mouseUp (up);
                    const float after = proc->getController().getAssignments()[1].amount;
                    check (after > before + 0.1f, "anneau au-dessus du potard : molette et glisser vers le haut = plage plus grande ("
                               + juce::String (before, 2) + " -> " + juce::String (after, 2) + ")");
                    save (*ed, dir.getChildFile ("ccb_rack_lfo_anneaux.png"), 1.0f);
                    juce::MouseEvent dc (src, c, {}, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, overDrive, overDrive, t0, c, t0, 2, false);
                    overDrive->mouseDoubleClick (dc);
                    check (proc->getController().getAssignments().size() == 1, "double-clic sur l'anneau du potard : affectation supprimee");
                    proc->getController().assign (1, "tape_drive", after, true);
                    animate (3);
                }
            }
            {
                // Le de du LFO 3 : nouvelle forme sans ouvrir l'editeur
                auto& s3 = view.getColumn().getLfoStrip (2);
                const auto before = proc->getEngine().lfos[2]->getStore().editPattern();
                s3.dice.onClick();
                check (! (before == proc->getEngine().lfos[2]->getStore().editPattern()) && s3.dice.isVisible(),
                       "de du LFO 3 : nouvelle forme tiree sans ouvrir l'editeur");
                proc->getEngine().lfos[2]->getStore().undo();
            }
            // Le double-clic sur le potard le remet a son defaut, l'affectation reste
            // (le double-clic sur le petit anneau du LFO, lui, supprime l'affectation)
            const auto ringsBefore = strip.rings().size();
            check (ringsBefore == 1, "un anneau d'affectation sous le LFO 1");
            {
                auto r0 = strip.rings()[0].second.getCentre();
                juce::MouseEvent dc (src, r0, {}, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &strip, &strip, t0, r0, t0, 2, false);
                strip.mouseDoubleClick (dc);
            }
            check (proc->getController().getAssignments().size() == 1 && proc->getController().getAssignments()[0].paramID == "tape_drive",
                   "double-clic sur l'anneau : affectation supprimee");
            // Editeur deplie du LFO 2
            view.toggleLfoPanel (1);
            animate (4);
            save (*ed, dir.getChildFile ("ccb_rack_lfo_editeur.png"), 1.0f);
            check (view.findLayoutProblems().isEmpty(), "mise en page saine avec un LFO deplie");
            view.toggleLfoPanel (1);
        }

        // Un seul reglage de dosage par module, le meme dans la console et la vue detaillee
        {
            auto knobIDs = [] (juce::Component& root)
            {
                juce::StringArray ids;
                std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
                {
                    for (auto* ch : c.getChildren())
                    {
                        if (auto* k = dynamic_cast<ccb::CCBKnob*> (ch))
                        {
                            if (k->getParameter() != nullptr && ch->isVisible()) ids.add (k->getParameter()->getParameterID());
                        }
                        else walk (*ch);
                    }
                };
                walk (root);
                return ids;
            };
            const std::pair<ccb::RackSlot, const char*> expected[] = {
                { ccb::RackSlot::filter, "rack_amtFilter" }, { ccb::RackSlot::tape, "rack_amtTape" },
                { ccb::RackSlot::distortion, "dist_mix" }, { ccb::RackSlot::comp, "comp_mix" }, { ccb::RackSlot::crush, "crush_mix" },
                { ccb::RackSlot::noise, "noise_mix" }, { ccb::RackSlot::delay, "dly_mix" }, { ccb::RackSlot::reverb, "rev_mix" } };
            for (const auto& [slot, id] : expected)
            {
                const auto onStrip = knobIDs (*view.getStrip (slot));
                view.openDetail (slot);
                animate (2);
                const auto inPanel = knobIDs (*view.getDetailPanel());
                view.showOverview();
                animate (1);
                int dosage = 0;
                for (auto* other : { "rack_amtFilter", "rack_amtTape", "filt_mix", "tape_mix", "dist_mix", "comp_mix", "crush_mix", "noise_mix", "dly_mix", "rev_mix" })
                    if (juce::String (other) != id && (onStrip.contains (other) || inPanel.contains (other))) ++dosage;
                check (onStrip.contains (id) && inPanel.contains (id) && dosage == 0,
                       juce::String (ccb::rackSlotInfo (slot).name) + " : un seul dosage (" + id + ") dans la console et la vue detaillee");
            }
        }

        // Compresseur : le point de ratio suit la souris (sortie voulue a 0 dB -> ratio)
        {
            auto* ratio = proc->getState().getParameter ("comp_ratio");
            const float r = ccb::CompScreen::ratioForOutput (*ratio, 1, 0.0f, -10.0f, -20.0f, 0.0f, false);
            const float out = ccb::CompScreen::staticOut (1, 0.0f, -20.0f, r, 0.0f, false);
            check (std::abs (r - 2.0f) < 0.15f && std::abs (out + 10.0f) < 0.3f,
                   "comp : point de ratio a -10 dB pour un seuil a -20 dB -> ratio " + juce::String (r, 2) + ":1");
        }

        // Amount du Filter a 30 % : la courbe s'aplatit
        {
            auto* p = proc->getState().getParameter (ccb::RackEngine::moduleAmountID (ccb::RackSlot::filter));
            auto* lp = proc->getState().getParameter ("filt_lpFreq");
            auto* hs = proc->getState().getParameter ("filt_hpFreq");
            lp->setValueNotifyingHost (lp->convertTo0to1 (2500.0f));
            hs->setValueNotifyingHost (hs->convertTo0to1 (300.0f));
            p->setValueNotifyingHost (0.3f);
            animate (3);
            auto* f = view.getStrip (ccb::RackSlot::filter);
            auto img = view.createComponentSnapshot (f->getBounds() + view.getConsole().getPosition(), true, 2.0f);
            juce::FileOutputStream out (dir.getChildFile ("ccb_rack_filtre_amount30.png").getFullPathName());
            out.setPosition (0); out.truncate();
            juce::PNGImageFormat().writeImageToStream (img, out);
            p->setValueNotifyingHost (1.0f);
            animate (3);
            auto img2 = view.createComponentSnapshot (f->getBounds() + view.getConsole().getPosition(), true, 2.0f);
            juce::FileOutputStream out2 (dir.getChildFile ("ccb_rack_filtre_amount100.png").getFullPathName());
            out2.setPosition (0); out2.truncate();
            juce::PNGImageFormat().writeImageToStream (img2, out2);
            proc->getController().applyPreset (ccb::RackController::initPreset());
            animate (2);
        }

        // Colonne de droite, en gros plan
        {
            auto col = view.getColumn().getBounds();
            auto img = view.createComponentSnapshot (col.expanded (6), true, 3.0f);
            juce::FileOutputStream out (dir.getChildFile ("ccb_rack_colonne.png").getFullPathName());
            out.setPosition (0); out.truncate();
            juce::PNGImageFormat().writeImageToStream (img, out);
        }

        // Glisser-deposer : la Reverb tout au debut, puis retour a l'ordre par defaut
        auto& ctl = proc->getController();
        ctl.moveSlot (ccb::RackSlot::reverb, 0);
        animate (2);
        check (ctl.getOrder()[0] == ccb::RackSlot::reverb && view.getStrip (ccb::RackSlot::reverb)->getX() == 0,
               "Reverb deplacee en tete : la tranche suit");
        check (view.findLayoutProblems().isEmpty(), "mise en page saine apres deplacement");
        ctl.setOrder (ccb::RackEngine::defaultOrder());
        animate (2);

        // Chaque vue detaillee
        for (int i = 0; i < ccb::numRackModules; ++i)
        {
            const auto s = (ccb::RackSlot) i;
            view.openDetail (s);
            animate (6);
            auto* panel = view.getDetailPanel();
            check (panel != nullptr, juce::String ("vue detaillee ") + ccb::rackSlotInfo (s).name);
            if (panel != nullptr)
            {
                const auto pr = panel->findLayoutProblems();
                for (const auto& p : pr) std::printf ("    - %s\n", p.toRawUTF8());
                check (pr.isEmpty(), juce::String ("  panneau ") + ccb::rackSlotInfo (s).name + " sans chevauchement");
            }
            save (*ed, dir.getChildFile ("ccb_rack_detail_" + juce::String (ccb::rackSlotInfo (s).key) + ".png"), 1.0f);
        }
        view.showOverview();

        // Un preset de chaque categorie (rendu visuel)
        const auto& presets = ccb::RackController::factoryPresets();
        ctl.applyPreset (presets[20]);
        animate (20);
        save (*ed, dir.getChildFile ("ccb_rack_preset.png"), 1.0f);

        ed->setSize (W * 6 / 10, H * 6 / 10);
        check (ed->getWidth() == W * 6 / 10, "taille minimale " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
        animate (2);
        save (*ed, dir.getChildFile ("ccb_rack_min.png"), 1.0f);
        ed->setSize (W * 2, H * 2);
        check (ed->getWidth() == W * 2, "taille maximale " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
        ed->setSize (1750, 1000);
    }

    juce::MemoryBlock state;
    proc->getStateInformation (state);
    auto proc2 = std::make_unique<CCBRackProcessor>();
    proc2->setStateInformation (state.getData(), (int) state.getSize());
    check (proc2->getController().getCurrentPresetName() == proc->getController().getCurrentPresetName(),
           "preset courant retrouve : " + proc2->getController().getCurrentPresetName());
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor());
        check (ed->getWidth() == 1750 && ed->getHeight() == 1000,
               "taille retrouvee apres rechargement : " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
    }
    for (int i = 0; i < 5; ++i) { std::unique_ptr<juce::AudioProcessorEditor> ed (proc2->createEditor()); }
    check (true, "interface ouverte et refermee 5 fois");
    const char junk[] = "pas un etat valide";
    proc2->setStateInformation (junk, (int) sizeof (junk));
    check (true, "etat corrompu ignore sans plantage");

    std::printf ("CCB Rack : %d echec(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
