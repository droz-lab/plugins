#pragma once

#include "ui/CCBModuleLayout.h"
#include "ui/CCBTapeReels.h"
#include "dsp/TapeProcessor.h"
#include "util/ScopeTap.h"

namespace ccb
{

/** Panneau de module de CCB Tape : le design d'origine (avant la refonte).
    En haut : les deux bobines animees. En bas, trois sections a potards classiques :
      - Saturation : Drive, Tone, Speed (7.5 / 15 / 30 ips), Auto Gain ;
      - Modulation : Wow, Flutter, Rate, Drift ;
      - Sortie : Hiss, Mix, Output, Oversampling, Bypass, RND + Amount.
    Tout est en facade : pas de tiroir. Le panneau reste autonome (APVTS + brique
    DSP) et pourra etre affiche tel quel dans CCB Rack. */
class TapePanel : public CCBModuleLayout
{
public:
    TapePanel (const Context&, const TapeProcessor& tape, ScopeTap& outputTap, const juce::String& version);

    void paint (juce::Graphics&) override;
    void resized() override;
    juce::String footerHints() const override;

private:
    CCBTapeReels reels;

    CCBKnob drive, tone;
    CCBChoice speed;
    CCBToggle autoGain;

    CCBKnob wow, flutter, wowRate, drift;

    CCBKnob hiss, mix, output;
    CCBChoice oversampling;
    CCBToggle bypass;
    juce::TextButton rnd { "RND" };
    CCBKnob amount;

    juce::Rectangle<float> satPanel, modPanel, outPanel;
};

} // namespace ccb
