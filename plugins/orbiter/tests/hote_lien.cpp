#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cstdio>
#include <droz/liens.h>
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    juce::AudioPluginFormatManager fm;
    fm.addFormat (std::make_unique<juce::VST3PluginFormat>());
    std::vector<std::unique_ptr<juce::AudioPluginInstance>> inst;
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    for (int a = 1; a < argc; ++a)
    {
        juce::OwnedArray<juce::PluginDescription> d;
        fm.getFormat (0)->findAllTypesForFile (d, argv[a]);
        juce::String err;
        auto p = fm.createPluginInstance (*d[0], 48000.0, 512, err);
        std::printf ("charge %s %s\n", argv[a], err.toRawUTF8());
        p->prepareToPlay (48000.0, 512);
        juce::AudioProcessor::TrackProperties tp; tp.name = "Basse";
        p->updateTrackProperties (tp);
        inst.push_back (std::move (p));
    }
    {
        droz::boson::Pistes pi; droz::boson::Liens li;
        for (int k = 0; k < 30; ++k) { juce::MessageManager::getInstance()->runDispatchLoopUntil (50); for (auto& q : inst) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; q->processBlock (b, m); } }
        auto* c = li.meneurDeLaPiste (pi, droz::boson::Source::orbiter, "Basse", juce::Time::getMillisecondCounter() + 1);
        std::printf ("lien orbiter trouve : %d\n", c != nullptr);
    }
    std::vector<std::unique_ptr<juce::AudioProcessorEditor>> eds;
    for (auto& p : inst)
    {
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        std::printf ("ouvre %s\n", p->getName().toRawUTF8()); std::fflush (stdout);
        eds.emplace_back (p->createEditorIfNeeded());
        if (eds.back() != nullptr) { eds.back()->setVisible (true); eds.back()->addToDesktop (juce::ComponentPeer::windowHasTitleBar); }
        std::printf ("editeur %s en %.0f ms\n", p->getName().toRawUTF8(), juce::Time::getMillisecondCounterHiRes() - t0);
        // pompe les messages 2 s
        const auto fin = juce::Time::getMillisecondCounter() + 2000;
        int tours = 0;
        while (juce::Time::getMillisecondCounter() < fin)
        {
            const auto t1 = juce::Time::getMillisecondCounterHiRes();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
            for (auto& q : inst) { juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; q->processBlock (b, m); }
            const auto dt = juce::Time::getMillisecondCounterHiRes() - t1;
            if (dt > 200) { std::printf ("  boucle bloquee %.0f ms\n", dt); std::fflush (stdout); }
            ++tours;
        }
        std::printf ("  %d tours\n", tours);
        std::fflush (stdout);
    }
    {
        droz::boson::Pistes pi; droz::boson::Liens li;
        auto* c = li.meneurDeLaPiste (pi, droz::boson::Source::orbiter, "Basse", juce::Time::getMillisecondCounter() + 1);
        std::printf ("lien : %d suiveur %llx\n", c != nullptr, c ? (unsigned long long) c->suiveur.load() : 0ull);
    }
    eds.clear();
    inst.clear();
    std::printf ("fin\n");
}
