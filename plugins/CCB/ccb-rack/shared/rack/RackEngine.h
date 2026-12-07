#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/FilterProcessor.h"
#include "dsp/DistortionProcessor.h"
#include "dsp/TapeProcessor.h"
#include "dsp/CompProcessor.h"
#include "dsp/CrushProcessor.h"
#include "dsp/NoiseProcessor.h"
#include "dsp/DelayProcessor.h"
#include "dsp/ReverbProcessor.h"
#include "dsp/EqProcessor.h"
#include "dsp/MultibandProcessor.h"
#include "dsp/XyProcessor.h"
#include "util/Randomizer.h"
#include "util/ScopeTap.h"
#include "util/StereoTap.h"
#include "RackLfo.h"
#include <array>
#include <atomic>
#include <optional>
#include <vector>
#include <map>

namespace ccb
{

/** Les 11 emplacements de la chaine de CCB Rack : 8 modules + 3 utilitaires. */
enum class RackSlot : int
{
    filter = 0, distortion, tape, comp, crush, noise, delay, reverb,   // modules (tranches)
    eq1, eq2, multiband,                                               // utilitaires (pastilles)
    count
};

constexpr int numRackSlots = (int) RackSlot::count;
constexpr int numRackModules = 8;
inline bool isModule (RackSlot s) noexcept { return (int) s < numRackModules; }

using RackOrder = std::array<RackSlot, numRackSlots>;

/** Informations fixes d'un emplacement (nom, cle de sauvegarde, parametres ON / Mix). */
struct RackSlotInfo
{
    const char* key;        // "filter", "eq1"... (sauvegarde : ne jamais changer)
    const char* name;       // "FILTER"
    const char* onID;       // parametre de marche (inverse = bypass pour les modules)
    bool onIsBypass;        // true : le parametre est un bypass (ON = 0)
    const char* mixID;      // nullptr pour les utilitaires
};
const RackSlotInfo& rackSlotInfo (RackSlot s) noexcept;

/** Moteur audio de CCB Rack : toutes les briques, la chaine reordonnable, le pad XY et
    les reglages globaux. Sans interface : utilise par le plugin et par les tests.

    Chaine : Input -> [11 emplacements dans l'ordre choisi] -> pad XY -> Mix general
    (sec compense en latence) -> Output -> Bypass general (fondu, sec compense).
    Un changement d'ordre (glisser-deposer, RND) se fait par un court fondu. */
class RackEngine
{
public:
    struct IDs
    {
        static constexpr const char* input     = "rack_input";
        static constexpr const char* output    = "rack_output";
        /** Amount general : dose l'intensite de tous les modules (0 = tout neutre). */
        static constexpr const char* amount    = "rack_amount";
        /** Sortie : Tilt (sombre <-> brillant), largeur stereo, grave en mono. */
        static constexpr const char* tilt      = "rack_tilt";
        static constexpr const char* width     = "rack_width";
        static constexpr const char* monoBass  = "rack_monoBass";
        /** Mode zero latence (coupe par defaut) : aucun suréchantillonnage nulle part. */
        static constexpr const char* zeroLatency = "rack_zeroLatency";
        static constexpr const char* bypass    = "rack_bypass";
        static constexpr const char* rndAmount = "rack_rndAmount";
        /** Parametres des panneaux de module (vue detaillee), communs a tous. */
        static constexpr const char* moduleRndAmount = "ccb_rndAmount";
        static constexpr const char* compMeterSource = "ccb_meterSource";
        static constexpr const char* filterAnalyzer  = "ccb_analyzer";
    };

    /** Amount d'un module qui ne peut pas avoir de Mix (Filter, Tape : leurs filtres et le
        wow phaseraient) : dose son intensite, sans melange sec / traite. Il remplace leur Mix
        partout dans le rack. nullptr pour les autres (qui gardent leur Mix). */
    static const char* moduleAmountID (RackSlot) noexcept;
    /** Mix du Filter et de la Tape : figes a 100 % dans le rack (ni affiches, ni tires, ni modules). */
    static std::array<const char*, 2> pinnedMixIDs() noexcept;

    RackEngine();

    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);
    void attach (juce::AudioProcessorValueTreeState& state);

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();
    /** Position de lecture de l'hote (tempo, position en noires, lecture / arret). */
    struct HostTransport
    {
        std::optional<double> bpm;
        std::optional<double> ppq;
        NoiseProcessor::Transport state = NoiseProcessor::Transport::unknown;
    };
    void process (juce::AudioBuffer<float>& buffer, const HostTransport& transport) noexcept;
    /** bpm : tempo de l'hote s'il est connu (sans position : les LFO tournent sur leur horloge). */
    void process (juce::AudioBuffer<float>& buffer, std::optional<double> bpm, NoiseProcessor::Transport transport) noexcept
    {
        process (buffer, HostTransport { bpm, std::nullopt, transport });
    }
    int getLatencySamples() const noexcept { return latency.load (std::memory_order_relaxed); }

    /** Mode zero latence. A appeler hors du fil audio, puis prepare() (le Comp change de
        moteur de couleur : un court silence au basculement). */
    void setZeroLatency (bool z) noexcept;
    bool isZeroLatency() const noexcept { return zeroLatency; }

    //==========================================================================
    // Ordre de la chaine (depuis le fil de l'interface ; applique en douceur par le fil audio)
    static RackOrder defaultOrder() noexcept;
    void setOrder (const RackOrder& order) noexcept;
    RackOrder getOrder() const noexcept { return unpack (requestedOrder.load (std::memory_order_relaxed)); }
    static juce::String orderToString (const RackOrder&);
    /** Lit un ordre sauvegarde ; les emplacements manquants ou en double sont corriges. */
    static RackOrder orderFromString (const juce::String&);
    static bool isValidOrder (const RackOrder&) noexcept;

    //==========================================================================
    // Mesures pour l'interface (crete, lineaire)
    float getSlotLevel (RackSlot s) const noexcept { return slotLevel[(size_t) s].load (std::memory_order_relaxed); }
    float getInputLevel() const noexcept  { return inLevel.load (std::memory_order_relaxed); }
    float getOutputLevel() const noexcept { return outLevel.load (std::memory_order_relaxed); }
    bool hasHostTempo() const noexcept { return hostTempo.load (std::memory_order_relaxed); }

    //==========================================================================
    // Briques (les panneaux de la vue detaillee et les afficheurs les lisent)
    FilterProcessor filter;
    DistortionProcessor distortion;
    TapeProcessor tape;
    CompProcessor comp;
    CrushProcessor crush;
    NoiseProcessor noise;
    DelayProcessor delay;
    ReverbProcessor reverb;
    EqProcessor eq1 { "eq1_" }, eq2 { "eq2_" };
    MultibandProcessor multiband;
    XyProcessor xy;

    /** Copies de signal pour les ecrans : vue detaillee (Distortion, Tape), spectre des EQ,
        analyseur et correlateur de sortie. */
    ScopeTap distortionTap, tapeTap, eq1Tap, eq2Tap;
    StereoTap outputTap;

    //==========================================================================
    // LFO (CCB Shaper) et modulation des potards
    std::array<std::unique_ptr<RackLfo>, RackLfo::numLfos> lfos;

    /** Une affectation : le LFO "lfo" module le parametre "paramID".
        amount (-1..1, en part de la course du potard) : plage et direction.
        Unipolaire : le potard va de sa valeur a valeur + amount. Bipolaire : +/- amount. */
    struct LfoAssignment
    {
        int lfo = 0;
        juce::String paramID;
        float amount = 0.5f;
        bool bipolar = false;
        bool operator== (const LfoAssignment& o) const noexcept
        {
            return lfo == o.lfo && paramID == o.paramID && juce::exactlyEqual (amount, o.amount) && bipolar == o.bipolar;
        }
    };
    static constexpr int maxAssignments = 48;
    /** Fil de l'interface : remplace la table des affectations (prise en compte au bloc suivant). */
    void setAssignments (const std::vector<LfoAssignment>&);
    /** Valeur modulee courante (0..1 de la course) de l'affectation i, pour l'affichage. */
    float getModulatedValue (int i) const noexcept
    {
        return i >= 0 && i < maxAssignments ? modShown[(size_t) i].load (std::memory_order_relaxed) : 0.0f;
    }
    /** Un parametre peut-il etre module (potard continu du rack) ? */
    bool isModulatable (const juce::String& paramID) const;

    /** Randomiseur d'un module (plages de sa brique), pour le RND global et la vue detaillee. */
    static void addModuleRandomRanges (RackSlot s, Randomizer& r);

private:
    static uint64_t pack (const RackOrder&) noexcept;
    static RackOrder unpack (uint64_t) noexcept;
    void processSlot (RackSlot s, juce::AudioBuffer<float>& b) noexcept;
    int computeLatency() const noexcept;

    std::atomic<uint64_t> requestedOrder;
    uint64_t activeOrder = 0;
    enum class Fade { none, out, in } fade = Fade::none;

    void applyIntensities() noexcept;
    void applyModulation (int sampleIndex) noexcept;

    // Valeurs relais lues par les briques : potard (hote) + modulation
    struct ModTable
    {
        int count = 0;
        struct Entry { int param = -1, lfo = 0; float amount = 0.0f; bool bipolar = false; } e[maxAssignments];
    };
    std::vector<juce::RangedAudioParameter*> modParams;
    std::vector<std::atomic<float>*> baseValues;
    std::unique_ptr<std::atomic<float>[]> relay;
    std::vector<float> normScratch;
    std::map<juce::String, int> paramIndex;
    std::vector<std::pair<int, float>> pinned;
    shaper::TripleBuffer<ModTable> modTable;
    std::array<std::atomic<float>, maxAssignments> modShown {};
    std::vector<float> lfoBuf[RackLfo::numLfos];
    const ModTable* currentTable = nullptr;
    void processOutputStage (juce::AudioBuffer<float>&) noexcept;

    std::atomic<float>* pInput = nullptr, *pOutput = nullptr, *pAmount = nullptr, *pBypass = nullptr;
    std::atomic<float>* pTilt = nullptr, *pWidth = nullptr, *pMonoBass = nullptr;
    std::array<std::atomic<float>*, numRackModules> pModuleAmount {};
    juce::SmoothedValue<float> inSm, outSm, bypassSm, tiltSm, widthSm;
    float tiltLp[2] {}, tiltCoef = 0.0f;
    EqProcessor::Tpt monoHp;
    float monoHz = 0.0f;

    double fs = 48000.0;
    int maxBlock = 0;
    bool zeroLatency = false;
    juce::AudioBuffer<float> dryBuf;
    std::vector<float> dryRing[2];
    int ringMask = 0, ringWrite = 0;

    std::atomic<int> latency { 0 };
    std::array<std::atomic<float>, numRackSlots> slotLevel {};
    std::atomic<float> inLevel { 0.0f }, outLevel { 0.0f };
    std::atomic<bool> hostTempo { false };
};

} // namespace ccb
