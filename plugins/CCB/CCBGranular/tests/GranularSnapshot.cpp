// Ouvre CCB Granular sans DAW et verifie son interface :
//   - trois samples charges, des notes jouees : captures PNG (taille de base, reglages fins
//     du filtre ouverts, taille minimale) ;
//   - aucun chevauchement entre les elements ;
//   - l'etat (parametres + samples embarques) se sauvegarde et se recharge ;
//   - un etat corrompu ne fait pas planter.
//
//   CCBGranularSnapshot <dossier>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

using namespace ccb::granular;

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

/** Samples de demonstration : une nappe, une boucle de batterie, une voix. */
SampleData::Ptr makeDemo (int kind, double fs)
{
    SampleData::Ptr s = new SampleData();
    const int n = (int) (fs * (kind == 1 ? 4.0 : 7.0));
    s->audio.setSize (2, n);
    juce::Random r (kind + 3);
    const double twoPi = juce::MathConstants<double>::twoPi;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs, u = (double) i / n;
        double v = 0.0;
        if (kind == 0)        // nappe : accord doux qui respire
        {
            const double env = std::min (1.0, u * 8.0) * std::min (1.0, (1.0 - u) * 5.0) * (0.6 + 0.4 * std::sin (t * 1.7));
            for (double f : { 130.81, 196.0, 261.63, 329.63 })
                v += std::sin (twoPi * f * t + std::sin (t * 0.7)) * 0.18;
            v *= env;
        }
        else if (kind == 1)   // boucle : grosse caisse, caisse claire, charleston
        {
            const double beat = std::fmod (t, 0.5), half = std::fmod (t + 0.25, 0.5);
            v = std::sin (twoPi * (50.0 + 120.0 * std::exp (-beat * 30.0)) * beat) * std::exp (-beat * 9.0) * 0.8;
            if (std::fmod (t, 1.0) >= 0.5) v += (r.nextFloat() * 2.0 - 1.0) * std::exp (-std::fmod (t, 0.5) * 18.0) * 0.4;
            v += (r.nextFloat() * 2.0 - 1.0) * std::exp (-half * 60.0) * 0.15;
        }
        else                  // voix : phrases qui montent et descendent
        {
            const double phr = std::max (0.0, std::sin (u * juce::MathConstants<double>::pi * 3.2));
            const double f0 = 185.0 * (1.0 + 0.03 * std::sin (t * 5.5));
            for (int h = 1; h < 8; ++h)
                v += std::sin (twoPi * f0 * h * t) / (h * 1.6);
            v *= phr * 0.3;
        }
        s->audio.setSample (0, i, (float) v);
        s->audio.setSample (1, i, (float) v * 0.95f);
    }
    s->sampleRate = fs;
    s->name = kind == 0 ? "pad_brume_C3.wav" : (kind == 1 ? "loop_vinyl_120bpm.wav" : "voix_chorale_F#3.wav");
    s->path = "/demo/" + s->name;
    s->computePeaks();
    return s;
}

void setValue (juce::AudioProcessorValueTreeState& st, const juce::String& id, float v)
{
    auto* p = st.getParameter (id);
    p->setValueNotifyingHost (p->convertTo0to1 (v));
}
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "captures");
    dir.createDirectory();
    constexpr int W = CCBGranularProcessor::baseWidth, H = CCBGranularProcessor::baseHeight;

    auto proc = std::make_unique<CCBGranularProcessor>();
    const double fs = 48000.0;
    proc->setRateAndBufferSizeDetails (fs, 512);
    proc->prepareToPlay (fs, 512);

    // Trois samples et des reglages varies (comme la maquette)
    auto& st = proc->getState();
    // Samples ecrits en WAV puis charges comme depuis l'interface (decodage + analyse du tempo)
    const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ccb_granular_snapshot");
    tmp.createDirectory();
    for (int i = 0; i < numLanes; ++i)
    {
        auto demo = makeDemo (i, fs);
        const auto f = tmp.getChildFile (demo->name);
        f.deleteFile();
        {
            std::unique_ptr<juce::OutputStream> os = std::make_unique<juce::FileOutputStream> (f);
            juce::WavAudioFormat wav;
            auto w = wav.createWriterFor (os, juce::AudioFormatWriterOptions().withSampleRate (fs).withNumChannels (2).withBitsPerSample (24));
            w->writeFromAudioSampleBuffer (demo->audio, 0, demo->numFrames());
        }
        proc->loadSampleAsync (i, f);
    }
    auto waitIdle = [&]
    {
        for (int k = 0; k < 400; ++k)
        {
            proc->pollBackgroundWork();
            bool busy = false;
            for (int i = 0; i < numLanes; ++i) busy |= proc->isLoading (i) || proc->isSeparating (i);
            for (int i = 0; i < numLanes; ++i) busy |= proc->getState().getRawParameterValue (ids::lane (i, ids::warp))->load() > 0.5f && proc->isWarpPending (i);
            if (! busy) return true;
            juce::Thread::sleep (25);
        }
        return false;
    };
    check (waitIdle(), "Chargement des trois samples (WAV)");
    const float loopBpm = proc->getState().getRawParameterValue (ids::lane (1, ids::bpm))->load();
    check (std::abs (loopBpm - 120.0f) < 1.0f, "Tempo de la boucle detecte au chargement (" + juce::String (loopBpm, 2) + " BPM)");
    setValue (st, ids::lane (0, ids::position), 32.0f);  setValue (st, ids::lane (0, ids::scan), 0.25f);
    setValue (st, ids::lane (0, ids::spray), 30.0f);     setValue (st, ids::lane (0, ids::size), 260.0f);
    setValue (st, ids::lane (0, ids::random), 35.0f);    setValue (st, ids::lane (0, ids::reverse), 20.0f);
    setValue (st, ids::lane (1, ids::position), 10.0f);  setValue (st, ids::lane (1, ids::scan), 0.45f);
    setValue (st, ids::lane (1, ids::size), 60.0f);      setValue (st, ids::lane (1, ids::density), 24.0f);
    setValue (st, ids::lane (1, ids::cloud), 0.0f);      setValue (st, ids::lane (1, ids::window), 4.0f);
    setValue (st, ids::lane (1, ids::octave), -0.4f);    setValue (st, ids::lane (1, ids::reverse), 30.0f);
    setValue (st, ids::lane (2, ids::position), 44.0f);  setValue (st, ids::lane (2, ids::freeze), 1.0f);
    setValue (st, ids::lane (2, ids::key), 0.0f);        setValue (st, ids::lane (2, ids::size), 500.0f);
    setValue (st, ids::lane (2, ids::spray), 45.0f);     setValue (st, ids::lane (2, ids::octave), 0.7f);
    setValue (st, ids::lane (2, ids::quant), 1.0f);      setValue (st, ids::lane (2, ids::random), 700.0f);
    setValue (st, ids::lane (2, ids::tuneSt), -6.0f);    setValue (st, ids::lane (2, ids::tuneCt), 12.0f);
    setValue (st, ids::lane (0, ids::colorDose), 45.0f);  setValue (st, ids::lane (0, ids::colorCrush), 1.0f);
    setValue (st, ids::lane (1, ids::warp), 1.0f);       setValue (st, ids::lane (1, ids::warpMode), 0.0f);
    setValue (st, ids::lane (1, ids::sync), 1.0f);       setValue (st, ids::lane (1, ids::sizeDiv), 3.0f);
    setValue (st, ids::lane (1, ids::densDiv), 5.0f);    setValue (st, ids::lane (1, ids::scan), 0.7f);
    setValue (st, ids::lane (2, ids::zoneStart), 22.0f); setValue (st, ids::lane (2, ids::zoneEnd), 64.0f);
    setValue (st, ids::lane (0, ids::lowCut), 180.0f);   setValue (st, ids::lane (0, ids::highCut), 7000.0f);
    setValue (st, ids::lane (1, ids::pan), -0.3f);
    setValue (st, ids::lane (1, ids::tonal), 70.0f);
    setValue (st, ids::lane (2, ids::trim), 9.0f);
    setValue (st, ccb::MultibandProcessor::IDs::on, 1.0f);
    setValue (st, ids::scaleRoot, 9.0f);                 setValue (st, ids::scaleType, 2.0f);
    setValue (st, ccb::FilterProcessor::IDs::lpFreq, 2400.0f);  setValue (st, ccb::FilterProcessor::IDs::lpRes, 40.0f);
    setValue (st, ccb::FilterProcessor::IDs::hpFreq, 60.0f);

    // Un marqueur deplace sur la boucle (warp), puis calcul de la version warpee
    {
        auto m = proc->getMarkers (1);
        const auto tr = proc->getTransients (1);
        if (tr.size() > 3)
        {
            m.push_back ({ tr[3], WarpMap (m).beatAtSrc (tr[3]) + 0.25 });
            proc->setMarkers (1, m);
        }
        check (proc->getMarkers (1).size() >= 3, "Warp : marqueur ajoute sur une attaque");
    }
    check (waitIdle(), "Warp : version calculee en arriere-plan");
    check (proc->getEngine().getBank().getSharedWarped (1) != nullptr, "Warp : version warpee installee");
    check (waitIdle() && proc->getEngine().getBank().getSharedLayers (1) != nullptr
               && proc->getEngine().getBank().getSharedLayers (1)->source == proc->getEngine().getBank().getSharedWarped (1).get(),
           "Tonal : couches calculees sur la version warpee");

    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    float peak = 0.0f;
    bool finite = true;
    auto feed = [&] (int blocks)
    {
        for (int i = 0; i < blocks; ++i)
        {
            proc->processBlock (buf, midi);
            midi.clear();
            peak = juce::jmax (peak, buf.getMagnitude (0, buf.getNumSamples()));
            for (int c = 0; c < 2; ++c)
                for (int k = 0; k < buf.getNumSamples(); ++k)
                    finite &= std::isfinite (buf.getSample (c, k));
        }
    };
    for (int n : { 57, 60, 64 })
        midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditor());
    auto* editor = dynamic_cast<CCBGranularEditor*> (ed.get());
    check (editor != nullptr, "L'interface s'ouvre");
    if (editor == nullptr)
        return 1;

    // Joue ~1 s en faisant vivre l'ecran
    for (int k = 0; k < 30; ++k)
    {
        feed (3);
        editor->step (1.0f / 30.0f);
    }
    check (peak > 0.01f && finite, "Trois notes : ca sonne, sans valeur invalide (crete " + juce::String (peak, 3) + ")");
    check (proc->getEngine().getActiveVoices() == 3, "Trois voix actives");

    editor->setSize (W, H);
    auto& panel = editor->getPanel();
    const auto problems = panel.findLayoutProblems();
    for (auto& p : problems)
        std::printf ("    %s\n", p.toRawUTF8());
    check (problems.isEmpty(), "Mise en page sans chevauchement");
    check (save (*editor, dir.getChildFile ("ccb_granular.png"), 1.0f), "Capture taille de base");

    // Reglages fins du filtre
    for (auto* c : panel.getChildren())
        if (auto* b = dynamic_cast<juce::TextButton*> (c))
            if (b->getButtonText().contains ("glages fins"))
            {
                b->setToggleState (true, juce::dontSendNotification);
                b->onClick();
            }
    const auto problems2 = panel.findLayoutProblems();
    for (auto& p : problems2)
        std::printf ("    %s\n", p.toRawUTF8());
    check (problems2.isEmpty(), "Reglages fins ouverts : sans chevauchement");
    check (save (*editor, dir.getChildFile ("ccb_granular_reglages_fins.png"), 1.0f), "Capture reglages fins");

    // Lane 3 repliee : les deux autres prennent la place
    setValue (st, ids::lane (2, ids::fold), 1.0f);
    editor->step (1.0f / 30.0f);
    const auto problems3 = panel.findLayoutProblems();
    for (auto& p : problems3)
        std::printf ("    %s\n", p.toRawUTF8());
    check (problems3.isEmpty() && panel.lanes[2]->getHeight() < 60 && panel.lanes[0]->getHeight() > 350,
           "Lane repliee : en-tete seul, les autres s'agrandissent (" + juce::String (panel.lanes[0]->getHeight()) + " px)");
    check (save (*editor, dir.getChildFile ("ccb_granular_repliee.png"), 1.0f), "Capture lane repliee");
    setValue (st, ids::lane (2, ids::fold), 0.0f);
    editor->step (1.0f / 30.0f);

    // Presets : sauver, changer un reglage, recharger
    {
        const auto pf = tmp.getChildFile ("Test preset.ccbgran");
        check (proc->savePreset (pf) && pf.existsAsFile(), "Preset : sauvegarde (" + juce::String ((int) pf.getSize() / 1024) + " Ko, samples compris)");
        setValue (st, ids::lane (0, ids::spray), 77.0f);
        const int w = proc->uiWidth.load();
        check (proc->loadPreset (pf) && std::abs (st.getRawParameterValue (ids::lane (0, ids::spray))->load() - 30.0f) < 0.01f
                   && proc->getPresetName() == "Test preset" && proc->uiWidth.load() == w,
               "Preset : rechargement (reglages, nom, taille de fenetre gardee)");
    }

    editor->setSize (W / 2, H / 2);
    check (editor->getWidth() == W / 2, "Taille minimale (50 %)");
    check (save (*editor, dir.getChildFile ("ccb_granular_min.png"), 2.0f), "Capture taille minimale");
    editor->setSize (1110, 750);

    // Etat : sauvegarde (samples embarques) et rechargement dans un nouveau plugin
    juce::MemoryBlock saved;
    proc->getStateInformation (saved);
    ed.reset();
    auto proc2 = std::make_unique<CCBGranularProcessor>();
    proc2->setStateInformation (saved.getData(), (int) saved.getSize());
    bool samplesBack = true;
    for (int i = 0; i < numLanes; ++i)
    {
        auto a = proc->getEngine().getBank().getShared (i), b = proc2->getEngine().getBank().getShared (i);
        samplesBack &= b != nullptr && a != nullptr && b->numFrames() == a->numFrames() && b->name == a->name;
    }
    check (samplesBack, "Rechargement : les trois samples reviennent (embarques, " + juce::String ((int) saved.getSize() / 1024) + " Ko)");
    check (std::abs (proc2->getState().getParameter (ids::lane (2, ids::tuneSt))->getValue()
                     - proc->getState().getParameter (ids::lane (2, ids::tuneSt))->getValue()) < 1.0e-6f, "Rechargement : reglages retrouves");
    check (proc2->uiWidth.load() == 1110, "Rechargement : taille de fenetre retrouvee");
    check (proc2->getMarkers (1).size() == proc->getMarkers (1).size(), "Rechargement : marqueurs de warp retrouves");

    std::unique_ptr<juce::AudioProcessorEditor> ed2 (proc2->createEditor());
    check (ed2 != nullptr && ed2->getWidth() == 1110, "Reouverture a la taille memorisee");
    ed2.reset();

    // Etat corrompu
    const char junk[] = "pas un etat CCB";
    proc2->setStateInformation (junk, (int) sizeof (junk));
    juce::MemoryBlock trunc (saved.getData(), saved.getSize() / 3);
    proc2->setStateInformation (trunc.getData(), (int) trunc.getSize());
    check (true, "Etat corrompu ou tronque : pas de plantage");

    std::printf ("%s\n", failures == 0 ? "TOUT PASSE" : "DES VERIFICATIONS ECHOUENT");
    return failures == 0 ? 0 : 1;
}
