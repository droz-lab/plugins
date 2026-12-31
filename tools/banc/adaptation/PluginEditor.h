#pragma once
// Banc d'essai : prend la place de plugins/<x>/src/PluginEditor.h. Pas de fenetre dans le banc.
#include "PluginProcessor.h"
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (juce::AudioProcessor&) {}
};
