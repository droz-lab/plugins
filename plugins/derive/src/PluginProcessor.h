#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <droz/dsp.h>

#include "Moteur.h"

#include <array>
#include <atomic>


class PluginProcessor final : public juce::AudioProcessor
{
public:
    PluginProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Taille de la fenetre : gardee dans l'etat du plugin, sinon le DAW la perd a la reouverture.
    std::atomic<int> editorWidth { 1000 }, editorHeight { 720 };

    // Ce que le visuel lit (jamais de verrou cote audio).
    std::array<std::atomic<float>, derive::maxQuartiers> dosages {};
    std::array<std::atomic<float>, derive::maxQuartiers> ouvertures {}; // Gate 3 de chaque quartier (1 = ouverte)
    std::atomic<double> noires { 0.0 }, tempo { 120.0 };
    std::atomic<bool> sonPresent { false };

    /** Les quartiers du pad (fil de l'interface). Gardes dans l'etat du projet, pas automatisables. */
    derive::Config getConfig() const;
    void setConfig (const derive::Config&);
    /** Monte a chaque changement de configuration (l'interface se redessine). */
    std::atomic<int> versionConfig { 0 };

    static juce::String configEnTexte (const derive::Config&);
    static derive::Config configDepuisTexte (const juce::String&);

    static constexpr int tailleOnde = 1024;
    /** Copie de la forme d'onde de sortie (mono) : renvoie false si elle n'a pas pu etre lue cette fois. */
    bool lireOnde (std::array<float, tailleOnde>& dest) const;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::atomic<float>* pX = nullptr;
    std::atomic<float>* pY = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pSortie = nullptr;
    std::atomic<float>* pFondu = nullptr;

    derive::Config configPartagee = derive::Config::usine(); // sous verrouConfig
    mutable juce::SpinLock verrouConfig;
    int versionAudio = -1; // derniere version lue par le fil audio

    derive::Moteur moteur;
    juce::AudioBuffer<float> mono; // entree mono dupliquee, reservee dans prepareToPlay

    std::array<float, tailleOnde> ondeAudio {};
    int ondePos = 0;
    std::array<float, tailleOnde> ondePartagee {};
    mutable juce::SpinLock verrouOnde;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
