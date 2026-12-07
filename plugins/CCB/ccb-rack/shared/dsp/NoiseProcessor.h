#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "util/Randomizer.h"
#include "dsp/noise/NoiseGenerators.h"
#include <array>
#include <atomic>
#include <memory>

namespace ccb
{

/** Brique DSP "couche de bruit organique" de la suite CCB.

    Deux slots de bruit (A et B) proceduraux, sculptes (HP / LP / largeur),
    dont le niveau et la brillance suivent (ou fuient) l'enveloppe du signal
    d'entree. Aucune dependance a l'interface graphique : utilisee telle quelle
    dans CCB Noise, dans les tests, et plus tard dans CCB Rack.

    Contrat commun a toutes les briques CCB :
      - addParameters()  : declare ses parametres (IDs prefixes "noise_")
      - addRandomRanges(): plages musicales pour RND
      - attach()         : se branche sur l'AudioProcessorValueTreeState de l'hote
      - prepare()/reset()/process()/getLatencySamples()
    Specifique a cette brique :
      - setTransport()   : etat de lecture de l'hote (lecture / arret). Dans un
                           plugin seul, le processeur le lit avec transportFrom().
                           Dans CCB Rack, le processeur parent le lit une fois
                           et le transmet a chaque brique qui en a besoin.

    Chaine : entree -> [detection : HPF -> redressement -> sensibilite ->
    attaque / relachement -> seuil] -> enveloppe 0..1
             slots A, B : generateur -> HP -> LP (+ Env -> Tone) -> largeur ->
             niveau x gain d'enveloppe -> somme -> anti-DC -> fondu transport
    sortie = (dry x Dry + bruit x Mix) x Output, bypass sans clic. Aucune latence.
*/
class NoiseProcessor
{
public:
    using NoiseType = noise::NoiseType;
    static constexpr int numSlots = 2;
    static constexpr int numTypes = (int) NoiseType::count;

    //==========================================================================
    // Identifiants des parametres : STABLES A VIE, ne jamais les renommer.
    struct SlotIDs
    {
        const char* on;
        const char* type;
        const char* level;
        const char* texture;
        const char* age;
        const char* hp;
        const char* lp;
        const char* width;
        const char* envFollow;
    };

    struct IDs
    {
        static constexpr SlotIDs a { "noise_aOn", "noise_aType", "noise_aLevel", "noise_aTexture", "noise_aAge",
                                     "noise_aHp", "noise_aLp", "noise_aWidth", "noise_aEnvFollow" };
        static constexpr SlotIDs b { "noise_bOn", "noise_bType", "noise_bLevel", "noise_bTexture", "noise_bAge",
                                     "noise_bHp", "noise_bLp", "noise_bWidth", "noise_bEnvFollow" };
        static constexpr const char* humFreq          = "noise_humFreq";
        static constexpr const char* detectSource     = "noise_detectSource";
        static constexpr const char* detectHpf        = "noise_detectHpf";
        static constexpr const char* attack           = "noise_attack";
        static constexpr const char* release          = "noise_release";
        static constexpr const char* sensitivity      = "noise_sensitivity";
        static constexpr const char* threshold        = "noise_threshold";
        static constexpr const char* envAmount        = "noise_envAmount";
        static constexpr const char* floor            = "noise_floor";
        static constexpr const char* envToTone        = "noise_envToTone";
        static constexpr const char* mix              = "noise_mix";
        static constexpr const char* dry              = "noise_dry";
        static constexpr const char* noiseOnly        = "noise_noiseOnly";
        static constexpr const char* stopWithTransport= "noise_stopWithTransport";
        static constexpr const char* output           = "noise_output";
        static constexpr const char* bypass           = "noise_bypass";
    };

    static const SlotIDs& slotIDs (int slot) noexcept { return slot == 0 ? IDs::a : IDs::b; }

    /** Bornes utiles a l'interface et aux tests. */
    static constexpr float levelMinDb = -60.0f;   // -60 = -inf (coupe)
    static constexpr float floorMinDb = -60.0f;   // -60 = -inf (le bruit peut disparaitre)
    static constexpr float thresholdMinDb = -72.0f, thresholdMaxDb = 0.0f;
    /** Plage (dB) au-dessus du seuil pour que l'enveloppe passe de 0 a 1. */
    static constexpr float envRangeDb = 30.0f;

    enum class Transport { unknown = 0, playing, stopped };
    enum class DetectSource { sum = 0, max = 1 };

    struct SlotSettings
    {
        bool  on        = true;
        NoiseType type  = NoiseType::vinyl;
        float levelDb   = -30.0f;   // -60 (= -inf) .. 0
        float texture   = 0.5f;     // 0..1
        float age       = 0.3f;     // 0..1
        float hpHz      = 20.0f;    // 20..2000
        float lpHz      = 20000.0f; // 1000..20000
        float width     = 0.8f;     // 0..1
        bool  envFollow = true;
    };

    /** Reglages "en clair". Utilises par les tests (sans hote) et remplis
        depuis les parametres de l'hote quand la brique est attachee. */
    struct Settings
    {
        SlotSettings slot[numSlots] { SlotSettings {},
                                      SlotSettings { false, NoiseType::tapeHiss, -30.0f, 0.5f, 0.3f, 20.0f, 20000.0f, 0.8f, true } };
        float humHz          = 50.0f;
        DetectSource detect  = DetectSource::sum;
        float detectHpfHz    = 80.0f;
        float attackMs       = 2.0f;
        float releaseMs      = 80.0f;
        float sensitivityDb  = 0.0f;
        float thresholdDb    = -48.0f;
        float envAmount      = 0.5f;     // -1..+1
        float floorDb        = -60.0f;   // -60 (= -inf) .. 0
        float envToTone      = 0.0f;     // -1..+1
        float mix            = 1.0f;     // 0..1
        float dry            = 1.0f;     // 0..1
        bool  noiseOnly      = false;
        bool  stopWithTransport = true;
        float outputDb       = 0.0f;
        bool  bypass         = false;
    };

    NoiseProcessor();
    ~NoiseProcessor();

    //==========================================================================
    /** Ajoute les parametres de la brique au layout de l'hote. */
    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);

    /** Plages "musicales" pour le bouton RND. Output, Dry, Bypass, Noise Only
        et Stop with transport ne sont jamais tires au sort. */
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

    /** Aucune latence : le bruit est ajoute sans retarder le signal. */
    int getLatencySamples() const noexcept { return 0; }

    /** Etat de lecture de l'hote. Peut etre appele a chaque bloc depuis le fil audio. */
    void setTransport (Transport t) noexcept { transport = t; }
    /** Porte de silence (chaine Droz, CCB Rack seulement) : sans aucun son en entree, le bruit s'eteint.
        Coupee par defaut : le module seul garde son comportement (Env Amount -100 % remplit les silences). */
    void setSilenceGate (bool on) noexcept { silenceGateOn = on; }
    /** Lit l'etat de lecture d'un AudioPlayHead (nullptr ou inconnu = Transport::unknown,
        traite comme "en lecture" pour ne jamais couper le bruit a tort). Temps reel. */
    static Transport transportFrom (juce::AudioPlayHead* playHead) noexcept;

    //==========================================================================
    // Mesures pour l'interface (lisibles depuis n'importe quel fil).
    /** Enveloppe du signal d'entree apres detection et sensibilite, en dBFS. */
    float getInputEnvelopeDb() const noexcept { return inputEnvDb.load (std::memory_order_relaxed); }
    /** Enveloppe normalisee 0..1 (0 = sous le seuil). */
    float getEnvelope() const noexcept { return envNorm.load (std::memory_order_relaxed); }
    /** Gain applique par l'enveloppe aux slots qui la suivent (0..1). */
    float getEnvelopeGain() const noexcept { return envGainMeter.load (std::memory_order_relaxed); }
    /** Niveau de la couche de bruit resultante (avant Mix), en dBFS. */
    float getNoiseLevelDb() const noexcept { return noiseDb.load (std::memory_order_relaxed); }
    /** Activite d'un slot (0..1), pour animer son icone. */
    float getSlotActivity (int slot) const noexcept { return slotActivity[(size_t) juce::jlimit (0, 1, slot)].load (std::memory_order_relaxed); }
    /** Vrai si le transport coupe actuellement le bruit. */
    bool isMutedByTransport() const noexcept { return transportMuted.load (std::memory_order_relaxed); }

private:
    using Smoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    static constexpr int subBlock = 32;

    struct Slot
    {
        std::array<std::unique_ptr<noise::NoiseGenerator>, numTypes> gens;
        int activeType = 0, prevType = -1;
        float xfade = 1.0f;                     // 0 -> 1 pendant un changement de type
        noise::Svf hp[2], lp[2];
        Smoother onSm, levelSm, textureSm, ageSm, hpSm, lpSm, widthSm;
        bool envFollow = true;
        float activity = 0.0f;
    };

    Settings readSettings() const noexcept;
    Settings readRawSettings() const noexcept;
    std::atomic<float> intensity { 1.0f };
    void setTargets (const Settings& s, bool immediate) noexcept;
    void processChunk (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept;
    void renderSlot (Slot& slot, int index, int n, float lpMul) noexcept;
    void renderGenerator (Slot& slot, int type, float* l, float* r, int n, const noise::GenParams& gp, float width) noexcept;
    float envelopeGainFor (float env) const noexcept;

    struct Attached
    {
        struct SlotParams
        {
            std::atomic<float>* on = nullptr;
            std::atomic<float>* type = nullptr;
            std::atomic<float>* level = nullptr;
            std::atomic<float>* texture = nullptr;
            std::atomic<float>* age = nullptr;
            std::atomic<float>* hp = nullptr;
            std::atomic<float>* lp = nullptr;
            std::atomic<float>* width = nullptr;
            std::atomic<float>* envFollow = nullptr;
        } slot[numSlots];
        std::atomic<float>* humFreq = nullptr;
        std::atomic<float>* detectSource = nullptr;
        std::atomic<float>* detectHpf = nullptr;
        std::atomic<float>* attack = nullptr;
        std::atomic<float>* release = nullptr;
        std::atomic<float>* sensitivity = nullptr;
        std::atomic<float>* threshold = nullptr;
        std::atomic<float>* envAmount = nullptr;
        std::atomic<float>* floor = nullptr;
        std::atomic<float>* envToTone = nullptr;
        std::atomic<float>* mix = nullptr;
        std::atomic<float>* dry = nullptr;
        std::atomic<float>* noiseOnly = nullptr;
        std::atomic<float>* stopWithTransport = nullptr;
        std::atomic<float>* output = nullptr;
        std::atomic<float>* bypass = nullptr;
    };

    Attached params;
    bool isAttached = false;
    Settings manual;
    Settings current;

    double sampleRate = 44100.0;
    float fs = 44100.0f;
    Transport transport = Transport::unknown;

    Slot slots[numSlots];

    // Suiveur d'enveloppe
    noise::Svf detectHp[2];
    float cachedDetectHpf = -1.0f;
    float peak = 0.0f;                // crete rapide (amplitude lineaire)
    float peakRelease = 0.0f;
    int peakHoldSamples = 1, peakHoldCount = 0;
    float envSmooth = 0.0f;           // enveloppe normalisee lissee (attack / release)
    float attackSeconds = 0.002f, releaseSeconds = 0.08f;
    float lastEnvNorm = 0.0f, lastEnvGain = 1.0f;
    Smoother sensitivitySm, thresholdSm, envAmountSm, floorSm, envToToneSm;

    // Sortie
    Smoother mixSm, drySm, noiseOnlySm, outputSm, bypassSm;
    float transportGain = 1.0f;
    // Porte de silence (chaine Droz) : sans aucun son en entree, le bruit s'eteint en douceur.
    bool silenceGateOn = false;
    float silenceGain = 1.0f;
    int silentSamples = 0;
    noise::Svf dcBlock[2];
    float noiseMeter = 0.0f;

    // Tampons de travail (taille fixe : aucune allocation)
    float busL[subBlock] {}, busR[subBlock] {}, envGain[subBlock] {};
    float tmpL[subBlock] {}, tmpR[subBlock] {}, genL[subBlock] {}, genR[subBlock] {};

    std::atomic<float> inputEnvDb { -100.0f }, envNorm { 0.0f }, envGainMeter { 1.0f }, noiseDb { -100.0f };
    std::array<std::atomic<float>, numSlots> slotActivity {};
    std::atomic<bool> transportMuted { false };
};

} // namespace ccb
