#pragma once
#include "PluginProcessor.h"
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor& p) : AudioProcessorEditor (p) { setSize (1180, 780); }
};
