#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include "ui/CCBScreen.h"
#include "ui/CCBValueReadout.h"

namespace ccb
{

/** Grand affichage de CCB Filter : courbe de reponse (calcul analytique de la
    partie lineaire du filtre), analyseur de spectre de la sortie en fond et
    deux noeuds deplacables (HP et LP).

    Souris sur un noeud :
      - glisser horizontalement : frequence ; verticalement : resonance
      - molette : pente ; double-clic : valeurs par defaut ; clic droit : on / off

    Ne connait le DSP que par des fonctions (lectures atomiques / FIFO sans
    verrou cote processeur) : aucun verrou avec le fil audio. */
class FilterScreen : public CCBScreen
{
public:
    struct Source
    {
        std::function<int (float*, int)> readAnalyzer;   // echantillons de sortie (mono)
        std::function<float (int, int)> drift;           // derive (octaves), filtre 0/1, canal 0/1
        std::function<double()> hostRate;                // frequence de l'hote
        std::function<double()> processingRate;          // frequence interne (suréchantillonnee)
        juce::String analyzerParamID;
        /** CCB Rack : Amount du module (0 = filtre a plat). Vide = 1. */
        std::function<float()> intensity;
    };

    FilterScreen (juce::AudioProcessorValueTreeState& state, Source source);
    ~FilterScreen() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Lit l'analyseur tout de suite (captures et tests, sans boucle de messages). */
    void pollNow() { advance (0.0f); }
    void advance (float seconds) override;

    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    // Echelles (publiques : utiles aux tests et aux captures)
    static constexpr float minHz = 20.0f, maxHz = 20000.0f;
    static constexpr float dbTop = 30.0f, dbBottom = -42.0f;

private:
    struct Node
    {
        const char* name;
        juce::RangedAudioParameter* on;
        juce::RangedAudioParameter* freq;
        juce::RangedAudioParameter* res;
        juce::RangedAudioParameter* slope;
        bool highPass;
    };

    void placeReadouts();
    float freqToX (double f) const noexcept;
    double xToFreq (float x) const noexcept;
    float dbToY (double db) const noexcept;
    double yToDb (float y) const noexcept;
    juce::Point<float> nodePosition (const Node&) const;
    int hitNode (juce::Point<float> p) const;
    double curveDb (double f, float driftHp, float driftLp, double rate) const;
    void drawAnalyzer (juce::Graphics&);
    void drawGrid (juce::Graphics&);
    void drawNodeInfo (juce::Graphics&, const Node&);
    static float value (juce::RangedAudioParameter* p) { return p->convertFrom0to1 (p->getValue()); }
    static void setValue (juce::RangedAudioParameter* p, float v);

    juce::AudioProcessorValueTreeState& state;
    Source source;
    juce::RangedAudioParameter* analyzerOn = nullptr;
    juce::RangedAudioParameter* resComp = nullptr;
    juce::RangedAudioParameter* spread = nullptr;
    std::array<Node, 2> nodes;
    std::array<std::unique_ptr<CCBValueReadout>, 2> freqValue;
    juce::Rectangle<float> plot;

    int hover = -1, dragging = -1, wheelNode = -1;
    double wheelUntil = 0.0;
    float dragFreqStart = 0.0f, dragResStart = 0.0f;
    juce::Point<float> dragStart;

    // Analyseur
    static constexpr int fftOrder = 12, fftSize = 1 << fftOrder;
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::vector<float> ring, fftData, pull, spectrumDb;
    int ringPos = 0;
    bool analyzerHasData = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FilterScreen)
};

} // namespace ccb
