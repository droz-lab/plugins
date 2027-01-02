// Droz Riff : l'ecran de chaque bloc du son et de chaque effet. Un dessin qui suit les reglages entendus. Deux se touchent :
// le filtre (coupure et resonance) et les EQ (chaque point).
#pragma once

#include "Outils.h"

#include <juce_dsp/juce_dsp.h>

class Ecran final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Ecran (Partage&, int sequence, int bloc);
    void suivre();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    using B = PluginProcessor::Bloc;
    float par (int p) const; // entendu, pour ce bloc
    int ind (int p) const { return PluginProcessor::estSon (bloc) ? riff::parSon (seq, p) : p; }
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (1); }
    void tracer (juce::Graphics&, const std::function<float (float)>& f, juce::Colour c, bool plein, float trait = 1.8f) const;
    void source (juce::Graphics&);
    void filtre (juce::Graphics&);
    void enveloppe (juce::Graphics&);
    void eq (juce::Graphics&);
    void effet (juce::Graphics&);
    float gainEq (float hz) const;
    struct Poignee { int px = -1, py = -1; juce::Point<float> ou; };
    std::array<Poignee, 4> poignees() const;
    static float versX (float hz) { return std::log (hz / 20.0f) / std::log (1000.0f); }
    static float versHz (float x) { return 20.0f * std::pow (1000.0f, x); }

    Partage& ctx;
    const int seq, bloc;
    int prise = -1;
    double somme = -1;
    std::array<float, 64> spectre {};
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> tampon;
};
/** La couleur d'un effet, la meme pour son cadre et son dessin. */
juce::Colour couleurEffet (int bloc);
