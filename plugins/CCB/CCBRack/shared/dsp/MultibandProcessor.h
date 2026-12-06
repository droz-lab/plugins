#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DspCommon.h"
#include "EqProcessor.h"
#include <array>
#include <atomic>

namespace ccb
{

/** Compresseur multibande de CCB Rack (utilitaire, desactive par defaut).

    3 bandes, coupures fixes 120 Hz et 2.5 kHz (Linkwitz-Riley 24 dB/oct, somme a plat).
    Chaque bande : compression vers le bas ET vers le haut.

    Style (0..1) dose le caractere :
      0 = multibande classique : 3:1 vers le bas, genou doux, presque pas de remontee ;
      1 = facon OTT : ratio enorme vers le bas, forte remontee des details faibles
          (jusqu'a +24 dB), temps rapides : tout est ecrase et mis en avant.
    Amount = dosage (parallele, en phase : le "sec" est la somme des bandes non compressees).
    Time = vitesse (0 = tres rapide, 1 = lent). Input / Output en dB. */
class MultibandProcessor
{
public:
    struct IDs
    {
        static constexpr const char* on     = "mb_on";
        static constexpr const char* amount = "mb_amount";
        static constexpr const char* style  = "mb_style";
        static constexpr const char* time   = "mb_time";
        static constexpr const char* input  = "mb_input";
        static constexpr const char* output = "mb_output";
    };

    static constexpr int numBands = 3;
    static constexpr float crossLowHz = 120.0f, crossHighHz = 2500.0f;
    /** Niveau de bande ressorti a l'identique (compensation automatique du Style). */
    static constexpr float makeupReferenceDb = -14.0f;
    /** Part de la reduction compensee (0.39 : ~+6 dB a fond vers OTT). */
    static constexpr float makeupAmount = 0.39f;

    struct Settings
    {
        bool  on       = false;
        float amount   = 0.4f;   // 0..1
        float style    = 0.5f;   // 0 classique .. 1 OTT
        float time     = 0.4f;   // 0..1
        float inputDb  = 0.0f;
        float outputDb = 0.0f;
    };

    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);

    void attach (juce::AudioProcessorValueTreeState& state);
    void setSettings (const Settings& s) noexcept { manual = s; }
    Settings readSettings() const noexcept;

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer) noexcept;
    int getLatencySamples() const noexcept { return 0; }

    /** Gain applique a chaque bande (dB, + = remontee, - = reduction), pour l'affichage. */
    float getBandGainDb (int band) const noexcept { return bandGainMeter[(size_t) juce::jlimit (0, 2, band)].load (std::memory_order_relaxed); }

    /** Courbe statique d'une bande (dB in -> gain dB), pour l'affichage et les tests. */
    static float staticGainDb (float levelDb, float style) noexcept;

private:
    using Smoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    static constexpr int subBlock = 32;

    struct Params
    {
        std::atomic<float>* on = nullptr, *amount = nullptr, *style = nullptr, *time = nullptr, *input = nullptr, *output = nullptr;
    } params;
    bool isAttached = false;
    Settings manual;

    double fs = 48000.0;
    // Coupures LR4 : 2 passe-bas + 2 passe-haut (Q Butterworth 0.707 en cascade) par coupure
    EqProcessor::Tpt lp1[2], hp1[2], lp2[2], hp2[2], apL[2], apH[2];
    float env[numBands] {};                // niveau detecte (dB)
    float fastEnv[numBands] {};            // crete instantanee (dB)
    float gainDb[numBands] {};             // gain lisse (dB)
    Smoother amountSm, styleSm, inSm, outSm, onSm;
    float timeValue = 0.4f;
    std::array<std::atomic<float>, numBands> bandGainMeter {};
};

} // namespace ccb
