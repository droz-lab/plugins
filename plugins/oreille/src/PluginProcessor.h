#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/dsp.h>
#include <droz/boson.h>
#include <droz/boson2.h>
#include <droz/ecoute.h>
#include <droz/mappeur.h>

#include "Analyse.h"

#include <atomic>

class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();
    ~PluginProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    void updateTrackProperties (const TrackProperties&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Taille de la fenetre : gardee dans l'etat du plugin, sinon le DAW la perd a la reouverture.
    std::atomic<int> editorWidth { 560 }, editorHeight { 380 };

    /** Ce qu'Oreille entend (copie pour l'interface, sous SpinLock : le fil audio n'essaie que le verrou). */
    droz::boson::ecoute::Mesures mesuresVues();
    juce::String nomPisteVu();
    std::atomic<bool> cosmogonyVivant { false };
    uint64_t instancePresence() const noexcept { return instance; }

    /** Pour les tests : publie maintenant (sans attendre les 50 ms). */
    void publierMaintenant() noexcept { compteurPublication = 1 << 30; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::atomic<float>* pEcoute = nullptr;
    std::atomic<float>* pSeuil = nullptr;
    std::atomic<float>* pJeu = nullptr;
    oreille::Analyseur analyse;
    double sr = 48000.0;

    // Boson : presence (Qui ecoute), pistes du live (v2, role Musicien), zone ecoute
    droz::boson::Lien boson;
    std::unique_ptr<droz::boson::v2::Live> live2;
    std::unique_ptr<droz::boson::ecoute::Zone> zoneEcoute;
    uint64_t instance = 0;
    std::shared_ptr<std::atomic<bool>> vivant = std::make_shared<std::atomic<bool>> (true); // pour les appels differes
    int compteurPresence = 0, compteurPublication = 0;
    uint32_t numero = 0;
    bool aPublie = false;
    juce::SpinLock verrouNom;
    std::array<char, droz::boson::v2::tailleNom> nomPiste {};
    juce::SpinLock verrouVue;
    droz::boson::ecoute::Mesures vue {};
    droz::boson::Mappeur mappeur { *this, droz::boson::Source::oreille, "Oreille" }; // looper de Cosmogony, TouchOSC

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
