#pragma once

#include "ui/CCBModuleLayout.h"
#include "dsp/DistortionProcessor.h"
#include "util/ScopeTap.h"
#include "DistortionScreen.h"

namespace ccb
{

/** Panneau de module de CCB Distortion.
    Ecran : courbe de transfert + oscilloscope, glisser = Drive / Character, Alt = Bias.
    Icones : Soft / Tube / Diode / Fuzz / Fold. Valeurs neon : Drive, Character.
    Facade : Drive, Character, Tight, Tone, Mix.
    Tiroir : Bias, Downsample, Lowpass, Auto Gain, Oversampling + Output, Bypass, RND. */
class DistortionPanel : public CCBModuleLayout
{
public:
    DistortionPanel (const Context&, DistortionProcessor& dist, ScopeTap& outputTap, const juce::String& version);

    DistortionScreen screen;

private:
    CCBModeIcons modes;
    CCBValueReadout driveValue, characterValue;
    CCBKnob drive, character, tight, tone, mix;
    CCBKnob bias, downsample, lowpass;
    CCBToggle autoGain;
    CCBChoice oversampling;
};

} // namespace ccb
