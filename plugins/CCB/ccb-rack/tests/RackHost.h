#pragma once
// Hote minimal pour tester CCB Rack sans plugin : un APVTS avec tous les parametres du rack.
#include "rack/RackEngine.h"
#include "rack/RackController.h"

namespace ccbtest
{
struct RackHost : juce::AudioProcessor
{
    RackHost() : state (*this, nullptr, "R", make()) { engine.attach (state); }
    static juce::AudioProcessorValueTreeState::ParameterLayout make()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        ccb::RackEngine::addParameters (l);
        return l;
    }
    const juce::String getName() const override { return "R"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    using juce::AudioProcessor::processBlock;
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

    ccb::RackEngine engine;
    juce::AudioProcessorValueTreeState state;
    ccb::RackController controller { state, engine };
};
}
