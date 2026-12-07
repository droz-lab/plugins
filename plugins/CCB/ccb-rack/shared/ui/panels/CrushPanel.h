#pragma once

#include "ui/CCBModuleLayout.h"
#include "ui/CCBCrushPad.h"
#include "dsp/CrushProcessor.h"

namespace ccb
{

/** Panneau de module de CCB Crush (reference de la refonte de la suite).
    Ecran : pad XY Bits / Rate avec oscilloscope, ecran qui se degrade.
    Valeurs neon : Bits et Rate (cliquables). Icones : Linear / mu-law / Sampler.
    Facade : Drive, Alias, Jitter, Wander, Mix.
    Tiroir : Spread, Gate, Dither + Output, Bypass, RND. */
class CrushPanel : public CCBModuleLayout
{
public:
    CrushPanel (const Context&, CrushProcessor& crush, const juce::String& version);

    juce::String footerHints() const override;
    void advanceScreen (float seconds) override;
    void paint (juce::Graphics&) override;

    CCBCrushPad pad;

protected:
    void paintTitle (juce::Graphics&, juce::Rectangle<float> ccbArea, juce::Rectangle<float> nameArea) override;

private:
    CrushProcessor& crush;
    CCBModeIcons modes;
    CCBValueReadout bitsValue, rateValue;
    CCBKnob drive, alias, jitter, wander, mix;
    CCBKnob spread, gate;
    CCBToggle dither;
};

} // namespace ccb
