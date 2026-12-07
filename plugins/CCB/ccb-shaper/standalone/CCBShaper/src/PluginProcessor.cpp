#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
}

CCBShaperProcessor::CCBShaperProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CCBShaper", createLayout())
{
    bypassParam = dynamic_cast<juce::AudioParameterBool*> (state.getParameter (IDs::bypass));
    pMix    = state.getRawParameterValue (IDs::mix);
    pSmooth = state.getRawParameterValue (IDs::smooth);
    pSwing  = state.getRawParameterValue (IDs::swing);
    pSlot   = state.getRawParameterValue (IDs::slot);
    pOutput = state.getRawParameterValue (IDs::output);
    pBypass = state.getRawParameterValue (IDs::bypass);

    store.onChanged = [this] (const auto& patterns) { engine.publish (patterns); };
    engine.publish (store.all());
}

CCBShaperProcessor::~CCBShaperProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout CCBShaperProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto pct = [] (float v, int) { return String (roundToInt (v)); };

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::mix, 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (pct)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::smooth, 1 }, "Smooth",
        NormalisableRange<float> (0.0f, 50.0f, 0.01f, 0.4f), 2.0f,
        AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return v < 10.0f ? String (v, 1) : String (roundToInt (v)); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::swing, 1 }, "Swing",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (pct)));

    // 0 = zone d'edition (ce qu'on compose), 1..8 = patterns ranges avec STORE
    StringArray slots { fr ("Édition") };
    for (int i = 1; i <= shaper::numSlots; ++i) slots.add (String (i));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::slot, 1 }, "Pattern", slots, 0));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::output, 1 }, "Trim",
        NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return String (v, 1); })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::bypass, 1 }, "Bypass", false));

    // Generateur : reglages de composition, sauvegardes mais pas automatisables
    auto notAuto = AudioParameterFloatAttributes().withLabel ("%").withAutomatable (false).withStringFromValueFunction (pct);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::chaos, 1 }, "Chaos",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, notAuto));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::density, 1 }, fr ("Densité"),
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, notAuto));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::style, 1 }, "Style",
        shaper::Generator::styleNames(), 0, AudioParameterChoiceAttributes().withAutomatable (false)));
    auto lock = [&layout] (const char* id, const char* name)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, false,
                                                           AudioParameterBoolAttributes().withAutomatable (false)));
    };
    lock (IDs::lockRhythm, "Lock Rhythm");
    lock (IDs::lockLevel, "Lock Levels");
    lock (IDs::lockShape, "Lock Shapes");
    lock (IDs::lockRatchet, "Lock Ratchets");
    return layout;
}

bool CCBShaperProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono());
}

void CCBShaperProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (0);
}

void CCBShaperProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    shaper::ShaperEngine::Transport t;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            t.playing = pos->getIsPlaying();
            if (auto bpm = pos->getBpm())          t.bpm = *bpm;
            if (auto ppq = pos->getPpqPosition())  t.ppq = *ppq;
            else                                    t.playing = false;
        }

    shaper::ShaperEngine::Settings s;
    s.mix = pMix->load() * 0.01f;
    s.smoothMs = pSmooth->load();
    s.swing = pSwing->load() * 0.01f;
    s.outputDb = pOutput->load();
    s.bypass = pBypass->load() > 0.5f;
    s.slot = juce::roundToInt (pSlot->load());
    engine.process (buffer, s, t);
}

//==============================================================================
int CCBShaperProcessor::getActiveSlot() const noexcept
{
    return juce::jlimit (0, shaper::numBanks - 1, juce::roundToInt (pSlot->load()));
}

void CCBShaperProcessor::setActiveSlot (int slot)
{
    if (auto* p = state.getParameter (IDs::slot))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (0, shaper::numBanks - 1, slot)));
        p->endChangeGesture();
    }
}

shaper::Generator::Settings CCBShaperProcessor::getGeneratorSettings() const
{
    auto get = [this] (const char* id) { return state.getRawParameterValue (id)->load(); };
    shaper::Generator::Settings g;
    g.style = (shaper::Generator::Style) juce::jlimit (0, shaper::Generator::numStyles - 1, juce::roundToInt (get (IDs::style)));
    g.chaos = get (IDs::chaos) * 0.01f;
    g.density = get (IDs::density) * 0.01f;
    g.lockRhythm  = get (IDs::lockRhythm) > 0.5f;
    g.lockLevel   = get (IDs::lockLevel) > 0.5f;
    g.lockShape   = get (IDs::lockShape) > 0.5f;
    g.lockRatchet = get (IDs::lockRatchet) > 0.5f;
    return g;
}

void CCBShaperProcessor::generate()
{
    store.set (shaper::editIndex, shaper::Generator::generate (store.editPattern(), getGeneratorSettings(), rng));
}

//==============================================================================
juce::AudioProcessorEditor* CCBShaperProcessor::createEditor()
{
    return new CCBShaperEditor (*this);
}

void CCBShaperProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("version_etat", stateVersion, nullptr);
    ccb::storeWindowSize (copy, uiWidth.load(), uiHeight.load());
    copy.setProperty ("drawerOpen", drawerOpen.load(), nullptr);
    copy.setProperty ("snap", snap, nullptr);
    copy.removeChild (copy.getChildWithName ("Patterns"), nullptr);
    copy.appendChild (store.toTree(), nullptr);
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void CCBShaperProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Lecture tolerante : un etat illisible est ignore, jamais de plantage.
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            ccb::restoreWindowSize (tree, ccb::uiBaseWidth, uiWidth, uiHeight);
            drawerOpen = (bool) tree.getProperty ("drawerOpen", false);
            snap = (bool) tree.getProperty ("snap", true);
            const auto patterns = tree.getChildWithName ("Patterns").createCopy();
            tree.removeChild (tree.getChildWithName ("Patterns"), nullptr);
            state.replaceState (tree);
            store.fromTree (patterns);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CCBShaperProcessor();
}
