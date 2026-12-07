#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/DelayProcessor.h"
#include <functional>
#include <vector>

/** Grand ecran de CCB Delay : la ligne de temps des repetitions.

    - Le signal sec est a gauche, chaque repetition est une barre neon dont la
      hauteur suit son niveau reel (Feedback, Tone, Age), et qui s'estompe vers la droite.
    - Ping-Pong : barres au-dessus (L) et en dessous (R) d'une ligne mediane.
      Mid-Side : barres du centre (Mid) et des cotes (Side) de couleurs differentes.
    - Age rend les barres floues et tremblantes, Tone les teinte (chaud / fin).
    - POIGNEE sur la 1re repetition : horizontal = temps (aimante sur la grille en
      Sync), vertical = feedback. Maj + glisser = reglage fin. Double-clic = defaut.
      Une seconde petite poignee regle l'Offset quand il n'est pas nul.
    - Clic sur l'etiquette de temps : bascule Sync / ms.
    - Les barres pulsent avec le niveau des repetitions mesure par le DSP. */
class EchoDisplay : public juce::Component,
                    public juce::SettableTooltipClient,
                    private juce::Timer
{
public:
    /** hasHostTempo : vrai quand le DAW donne son tempo (sinon "(defaut)" s'affiche). */
    EchoDisplay (juce::AudioProcessorValueTreeState&, const ccb::DelayProcessor&, std::function<bool()> hasHostTempo,
                 juce::Colour accent);
    ~EchoDisplay() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void visibilityChanged() override;

    /** Avance l'animation (appele par le timer, et par l'outil de capture). */
    void advance (float seconds);

private:
    enum class Target { none, main, offset, timeLabel };

    void timerCallback() override { advance (1.0f / 30.0f); }

    juce::Rectangle<float> plotArea() const;
    juce::Rectangle<float> timeLabelArea() const;
    float timeToX (float ms) const;
    float fbToY (float fb) const;
    juce::Point<float> mainHandle() const;
    juce::Point<float> offsetHandle() const;
    bool hasOffsetHandle() const;
    Target hitTest (juce::Point<float>) const;
    float targetSpan() const;
    float maxTimeMs() const;
    juce::String timeText() const;

    void setParam (juce::RangedAudioParameter*, float realValue);
    void beginGesture (Target);
    void endGesture();
    void reAnchor (const juce::MouseEvent&);

    juce::AudioProcessorValueTreeState& state;
    const ccb::DelayProcessor& delay;
    std::function<bool()> hasHostTempo;
    juce::Colour accent;

    juce::RangedAudioParameter *pTime, *pSync, *pDiv, *pFeedback, *pOffset;

    // Etat affiche (relu a chaque image)
    ccb::DelayProcessor::Settings settings;
    double bpm = ccb::DelayProcessor::defaultBpm;
    std::vector<ccb::DelayProcessor::Echo> echoes;
    float span = 1000.0f, spanGoal = 1000.0f;   // largeur de la fenetre de temps (ms)
    float clock = 0.0f;
    float inLevel = 0.0f, echoLevel = 0.0f;

    // Souris
    Target hover = Target::none, dragging = Target::none;
    juce::Point<float> anchorPos;
    float anchorMs = 0.0f, anchorFb = 0.0f, anchorOffset = 0.0f;
    bool anchorFine = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EchoDisplay)
};
