#pragma once

#include "ui/CCBScreen.h"
#include "dsp/DistortionProcessor.h"
#include <functional>
#include <vector>

namespace ccb
{

/** Ecran de CCB Distortion : grande courbe de transfert neon (entree -> sortie),
    recalculee avec les memes fonctions que le DSP, et en fond un oscilloscope de
    la sortie. Deux points suivent le niveau reel du signal sur la courbe.
    Glisser horizontalement = Drive, verticalement = Character, Alt + vertical = Bias. */
class DistortionScreen : public CCBScreen
{
public:
    DistortionScreen (juce::AudioProcessorValueTreeState&, DistortionProcessor&,
                      std::function<int (float*, int)> readOutput, juce::Colour accent);

    void advance (float seconds) override;
    void paint (juce::Graphics&) override;
    void resized() override { rebuild(); }

private:
    void rebuild();
    juce::Point<float> toScreen (float x, float y) const;

    DistortionProcessor& dsp;
    std::function<int (float*, int)> readOutput;
    std::atomic<float>* pDrive;
    std::atomic<float>* pMode;
    std::atomic<float>* pChar;
    std::atomic<float>* pBias;

    juce::Path curve, ghost;
    float lastDrive = -1.0f, lastMode = -1.0f, lastChar = -1.0f, lastBias = -1.0f;
    float displayScale = 1.0f, level = 0.0f, flicker = 1.0f;
    juce::Random rng { 0x5EED };
    juce::Rectangle<float> plot;

    // Oscilloscope (fil de l'interface)
    std::vector<float> history, pull;
    int writePos = 0;
};

} // namespace ccb
