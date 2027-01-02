// Droz Riff : l'ecran de chaque bloc du son et de chaque effet. Un dessin qui suit les reglages entendus, et des points
// a glisser : chacun porte un ou deux reglages, un par axe.
#pragma once

#include "Outils.h"

#include <juce_dsp/juce_dsp.h>

class Ecran final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Ecran (Partage&, int sequence, int bloc);
    ~Ecran() override { lacher(); }
    void suivre();
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    /** Pour les tests : les points a glisser. */
    int combien() const { return poignees().n; }
    juce::Point<float> place (int i) const { return poignees().v[(size_t) i].ou; }
    int lequel() const noexcept { return bloc; }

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
    /** De 0 a 1 dans l'ecran, y vers le haut. Une largeur negative retourne l'axe. */
    struct Axe
    {
        enum Loi { part, hz, duree }; // la course du reglage ; l'echelle des frequences ; une duree resserree
        int p = -1;
        float de = 0, large = 1;
        Loi loi = part;
    };
    struct Poignee { Axe x, y; juce::Point<float> ou; const char* nom = ""; }; // sans reglage, un axe reste a `de`
    struct Poignees { std::array<Poignee, 5> v; int n = 0; };
    Poignees poignees() const;
    float lireAxe (const Axe&) const;
    void poserAxe (const Axe&, float place);
    int proche (juce::Point<float>) const;
    void points (juce::Graphics&, juce::Colour);
    void bouger (juce::Point<float>);
    void lacher();
    std::array<int, 2> tenus { -1, -1 }; // les reglages dont le geste d'automation est ouvert
    juce::Point<float> ecart;
    static float versX (float hz) { return std::log (hz / 20.0f) / std::log (1000.0f); }
    static float versHz (float x) { return 20.0f * std::pow (1000.0f, x); }

    Partage& ctx;
    const int seq, bloc;
    int prise = -1, survol = -1;
    double somme = -1;
    std::array<float, 64> spectre {};
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> tampon;
};
/** La couleur d'un effet, la meme pour son cadre et son dessin. */
juce::Colour couleurEffet (int bloc);
