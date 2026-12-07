#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "rack/RackEngine.h"
#include "rack/RackController.h"
#include <array>

/** CCB Rack : toutes les briques CCB dans une seule chaine reordonnable.
    Le son est dans ccb::RackEngine, le pilotage (ordre, cadenas, RND, presets)
    dans ccb::RackController (shared/rack/). */
class CCBRackProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    CCBRackProcessor();
    ~CCBRackProcessor() override;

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
    double getTailLengthSeconds() const override { return 20.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getState() noexcept { return state; }
    ccb::RackEngine& getEngine() noexcept { return engine; }
    ccb::RackController& getController() noexcept { return controller; }

    /** Taille de la fenetre (base 1400 x 800), gardee dans l'etat du projet. */
    static constexpr int baseWidth = 1400, baseHeight = 800;
    std::atomic<int> uiWidth { baseWidth }, uiHeight { baseHeight };
    /** Tiroir de chaque module (vue detaillee) et utilitaires / pad deplies. */
    std::array<std::atomic<bool>, ccb::numRackSlots> drawerOpen {};

    static constexpr int stateVersion = 1;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;

    ccb::RackEngine engine;
    double preparedRate = 0.0;
    int preparedBlock = 512;
    juce::AudioProcessorValueTreeState state;
    ccb::RackController controller { state, engine };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBRackProcessor)
};
