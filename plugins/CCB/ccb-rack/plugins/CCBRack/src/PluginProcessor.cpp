#include "PluginProcessor.h"
#include "PluginEditor.h"

CCBRackProcessor::CCBRackProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CCBRack", createLayout())
{
    engine.attach (state);
    // Un rack tout neuf part de la base "Init" : ambiance ~20 % des l'insertion.
    controller.applyPreset (ccb::RackController::initPreset());
    startTimerHz (10);
}

CCBRackProcessor::~CCBRackProcessor()
{
    stopTimer();
}

juce::AudioProcessorValueTreeState::ParameterLayout CCBRackProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    ccb::RackEngine::addParameters (layout);
    return layout;
}

void CCBRackProcessor::timerCallback()
{
    // Mode zero latence : bascule hors du fil audio (le moteur est re-prepare)
    const bool wantZero = state.getRawParameterValue (ccb::RackEngine::IDs::zeroLatency)->load() > 0.5f;
    if (wantZero != engine.isZeroLatency())
    {
        suspendProcessing (true);
        engine.setZeroLatency (wantZero);
        if (preparedRate > 0.0)
            engine.prepare (preparedRate, preparedBlock);
        suspendProcessing (false);
    }

    // La latence change avec le suréchantillonnage des briques : signalee depuis
    // le fil principal, jamais depuis le fil audio.
    const int l = engine.getLatencySamples();
    if (l != getLatencySamples())
        setLatencySamples (l);
}

bool CCBRackProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void CCBRackProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    preparedRate = sampleRate;
    preparedBlock = samplesPerBlock;
    engine.setZeroLatency (state.getRawParameterValue (ccb::RackEngine::IDs::zeroLatency)->load() > 0.5f);
    engine.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (engine.getLatencySamples());
}

void CCBRackProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    auto* ph = getPlayHead();
    ccb::RackEngine::HostTransport t;
    t.bpm = ccb::DelayProcessor::tempoFrom (ph);
    t.state = ccb::NoiseProcessor::transportFrom (ph);
    if (ph != nullptr)
        if (const auto pos = ph->getPosition())
            if (const auto ppq = pos->getPpqPosition())
                t.ppq = *ppq;
    engine.process (buffer, t);
}

juce::AudioProcessorEditor* CCBRackProcessor::createEditor()
{
    return new CCBRackEditor (*this);
}

void CCBRackProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto copy = state.copyState();
    copy.setProperty ("version_etat", stateVersion, nullptr);
    copy.setProperty ("uiWidth", uiWidth.load(), nullptr);
    copy.setProperty ("uiHeight", uiHeight.load(), nullptr);
    controller.writeToState (copy);
    if (auto xml = copy.createXml())
        copyXmlToBinary (*xml, destData);
}

void CCBRackProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Lecture tolerante : un etat illisible est ignore, jamais de plantage.
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            const int w = tree.getProperty ("uiWidth", baseWidth);
            uiWidth  = juce::jlimit (baseWidth * 6 / 10, baseWidth * 2, w);
            // Hauteur sauvegardee si elle existe (chaine Droz : la taille choisie revient au pixel pres), sinon deduite du rapport.
            uiHeight = tree.hasProperty ("uiHeight")
                           ? juce::jlimit (baseHeight * 6 / 10, baseHeight * 2, (int) tree.getProperty ("uiHeight"))
                           : juce::roundToInt ((float) uiWidth.load() * (float) baseHeight / (float) baseWidth);
            controller.readFromState (tree);
            state.replaceState (tree);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CCBRackProcessor();
}
