#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <vector>

namespace ccb
{

/** Oscilloscope defilant de CCB Noise.

    Trace en continu, sur une meme echelle en dB :
      - l'enveloppe du signal d'entree (cyan, zone remplie) ;
      - le niveau de la couche de bruit resultante (vert phosphore).
    On voit ainsi le bruit "respirer" avec le synthe.
    Le seuil (Threshold) est une ligne horizontale qu'on deplace a la souris ;
    double-clic = seuil par defaut.

    Ne connait pas le DSP : il lit ses valeurs par des fonctions (atomiques
    cote processeur), donc aucun verrou avec le fil audio. */
class CCBNoiseScope : public juce::Component,
                      public juce::SettableTooltipClient,
                      private juce::Timer
{
public:
    struct Source
    {
        std::function<float()> inputDb;     // enveloppe d'entree, dBFS
        std::function<float()> noiseDb;     // niveau du bruit, dBFS
        std::function<bool()>  running;     // false = bypass / transport arrete
        std::function<juce::String()> status; // texte d'etat (ex. "TRANSPORT STOP"), vide sinon
    };

    CCBNoiseScope (Source s, juce::AudioProcessorValueTreeState& state, const juce::String& thresholdID,
                   juce::Colour inputColour, juce::Colour noiseColour);
    ~CCBNoiseScope() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void visibilityChanged() override;

    static constexpr float minDb = -72.0f, maxDb = 0.0f;

    /** Fait avancer l'ecran tout de suite (captures, sans boucle de messages). */
    void pollNow() { timerCallback(); }

private:
    void timerCallback() override;
    juce::Rectangle<float> plotArea() const;
    float dbToY (float db) const;
    float yToDb (float y) const;
    bool nearThreshold (float y) const;

    Source source;
    juce::RangedAudioParameter* thresholdParam = nullptr;
    std::unique_ptr<juce::ParameterAttachment> thresholdAttachment;
    float thresholdDb = -48.0f;
    bool dragging = false, hoverLine = false;

    juce::Colour inColour, noiseColour;
    static constexpr int historySize = 420;
    std::vector<float> inHistory, noiseHistory;
    int writePos = 0;
    float smoothNoise = -100.0f;
};

} // namespace ccb
