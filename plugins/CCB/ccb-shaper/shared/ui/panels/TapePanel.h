#pragma once

#include "ui/CCBModuleLayout.h"
#include "dsp/TapeProcessor.h"
#include "util/ScopeTap.h"
#include "TapeScreen.h"

namespace ccb
{

/** Panneau de module de CCB Tape.
    Ecran : platine a bande (bobines + forme d'onde imprimee), glisser = Drive / Wow.
    Icones : vitesse 7.5 / 15 / 30 ips. Valeurs neon : Drive, Wow.
    Facade : Drive, Tone, Wow, Flutter, Hiss, Mix.
    Tiroir : Wow Rate, Stereo Drift, Auto Gain, Oversampling + Output, Bypass, RND. */
class TapePanel : public CCBModuleLayout
{
public:
    TapePanel (const Context&, const TapeProcessor& tape, ScopeTap& outputTap, const juce::String& version);

    TapeScreen screen;

private:
    CCBModeIcons speed;
    CCBValueReadout driveValue, wowValue;
    CCBKnob drive, tone, wow, flutter, hiss, mix;
    CCBKnob wowRate, drift;
    CCBToggle autoGain;
    CCBChoice oversampling;
};

} // namespace ccb
