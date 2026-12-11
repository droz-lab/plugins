#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
constexpr int stateVersion = 1;
}

PluginProcessor::PluginProcessor()
    // Instrument sans entree audio : Cosmogony ne fait pas de son, il dirige les autres plugins.
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    energie = apvts.getRawParameterValue ("energie");
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Les identifiants et leur version (1) ne changent JAMAIS apres une sortie :
    // les projets et les automations des DAW en dependent. Les libelles, eux, peuvent changer.
    using Choix = juce::AudioParameterChoice;
    using Entier = juce::AudioParameterInt;
    const auto u8 = [] (const char* t) { return juce::String::fromUTF8 (t); };

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "energie", 1 }, u8 ("Énergie"),
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<Choix> (juce::ParameterID { "tonique", 1 }, "Tonique",
        juce::StringArray { "Do", u8 ("Do♯"), u8 ("Ré"), u8 ("Mi♭"), "Mi", "Fa", u8 ("Fa♯"), "Sol", u8 ("La♭"), "La", u8 ("Si♭"), "Si" }, 9));
    layout.add (std::make_unique<Choix> (juce::ParameterID { "mode", 1 }, "Mode",
        juce::StringArray { "Majeur", "Mineur", "Dorien", "Phrygien", "Lydien", "Mixolydien", "Locrien", "Mineur harmonique" }, 1));
    layout.add (std::make_unique<Entier> (juce::ParameterID { "transposition", 1 }, "Transposition", -12, 12, 0,
        juce::AudioParameterIntAttributes().withLabel ("dt")));
    layout.add (std::make_unique<Choix> (juce::ParameterID { "quantification", 1 }, "Quantification",
        juce::StringArray { u8 ("Immédiat"), "Temps", "Mesure", "Fin de grille", "Cycle" }, 2));
    layout.add (std::make_unique<Entier> (juce::ParameterID { "montee", 1 }, u8 ("Montée"), 1, 32, 4,
        juce::AudioParameterIntAttributes().withLabel ("mes")));
    layout.add (std::make_unique<Choix> (juce::ParameterID { "respiration", 1 }, "Respiration",
        juce::StringArray { "Aucune", "Croche", "Temps", "2 temps", "Mesure" }, 2));
    layout.add (std::make_unique<Entier> (juce::ParameterID { "intensite", 1 }, u8 ("Intensité"), 1, 5, 3));

    return layout;
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    energieLissee.reset (sampleRate, 50.0f);
    energieLissee.snap (energie->load() * 0.01f);
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    // Cosmogony ne produit pas de son : la sortie audio reste muette.
    buffer.clear();
    // Les notes recues serviront aux commandes (Launchpad, pedalier) ; pour l'instant on ne renvoie rien.
    midi.clear();

    // Energie lissee : c'est elle qui sera publiee aux autres plugins par Boson (PR commun droz_live).
    energieLissee.setTarget (energie->load() * 0.01f);
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        energieLissee.next();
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
    editorWidth = juce::jlimit (320, 1600, static_cast<int> (state.getProperty ("largeur", 720)));
    editorHeight = juce::jlimit (200, 1200, static_cast<int> (state.getProperty ("hauteur", 340)));
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
