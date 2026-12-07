#pragma once

#include "ui/CCBModuleLayout.h"
#include "dsp/CompProcessor.h"
#include "CompScreen.h"

namespace ccb
{

/** Panneau de module de CCB Comp.
    Ecran : vu-metre (GR / IN / OUT) + courbe de transfert interactive (Threshold, Ratio).
    Icones : Opto / VCA / FET, et All Buttons (visible en FET seulement).
    Valeurs neon : Threshold, Ratio. Facade : Attack, Release, Color, Makeup, Mix.
    Tiroir : Knee, Detect, Auto Release, SC HPF, Stereo Link, Auto Makeup + Output, Bypass, RND. */
class CompPanel : public CCBModuleLayout
{
public:
    CompPanel (const Context&, const CompProcessor& comp, const juce::String& meterSourceID, const juce::String& version);

    void tick() override;
    void advanceScreen (float seconds) override { screen.advance (seconds); screen.stepMeters (seconds); }

    CompScreen screen;

private:
    void updateForMode (int mode);

    CCBModeIcons model;
    CCBToggle allButtons;
    CCBValueReadout thresholdValue, ratioValue;
    CCBKnob attack, release, color, makeup, mix;
    CCBKnob knee, detect, scHpf, link;
    CCBToggle autoRelease, autoMakeup;
    int mode = -1;
};

} // namespace ccb
