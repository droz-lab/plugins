#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DspCommon.h"
#include <atomic>

namespace ccb
{

/** EQ 4 bandes "console" de CCB Rack (utilitaire, deux instances : eq1_, eq2_).

    Coupe-bas (12 / 24 dB/oct) -> cloche 1 -> cloche 2 -> coupe-haut (12 / 24 dB/oct)
    -> legere couleur console (transfo : un peu de 2e / 3e harmonique sur le grave,
    a peine audible) -> output.

    Filtres TPT (Simper / Zavalishin) : stables quand on tourne les potards en continu.
    Cloches a Q proportionnel (comme les consoles) : plus le gain est faible, plus la
    cloche est large et douce.

    Les IDs dependent du prefixe (deux EQ dans le meme rack) : IDs::forPrefix ("eq1_"). */
class EqProcessor
{
public:
    struct IDs
    {
        juce::String on, lcFreq, lcSlope, b1Freq, b1Gain, b1Q, b2Freq, b2Gain, b2Q, hcFreq, hcSlope, output;
        static IDs forPrefix (const juce::String& prefix);
    };

    /** Bornes des reglages (interface et tests). */
    static constexpr float lcMin = 20.0f, lcMax = 1000.0f;
    static constexpr float hcMin = 1500.0f, hcMax = 20000.0f;
    static constexpr float bellMinHz = 30.0f, bellMaxHz = 16000.0f, gainRange = 15.0f;

    struct Settings
    {
        bool  on        = true;
        float lcHz      = 20.0f;     // 20 = coupe-bas coupe
        bool  lcSteep   = false;     // false = 12 dB/oct, true = 24
        float b1Hz      = 250.0f;
        float b1Db      = 0.0f;
        float b1Q       = 0.8f;
        float b2Hz      = 3000.0f;
        float b2Db      = 0.0f;
        float b2Q       = 0.8f;
        float hcHz      = 20000.0f;  // 20 k = coupe-haut coupe
        bool  hcSteep   = false;
        float outputDb  = 0.0f;
    };

    explicit EqProcessor (const juce::String& prefix = "eq1_");

    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout,
                               const juce::String& prefix, const juce::String& namePrefix);

    void attach (juce::AudioProcessorValueTreeState& state);
    void setSettings (const Settings& s) noexcept { manual = s; }
    Settings readSettings() const noexcept;

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer) noexcept;
    int getLatencySamples() const noexcept { return 0; }

    const IDs& getIDs() const noexcept { return ids; }

    /** Reponse (dB) de l'EQ pour l'affichage de la courbe. */
    static float responseDb (const Settings& s, float hz) noexcept;

    /** Etage TPT generique (passe-bas, passe-haut, cloche). */
    struct Tpt
    {
        float g = 0.0f, k = 1.0f, a1 = 1.0f, a2 = 0.0f, a3 = 0.0f, m0 = 1.0f, m1 = 0.0f, m2 = 0.0f;
        float ic1[2] {}, ic2[2] {};
        void reset() noexcept { ic1[0] = ic1[1] = ic2[0] = ic2[1] = 0.0f; }
        void setLowPass (double fs, double f, double q) noexcept;
        void setHighPass (double fs, double f, double q) noexcept;
        void setBell (double fs, double f, double q, double gainDb) noexcept;
        void setIdentity() noexcept { m0 = 1.0f; m1 = m2 = 0.0f; }
        inline float process (float x, int c) noexcept
        {
            const float v3 = x - ic2[c];
            const float v1 = a1 * ic1[c] + a2 * v3;
            const float v2 = ic2[c] + a2 * ic1[c] + a3 * v3;
            ic1[c] = 2.0f * v1 - ic1[c];
            ic2[c] = 2.0f * v2 - ic2[c];
            return m0 * x + m1 * v1 + m2 * v2;
        }
        void sanitize() noexcept;
    private:
        void setFreq (double fs, double f, double q) noexcept;
    };

private:
    using Smoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    static constexpr int subBlock = 32;

    void setTargets (const Settings& s, bool immediate) noexcept;
    void updateFilters() noexcept;

    IDs ids;
    struct Params
    {
        std::atomic<float>* on = nullptr, *lcFreq = nullptr, *lcSlope = nullptr, *b1Freq = nullptr, *b1Gain = nullptr,
                          *b1Q = nullptr, *b2Freq = nullptr, *b2Gain = nullptr, *b2Q = nullptr, *hcFreq = nullptr,
                          *hcSlope = nullptr, *output = nullptr;
    } params;
    bool isAttached = false;
    Settings manual, current;

    double fs = 48000.0;
    // Frequences en log2 (glissement regulier), gains en dB
    Smoother lcSm, b1fSm, b1gSm, b1qSm, b2fSm, b2gSm, b2qSm, hcSm, outSm, onSm;
    bool lcSteep = false, hcSteep = false;
    Tpt lc[2], b1, b2, hc[2];
    float trafoLp[2] {};
    float trafoCoef = 0.0f;
};

} // namespace ccb
