#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "util/Randomizer.h"
#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace ccb
{

/** Calculs du filtre partages entre le DSP et l'affichage (courbe de reponse).
    Tout est exprime pour un prototype passe-bas normalise (coupure = 1) ;
    le passe-haut s'en deduit par la transformation s -> 1/s. */
namespace filtermath
{
    constexpr int maxSlots = 6;           // 6 sections du 2e ordre = 12 poles = 72 dB/oct
    constexpr double minSlope = 6.0, maxSlope = 72.0;

    /** Une section du 2e ordre du prototype : pulsation propre w0 et facteur Q.
        Q <= 0.5 : deux poles reels. present = false : section absente (identite).
        weight : 0..1, presence progressive (dose aussi la saturation de la section). */
    struct Slot { double w0 = 1.0, q = 0.7071; bool present = false; double weight = 1.0; };

    struct Prototype
    {
        std::array<Slot, maxSlots> slots {};
        double order = 2.0;
    };

    /** Pente continue : place les poles pour un ordre reel N = pente / 6.
        Aux ordres entiers : Butterworth exact (-3 dB a la coupure, pente nette des
        la premiere octave). Entre deux ordres : le pole supplementaire arrive
        continument depuis l'infini et les autres glissent vers leur place suivante. */
    void computePrototype (double slopeDbPerOct, Prototype& out) noexcept;

    /** Resonance 0..1 -> gain de boucle k du ladder (0..~3.7, oscillation a 4)
        et accord des etages pour que le pic tombe sur la coupure. */
    struct ResonanceMap { double k = 0.0, tune = 1.0; };
    ResonanceMap resonance (double res01) noexcept;

    /** Gain de bande passante selon Res Comp (1 = aucune perte, 0 = ladder brut). */
    inline double passbandGain (double k, double resComp01) noexcept
    {
        return std::pow (1.0 + k, -(1.0 - juce::jlimit (0.0, 1.0, resComp01)));
    }

    /** Module de la partie lineaire d'un filtre (HP ou LP) a une frequence.
        sampleRate > 0 : tient compte du prewarping exact du filtre numerique. */
    double magnitude (bool highPass, double freqHz, double cutoffHz, double slopeDb,
                      double res01, double resComp01, double sampleRate) noexcept;
}

/** Brique DSP "filtre de decoupe colore" de la suite CCB (HP puis LP).

    Aucune dependance a l'interface graphique : utilisee telle quelle par
    CCB Filter, par les tests et plus tard par CCB Rack.

    Contrat commun a toutes les briques CCB :
      - addParameters()  : declare ses parametres (IDs prefixes "filt_")
      - attach()         : se branche sur l'AudioProcessorValueTreeState de l'hote
      - prepare()/reset()/process()/getLatencySamples()

    Chaine : Drive -> [suréchantillonnage -> HP -> LP] -> anti-DC (modes satures)
    -> compensation de gain -> limiteur de securite -> mix (dry retarde) -> output.

    Chaque filtre = boucle ladder 4 poles non lineaire (resonance) suivie de
    6 sections du 2e ordre TPT (pente continue 6..72 dB/oct). */
class FilterProcessor
{
public:
    //==========================================================================
    // Identifiants des parametres : STABLES A VIE, ne jamais les renommer.
    struct IDs
    {
        static constexpr const char* hpOn         = "filt_hpOn";
        static constexpr const char* hpFreq       = "filt_hpFreq";
        static constexpr const char* hpRes        = "filt_hpRes";
        static constexpr const char* hpSlope      = "filt_hpSlope";
        static constexpr const char* lpOn         = "filt_lpOn";
        static constexpr const char* lpFreq       = "filt_lpFreq";
        static constexpr const char* lpRes        = "filt_lpRes";
        static constexpr const char* lpSlope      = "filt_lpSlope";
        static constexpr const char* mode         = "filt_mode";
        static constexpr const char* drive        = "filt_drive";
        static constexpr const char* resComp      = "filt_resComp";
        static constexpr const char* drift        = "filt_drift";
        static constexpr const char* spread       = "filt_spread";
        static constexpr const char* autoGain     = "filt_autoGain";
        static constexpr const char* oversampling = "filt_oversampling";
        static constexpr const char* mix          = "filt_mix";
        static constexpr const char* output       = "filt_output";
        static constexpr const char* bypass       = "filt_bypass";
    };

    enum class Mode { ladder = 0, diode = 1, clean = 2 };
    enum class Oversampling { x1 = 0, x2 = 1, x4 = 2 };

    // Plages des frequences (Hz)
    static constexpr float hpMinHz = 10.0f, hpMaxHz = 20000.0f;
    static constexpr float lpMinHz = 20.0f, lpMaxHz = 22000.0f;

    /** Reglages "en clair" (tests, ou remplis depuis l'hote). */
    struct Settings
    {
        bool  hpOn = true;   float hpFreq = 20.0f;    float hpRes = 0.0f;  float hpSlope = 12.0f;
        bool  lpOn = true;   float lpFreq = 20000.0f; float lpRes = 0.0f;  float lpSlope = 12.0f;
        Mode  mode = Mode::ladder;
        float drive   = 0.0f;   // 0..1
        float resComp = 1.0f;   // 0..1
        float drift   = 0.0f;   // 0..1
        float spread  = 0.0f;   // -1..+1
        bool  autoGain = true;
        Oversampling oversampling = Oversampling::x2;
        float mix = 1.0f;       // 0..1
        float outputDb = 0.0f;
        bool  bypass = false;
    };

    FilterProcessor();
    ~FilterProcessor();

    //==========================================================================
    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);

    /** Plages "musicales" pour RND. HP <= ~1 kHz, LP >= ~800 Hz sauf a Amount 100 %.
        Output, bypass, oversampling et auto gain ne sont jamais tires au sort. */
    static void addRandomRanges (Randomizer& r);

    void attach (juce::AudioProcessorValueTreeState& state);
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

    int getLatencySamples() const noexcept { return latency.load (std::memory_order_relaxed); }

    //==========================================================================
    // Pour l'affichage (lisible depuis le fil de l'interface, sans verrou)

    /** Derive analogique actuelle, en octaves (filtre 0 = HP, 1 = LP ; canal 0/1). */
    float getDriftOctaves (int filter, int channel) const noexcept
    {
        return driftDisplay[(size_t) (juce::jlimit (0, 1, filter) * 2 + juce::jlimit (0, 1, channel))].load (std::memory_order_relaxed);
    }

    /** Frequence interne de traitement (apres suréchantillonnage). */
    double getProcessingRate() const noexcept { return processingRate.load (std::memory_order_relaxed); }

    /** Frequence de l'hote (celle des echantillons de l'analyseur). */
    double getHostRate() const noexcept { return hostRate.load (std::memory_order_relaxed); }

    /** Lit les derniers echantillons de sortie (mono) pour l'analyseur.
        Fil de l'interface uniquement. Retourne le nombre d'echantillons lus. */
    int readAnalyzer (float* dest, int maxSamples) noexcept;

private:
    using Smoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    static constexpr int sub = 64;   // sous-blocs de calcul des coefficients

    // --- Un filtre (HP ou LP), deux canaux ---------------------------------
    struct SampleCoefs
    {
        double ladG = 0.0, ladA = 0.0, k = 0.0, pb = 1.0, on = 0.0;
        double a1[filtermath::maxSlots] {}, a2[filtermath::maxSlots] {}, a3[filtermath::maxSlots] {},
               kk[filtermath::maxSlots] {}, satW[filtermath::maxSlots] {};
        bool live[filtermath::maxSlots] {};
    };

    struct Unit
    {
        bool highPass = false;
        Smoother logFreq, res, slope, on;
        filtermath::Prototype proto;
        double protoSlope = -1.0;
        double lad[2][4] {};
        double ic1[2][filtermath::maxSlots] {}, ic2[2][filtermath::maxSlots] {};
        bool wasLive[2][filtermath::maxSlots] {};
        bool running = false;
        SampleCoefs c[2][sub];
    };

    Settings readSettings() const noexcept;
    Settings readRawSettings() const noexcept;
    std::atomic<float> intensity { 1.0f };
    std::atomic<bool> zeroLatency { false };
    void processChunk (float* const* ch, int numCh, int n) noexcept;
    void computeCoefs (Unit& u, int i, float driftL, float driftR, float spreadOct) noexcept;
    double runUnit (Unit& u, int c, const SampleCoefs& k, double x) noexcept;
    void warmStart (Unit& u, int c, double x) noexcept;
    void applyOversampling (Oversampling os) noexcept;
    void setTargets (const Settings& s, bool immediate) noexcept;
    void clearStates() noexcept;
    int latencyFor (Oversampling os) const noexcept;

    // Saturations (melange des modes, fondu ~20 ms)
    double satLoop (double x) const noexcept;
    double satStage (double x) const noexcept;

    struct Attached
    {
        std::atomic<float>* hpOn = nullptr; std::atomic<float>* hpFreq = nullptr;
        std::atomic<float>* hpRes = nullptr; std::atomic<float>* hpSlope = nullptr;
        std::atomic<float>* lpOn = nullptr; std::atomic<float>* lpFreq = nullptr;
        std::atomic<float>* lpRes = nullptr; std::atomic<float>* lpSlope = nullptr;
        std::atomic<float>* mode = nullptr; std::atomic<float>* drive = nullptr;
        std::atomic<float>* resComp = nullptr; std::atomic<float>* drift = nullptr;
        std::atomic<float>* spread = nullptr; std::atomic<float>* autoGain = nullptr;
        std::atomic<float>* oversampling = nullptr; std::atomic<float>* mix = nullptr;
        std::atomic<float>* output = nullptr; std::atomic<float>* bypass = nullptr;
    };

    Attached params;
    bool isAttached = false;
    Settings manual;

    double sampleRate = 44100.0;
    int maxBlockSize = 512;
    std::atomic<int> latency { 0 };
    std::atomic<double> processingRate { 88200.0 };
    std::atomic<double> hostRate { 44100.0 };
    std::array<std::atomic<float>, 4> driftDisplay {};

    Oversampling activeOS = Oversampling::x2;
    int osFactor = 2;

    Unit hp, lp;

    Smoother driveSm, resCompSm, driftSm, spreadSm, mixSm, outputSm, bypassSm, autoGainSm;
    Smoother wLadder, wDiode, wClean;     // poids des modes

    // Valeurs courantes des saturations (mises a jour par echantillon de base)
    double curWL = 1.0, curWD = 0.0, curWC = 0.0;

    // Gains d'entree / de compensation par echantillon du sous-bloc
    double inGain[sub] {}, outComp[sub] {};
    double wlArr[sub] {}, wdArr[sub] {}, wcArr[sub] {};

    // Derive : 4 marches aleatoires lissees (HP L/R, LP L/R)
    uint32_t driftRng = 0x2545F491u;
    float driftTarget[4] {}, driftA[4] {}, driftB[4] {};
    int driftCounter = 0, driftPeriod = 1;
    float driftCoef = 0.0f;

    // Anti-DC (modes satures)
    double dcState[2] {};
    double dcCoef = 0.0;

    // Suréchantillonnage. JUCE donne une latence fractionnaire : on ajoute au signal
    // traite un petit retard fractionnaire (Lagrange, a la frequence suréchantillonnee)
    // pour tomber sur un nombre entier d'echantillons, exactement aligne avec le dry.
    std::unique_ptr<juce::dsp::Oversampling<float>> os2, os4;
    double fracDelayOS = 0.0;            // retard ajoute, en echantillons suréchantillonnes
    int fracInt = 0;
    double lagr[4] {};
    float alignBuf[2][32] {};
    int alignPos = 0;

    // Dry retarde de la latence
    std::vector<float> dryRing[2];
    int dryMask = 0, dryWrite = 0, dryDelay = 0;
    juce::AudioBuffer<float> dryOut;

    // Analyseur : FIFO sans verrou vers l'interface
    juce::AbstractFifo analyzerFifo { 1 << 14 };
    std::vector<float> analyzerBuf;
};

} // namespace ccb
