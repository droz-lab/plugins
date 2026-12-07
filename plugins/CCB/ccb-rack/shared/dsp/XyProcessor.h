#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DspCommon.h"
#include "EqProcessor.h"
#include "TapeProcessor.h"
#include "CrushProcessor.h"
#include "ReverbProcessor.h"
#include <atomic>

namespace ccb
{

/** Pad XY de CCB Rack : couche finale, apres toute la chaine, avec son propre traitement.

        Warm (haut gauche)        Vintage (haut droite)
        Clean (bas gauche)        Thin (bas droite)

    Le point (x, y) donne le poids de chaque coin (interpolation bilineaire). Clean = aucun
    effet : la distance au coin Clean sert de dosage (pas d'Amount).
      - Warm    : saturation bande, aigus adoucis, nivellement "opto" doux ;
      - Vintage : wow / flutter, crush leger, reverb Vintage, aigus fatigues (aucun bruit ajoute) ;
      - Thin    : passe-haut, mediums creuses, petite presence.
    Reutilise les briques de la suite (Tape, Crush, Reverb, EQ) en mode manuel.
    Aucune latence (bande en 1x). */
class XyProcessor
{
public:
    struct IDs
    {
        static constexpr const char* x = "xy_x";
        static constexpr const char* y = "xy_y";
    };

    struct Weights { float clean = 1.0f, warm = 0.0f, vintage = 0.0f, thin = 0.0f; };
    static Weights weightsFor (float x, float y) noexcept;

    XyProcessor();

    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);
    void attach (juce::AudioProcessorValueTreeState& state);
    /** Sans hote (tests) : position fixee a la main. */
    void setPosition (float x, float y) noexcept { manualX = x; manualY = y; }

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer) noexcept;
    int getLatencySamples() const noexcept { return 0; }

    /** CCB Rack : Amount general (0 = aucun effet, comme le coin Clean). */
    void setIntensity (float k) noexcept { intensity.store (juce::jlimit (0.0f, 1.0f, k), std::memory_order_relaxed); }

private:
    void applyWeights (const Weights& w) noexcept;

    std::atomic<float>* px = nullptr;
    std::atomic<float>* py = nullptr;
    float manualX = 0.0f, manualY = 0.0f;
    float lastX = -1.0f, lastY = -1.0f, lastK = -1.0f;
    std::atomic<float> intensity { 1.0f };
    bool active = false;

    EqProcessor eq { "xyeq_" };
    TapeProcessor tape;
    CrushProcessor crush;
    ReverbProcessor reverb;

    // Nivellement "opto" (Warm)
    double fs = 48000.0;
    float optoEnv = 0.0f, optoGain = 1.0f, warmAmount = 0.0f;
    juce::SmoothedValue<float> warmSm;
};

} // namespace ccb
