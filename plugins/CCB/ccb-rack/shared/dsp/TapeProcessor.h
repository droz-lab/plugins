#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "DspCommon.h"
#include "util/Randomizer.h"
#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace ccb
{

/** Brique DSP "bande magnetique" de la suite CCB.

    Aucune dependance a l'interface graphique : elle s'utilise telle quelle
    dans CCB Tape, dans les tests, et plus tard dans CCB Rack.

    Contrat commun a toutes les briques CCB :
      - addParameters()  : declare ses parametres (IDs prefixes "tape_")
      - attach()         : se branche sur l'AudioProcessorValueTreeState de l'hote
      - prepare()/reset()/process()/getLatencySamples()

    Chaine : Drive -> pre-emphase -> [suréchantillonnage -> saturation
    asymetrique avec hysteresis] -> de-emphase -> compensation de gain ->
    anti-DC 10 Hz -> head bump -> perte d'aigus -> wow & flutter -> souffle ->
    tone (tilt) -> mix (dry retarde de la latence) -> output.
*/
class TapeProcessor
{
public:
    //==========================================================================
    // Identifiants des parametres : STABLES A VIE, ne jamais les renommer.
    struct IDs
    {
        static constexpr const char* drive        = "tape_drive";
        static constexpr const char* speed        = "tape_speed";
        static constexpr const char* tone         = "tape_tone";
        static constexpr const char* wow          = "tape_wow";
        static constexpr const char* flutter      = "tape_flutter";
        static constexpr const char* wowRate      = "tape_wowRate";
        static constexpr const char* stereoDrift  = "tape_stereoDrift";
        static constexpr const char* hiss         = "tape_hiss";
        static constexpr const char* autoGain     = "tape_autoGain";
        static constexpr const char* oversampling = "tape_oversampling";
        static constexpr const char* mix          = "tape_mix";
        static constexpr const char* output       = "tape_output";
        static constexpr const char* bypass       = "tape_bypass";
    };

    enum class Speed { ips7_5 = 0, ips15 = 1, ips30 = 2 };
    enum class Oversampling { x1 = 0, x2 = 1, x4 = 2 };

    /** Reglages "en clair". Utilises par les tests (sans hote) et remplis
        depuis les parametres de l'hote quand la brique est attachee. */
    struct Settings
    {
        float drive        = 0.35f;   // 0..1
        Speed speed        = Speed::ips15;
        float tone         = 0.0f;    // -1..+1
        float wow          = 0.2f;    // 0..1
        float flutter      = 0.15f;   // 0..1
        float wowRate      = 0.8f;    // Hz
        float stereoDrift  = 0.3f;    // 0..1
        float hiss         = 0.0f;    // 0..1
        bool  autoGain     = true;
        Oversampling oversampling = Oversampling::x2;
        float mix          = 1.0f;    // 0..1
        float outputDb     = 0.0f;    // dB
        bool  bypass       = false;
    };

    TapeProcessor();
    ~TapeProcessor();

    //==========================================================================
    /** Ajoute les parametres de la brique au layout de l'hote. */
    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);

    /** Plages "musicales" pour le bouton RND. Output, bypass, oversampling
        et auto gain ne sont jamais tires au sort. */
    static void addRandomRanges (Randomizer& r);

    /** Recupere les pointeurs vers les valeurs des parametres de l'hote.
        A appeler une fois, apres la creation de l'AudioProcessorValueTreeState. */
    void attach (juce::AudioProcessorValueTreeState& state);

    /** Fixe les reglages directement (tests, ou hote sans APVTS). */
    void setSettings (const Settings& s) noexcept { manual = s; }

    //==========================================================================
    /** CCB Rack : intensite 0..1 (Amount du module x Amount general). 1 = reglages tels
        quels, 0 = module neutre (en bypass). Fil quelconque, sans verrou. */
    void setIntensity (float k) noexcept { intensity.store (juce::jlimit (0.0f, 1.0f, k), std::memory_order_relaxed); }
    /** Rapproche les reglages du neutre selon l'intensite (publique pour les tests). */
    static void applyIntensity (Settings& s, float k) noexcept;
    /** CCB Rack, mode zero latence : suréchantillonnage force a 1x (en direct). */
    void setZeroLatency (bool z) noexcept { zeroLatency.store (z, std::memory_order_relaxed); }

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    /** Latence actuelle : 0 en 1x, celle des filtres de suréchantillonnage en 2x/4x.
        Lisible depuis n'importe quel fil. */
    int getLatencySamples() const noexcept { return latency.load (std::memory_order_relaxed); }

    /** Etat utile a un affichage (bobines...). Lisible depuis n'importe quel fil. */
    float getWowDisplay() const noexcept { return wowDisplay.load (std::memory_order_relaxed); }

private:
    using Smoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    Settings readSettings() const noexcept;
    Settings readRawSettings() const noexcept;
    std::atomic<float> intensity { 1.0f };
    std::atomic<bool> zeroLatency { false };
    void processChunk (float* const* ch, int numCh, int n) noexcept;
    void applyOversampling (Oversampling os) noexcept;
    void applySpeed (Speed sp) noexcept;
    void setTargets (const Settings& s, bool immediate) noexcept;
    void updateDriveCache (float drive) noexcept;
    void clearStates() noexcept;
    int latencyFor (Oversampling os) const noexcept;

    struct Attached
    {
        std::atomic<float>* drive = nullptr;
        std::atomic<float>* speed = nullptr;
        std::atomic<float>* tone = nullptr;
        std::atomic<float>* wow = nullptr;
        std::atomic<float>* flutter = nullptr;
        std::atomic<float>* wowRate = nullptr;
        std::atomic<float>* stereoDrift = nullptr;
        std::atomic<float>* hiss = nullptr;
        std::atomic<float>* autoGain = nullptr;
        std::atomic<float>* oversampling = nullptr;
        std::atomic<float>* mix = nullptr;
        std::atomic<float>* output = nullptr;
        std::atomic<float>* bypass = nullptr;
    };

    Attached params;
    bool isAttached = false;
    Settings manual;

    double sampleRate = 44100.0;
    int maxBlockSize = 512;
    std::atomic<int> latency { 0 };
    std::atomic<float> wowDisplay { 0.0f };

    Oversampling activeOS = Oversampling::x2;
    Speed activeSpeed = Speed::ips15;
    float speedWowScale = 1.0f;

    // Parametres lisses
    Smoother driveSm, toneSm, wowSm, flutterSm, wowRateSm, driftSm,
             hissSm, mixSm, outputSm, bypassSm, autoGainSm;

    // Saturation : valeurs derivees du drive, recalculees seulement quand il bouge
    float cachedDrive = -1.0f;
    float cG = 1.0f, cB = 0.0f, cTb = 0.0f, cH = 0.0f, cCompAG = 1.0f, cCompRaw = 1.0f;
    float hyst[2] {};

    // Filtres
    detail::Biquad preEmph, deEmph, dcBlock, headBump, headDip, hfLoss, hissHP, hissLP;
    float tiltLp[2] {};
    float tiltCoef = 0.0f;

    // Suréchantillonnage
    std::unique_ptr<juce::dsp::Oversampling<float>> os2, os4;

    // Wow & flutter
    std::vector<float> wfBuf[2];
    int wfMask = 0, wfWrite = 0;
    double wowPhase = 0.0, flPhase1 = 0.0, flPhase2 = 0.0;
    float driftTarget[2] {}, driftA[2] {}, driftB[2] {};
    int driftCounter = 0, driftPeriod = 1;
    float driftCoef = 0.0f;
    detail::Noise driftNoise, hissNoise[2];

    // Dry retarde de la latence (mix et bypass en phase)
    std::vector<float> dryRing[2];
    int dryMask = 0, dryWrite = 0, dryDelay = 0;

    // Tampons de travail, alloues dans prepare()
    juce::AudioBuffer<float> dryOut;
    std::vector<float> bArr, tbArr, hArr, compArr;
};

} // namespace ccb
