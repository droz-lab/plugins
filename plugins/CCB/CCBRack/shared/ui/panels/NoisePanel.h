#pragma once

#include "ui/CCBModuleLayout.h"
#include "dsp/NoiseProcessor.h"
#include "NoiseScreen.h"

namespace ccb
{

/** Panneau de module de CCB Noise.
    Ecran : oscilloscope defilant + seuil, slots A et B en cartes (type, niveau,
    on/off, reglages detailles en panneau flottant).
    Facade : Env Amount (mis en valeur), Attack, Release, Floor, Mix.
    Tiroir : Detect Source, Detect HPF, Sensitivity, Env > Tone, Hum 50/60 Hz, Dry,
    Noise Only, Stop with transport + Output, Bypass, RND. */
class NoisePanel : public CCBModuleLayout
{
public:
    NoisePanel (const Context&, const NoiseProcessor& noise, const juce::String& version);

    void advanceScreen (float seconds) override { screen.advance (seconds); screen.stepScope(); }

    NoiseScreen screen;

private:
    CCBKnob envAmount, attack, release, floor, mix;
    CCBKnob detectHpf, sensitivity, envToTone, dry;
    CCBChoice detectSource, humFreq;
    CCBToggle noiseOnly, stopWithTransport;
};

} // namespace ccb
