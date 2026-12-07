#pragma once

#include "ui/CCBModuleLayout.h"
#include "dsp/DelayProcessor.h"
#include "EchoDisplay.h"

namespace ccb
{

/** Panneau de module de CCB Delay (reference de la refonte de la suite).
    Ecran : ligne de temps des repetitions, poignee temps / feedback.
    Facade : Time, Feedback, Tone, Age, Width (ou M/S Focus), Mix.
    Tiroir : Offset, Ducking, Time change, Ping-pong start + Output, Bypass, RND. */
class DelayPanel : public CCBModuleLayout
{
public:
    DelayPanel (const Context&, const DelayProcessor& delay, std::function<bool()> hasHostTempo, const juce::String& version);

    void tick() override;
    juce::String footerHints() const override;
    void randomize() override;
    void advanceScreen (float seconds) override { display.advance (seconds); }

    EchoDisplay display;

private:
    const DelayProcessor& delay;
    std::function<bool()> hasHostTempo;
    CCBModeIcons modes;
    CCBKnob timeMs, timeDiv, feedback, tone, age, width, msFocus, mix;
    CCBKnob offset, duck;
    CCBChoice timeChange, pingPongStart;
};

} // namespace ccb
