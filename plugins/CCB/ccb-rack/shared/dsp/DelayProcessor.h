#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "util/Randomizer.h"
#include "dsp/DspCommon.h"
#include <array>
#include <atomic>
#include <optional>
#include <vector>

namespace ccb
{

/** Brique DSP "delay a bande / vieux delay analogique" de la suite CCB.

    Ligne a retard stereo (interpolation d'Hermite, 3e ordre) jusqu'a 4 s,
    temps libre (1 ms a 2 s) ou synchronise au tempo de l'hote (1/64 a 2 mesures,
    binaire / pointe / triolet). Tout l'usure est DANS la boucle de feedback :
    chaque repetition est un peu plus sombre (ou plus fine), plus saturee,
    plus "pleurante" que la precedente.

    Contrat commun a toutes les briques CCB :
      - addParameters()   : declare ses parametres (IDs prefixes "dly_")
      - addRandomRanges() : plages musicales pour RND
      - attach()          : se branche sur l'AudioProcessorValueTreeState de l'hote
      - prepare()/reset()/process()/getLatencySamples()
    Specifique a cette brique :
      - setTempo()        : tempo de l'hote (BPM). Dans un plugin seul, le
                            processeur le lit avec tempoFrom(getPlayHead()).
                            Dans CCB Rack, le processeur parent le lit une fois
                            et le transmet a chaque brique.

    Chaine, par echantillon :
      lecture des lignes (temps glissant "Tape" ou fondu "Jump", + wow & flutter)
      -> routage selon le mode (Stereo / Ping-Pong / Mid-Side)
      -> ecriture = limiteur( souffle + sat( LP age( Tone( entree + feedback x lecture ))))
      -> sortie humide = lectures (largeur ou M/S Focus), ducking
      -> sortie = (sec, humide) melanges par Mix, puis Output, bypass sans clic.
    Aucune latence ajoutee.
*/
class DelayProcessor
{
public:
    //==========================================================================
    // Identifiants des parametres : STABLES A VIE, ne jamais les renommer.
    struct IDs
    {
        static constexpr const char* time          = "dly_time";
        static constexpr const char* sync          = "dly_sync";
        static constexpr const char* division      = "dly_div";
        static constexpr const char* feedback      = "dly_feedback";
        static constexpr const char* tone          = "dly_tone";
        static constexpr const char* age           = "dly_age";
        static constexpr const char* width         = "dly_width";
        static constexpr const char* msFocus       = "dly_msFocus";
        static constexpr const char* mode          = "dly_mode";
        static constexpr const char* mix           = "dly_mix";
        static constexpr const char* offset        = "dly_offset";
        static constexpr const char* duck          = "dly_duck";
        static constexpr const char* timeChange    = "dly_timeChange";
        static constexpr const char* pingPongStart = "dly_pingPongStart";
        static constexpr const char* output        = "dly_output";
        static constexpr const char* bypass        = "dly_bypass";
    };

    enum class Mode { stereo = 0, pingPong = 1, midSide = 2 };
    enum class TimeChange { tape = 0, jump = 1 };

    /** Bornes utiles a l'interface et aux tests. */
    static constexpr float minTimeMs = 1.0f, maxFreeTimeMs = 2000.0f;
    static constexpr float maxDelaySeconds = 4.0f;
    static constexpr float maxFeedback = 1.1f;
    static constexpr double defaultBpm = 120.0;

    //==========================================================================
    // Divisions de tempo, rangees de la plus courte a la plus longue
    // (le potard et la poignee de l'ecran les parcourent dans l'ordre).
    struct Division
    {
        const char* name;   // "1/8 D"
        double quarters;    // duree en noires
    };
    static constexpr int numDivisions = 24;
    static const std::array<Division, numDivisions>& divisions() noexcept;
    static int defaultDivision() noexcept;              // 1/8 D
    static double divisionMs (int index, double bpm) noexcept;
    /** Division la plus proche (en echelle logarithmique) d'un temps en ms. */
    static int nearestDivision (double ms, double bpm) noexcept;

    /** Reglages "en clair". Utilises par les tests (sans hote) et remplis
        depuis les parametres de l'hote quand la brique est attachee. */
    struct Settings
    {
        float timeMs        = 375.0f;  // mode libre, 1..2000
        bool  sync          = true;
        int   division      = 12;      // 1/8 D (voir divisions())
        float feedback      = 0.35f;   // 0..1.1
        float tone          = 0.0f;    // -1 (sombre) .. +1 (fin)
        float age           = 0.25f;   // 0..1
        float width         = 1.0f;    // 0..1.5 (Stereo, Ping-Pong)
        float msFocus       = 0.0f;    // -1 (Mid seul) .. +1 (Side seul)
        Mode  mode          = Mode::stereo;
        float mix           = 0.25f;   // 0..1
        float offset        = 0.0f;    // -0.5..+0.5
        float duck          = 0.0f;    // 0..1
        TimeChange timeChange = TimeChange::tape;
        int   pingPongStart = 0;       // 0 = gauche, 1 = droite
        float outputDb      = 0.0f;
        bool  bypass        = false;
    };

    DelayProcessor();

    //==========================================================================
    /** Ajoute les parametres de la brique au layout de l'hote. */
    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);

    /** Plages "musicales" pour le bouton RND. Output et Bypass ne sont jamais
        tires au sort, ni Sync. syncMode = true : seule la division (musicale)
        est tiree ; false : seul le temps en ms. */
    static void addRandomRanges (Randomizer& r, bool syncMode);
    static void addRandomRanges (Randomizer& r) { addRandomRanges (r, true); }

    /** Recupere les pointeurs vers les valeurs des parametres de l'hote. */
    void attach (juce::AudioProcessorValueTreeState& state);

    /** Reglages "en clair" lus dans un APVTS (pour l'interface : fil de message). */
    static Settings settingsFrom (juce::AudioProcessorValueTreeState& state);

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

    /** Aucune latence : le signal sec n'est pas retarde. */
    int getLatencySamples() const noexcept { return 0; }

    /** Tempo de l'hote en BPM (ignore si hors 20..999). Temps reel. */
    void setTempo (double bpm) noexcept;
    double getTempo() const noexcept { return tempoBpm.load (std::memory_order_relaxed); }
    /** Lit le tempo d'un AudioPlayHead (vide si inconnu). Temps reel. */
    static std::optional<double> tempoFrom (juce::AudioPlayHead* playHead) noexcept;

    /** Temps de base (ms) correspondant a des reglages et un tempo, borne a 1 ms..4 s. */
    static double baseTimeMs (const Settings& s, double bpm) noexcept;

    //==========================================================================
    // Mesures pour l'interface (lisibles depuis n'importe quel fil).
    /** Niveau crete du signal d'entree (lineaire, retombee douce). */
    float getInputLevel() const noexcept { return inputMeter.load (std::memory_order_relaxed); }
    /** Niveau crete des repetitions (sortie humide, lineaire). */
    float getEchoLevel() const noexcept { return echoMeter.load (std::memory_order_relaxed); }
    /** Temps de retard reellement joue (ms), glissement compris. */
    float getCurrentDelayMs() const noexcept { return currentDelayMs.load (std::memory_order_relaxed); }

    //==========================================================================
    // Modele des repetitions pour l'ecran (fonction pure, testable).
    enum class EchoSide { both = 0, left, right, mid, side };
    struct Echo
    {
        float timeMs = 0.0f;
        float level  = 0.0f;   // lineaire, 1 = niveau de l'entree
        EchoSide side = EchoSide::both;
        int index = 1;         // 1 = premiere repetition
    };
    /** Gain moyen d'un passage dans la boucle (filtres Tone + Age), sur un spectre de synthe. */
    static float loopPassGain (float tone, float age) noexcept;
    /** Remplit `out` avec les repetitions jusqu'a maxTimeMs (au plus out.size()).
        Renvoie le nombre de repetitions. */
    static int computeEchoes (const Settings& s, double bpm, float maxTimeMs, std::vector<Echo>& out);

private:
    using Smoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    static constexpr int subBlock = 32;
    static constexpr int numModes = 3;

    /** Temps de retard d'une tete de lecture : glissement (Tape) ou fondu (Jump). */
    struct Head
    {
        double current = 0.0, next = 0.0;   // en echantillons
        float fade = 0.0f;
        bool fading = false;
    };

    /** Etat des filtres de boucle d'un mode (2 canaux). */
    struct Chain
    {
        detail::Svf hp, lp;
        float ageLp[2] {};
        void reset() noexcept { hp.reset(); lp.reset(); ageLp[0] = ageLp[1] = 0.0f; }
    };

    Settings readSettings() const noexcept;
    Settings readRawSettings() const noexcept;
    std::atomic<float> intensity { 1.0f };
    void updateBlockTargets (const Settings& s, bool immediate) noexcept;
    void updateFilters() noexcept;
    void advanceHead (Head& h, double target, float glideK, float maxRate, bool jump) noexcept;
    inline float readLine (const float* line, double delaySamples) const noexcept;
    inline float readHead (const float* line, const Head& h, float mod) const noexcept;
    inline float loopProcess (Chain& c, int ch, float x) noexcept;
    void processMode (int mode, float a1, float b1, float a2, float b2, float inL, float inR,
                      float& wL, float& wR, float& outL, float& outR) noexcept;

    struct Attached
    {
        std::atomic<float>* time = nullptr;
        std::atomic<float>* sync = nullptr;
        std::atomic<float>* division = nullptr;
        std::atomic<float>* feedback = nullptr;
        std::atomic<float>* tone = nullptr;
        std::atomic<float>* age = nullptr;
        std::atomic<float>* width = nullptr;
        std::atomic<float>* msFocus = nullptr;
        std::atomic<float>* mode = nullptr;
        std::atomic<float>* mix = nullptr;
        std::atomic<float>* offset = nullptr;
        std::atomic<float>* duck = nullptr;
        std::atomic<float>* timeChange = nullptr;
        std::atomic<float>* pingPongStart = nullptr;
        std::atomic<float>* output = nullptr;
        std::atomic<float>* bypass = nullptr;
    };

    Attached params;
    bool isAttached = false;
    Settings manual;

    double sampleRate = 44100.0;
    float fs = 44100.0f;
    std::atomic<double> tempoBpm { defaultBpm };

    // Lignes a retard (stockent toujours un signal gauche / droite)
    std::vector<float> lineL, lineR;
    int lineMask = 0, writePos = 0;
    double minDelaySamples = 4.0, maxDelaySamples = 1000.0;
    Head head1, head2;          // tete 1 = temps de base, tete 2 = temps decale (Offset)
    TimeChange timeChange = TimeChange::tape;

    // Modes et fondu entre modes
    Chain chains[numModes];
    int modeFrom = 0, modeTo = 0;
    float modeFade = 1.0f;      // 1 = termine

    // Wow & flutter
    double wowPhase = 0.0, flutterPhase = 0.0, flutterPhase2 = 0.0;
    float wowRate = 0.8f, wowDrift = 0.0f, wowDriftTarget = 0.0f;
    detail::Noise rng;
    detail::Noise hissRng;
    detail::Svf hissHp;
    // Le souffle suit le son (chaine Droz) : il s'eteint avec les echos au lieu de tourner sans fin.
    float hissEnv = 0.0f, hissRelease = 0.0f;

    // Parametres lisses
    Smoother feedbackSm, toneSm, ageSm, widthSm, focusSm, mixSm, outputSm, bypassSm, duckSm, panSm;
    float ageLpCoef = 1.0f;     // filtre "Age" (1 = transparent)
    double loopGroupDelay = 0.0; // retard de groupe des filtres de boucle (ech.), compense a la lecture
    float satCeiling = 4.0f, satEven = 0.0f, hissGain = 0.0f, wowDepth = 0.0f, flutterDepth = 0.0f;

    // Ducking
    float duckEnv = 0.0f, duckGain = 1.0f, duckAtt = 0.0f, duckRel = 0.0f;

    // Mesures
    float inPeak = 0.0f, echoPeak = 0.0f, meterRelease = 0.0f;
    std::atomic<float> inputMeter { 0.0f }, echoMeter { 0.0f }, currentDelayMs { 0.0f };
};

} // namespace ccb
