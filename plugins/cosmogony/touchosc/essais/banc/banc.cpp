// Hote sans DAW : charge les VST3 Droz ensemble, transport en marche, et laisse Cosmogony repondre en OSC.
#include <juce_audio_utils/juce_audio_utils.h>
struct Tete : juce::AudioPlayHead {
    juce::Optional<PositionInfo> getPosition() const override {
        PositionInfo p; p.setBpm (120); p.setTimeSignature (TimeSignature { 4, 4 }); p.setIsPlaying (true);
        p.setPpqPosition (ppq); p.setPpqPositionOfLastBarStart (std::floor (ppq / 4.0) * 4.0);
        p.setTimeInSamples (ech); p.setTimeInSeconds ((double) ech / 48000.0); return p; }
    double ppq = 0; int64_t ech = 0; };
struct App : juce::JUCEApplicationBase, juce::Timer {
    const juce::String getApplicationName() override { return "banc"; }
    const juce::String getApplicationVersion() override { return "1"; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void anotherInstanceStarted (const juce::String&) override {}
    void systemRequestedQuit() override { quit(); }
    void suspended() override {} void resumed() override {} void unhandledException (const std::exception*, const juce::String&, int) override {}
    void shutdown() override { stopTimer(); plugs.clear(); }
    void initialise (const juce::String&) override {
        auto a = getCommandLineParameterArray(); secondes = a[0].getDoubleValue();
        formats.addFormat (std::make_unique<juce::VST3PluginFormat>());
        for (int i = 1; i < a.size(); ++i) {
            const auto nom = a[i].upToFirstOccurrenceOf ("=", false, false), vst = a[i].fromFirstOccurrenceOf ("=", false, false);
            juce::OwnedArray<juce::PluginDescription> d; for (auto* f : formats.getFormats()) f->findAllTypesForFile (d, vst);
            juce::String err; std::unique_ptr<juce::AudioPluginInstance> p;
            if (! d.isEmpty()) p = formats.createPluginInstance (*d[0], 48000.0, 480, err);
            if (p == nullptr) { std::printf ("ERREUR %s %s\n", vst.toRawUTF8(), err.toRawUTF8()); setApplicationReturnValue (1); quit(); return; }
            p->setPlayHead (&tete); p->prepareToPlay (48000.0, 480);
            juce::AudioProcessor::TrackProperties tp; tp.name = nom; p->updateTrackProperties (tp);
            plugs.push_back (std::move (p)); }
        std::printf ("pret %d\n", (int) plugs.size()); std::fflush (stdout);
        t0 = juce::Time::getMillisecondCounterHiRes(); startTimer (10); }
    void timerCallback() override {
        const auto t = juce::Time::getMillisecondCounterHiRes() - t0; if (t > secondes * 1000) { quit(); return; }
        for (int k = 0; k < 8 && (double) tete.ech / 48.0 < t; ++k) {
            for (auto& p : plugs) { juce::AudioBuffer<float> b (juce::jmax (2, p->getTotalNumInputChannels(), p->getTotalNumOutputChannels()), 480); b.clear(); juce::MidiBuffer m; p->processBlock (b, m); }
            tete.ech += 480; tete.ppq += 0.02; } }
    juce::AudioPluginFormatManager formats; std::vector<std::unique_ptr<juce::AudioPluginInstance>> plugs; Tete tete; double secondes = 60, t0 = 0; };
START_JUCE_APPLICATION (App)
