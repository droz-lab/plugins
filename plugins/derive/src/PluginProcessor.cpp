#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
constexpr int stateVersion = 1;
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    pX = apvts.getRawParameterValue ("x");
    pY = apvts.getRawParameterValue ("y");
    pMix = apvts.getRawParameterValue ("mix");
    pSortie = apvts.getRawParameterValue ("sortie");
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    using FloatParam = juce::AudioParameterFloat;
    using Attr = juce::AudioParameterFloatAttributes;
    auto pourcent = [] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; };

    // Identifiants figes a vie apres la premiere sortie : les projets et les automations en dependent.
    // X et Y sont deux parametres separes : le trajet du point s'automatise comme deux courbes.
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "x", 1 }, "X", juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f,
                                              Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 3); })));
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "y", 1 }, "Y", juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f,
                                              Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 3); })));
    // Interrupteur en liste a deux choix (docs/PIEGES.md : un AudioParameterBool rate le test d'etat).
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "maintien", 1 }, "Maintien",
                                                              juce::StringArray { juce::String::fromUTF8 ("Éteint"), "Allume" }, 1));
    juce::NormalisableRange<float> retour (20.0f, 2000.0f);
    retour.setSkewForCentre (200.0f);
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "retour", 1 }, "Retour", retour, 250.0f,
                                              Attr().withLabel ("ms").withStringFromValueFunction (
                                                  [] (float v, int) { return juce::String (juce::roundToInt (v)) + " ms"; })));
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "mix", 1 }, "Mix", juce::NormalisableRange<float> (0.0f, 1.0f), 1.0f,
                                              Attr().withStringFromValueFunction (pourcent)));
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "sortie", 1 }, "Sortie", juce::NormalisableRange<float> (-24.0f, 12.0f, 0.01f), 0.0f,
                                              Attr().withLabel ("dB").withStringFromValueFunction (
                                                  [] (float v, int) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB"; })));
    return layout;
}

void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    moteur.setPoint (pX->load(), pY->load());
    moteur.setMix (pMix->load());
    moteur.setSortie (pSortie->load());
    moteur.prepare (sampleRate);
    mono.setSize (2, juce::jmax (1, samplesPerBlock), false, true, false);
    ondeAudio.fill (0.0f);
    ondePos = 0;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    const int n = buffer.getNumSamples();
    if (n <= 0 || buffer.getNumChannels() <= 0)
        return;

    // Tempo et position de l'hote : tout peut manquer (repli : tempo courant, la phase continue seule).
    if (auto* head = getPlayHead())
        if (const auto position = head->getPosition())
        {
            if (const auto b = position->getBpm(); b && std::isfinite (*b) && *b > 0)
                moteur.setTempo (*b);
            if (const auto q = position->getPpqPosition(); q && position->getIsPlaying() && std::isfinite (*q))
                moteur.setPpq (*q);
        }

    moteur.setPoint (pX->load(), pY->load());
    moteur.setMix (pMix->load());
    moteur.setSortie (pSortie->load());

    float* l = buffer.getWritePointer (0);
    float* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    if (r == nullptr)
    {
        // Mono : le moteur travaille en stereo, on garde la gauche. Tampon reserve ; un bloc plus grand que prevu
        // est traite en morceaux.
        const int cap = mono.getNumSamples();
        for (int off = 0; off < n; off += cap)
        {
            const int m = juce::jmin (cap, n - off);
            float* tl = mono.getWritePointer (0);
            float* tr = mono.getWritePointer (1);
            moteur.process (l + off, l + off, tl, tr, m);
            juce::FloatVectorOperations::copy (l + off, tl, m);
        }
    }
    else
        moteur.process (l, r, l, r, n);

    // Pour le visuel : dosages, position, forme d'onde.
    for (int z = 0; z < derive::nZones; ++z)
        dosages[(size_t) z].store (moteur.dosage (z), std::memory_order_relaxed);
    noires.store (moteur.positionNoires(), std::memory_order_relaxed);
    ouvertureGate3.store ((float) moteur.ouvertureGate3(), std::memory_order_relaxed);
    float crete = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float v = r != nullptr ? 0.5f * (l[i] + r[i]) : l[i];
        crete = juce::jmax (crete, std::abs (v));
        ondeAudio[(size_t) ondePos] = v;
        ondePos = (ondePos + 1) % tailleOnde;
    }
    sonPresent.store (crete > 1.0e-4f, std::memory_order_relaxed);
    if (const juce::SpinLock::ScopedTryLockType verrou (verrouOnde); verrou.isLocked())
        for (int i = 0; i < tailleOnde; ++i)
            ondePartagee[(size_t) i] = ondeAudio[(size_t) ((ondePos + i) % tailleOnde)];
}

bool PluginProcessor::lireOnde (std::array<float, tailleOnde>& dest) const
{
    const juce::SpinLock::ScopedLockType verrou (verrouOnde);
    dest = ondePartagee;
    return true;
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
    editorWidth = juce::jlimit (760, 1600, static_cast<int> (state.getProperty ("largeur", 1000)));
    editorHeight = juce::jlimit (560, 1200, static_cast<int> (state.getProperty ("hauteur", 720)));
    apvts.replaceState (state);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
