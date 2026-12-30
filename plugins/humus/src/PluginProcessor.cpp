#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
constexpr int stateVersion = 1;
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    volumeDb = apvts.getRawParameterValue ("volume");
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // L'identifiant ("volume") et son numero de version (1) ne changent JAMAIS apres une sortie :
    // les projets et les automations des DAW en dependent. Le libelle, lui, peut changer.
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "volume", 1 },
        "Volume",
        juce::NormalisableRange<float> (-60.0f, 0.0f, 0.01f),
        -6.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    return layout;
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    moteur.preparer (sampleRate);
    volume.reset (sampleRate, 20.0f);
    volume.snap (droz::dbToGain (volumeDb->load(), -60.0f));
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Instrument : pas d'entree audio, sortie mono ou stereo.
    const auto out = layouts.getMainOutputChannelSet();
    return layouts.getMainInputChannelSet().isDisabled()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    if (numChannels == 0)
        return;

    volume.setTarget (droz::dbToGain (volumeDb->load(), -60.0f));

    // Le son se calcule sur le premier canal, par tranches entre deux messages MIDI : chaque note part a
    // l'echantillon pres, quelle que soit la taille du bloc (l'export sonne comme l'ecoute).
    float* sortie = buffer.getWritePointer (0);
    int position = 0;
    const auto rendre = [&] (int fin)
    {
        for (; position < fin; ++position)
            sortie[position] = juce::jlimit (-1.0f, 1.0f, moteur.suivant() * volume.next());
    };

    for (const auto meta : midi)
    {
        rendre (juce::jlimit (position, numSamples, meta.samplePosition));
        const auto message = meta.getMessage();
        if (message.isNoteOn())
            moteur.noteOn (message.getNoteNumber(), message.getFloatVelocity());
        else if (message.isNoteOff())
            moteur.noteOff (message.getNoteNumber());
        else if (message.isAllNotesOff() || message.isAllSoundOff())
            moteur.toutRelacher();
    }
    rendre (numSamples);

    for (int ch = 1; ch < numChannels; ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, numSamples);
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    // Ici : convertir les anciens formats si state["version_etat"] < stateVersion.
    editorWidth = juce::jlimit (320, 1600, static_cast<int> (state.getProperty ("largeur", 420)));
    editorHeight = juce::jlimit (200, 1200, static_cast<int> (state.getProperty ("hauteur", 260)));
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
