#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace ccb::granular;

CCBGranularProcessor::CCBGranularProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CCBGranular", createLayout())
{
    engine.attach (state);
    filter.attach (state);
    multiband.attach (state);
    masterParam = state.getRawParameterValue (ids::master);
    for (auto& l : loading) l.store (0);
    for (auto& s : separating) s.store (false);
    startTimerHz (10);
}

CCBGranularProcessor::~CCBGranularProcessor()
{
    stopTimer();
    shuttingDown = true;
    loader.removeAllJobs (true, 5000);
}

juce::AudioProcessorValueTreeState::ParameterLayout CCBGranularProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addParameters (layout);
    ccb::FilterProcessor::addParameters (layout);
    ccb::MultibandProcessor::addParameters (layout);
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { analyzerID, 1 }, "Analyzer", true,
        juce::AudioParameterBoolAttributes().withAutomatable (false)));
    return layout;
}

void CCBGranularProcessor::timerCallback()
{
    engine.getBank().collectGarbage();
    for (int i = 0; i < numLanes; ++i)
    {
        updateWarp (i);
        updateLayers (i);
    }
    // Latence du filtre (suréchantillonnage) : signalee depuis le fil principal
    const int l = filter.getLatencySamples();
    if (l != getLatencySamples())
        setLatencySamples (l);
}

bool CCBGranularProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet().isDisabled();
}

void CCBGranularProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    filter.prepare (sampleRate, samplesPerBlock);
    multiband.prepare (sampleRate, samplesPerBlock);
    masterGain.reset (sampleRate, 0.03);
    masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (masterParam->load(), -59.9f));
    setLatencySamples (filter.getLatencySamples());
}

void CCBGranularProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    double bpm = 120.0, ppq = 0.0;
    bool playing = false;
    if (auto* ph = getPlayHead())
        if (const auto pos = ph->getPosition())
        {
            if (const auto b = pos->getBpm()) bpm = *b;
            if (const auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    engine.setTransport (bpm, ppq, playing);
    engine.process (buffer, midi);
    filter.process (buffer);
    multiband.process (buffer);

    masterGain.setTargetValue (juce::Decibels::decibelsToGain (masterParam->load(), -59.9f));
    if (masterGain.isSmoothing())
        masterGain.applyGain (buffer, buffer.getNumSamples());
    else
        buffer.applyGain (masterGain.getTargetValue());
}

juce::AudioProcessorEditor* CCBGranularProcessor::createEditor()
{
    return new CCBGranularEditor (*this);
}

//==============================================================================
// Samples

void CCBGranularProcessor::loadSampleAsync (int lane, const juce::File& file)
{
    ++loading[(size_t) lane];
    loader.addJob ([this, lane, file]
    {
        juce::String error;
        auto s = loadSample (file, &error);
        if (s != nullptr)
        {
            const auto analysis = analyseSample (*s);
            {
                const juce::ScopedLock sl (warpLock);
                auto& w = warpStates[(size_t) lane];
                w.transients = analysis.transients;
                w.detectedBpm = analysis.bpm;
                w.markers = WarpMap::defaults (s->lengthSeconds(), analysis.bpm);
                w.markerBpm = analysis.bpm;
                ++w.markerVersion;
                w.resetPending = true;   // le tempo detecte sera pose sur le parametre (fil principal)
            }
            engine.getBank().set (lane, s);
        }
        {
            const juce::ScopedLock sl (errorLock);
            loadErrors[(size_t) lane] = error;
        }
        --loading[(size_t) lane];
    });
}

void CCBGranularProcessor::clearSample (int lane)
{
    engine.getBank().set (lane, nullptr);
    {
        const juce::ScopedLock sl (warpLock);
        warpStates[(size_t) lane] = WarpState();
    }
    const juce::ScopedLock sl (errorLock);
    loadErrors[(size_t) lane].clear();
}

//==============================================================================
// Warp

std::vector<WarpMarker> CCBGranularProcessor::getMarkers (int lane) const
{
    const juce::ScopedLock sl (warpLock);
    return warpStates[(size_t) lane].markers;
}

void CCBGranularProcessor::setMarkers (int lane, std::vector<WarpMarker> m)
{
    auto s = engine.getBank().getShared (lane);
    if (s == nullptr)
        return;
    const juce::ScopedLock sl (warpLock);
    auto& w = warpStates[(size_t) lane];
    w.markers = WarpMap::sanitise (std::move (m), s->lengthSeconds());
    ++w.markerVersion;
}

std::vector<double> CCBGranularProcessor::getTransients (int lane) const
{
    const juce::ScopedLock sl (warpLock);
    return warpStates[(size_t) lane].transients;
}

juce::String CCBGranularProcessor::warpKey (int lane) const
{
    auto& st = state;
    const auto mode = (int) st.getRawParameterValue (ids::lane (lane, ids::warpMode))->load();
    const auto& w = warpStates[(size_t) lane];
    return juce::String (engine.getBank().getVersion (lane)) + "|" + juce::String (w.markerVersion) + "|"
         + juce::String (mode) + "|" + juce::String (juce::roundToInt (engine.getHostBpm() * 100.0));
}

bool CCBGranularProcessor::isWarpPending (int lane) const
{
    const juce::ScopedLock sl (warpLock);
    return warpStates[(size_t) lane].rendering || warpStates[(size_t) lane].renderedKey != warpKey (lane);
}

void CCBGranularProcessor::updateWarp (int lane)
{
    auto sample = engine.getBank().getShared (lane);
    auto* bpmParam = state.getParameter (ids::lane (lane, ids::bpm));
    const juce::ScopedLock sl (warpLock);
    auto& w = warpStates[(size_t) lane];
    if (sample == nullptr)
        return;

    // Sample tout juste charge : on pose le tempo detecte
    if (w.resetPending)
    {
        w.resetPending = false;
        bpmParam->setValueNotifyingHost (bpmParam->convertTo0to1 ((float) w.detectedBpm));
        w.markerBpm = bpmParam->convertFrom0to1 (bpmParam->getValue());
    }
    if (w.markers.size() < 2)
    {
        w.markers = WarpMap::defaults (sample->lengthSeconds(), w.markerBpm);
        ++w.markerVersion;
    }

    // Tempo d'origine change a la main : les marqueurs suivent
    const double bpm = bpmParam->convertFrom0to1 (bpmParam->getValue());
    if (std::abs (bpm - w.markerBpm) > 1.0e-3)
    {
        for (auto& m : w.markers)
            m.beat *= bpm / w.markerBpm;
        w.markerBpm = bpm;
        ++w.markerVersion;
    }

    if (state.getRawParameterValue (ids::lane (lane, ids::warp))->load() < 0.5f || w.rendering)
        return;
    const auto key = warpKey (lane);
    if (key == w.renderedKey)
        return;

    // Calcul de la version warpee en arriere-plan
    w.rendering = true;
    const WarpMap map (w.markers);
    const auto transients = w.transients;
    const auto mode = (WarpMode) juce::jlimit (0, 3, (int) state.getRawParameterValue (ids::lane (lane, ids::warpMode))->load());
    const double host = engine.getHostBpm();
    const int version = engine.getBank().getVersion (lane);
    loader.addJob ([this, lane, sample, map, transients, mode, host, version, key]
    {
        auto result = renderWarp (*sample, map, mode, host, transients);
        if (result != nullptr)
            engine.getBank().setWarped (lane, result, version);
        const juce::ScopedLock l2 (warpLock);
        warpStates[(size_t) lane].renderedKey = key;
        warpStates[(size_t) lane].rendering = false;
    });
}

void CCBGranularProcessor::updateLayers (int lane)
{
    // Couches tonal / transitoires : calculees a la demande (potard Tonal decentre),
    // sur le sample joue (la version warpee si le warp est actif et pret).
    if (std::abs (state.getRawParameterValue (ids::lane (lane, ids::tonal))->load()) < 0.05f || separating[(size_t) lane].load())
        return;
    auto& bank = engine.getBank();
    const bool warpOn = state.getRawParameterValue (ids::lane (lane, ids::warp))->load() > 0.5f;
    auto warped = bank.getSharedWarped (lane);
    auto target = warpOn && warped != nullptr ? warped : bank.getShared (lane);
    if (target == nullptr)
        return;
    auto current = bank.getSharedLayers (lane);
    if (current != nullptr && current->source == target.get())
        return;

    separating[(size_t) lane] = true;
    loader.addJob ([this, lane, target]
    {
        auto layers = separateLayers (*target, &shuttingDown);
        auto& b = engine.getBank();
        if (layers != nullptr && (b.getShared (lane) == target || b.getSharedWarped (lane) == target))
            b.setLayers (lane, layers);
        separating[(size_t) lane] = false;
    });
}

juce::String CCBGranularProcessor::getLoadError (int lane) const
{
    const juce::ScopedLock sl (errorLock);
    return loadErrors[(size_t) lane];
}

//==============================================================================
// Etat : parametres + samples (chemin, et audio embarque en FLAC si assez court)

void CCBGranularProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("version_etat", stateVersion, nullptr);
    copy.setProperty ("uiWidth", uiWidth.load(), nullptr);
    copy.setProperty ("uiHeight", uiHeight.load(), nullptr);
    copy.setProperty ("presetName", presetName, nullptr);

    juce::ValueTree samples ("SAMPLES");
    for (int i = 0; i < numLanes; ++i)
    {
        auto s = engine.getBank().getShared (i);
        if (s == nullptr)
            continue;
        juce::ValueTree t ("SAMPLE");
        t.setProperty ("lane", i, nullptr);
        t.setProperty ("name", s->name, nullptr);
        t.setProperty ("path", s->path, nullptr);
        juce::MemoryBlock flac;
        if (encodeEmbedded (*s, flac))
            t.setProperty ("flac", flac.toBase64Encoding(), nullptr);
        samples.addChild (t, -1, nullptr);
    }
    copy.removeChild (copy.getChildWithName ("SAMPLES"), nullptr);
    copy.addChild (samples, -1, nullptr);

    juce::ValueTree warpTree ("WARP");
    {
        const juce::ScopedLock sl (warpLock);
        for (int i = 0; i < numLanes; ++i)
        {
            juce::ValueTree l ("LANE");
            l.setProperty ("lane", i, nullptr);
            l.setProperty ("bpm", warpStates[(size_t) i].markerBpm, nullptr);
            for (auto& m : warpStates[(size_t) i].markers)
            {
                juce::ValueTree mk ("M");
                mk.setProperty ("src", m.src, nullptr);
                mk.setProperty ("beat", m.beat, nullptr);
                l.addChild (mk, -1, nullptr);
            }
            warpTree.addChild (l, -1, nullptr);
        }
    }
    copy.removeChild (copy.getChildWithName ("WARP"), nullptr);
    copy.addChild (warpTree, -1, nullptr);

    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void CCBGranularProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Lecture tolerante : un etat illisible est ignore, jamais de plantage.
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
        return;

    auto tree = juce::ValueTree::fromXml (*xml);
    // version_etat 1 : format actuel.
    // Taille de fenetre : rapport fixe, de 50 % a 200 % de la base 1480 x 1000
    const int w = juce::jlimit (baseWidth / 2, baseWidth * 2, (int) tree.getProperty ("uiWidth", uiWidth.load()));
    uiWidth = w;
    // Hauteur sauvegardee si elle existe (chaine Droz : la taille choisie revient au pixel pres), sinon deduite du rapport.
    uiHeight = tree.hasProperty ("uiHeight")
                   ? juce::jlimit (baseHeight / 2, baseHeight * 2, (int) tree.getProperty ("uiHeight"))
                   : juce::roundToInt (w * (double) baseHeight / baseWidth);

    presetName = tree.getProperty ("presetName", "Sans titre").toString();
    const auto samples = tree.getChildWithName ("SAMPLES");
    tree.removeChild (samples, nullptr);
    const auto warpTree = tree.getChildWithName ("WARP");
    tree.removeChild (warpTree, nullptr);
    state.replaceState (tree);

    std::array<bool, numLanes> found {};
    for (const auto& t : samples)
    {
        const int lane = (int) t.getProperty ("lane", -1);
        if (lane < 0 || lane >= numLanes)
            continue;
        const juce::String name = t.getProperty ("name"), path = t.getProperty ("path");
        SampleData::Ptr s;
        juce::MemoryBlock flac;
        if (t.hasProperty ("flac") && flac.fromBase64Encoding (t.getProperty ("flac").toString()))
            s = loadEmbedded (flac, name, path);
        if (s == nullptr && path.isNotEmpty() && juce::File (path).existsAsFile())
            s = loadSample (juce::File (path));
        engine.getBank().set (lane, s);
        found[(size_t) lane] = true;
        if (s == nullptr)
        {
            const juce::ScopedLock sl (errorLock);
            loadErrors[(size_t) lane] = "Sample introuvable : " + name;
        }
    }
    for (int i = 0; i < numLanes; ++i)
        if (! found[(size_t) i])
            engine.getBank().set (i, nullptr);

    // Warp : marqueurs du projet, attaques recalculees
    for (int i = 0; i < numLanes; ++i)
    {
        auto s = engine.getBank().getShared (i);
        WarpState ws;
        if (s != nullptr)
        {
            ws.transients = analyseSample (*s).transients;
            const auto l = warpTree.getChildWithProperty ("lane", i);
            std::vector<WarpMarker> m;
            for (const auto& mk : l)
                m.push_back ({ (double) mk.getProperty ("src", 0.0), (double) mk.getProperty ("beat", 0.0) });
            const double bpm = state.getRawParameterValue (ids::lane (i, ids::bpm))->load();
            ws.markerBpm = (double) l.getProperty ("bpm", bpm);
            ws.markers = m.size() >= 2 ? WarpMap::sanitise (m, s->lengthSeconds()) : WarpMap::defaults (s->lengthSeconds(), bpm);
            if (m.size() < 2) ws.markerBpm = bpm;
            ws.markerVersion = 1;
        }
        const juce::ScopedLock sl (warpLock);
        const bool busy = warpStates[(size_t) i].rendering;
        warpStates[(size_t) i] = ws;
        warpStates[(size_t) i].rendering = busy;
    }
}

//==============================================================================
// Presets

juce::File CCBGranularProcessor::getPresetFolder()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("CCB Granular").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

juce::Array<juce::File> CCBGranularProcessor::getPresetList() const
{
    auto files = getPresetFolder().findChildFiles (juce::File::findFiles, true, juce::String ("*") + presetExtension);
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFullPathName().compareNatural (b.getFullPathName()) < 0; });
    return files;
}

bool CCBGranularProcessor::loadPreset (const juce::File& f)
{
    juce::MemoryBlock data;
    if (! f.loadFileAsData (data) || data.getSize() == 0)
        return false;
    // Un preset ne change pas la taille de la fenetre
    const int w = uiWidth.load(), h = uiHeight.load();
    setStateInformation (data.getData(), (int) data.getSize());
    uiWidth = w;
    uiHeight = h;
    presetName = f.getFileNameWithoutExtension();
    presetFile = f;
    return true;
}

bool CCBGranularProcessor::savePreset (const juce::File& f)
{
    const auto target = f.withFileExtension (presetExtension);
    const auto previous = presetName;
    presetName = target.getFileNameWithoutExtension();
    juce::MemoryBlock data;
    getStateInformation (data);
    if (! target.getParentDirectory().createDirectory() || ! target.replaceWithData (data.getData(), data.getSize()))
    {
        presetName = previous;
        return false;
    }
    presetFile = target;
    return true;
}

void CCBGranularProcessor::stepPreset (int delta)
{
    const auto list = getPresetList();
    if (list.isEmpty())
        return;
    int i = list.indexOf (presetFile);
    i = i < 0 ? (delta > 0 ? 0 : list.size() - 1) : (i + delta + list.size()) % list.size();
    loadPreset (list[i]);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CCBGranularProcessor();
}
