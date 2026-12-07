#pragma once

#include "RackSpectrum.h"
#include "ui/CCBLookAndFeel.h"
#include "util/StereoTap.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace ccb
{

/** Analyseur de sortie de CCB Rack, en bas de la colonne de droite.

    Spectre : un trait neon tres fin sur la nuit, une brume en dessous, et la trainee
    des maximums qui s'efface lentement comme une remanence d'ecran.
    Correlateur : nuage de points phosphore (goniometre) qui persiste et s'estompe,
    et une barre -1 / +1 qui vire au rose si la phase s'inverse. */
class RackOutputAnalyzer : public juce::Component, public juce::SettableTooltipClient
{
public:
    RackOutputAnalyzer (StereoTap&, std::function<double()> hostRate);

    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;

    float getCorrelation() const noexcept { return correlation; }

private:
    juce::Rectangle<float> spectrumArea() const;
    juce::Rectangle<float> scopeArea() const;
    juce::Rectangle<float> barArea() const;
    void paintSpectrum (juce::Graphics&, juce::Rectangle<float>);
    void paintScope (juce::Graphics&, juce::Rectangle<float>);
    void paintBar (juce::Graphics&, juce::Rectangle<float>);

    StereoTap& tap;
    std::vector<float> left, right, mono;
    int monoReady = 0;
    RackSpectrum spectrum;
    juce::Image trails;          // persistance du goniometre
    float correlation = 1.0f, scale = 4.0f, drift = 0.0f;
};

/** Tilt de sortie : une petite fenetre ou un trait pivote autour du centre.
    Glisser vers le haut = plus brillant, vers le bas = plus sombre. Double-clic = 0.
    Molette aussi. */
class RackTiltPad : public juce::Component, public juce::SettableTooltipClient
{
public:
    RackTiltPad (juce::AudioProcessorValueTreeState&, const juce::String& paramID);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

private:
    juce::RangedAudioParameter* param;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    float startValue = 0.0f, lastY = 0.0f;
    bool dragging = false;
};

} // namespace ccb
