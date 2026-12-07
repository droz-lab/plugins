#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "util/Randomizer.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

namespace ccb
{

/** Brique DSP "bitcrusher vivant" de la suite CCB.

    De la legere patine numerique (vieux sampler, vieux convertisseur) a la
    destruction lo-fi totale. Aucune dependance a l'interface graphique :
    utilisee telle quelle dans CCB Crush, dans les tests et plus tard dans CCB Rack.

    Contrat commun a toutes les briques CCB :
      - addParameters()  : declare ses parametres (IDs prefixes "crush_")
      - addRandomRanges(): plages musicales pour RND
      - attach()         : se branche sur l'AudioProcessorValueTreeState de l'hote
      - prepare()/reset()/process()/getLatencySamples()

    Chaine (par canal) :
      entree -> Drive (gain + soft-clip, plus chaud en mode Sampler)
             -> anti-repliement (passe-bas 4 poles a la nouvelle Nyquist, dose par Alias)
             -> echantillonneur-bloqueur a accumulateur de phase fractionnaire (Rate continu)
                + Jitter d'horloge, decalage L/R (Spread)
             -> quantification continue (Bits fractionnaires) Linear / mu-law,
                Dither TPDF optionnel, instabilite (Jitter)
             -> reconstruction (passe-bas 4 poles, resonant en mode Sampler, dose par Alias)
             -> Gate doux -> compensation automatique de niveau
      sortie = (dry x (1 - Mix) + crush x Mix) x Output, bypass sans clic.
    Wander fait deriver lentement le point Bits / Rate autour du reglage.
    Aucune latence (filtres IIR, pas d'anticipation).

    Le resultat pour un reglage donne (Hz, bits) est le meme de 44,1 a 192 kHz :
    frequences, lissages et derives sont exprimes en Hz et en secondes. */
class CrushProcessor
{
public:
    //==========================================================================
    // Identifiants des parametres : STABLES A VIE, ne jamais les renommer.
    struct IDs
    {
        static constexpr const char* bits   = "crush_bits";
        static constexpr const char* rate   = "crush_rate";
        static constexpr const char* drive  = "crush_drive";
        static constexpr const char* alias  = "crush_alias";
        static constexpr const char* jitter = "crush_jitter";
        static constexpr const char* wander = "crush_wander";
        static constexpr const char* mode   = "crush_mode";
        static constexpr const char* mix    = "crush_mix";
        static constexpr const char* spread = "crush_spread";
        static constexpr const char* dither = "crush_dither";
        static constexpr const char* gate   = "crush_gate";
        static constexpr const char* output = "crush_output";
        static constexpr const char* bypass = "crush_bypass";
    };

    enum class Mode { linear = 0, muLaw, sampler };

    /** Bornes utiles a l'interface et aux tests. */
    static constexpr float minBits = 1.0f, maxBits = 24.0f;
    /** Rate : 200 Hz .. 192 kHz (en pratique borne a la frequence de l'hote :
        a la frequence de l'hote, plus aucune reduction de rate). */
    static constexpr float minRateHz = 200.0f, maxRateHz = 192000.0f;
    static constexpr float maxDriveDb = 24.0f;
    static constexpr float minOutputDb = -24.0f, maxOutputDb = 12.0f;

    /** Reglages "en clair". Utilises par les tests (sans hote) et remplis
        depuis les parametres de l'hote quand la brique est attachee. */
    struct Settings
    {
        float bits     = 12.0f;      // 1..24 (continu)
        float rateHz   = 22000.0f;   // 200..192000 (borne a la frequence de l'hote)
        float driveDb  = 0.0f;       // 0..24
        float alias    = 0.5f;       // 0..1
        float jitter   = 0.0f;       // 0..1
        float wander   = 0.0f;       // 0..1
        Mode  mode     = Mode::linear;
        float mix      = 1.0f;       // 0..1
        float spread   = 0.0f;       // 0..1
        bool  dither   = false;
        float gate     = 0.0f;       // 0..1
        float outputDb = 0.0f;
        bool  bypass   = false;

        /** Etage de sortie automatique (compensation de niveau + anti-DC). Toujours
            actif dans le plugin ; les tests peuvent le couper pour mesurer le crush brut. */
        bool  levelCompensation = true;
    };

    CrushProcessor();

    //==========================================================================
    /** Ajoute les parametres de la brique au layout de l'hote. */
    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);

    /** Plages "musicales" pour le bouton RND : Bits 6..14, Rate 4..22 kHz
        (jusqu'a 2 bits et 500 Hz quand Amount est eleve). Output, Bypass et
        Gate ne sont jamais tires au sort. */
    static void addRandomRanges (Randomizer& r);

    /** Recupere les pointeurs vers les valeurs des parametres de l'hote. */
    void attach (juce::AudioProcessorValueTreeState& state);

    /** Fixe les reglages directement (tests, ou hote sans APVTS). */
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

    /** Aucune latence : filtres IIR, pas d'anticipation. */
    int getLatencySamples() const noexcept { return 0; }

    //==========================================================================
    // Pour l'interface (lisible depuis n'importe quel fil, sans verrou).

    /** Position effective du point Bits / Rate apres Wander. */
    float getEffectiveBits() const noexcept   { return effBits.load (std::memory_order_relaxed); }
    float getEffectiveRateHz() const noexcept { return effRate.load (std::memory_order_relaxed); }
    /** Frequence d'echantillonnage de l'hote (0 avant prepare). */
    float getHostRate() const noexcept        { return hostRate.load (std::memory_order_relaxed); }

    /** Court extrait du signal (mono L+R) pour l'oscilloscope : entree et sortie.
        FIFO sans verrou, un seul lecteur (le fil de l'interface).
        Renvoie le nombre d'echantillons copies (au plus maxSamples). */
    int readScope (float* in, float* out, int maxSamples) noexcept;
    static constexpr int scopeCapacity = 1 << 15;

    //==========================================================================
    // Fonctions pures, exposees pour les tests et l'interface.

    /** Quantification lineaire continue ("mid-rise") : 2^bits niveaux, symetriques
        (1 bit = signe). Le silence numerique reste exactement nul. */
    static float quantizeLinear (float x, float bits, float dither = 0.0f, float offset = 0.0f) noexcept;
    /** Quantification mu-law (mu = 255) : pas fins pres de zero, grossiers en crete. */
    static float quantizeMuLaw (float x, float bits, float dither = 0.0f, float offset = 0.0f) noexcept;
    /** Soft-clip doux : lineaire jusqu'a 0,7, plafond a 1. */
    static float softClip (float x) noexcept;

private:
    using Smoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    static constexpr int subBlock = 32;

    /** Filtre a variables d'etat (TPT) : stable meme module a chaque bloc. */
    struct Svf
    {
        float ic1 = 0.0f, ic2 = 0.0f;
        void reset() noexcept { ic1 = ic2 = 0.0f; }
        inline float lowPass (float x, float g, float k) noexcept
        {
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + g * a1 * v3;
            const float v2 = ic2 + g * v1;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            return v2;
        }
    };

    /** Generateur aleatoire temps reel (xorshift32). */
    struct Rng
    {
        uint32_t s = 0x9E3779B9u;
        void seed (uint32_t v) noexcept { s = v != 0 ? v : 0x9E3779B9u; }
        inline uint32_t next() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
        inline float uni() noexcept { return (float) (next() >> 8) * (1.0f / 16777216.0f); }   // [0, 1)
        inline float bi() noexcept  { return uni() * 2.0f - 1.0f; }                             // [-1, 1)
    };

    /** Bruit lisse (derive lente) : cibles aleatoires reliees en douceur. */
    struct Drift
    {
        Rng rng;
        float from = 0.0f, to = 0.0f, t = 1.0f;
        float value = 0.0f;
        void reset (uint32_t seed) noexcept { rng.seed (seed); from = to = value = 0.0f; t = 1.0f; }
        /** Avance de dt secondes ; periode moyenne en secondes. Renvoie [-1, 1]. */
        float advance (float dt, float period) noexcept;
    };

    struct Channel
    {
        Svf aa[2], rec[2];
        double phase = 1.0;          // accumulateur fractionnaire de l'horloge
        double threshold = 1.0;      // fin de la periode en cours (Jitter)
        float held = 0.0f;           // echantillon bloque (deja quantifie)
        Rng rng, commonRng;
        float gateEnv = 0.0f, gateGain = 1.0f;
        float dc = 0.0f, dc1 = 0.0f;             // composante continue ajoutee par le crush
    };

    Settings readSettings() const noexcept;
    Settings readRawSettings() const noexcept;
    std::atomic<float> intensity { 1.0f };
    void setTargets (const Settings& s, bool immediate) noexcept;
    void processChunk (float* L, float* R, int n) noexcept;
    void pushScope (const float* inL, const float* inR, const float* outL, const float* outR, int n) noexcept;

    struct Attached
    {
        std::atomic<float>* bits = nullptr;
        std::atomic<float>* rate = nullptr;
        std::atomic<float>* drive = nullptr;
        std::atomic<float>* alias = nullptr;
        std::atomic<float>* jitter = nullptr;
        std::atomic<float>* wander = nullptr;
        std::atomic<float>* mode = nullptr;
        std::atomic<float>* mix = nullptr;
        std::atomic<float>* spread = nullptr;
        std::atomic<float>* dither = nullptr;
        std::atomic<float>* gate = nullptr;
        std::atomic<float>* output = nullptr;
        std::atomic<float>* bypass = nullptr;
    };

    Attached params;
    bool isAttached = false;
    Settings manual;
    Settings current;

    double sampleRate = 44100.0;
    float fs = 44100.0f;

    Smoother bitsSm, logRateSm, driveSm, aliasSm, jitterSm, wanderSm, mixSm, spreadSm,
             ditherSm, gateSm, outputSm, bypassSm, muSm, samplerSm;

    Channel ch[2];
    Drift wanderBits, wanderRate, clockDrift, quantDrift;
    float lastEffBits = 12.0f, lastEffRate = 22000.0f;

    // Compensation automatique de niveau
    float msDry = 0.0f, msWet = 0.0f, autoGain = 1.0f;

    // Tampons de travail (taille fixe : aucune allocation dans process)
    float dryL[subBlock] {}, dryR[subBlock] {};

    // Oscilloscope : FIFO sans verrou (un ecrivain : fil audio, un lecteur : interface)
    juce::AbstractFifo scopeFifo { scopeCapacity };
    // Alloues une fois dans le constructeur (sur le tas : l'objet reste petit,
    // meme cree sur la pile, ce qui compte sous Windows ou la pile fait 1 Mo).
    std::vector<float> scopeIn, scopeOut;

    std::atomic<float> effBits { 12.0f }, effRate { 22000.0f }, hostRate { 0.0f };
};

} // namespace ccb
