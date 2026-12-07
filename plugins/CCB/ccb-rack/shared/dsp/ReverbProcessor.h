#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "util/Randomizer.h"
#include "dsp/DspCommon.h"
#include "dsp/reverb/HallEngine.h"
#include <array>
#include <atomic>
#include <optional>

namespace ccb
{

/** Brique DSP "reverb hall onirique" de la suite CCB.

    Contrat commun a toutes les briques CCB :
      - addParameters()   : declare ses parametres (IDs prefixes "rev_")
      - addRandomRanges() : plages musicales pour RND
      - attach()          : se branche sur l'AudioProcessorValueTreeState de l'hote
      - prepare()/reset()/process()/getLatencySamples()
    Specifique a cette brique :
      - setTempo()        : tempo de l'hote (BPM) pour le pre-delai synchronise.
                            Dans un plugin seul, le processeur le lit avec
                            tempoFrom (getPlayHead()). Dans CCB Rack, le processeur
                            parent le lit une fois et le transmet a chaque brique.

    Chaine, par echantillon :
      entree -> Focus (passe-haut + passe-bas 12 dB/oct, sur le wet seulement)
             -> moteur hall (reverb::HallEngine : pre-delai, reflexions precoces,
                diffusion, FDN 16 lignes) -- Modern : a la frequence de l'hote ;
                Vintage : a 24 kHz, avec anti-repliement a l'entree et a la sortie
             -> fondu entre caracteres -> anti-DC -> Width (M/S) -> ducking
             -> Mix (sec / wet) -> Output -> bypass sans clic.
    Aucune latence ajoutee : le signal sec n'est jamais retarde. */
class ReverbProcessor
{
public:
    //==========================================================================
    // Identifiants des parametres : STABLES A VIE, ne jamais les renommer.
    struct IDs
    {
        static constexpr const char* decay        = "rev_decay";
        static constexpr const char* size         = "rev_size";
        static constexpr const char* predelay     = "rev_predelay";
        static constexpr const char* predelaySync = "rev_predelaySync";
        static constexpr const char* predelayDiv  = "rev_predelayDiv";
        static constexpr const char* diffusion    = "rev_diffusion";
        static constexpr const char* damping      = "rev_damping";
        static constexpr const char* bassMult     = "rev_bassMult";
        static constexpr const char* erLevel      = "rev_erLevel";
        static constexpr const char* modDepth     = "rev_modDepth";
        static constexpr const char* modRate      = "rev_modRate";
        static constexpr const char* focusLow     = "rev_focusLow";
        static constexpr const char* focusHigh    = "rev_focusHigh";
        static constexpr const char* width        = "rev_width";
        static constexpr const char* freeze       = "rev_freeze";
        static constexpr const char* duckAmount   = "rev_duckAmount";
        static constexpr const char* duckRelease  = "rev_duckRelease";
        static constexpr const char* character    = "rev_character";
        static constexpr const char* mix          = "rev_mix";
        static constexpr const char* output       = "rev_output";
        static constexpr const char* bypass       = "rev_bypass";
    };

    enum class Character { modern = 0, vintage = 1 };

    /** Bornes utiles a l'interface et aux tests. */
    static constexpr float minDecay = 0.2f, maxDecay = 20.0f;
    static constexpr float maxPredelayMs = 500.0f;          // reglage libre
    static constexpr float minFocusLow = 20.0f, maxFocusLow = 2000.0f;
    static constexpr float minFocusHigh = 1000.0f, maxFocusHigh = 20000.0f;
    static constexpr float erOffDb = -60.0f;                // en dessous : reflexions coupees (-inf)
    static constexpr double vintageRate = 24000.0;          // frequence interne du caractere Vintage
    static constexpr double defaultBpm = 120.0;

    //==========================================================================
    // Divisions de tempo du pre-delai (1/64 a 1/2, T = triolet, D = pointe), de la
    // plus courte a la plus longue.
    struct Division
    {
        const char* name;   // "1/16 D"
        double quarters;    // duree en noires
    };
    static constexpr int numDivisions = 17;
    static const std::array<Division, numDivisions>& divisions() noexcept;
    static int defaultDivision() noexcept;               // 1/32
    static double divisionMs (int index, double bpm) noexcept;

    /** Reglages "en clair". Utilises par les tests (sans hote) et remplis depuis
        les parametres de l'hote quand la brique est attachee. */
    struct Settings
    {
        float decay         = 2.5f;      // s (RT60)
        float size          = 0.6f;      // 0..1
        float predelayMs    = 20.0f;     // 0..500
        bool  predelaySync  = false;
        int   predelayDiv   = 4;         // 1/32
        float diffusion     = 0.75f;     // 0..1
        float dampingHz     = 6500.0f;   // 1 k..20 k
        float bassMult      = 1.0f;      // 0.5..2
        float erLevelDb     = -12.0f;    // -60 (= -inf) .. 0
        float modDepth      = 0.35f;     // 0..1
        float modRate       = 0.5f;      // Hz
        float focusLowHz    = 80.0f;
        float focusHighHz   = 14000.0f;
        float width         = 1.0f;      // 0..1.5
        bool  freeze        = false;
        float duckAmount    = 0.0f;      // 0..1
        float duckReleaseMs = 400.0f;    // 50..2000
        Character character = Character::modern;
        float mix           = 0.3f;      // 0..1
        float outputDb      = 0.0f;
        bool  bypass        = false;
    };

    ReverbProcessor() = default;

    //==========================================================================
    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);

    /** Plages "musicales" pour le bouton RND. Output, Bypass, Freeze et Sync ne sont
        jamais tires au sort. syncMode = true : seule la division du pre-delai est
        tiree ; false : seul le temps en ms. */
    static void addRandomRanges (Randomizer& r, bool syncMode);
    static void addRandomRanges (Randomizer& r) { addRandomRanges (r, false); }

    void attach (juce::AudioProcessorValueTreeState& state);
    static Settings settingsFrom (juce::AudioProcessorValueTreeState& state);
    void setSettings (const Settings& s) noexcept { manual = s; }

    //==========================================================================
    /** CCB Rack : intensite 0..1 (Amount du module x Amount general). 1 = reglages tels
        quels, 0 = module neutre (en bypass). Fil quelconque, sans verrou. */
    void setIntensity (float k) noexcept { intensity.store (juce::jlimit (0.0f, 1.0f, k), std::memory_order_relaxed); }
    /** Rapproche les reglages du neutre selon l'intensite (publique pour les tests). */
    static void applyIntensity (Settings& s, float k) noexcept;

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    /** Aucune latence : le signal sec n'est pas retarde. */
    int getLatencySamples() const noexcept { return 0; }

    /** Tempo de l'hote en BPM (ignore si hors 20..999). Temps reel. */
    void setTempo (double bpm) noexcept;
    double getTempo() const noexcept { return tempoBpm.load (std::memory_order_relaxed); }
    /** Lit le tempo d'un AudioPlayHead (vide si inconnu). Temps reel. */
    static std::optional<double> tempoFrom (juce::AudioPlayHead* playHead) noexcept;

    /** Pre-delai effectif (ms) pour des reglages et un tempo. */
    static double predelayMsFor (const Settings& s, double bpm) noexcept;

    /** Reponse (dB) des filtres Focus a une frequence : pour l'ecran et les tests. */
    static float focusResponseDb (float freqHz, float lowHz, float highHz) noexcept;

    //==========================================================================
    // Mesures pour l'interface (lisibles depuis n'importe quel fil).
    float getInputLevel() const noexcept { return inputMeter.load (std::memory_order_relaxed); }
    /** Niveau du wet (lineaire, avant Mix, retombee douce). */
    float getWetLevel() const noexcept { return wetMeter.load (std::memory_order_relaxed); }
    /** 0 = libre, 1 = queue figee (avec le fondu). */
    float getFreezeAmount() const noexcept { return freezeMeter.load (std::memory_order_relaxed); }
    /** Attenuation actuelle du ducking (lineaire, 1 = aucune). */
    float getDuckGain() const noexcept { return duckMeter.load (std::memory_order_relaxed); }

private:
    using Smoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    static constexpr int subBlock = 32;

    /** Pont de frequence pour le caractere Vintage : anti-repliement (Butterworth
        d'ordre 8), interpolation d'Hermite vers 24 kHz, moteur, retour a la
        frequence de l'hote, filtre anti-image. */
    struct VintageBridge
    {
        detail::Biquad aaIn[4], aaOut[4];
        float inHist[2][4] {};
        float outRing[2][4] {};
        double step = 2.0, nextT = 0.0, lastOutT = 0.0;
        bool active = false;

        void prepare (double hostRate, double engineRate);
        void reset();
        inline void process (reverb::HallEngine& e, float inL, float inR, float& outL, float& outR) noexcept;
    };

    Settings readSettings() const noexcept;
    Settings readRawSettings() const noexcept;
    std::atomic<float> intensity { 1.0f };
    void applyTargets (const Settings& s, bool immediate) noexcept;
    void updateFocus (bool immediate) noexcept;
    inline void runEngine (int index, float inL, float inR, float& outL, float& outR) noexcept;

    struct Attached
    {
        std::atomic<float>* decay = nullptr;
        std::atomic<float>* size = nullptr;
        std::atomic<float>* predelay = nullptr;
        std::atomic<float>* predelaySync = nullptr;
        std::atomic<float>* predelayDiv = nullptr;
        std::atomic<float>* diffusion = nullptr;
        std::atomic<float>* damping = nullptr;
        std::atomic<float>* bassMult = nullptr;
        std::atomic<float>* erLevel = nullptr;
        std::atomic<float>* modDepth = nullptr;
        std::atomic<float>* modRate = nullptr;
        std::atomic<float>* focusLow = nullptr;
        std::atomic<float>* focusHigh = nullptr;
        std::atomic<float>* width = nullptr;
        std::atomic<float>* freeze = nullptr;
        std::atomic<float>* duckAmount = nullptr;
        std::atomic<float>* duckRelease = nullptr;
        std::atomic<float>* character = nullptr;
        std::atomic<float>* mix = nullptr;
        std::atomic<float>* output = nullptr;
        std::atomic<float>* bypass = nullptr;
    };

    Attached params;
    bool isAttached = false;
    Settings manual;

    double sampleRate = 44100.0;
    float fs = 44100.0f;
    std::atomic<double> tempoBpm { defaultBpm };

    // Moteurs : 0 = Modern (frequence de l'hote), 1 = Vintage (24 kHz)
    reverb::HallEngine engines[2];
    VintageBridge bridge;
    int charFrom = 0, charTo = 0;
    float charFade = 1.0f;       // 1 = fondu termine

    // Focus (12 dB/oct) : frequences lissees en echelle log
    detail::Svf focusHp, focusLp;
    float focusLowNow = 80.0f, focusHighNow = 14000.0f;
    float focusLowTarget = 80.0f, focusHighTarget = 14000.0f;

    // Anti-DC sur le wet
    float dcX[2] {}, dcY[2] {}, dcR = 0.999f;

    Smoother widthSm, mixSm, outputSm, bypassSm;

    // Ducking
    // Ducking : enveloppe rapide du sec, puis attenuation (dB) lissee avec
    // l'attaque fixe et le release regle (Duck Release)
    float duckEnv = 0.0f, duckGain = 1.0f, duckAtt = 0.0f, duckEnvRel = 0.0f, duckAmountNow = 0.0f;
    float duckRedDb = 0.0f, duckReleaseSecs = 0.4f;

    // Mesures
    float inPeak = 0.0f, wetPeak = 0.0f, meterRelease = 0.0f;
    std::atomic<float> inputMeter { 0.0f }, wetMeter { 0.0f }, freezeMeter { 0.0f }, duckMeter { 1.0f };
};

} // namespace ccb
