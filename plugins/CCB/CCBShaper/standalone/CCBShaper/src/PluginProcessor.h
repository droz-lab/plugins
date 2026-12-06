#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "util/WindowSize.h"
#include "core/ShaperEngine.h"
#include "core/PatternStore.h"
#include "core/Generator.h"

/** CCB Shaper : shaper de volume a pas, synchronise au tempo, avec un generateur
    de patterns musicaux et 8 slots de pattern automatisables. */
class CCBShaperProcessor : public juce::AudioProcessor
{
public:
    CCBShaperProcessor();
    ~CCBShaperProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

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

    juce::AudioParameterBool* getBypassParameter() const override { return bypassParam; }

    juce::AudioProcessorValueTreeState& getState() noexcept { return state; }
    shaper::ShaperEngine& getEngine() noexcept { return engine; }
    shaper::PatternStore& getStore() noexcept { return store; }

    /** Ce qu'on entend (parametre automatisable "Pattern") : 0 = edition, 1..8 = slots. */
    int getActiveSlot() const noexcept;
    void setActiveSlot (int slot);

    /** Reglages du generateur lus dans les parametres. */
    shaper::Generator::Settings getGeneratorSettings() const;
    /** Genere un nouveau pattern dans la zone d'edition (annulable). */
    void generate();

    struct IDs
    {
        static constexpr const char* mix = "shp_mix";
        static constexpr const char* smooth = "shp_smooth";
        static constexpr const char* swing = "shp_swing";
        static constexpr const char* slot = "shp_slot";
        static constexpr const char* output = "shp_output";
        static constexpr const char* bypass = "shp_bypass";
        // Generateur (non automatisables : outils de composition)
        static constexpr const char* chaos = "shp_chaos";
        static constexpr const char* density = "shp_density";
        static constexpr const char* style = "shp_style";
        static constexpr const char* lockRhythm = "shp_lockRhythm";
        static constexpr const char* lockLevel = "shp_lockLevel";
        static constexpr const char* lockShape = "shp_lockShape";
        static constexpr const char* lockRatchet = "shp_lockRatchet";
    };

    /** Taille de la fenetre et etat du tiroir, gardes dans l'etat du projet. */
    std::atomic<int> uiWidth { ccb::uiBaseWidth }, uiHeight { ccb::uiBaseHeight };
    std::atomic<bool> drawerOpen { false };
    /** Snap de la grille (garde avec le projet). */
    bool snap = true;

    static constexpr int stateVersion = 1;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState state;
    shaper::ShaperEngine engine;
    shaper::PatternStore store;
    juce::Random rng;

    juce::AudioParameterBool* bypassParam = nullptr;
    std::atomic<float>* pMix = nullptr, *pSmooth = nullptr, *pSwing = nullptr,
                      * pSlot = nullptr, *pOutput = nullptr, *pBypass = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBShaperProcessor)
};
