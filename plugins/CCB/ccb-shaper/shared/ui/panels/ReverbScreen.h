#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "ui/CCBScreen.h"
#include "dsp/ReverbProcessor.h"
#include <array>
#include <functional>

namespace ccb
{

/** Grand ecran de CCB Reverb.

    Devant : le Focus spectral, de 20 Hz a 20 kHz en echelle log. La bande qui
    alimente la reverb est eclairee en neon (courbe reelle des filtres 12 dB/oct),
    avec deux poignees : Focus Low (passe-haut) et Focus High (passe-bas).
      - glisser une poignee : sa frequence (Maj = reglage fin) ;
      - glisser dans la bande : deplace les deux ensemble ;
      - double-clic : valeur(s) par defaut.
    Derriere : la queue, comme une brume de particules qui monte de la bande.
    Elle s'allume avec le niveau du wet, s'etend avec Size et Decay, et se fige
    en Freeze. Dessin leger : une seule image de halo, reutilisee.

    Ne lit le DSP que par des valeurs atomiques : aucun verrou avec le fil audio. */
class ReverbScreen : public CCBScreen
{
public:
    ReverbScreen (juce::AudioProcessorValueTreeState& state, const ReverbProcessor& reverb,
                  std::function<double()> tempo);

    void paint (juce::Graphics&) override;
    void resized() override;
    void advance (float seconds) override;

    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    static constexpr float minHz = 20.0f, maxHz = 20000.0f;
    static constexpr float dbTop = 6.0f, dbBottom = -42.0f;

    /** Position (en pixels) d'une poignee : 0 = Focus Low, 1 = Focus High (tests). */
    juce::Point<float> handlePosition (int handle) const;

private:
    enum Target { none = -1, lowHandle = 0, highHandle = 1, band = 2 };

    struct Particle
    {
        float x = 0.0f, y = 0.0f;       // x : position log 0..1 dans l'ecran ; y : hauteur 0 (bande) .. 1 (haut)
        float vx = 0.0f, vy = 0.0f;     // par seconde
        float age = 0.0f, life = 1.0f;  // s
        float radius = 1.0f;            // facteur de taille
        float glow = 1.0f;              // eclat propre
        bool alive = false;
    };

    float freqToX (float f) const noexcept;
    float xToFreq (float x) const noexcept;
    float dbToY (float db) const noexcept;
    Target hit (juce::Point<float>) const;
    void spawn (Particle&, bool initial);
    float value (juce::RangedAudioParameter* p) const { return p->convertFrom0to1 (p->getValue()); }
    void setFreq (juce::RangedAudioParameter* p, float hz);
    void drawGrid (juce::Graphics&);
    void drawMist (juce::Graphics&);
    void drawBand (juce::Graphics&);
    void drawInfo (juce::Graphics&);

    juce::AudioProcessorValueTreeState& state;
    const ReverbProcessor& reverb;
    std::function<double()> tempo;
    juce::RangedAudioParameter *focusLow, *focusHigh, *decay, *size, *predelay, *predelaySync, *predelayDiv,
                               *character, *freeze, *width, *mix;

    juce::Rectangle<float> plot;
    juce::Image blob, blobFrost;

    static constexpr int maxParticles = 110;
    std::array<Particle, maxParticles> particles;
    juce::Random rng { 0x5EED };
    float level = 0.0f;        // niveau du wet lisse (0..1, echelle dB)
    float frozen = 0.0f;       // fondu du gel
    float spawnAccum = 0.0f;
    float time = 0.0f;

    Target hover = none, dragging = none;
    float dragStartLow = 0.0f, dragStartHigh = 0.0f;
    juce::Point<float> dragStart;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReverbScreen)
};

} // namespace ccb
