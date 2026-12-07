#pragma once

#include "GranularWidgets.h"

namespace ccbgran
{

/** Enveloppe AHDSR reglable a la main, facon Vital.
    - Points : fin d'attaque, fin du hold, fin du decay (horizontal = temps,
      vertical = niveau de sustain), fin du release.
    - Losange au milieu de chaque segment courbe : on le tire, il suit la souris ;
      double-clic = segment droit. Cache sur un segment trop court ou plat.
    - Zoom automatique, fige pendant qu'on tire un point. */
class EnvelopeScreen : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit EnvelopeScreen (juce::AudioProcessorValueTreeState&);

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    enum Handle { none = -1, attack, hold, decay, release, curveA, curveD, curveR };

private:
    struct Geometry
    {
        float x0, xA, xH, xD, xS, xR, top, bottom, sustainY, scale;
    };

    void timerCallback() override { repaint(); }
    Geometry geometry (bool allowRescale);
    juce::Point<float> handlePos (const Geometry&, Handle) const;
    bool curveVisible (const Geometry&, Handle) const;
    Handle hit (juce::Point<float>);
    float ms (juce::RangedAudioParameter*) const;

    juce::RangedAudioParameter *att, *hld, *dec, *sus, *rel, *cA, *cD, *cR;
    Handle hover = none, dragging = none;
    float lockedScale = 0.0f;
};

} // namespace ccbgran
