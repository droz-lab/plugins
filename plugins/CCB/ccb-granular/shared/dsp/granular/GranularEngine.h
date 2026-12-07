#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "GranularParams.h"
#include "GranularSample.h"
#include "GranularTonal.h"
#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace ccb::granular
{

/** Moteur de CCB Granular : trois lanes de samples, des nuages de grains par
    voix, une enveloppe AHDSR courbe par voix.

    - Une note = une voix. Chaque voix fait tourner un nuage de grains dans
      chaque lane dont "Key" est actif (la note transpose les grains).
    - Les lanes dont "Key" est coupe jouent a hauteur fixe dans UN SEUL nuage
      partage, tant qu'au moins une touche est tenue (une enveloppe a part,
      attaque a la premiere touche, release a la derniere).
    - La tete de lecture de chaque lane = Position + defilement du Scan.
      Elle est commune a toutes les voix (c'est celle qu'on voit et qu'on attrape).

    Aucune allocation ni verrou dans process(). */
class GranularEngine
{
public:
    static constexpr int maxGrainsPerCloud = 128;
    /** Plafond global (toutes lanes et voix) : protege le processeur. */
    static constexpr int maxActiveGrains = 1536;

    struct Lane
    {
        bool  key = true, mute = false, solo = false, cloud = true, quant = false, freeze = false;
        int   tuneSt = 0, tuneCt = 0, pitch = 0, window = 0;
        float volumeDb = -3.0f, pan = 0.0f;
        float position = 0.25f;   // 0..1
        float scan = 0.0f;        // -1..+1 (reglage brut)
        float spray = 0.0f;       // 0..1
        float sizeMs = 120.0f, density = 15.0f;
        float shape = 0.5f;       // 0..1 (0.5 = fenetre symetrique)
        float randomCt = 0.0f;
        float octave = 0.0f;      // -1..+1
        float reverse = 0.0f, spread = 0.4f;   // 0..1

        // v2
        bool  sync = false;
        int   sizeDiv = 3, densDiv = 3;          // index dans divisions()
        float zoneStart = 0.0f, zoneEnd = 1.0f;  // 0..1
        float colorDose = 0.0f, colorInt = 0.5f; // 0..1
        std::array<bool, 4> colors { true, false, false, true };   // Tape, Crush, Drive, Filter

        // v3
        bool  warp = false;
        float bpm = 120.0f;                      // tempo d'origine du sample

        // Filtre de lane (coupe-bas / coupe-haut, 24 dB/oct, sans resonance)
        float lowCut = 20.0f, highCut = 20000.0f;

        // Separation tonal / transitoires (-1..+1) et volume du sample
        float tonal = 0.0f, trimDb = 0.0f;
    };

    struct Envelope
    {
        float attackMs = 0.0f, holdMs = 0.0f, decayMs = 450.0f, sustain = 1.0f, releaseMs = 1200.0f;
        float curveA = -0.3f, curveD = 0.5f, curveR = 0.5f;
    };

    struct Settings
    {
        std::array<Lane, numLanes> lanes {};
        Envelope env;
        PlayMode mode = PlayMode::poly;
        int voices = 8;
        float glideMs = 0.0f;
        int scaleRoot = 0, scaleMask = 0xfff;
    };

    /** Evenement d'affichage : un grain vient de naitre. */
    struct GrainEvent
    {
        float position;   // 0..1 dans le sample
        float duration;   // secondes
        float speed;      // deplacement par seconde, en fraction du sample (signe = sens)
        float amp;        // 0..1
        float pan;        // -1..+1
        juce::int8 lane;
        juce::int8 octave;   // -1, 0, +1
        juce::int8 colour;   // -1 = aucun, sinon GrainColour
    };

    /** Tempo et position de l'hote (a donner avant process). */
    void setTransport (double bpm, double ppq, bool playing) noexcept
    {
        hostBpm = bpm > 1.0 ? bpm : 120.0; hostPpq = ppq; hostPlaying = playing;
        lastHostBpm.store (hostBpm, std::memory_order_relaxed);
    }
    double getHostBpm() const noexcept { return lastHostBpm.load (std::memory_order_relaxed); }

    GranularEngine();

    void attach (juce::AudioProcessorValueTreeState& state);
    void setSettings (const Settings& s) noexcept { manual = s; }

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();

    /** Remplace le contenu de buffer par le son des voix (MIDI du bloc). */
    void process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi) noexcept;

    SampleBank& getBank() noexcept { return bank; }
    const SampleBank& getBank() const noexcept { return bank; }

    //==========================================================================
    // Interface graphique (lectures atomiques, sans verrou)

    /** Tete de lecture affichee (0..1). */
    float getPlayhead (int lane) const noexcept { return playhead[(size_t) lane].load (std::memory_order_relaxed); }
    /** Decalage du Scan (tete = Position + decalage). */
    float getScanOffset (int lane) const noexcept { return (float) scanOffsetShared[(size_t) lane].load (std::memory_order_relaxed); }
    /** Pendant qu'on tient la tete a la souris : le Scan est suspendu. */
    void setPlayheadHeld (int lane, bool held) noexcept { playheadHeld[(size_t) lane].store (held); }
    int getActiveVoices() const noexcept { return activeVoices.load (std::memory_order_relaxed); }
    /** Lit les grains nes depuis le dernier appel (fil de l'interface). */
    int popGrainEvents (GrainEvent* dest, int maxEvents) noexcept;

    /** Duree de la queue (release) pour l'hote. */
    double getTailSeconds() const noexcept { return tailSeconds.load(); }

    /** Fenetre de grain (t et forme 0..1) : utilisee aussi par l'affichage. */
    static float windowValue (int window, float t, float shape) noexcept;

private:
    //==========================================================================
    class Env
    {
    public:
        enum class Stage { idle, attack, hold, decay, sustain, release };
        void configure (const Envelope& e, double sampleRate) noexcept;
        void noteOn() noexcept { start = level; stage = Stage::attack; t = 0.0f; }
        void noteOff() noexcept { if (stage != Stage::idle) { start = level; stage = Stage::release; t = 0.0f; } }
        void kill() noexcept { stage = Stage::idle; level = 0.0f; }
        float next() noexcept;
        bool isActive() const noexcept { return stage != Stage::idle; }
        bool isReleasing() const noexcept { return stage == Stage::release; }
        float getLevel() const noexcept { return level; }

    private:
        Stage stage = Stage::idle;
        float level = 0.0f, start = 0.0f, t = 0.0f;
        float incA = 1.0f, incH = 1.0f, incD = 1.0f, incR = 1.0f, sus = 0.7f;
        float cA = 0.0f, cD = 0.0f, cR = 0.0f;
    };

    struct Grain
    {
        double pos = 0.0, inc = 1.0;
        int len = 0, age = 0, startOffset = 0;
        float gainL = 0.0f, gainR = 0.0f, invLen = 0.0f, shape = 0.5f;
        int window = 0;
        bool active = false;

        // Grain colore
        int colour = -1;
        float ci = 0.0f;                         // intensite
        float wowPhase = 0.0f, wowInc = 0.0f, wowDepth = 0.0f, lpA = 1.0f;
        float lp[2] {}, held[2] {};
        int holdN = 1, holdCount = 0;
        float quantStep = 0.0f, driveGain = 1.0f, driveNorm = 1.0f;
        float svfA1 = 0.0f, svfA2 = 0.0f, svfA3 = 0.0f, svfK = 1.0f;
        float ic1[2] {}, ic2[2] {};
    };

    struct Cloud
    {
        std::array<Grain, maxGrainsPerCloud> grains {};
        double countdown = 0.0;
        void clear() noexcept { for (auto& g : grains) g.active = false; countdown = 0.0; }
    };

    struct Voice
    {
        Env env;
        std::array<Cloud, numLanes> clouds {};
        int note = -1;
        float velocity = 0.0f;
        float currentNote = 60.0f, targetNote = 60.0f;
        bool sustained = false;   // touche relachee, pedale enfoncee
        juce::uint32 age = 0;
    };

    struct FixedCloud   // lanes a hauteur fixe : un seul nuage partage
    {
        Env env;
        std::array<Cloud, numLanes> clouds {};
        float velocity = 0.8f;
    };

    Settings readSettings() const noexcept;
    void handleMidi (const juce::MidiMessage& m) noexcept;
    void noteOn (int note, float velocity) noexcept;
    void noteOff (int note) noexcept;
    void releaseSustained() noexcept;
    void startVoice (Voice& v, int note, float velocity) noexcept;
    bool anythingSounding() const noexcept;

    void renderSegment (float* outL, float* outR, int start, int n) noexcept;
    void renderCloud (Cloud& c, int lane, float noteValue, float velGain, bool spawn, int start, int n) noexcept;
    void spawnGrain (Cloud& c, int lane, const SampleData& s, float noteValue, float velGain, int offset) noexcept;
    void setupColour (Grain& g, const Lane& L) noexcept;
    static void processColour (Grain& g, float& l, float& r) noexcept;
    float nextRandom() noexcept;   // 0..1

    //==========================================================================
    struct Attached
    {
        std::atomic<float>* playMode = nullptr; std::atomic<float>* voices = nullptr;
        std::atomic<float>* glide = nullptr;
        std::atomic<float>* envA = nullptr; std::atomic<float>* envH = nullptr; std::atomic<float>* envD = nullptr;
        std::atomic<float>* envS = nullptr; std::atomic<float>* envR = nullptr;
        std::atomic<float>* curveA = nullptr; std::atomic<float>* curveD = nullptr; std::atomic<float>* curveR = nullptr;
        std::atomic<float>* scaleRoot = nullptr; std::atomic<float>* scaleType = nullptr; std::atomic<float>* scaleMask = nullptr;
        struct LaneP
        {
            std::atomic<float>* tuneSt = nullptr; std::atomic<float>* tuneCt = nullptr; std::atomic<float>* key = nullptr;
            std::atomic<float>* volume = nullptr; std::atomic<float>* pan = nullptr; std::atomic<float>* mute = nullptr;
            std::atomic<float>* solo = nullptr; std::atomic<float>* position = nullptr; std::atomic<float>* scan = nullptr;
            std::atomic<float>* spray = nullptr; std::atomic<float>* size = nullptr; std::atomic<float>* density = nullptr;
            std::atomic<float>* cloud = nullptr; std::atomic<float>* window = nullptr; std::atomic<float>* shape = nullptr;
            std::atomic<float>* pitch = nullptr; std::atomic<float>* random = nullptr; std::atomic<float>* quant = nullptr;
            std::atomic<float>* octave = nullptr; std::atomic<float>* reverse = nullptr; std::atomic<float>* spread = nullptr;
            std::atomic<float>* freeze = nullptr;
            std::atomic<float>* sync = nullptr; std::atomic<float>* sizeDiv = nullptr; std::atomic<float>* densDiv = nullptr;
            std::atomic<float>* zoneStart = nullptr; std::atomic<float>* zoneEnd = nullptr;
            std::atomic<float>* colorDose = nullptr; std::atomic<float>* colorInt = nullptr;
            std::array<std::atomic<float>*, 4> colors {};
            std::atomic<float>* warp = nullptr; std::atomic<float>* bpm = nullptr;
            std::atomic<float>* lowCut = nullptr; std::atomic<float>* highCut = nullptr;
            std::atomic<float>* tonal = nullptr; std::atomic<float>* trim = nullptr;
        };
        std::array<LaneP, numLanes> lanes {};
    };

    Attached params;
    bool isAttached = false;
    Settings manual, cur;

    SampleBank bank;
    std::array<const SampleData*, numLanes> blockSample {};
    std::array<const SampleLayers*, numLanes> blockLayers {};   // nullptr = on lit le sample tel quel
    std::array<float, numLanes> gainTonal {}, gainTransient {}, trimGain {};
    std::array<double, numLanes> blockSizeSec {}, blockInterval {};   // taille / intervalle effectifs (Sync)

    double hostBpm = 120.0, hostPpq = 0.0;
    bool hostPlaying = false;
    std::atomic<double> lastHostBpm { 120.0 };
    int blockStartSample = 0;   // position du segment courant dans le bloc (alignement Sync)

    double sampleRate = 44100.0;
    int maxBlock = 512;

    // Voix et nuages en memoire dynamique : ~1 Mo de grains, trop pour la pile
    // (1 Mo par defaut sous Windows) quand le moteur est une variable locale.
    std::vector<Voice> voices;
    std::unique_ptr<FixedCloud> fixedStorage { std::make_unique<FixedCloud>() };
    FixedCloud& fixed = *fixedStorage;
    int fixedHeld = 0;
    juce::uint32 voiceCounter = 0;
    std::array<juce::uint8, 128> noteStack {};
    int stackSize = 0;
    std::array<bool, 128> keyDown {};
    bool sustainPedal = false;

    // Tetes de lecture
    std::array<double, numLanes> scanOffset {};
    std::array<std::atomic<double>, numLanes> scanOffsetShared {};
    std::array<std::atomic<float>, numLanes> playhead {};
    std::array<std::atomic<bool>, numLanes> playheadHeld {};
    std::array<float, numLanes> headNow {};

    // Gain de chaque lane (volume, mute / solo), lisse, par echantillon du bloc
    std::array<juce::SmoothedValue<float>, numLanes> laneGain;
    std::array<std::vector<float>, numLanes> laneRamp;
    std::vector<float> voiceL, voiceR;
    // Une paire de bus par lane : grains de la voix courante, puis somme de toutes les voix (filtree)
    std::array<std::vector<float>, numLanes> laneVoiceL, laneVoiceR, laneOutL, laneOutR;
    int activeGrains = 0;

    /** Filtre de lane : 2 sections du 2e ordre en passe-haut + 2 en passe-bas (TPT), par canal. */
    struct LaneFilter
    {
        float logLow = 0.0f, logHigh = 0.0f;   // frequences lissees (log2 Hz)
        float hp[2][2][2] {}, lp[2][2][2] {};   // [section][canal][etat]
        bool ready = false;
        void reset() noexcept { for (auto* a : { &hp, &lp }) for (auto& s : *a) for (auto& c : s) c[0] = c[1] = 0.0f; }
    };
    std::array<LaneFilter, numLanes> laneFilters;
    void filterLane (int lane, int start, int n) noexcept;

    juce::uint32 rng = 0x9E3779B9u;
    std::atomic<int> activeVoices { 0 };
    std::atomic<double> tailSeconds { 1.5 };

    // Grains vers l'affichage
    juce::AbstractFifo eventFifo { 1024 };
    std::array<GrainEvent, 1024> events {};
};

} // namespace ccb::granular
