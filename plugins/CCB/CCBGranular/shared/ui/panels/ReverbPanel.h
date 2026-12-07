#pragma once

#include "ui/CCBModuleLayout.h"
#include "ui/CCBSections.h"
#include "dsp/ReverbProcessor.h"
#include "ReverbScreen.h"

namespace ccb
{

/** Panneau de module de CCB Reverb.
    Ecran : Focus spectral (poignees Low / High) devant une brume qui suit la queue.
    Facade en 5 sections (zone de reglages CCBSections, sans tiroir) :
      ESPACE     Decay, Size, Pre-delay (+ Sync), Diffusion, ER Level
      TONALITE   Focus Low, Focus High, Damping, Bass Mult, Character
      MOUVEMENT  Mod Depth, Mod Rate, Width
      DYNAMIQUE  Duck Amount, Duck Release, Freeze
      SORTIE     Mix, Output, Amount, Bypass, RND */
class ReverbPanel : public CCBModuleLayout
{
public:
    ReverbPanel (const Context&, const ReverbProcessor& reverb, std::function<bool()> hasHostTempo, const juce::String& version);

    void tick() override;
    juce::String footerHints() const override;
    void randomize() override;
    void advanceScreen (float seconds) override { screen.advance (seconds); }

    ReverbScreen screen;
    CCBSections sections;

private:
    const ReverbProcessor& reverb;
    std::function<bool()> hasHostTempo;

    CCBKnob decay, size, predelayMs, predelayDiv, diffusion, erLevel;
    CCBToggle sync;
    CCBKnob focusLow, focusHigh, damping, bassMult;
    CCBChoice character;
    CCBKnob modDepth, modRate, width;
    CCBKnob duckAmount, duckRelease;
    CCBToggle freeze;
    CCBKnob mix, output, amount;
    CCBToggle bypass;
    juce::TextButton rnd { "RND" };
};

} // namespace ccb
