#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include <array>
#include <functional>
#include <vector>

namespace ccb
{

/** Grand pad XY de CCB Crush.

    Axe horizontal = Rate (echelle log, de 200 Hz a la frequence de l'hote),
    axe vertical = Bits (1 a 24). Un point lumineux a deplacer a la souris
    (Shift = reglage fin, double-clic = valeurs par defaut).

    En fond : oscilloscope temps reel (entree en fantome pale, sortie en neon),
    qui devient un escalier quand on baisse Bits et Rate. L'ecran se degrade
    avec le reglage : pixelisation (Rate), paliers de couleur (Bits), lignes
    de balayage, glitch RVB proportionnel au Jitter.
    Wander : point "fantome" (position effective) relie au point regle par un fil.

    Ne connait pas le DSP : il lit ses valeurs par des fonctions (FIFO et
    atomiques cote processeur), donc aucun verrou avec le fil audio. */
class CCBCrushPad : public juce::Component,
                    public juce::SettableTooltipClient,
                    private juce::Timer
{
public:
    struct Source
    {
        std::function<float()> effectiveBits;
        std::function<float()> effectiveRate;
        std::function<float()> hostRate;
        std::function<int (float*, float*, int)> readScope;
        std::function<float()> jitter;       // 0..1
        std::function<float()> wander;       // 0..1
        std::function<bool()>  bypassed;
    };

    CCBCrushPad (Source s, juce::AudioProcessorValueTreeState& state,
                 const juce::String& bitsID, const juce::String& rateID);
    ~CCBCrushPad() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void visibilityChanged() override;

    /** Rate maximal affiche (frequence de l'hote, 48 kHz par defaut). */
    float maxRate() const;

    /** Pour les captures d'ecran : lit le FIFO et prepare l'image tout de suite. */
    void refreshNow() { timerCallback(); }

private:
    void timerCallback() override;
    juce::Rectangle<float> plot() const;
    float rateToX (float hz) const;
    float bitsToY (float bits) const;
    float xToRate (float x) const;
    float yToBits (float y) const;
    void setFromPoint (juce::Point<float> p);
    void renderLayer (float physScale);

    Source source;
    juce::RangedAudioParameter* bitsParam = nullptr;
    juce::RangedAudioParameter* rateParam = nullptr;
    std::unique_ptr<juce::ParameterAttachment> bitsAttachment, rateAttachment;
    float bits = 12.0f, rate = 22000.0f;

    // Etat de l'affichage (lu au timer)
    float effBits = 12.0f, effRate = 22000.0f, host = 48000.0f, jitter = 0.0f, wander = 0.0f;
    bool bypassed = false;

    // Historique de l'oscilloscope (fil de l'interface seulement)
    static constexpr int historySize = 8192;
    std::vector<float> histIn, histOut, tmpIn, tmpOut;
    int writePos = 0;
    std::vector<float> viewIn, viewOut;   // fenetre declenchee a afficher
    float viewScale = 1.0f;

    // Ecran degrade : calque basse resolution
    juce::Image layer, base, overlay;
    juce::String baseKey, overlayKey;
    juce::Random rng;
    juce::Point<float> tremble;

    // Souris
    bool dragging = false, fine = false, hovering = false;
    juce::Point<float> hoverPos, dragStart;
    float dragStartBits = 0.0f, dragStartLogRate = 0.0f;
};

//==============================================================================
/** Dessine l'icone d'un mode de quantification de CCB Crush
    (0 Linear : escalier, 1 mu-law : paliers logarithmiques, 2 Sampler : cartouche "12").
    Utilisee par les icones de mode communes (CCBModeIcons). */
void drawCrushModeIcon (juce::Graphics&, int index, juce::Rectangle<float> r, juce::Colour c);

} // namespace ccb
