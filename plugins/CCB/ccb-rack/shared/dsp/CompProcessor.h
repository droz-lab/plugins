#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "util/Randomizer.h"
#include "dsp/CompModels.h"
#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace ccb
{

/** Brique DSP "compresseur vintage" de la suite CCB.

    Aucune dependance a l'interface graphique : elle s'utilise telle quelle
    dans CCB Comp, dans les tests, et plus tard dans CCB Rack.

    Contrat commun a toutes les briques CCB :
      - addParameters()  : declare ses parametres (IDs prefixes "comp_")
      - attach()         : se branche sur l'AudioProcessorValueTreeState de l'hote
      - prepare()/reset()/process()/getLatencySamples()

    Trois moteurs (voir CompModels.h) : Opto, VCA, FET. Chacun contient sa
    detection, son lissage, sa compensation de gain et sa coloration
    (suréchantillonnee 2x). Changer de modele fait un fondu de 30 ms entre
    l'ancien et le nouveau moteur, le nouveau demarrant avec la reduction de
    gain courante de l'ancien : ni clic ni saut de volume.

    Chaine : entree -> moteur (detection -> gain -> makeup -> couleur) ->
             fondu entre moteurs -> mix (dry retarde de la latence) -> output -> bypass.
*/
class CompProcessor
{
public:
    //==========================================================================
    // Identifiants des parametres : STABLES A VIE, ne jamais les renommer.
    struct IDs
    {
        static constexpr const char* mode        = "comp_mode";
        static constexpr const char* threshold   = "comp_threshold";
        static constexpr const char* ratio       = "comp_ratio";
        static constexpr const char* allButtons  = "comp_allButtons";
        static constexpr const char* attack      = "comp_attack";
        static constexpr const char* release     = "comp_release";
        static constexpr const char* autoRelease = "comp_autoRelease";
        static constexpr const char* knee        = "comp_knee";
        static constexpr const char* detect      = "comp_detect";
        static constexpr const char* scHpf       = "comp_scHpf";
        static constexpr const char* stereoLink  = "comp_stereoLink";
        static constexpr const char* color       = "comp_color";
        static constexpr const char* makeup      = "comp_makeup";
        static constexpr const char* autoMakeup  = "comp_autoMakeup";
        static constexpr const char* mix         = "comp_mix";
        static constexpr const char* output      = "comp_output";
        static constexpr const char* bypass      = "comp_bypass";
    };

    using Mode = comp::Mode;

    /** Reglages en unites "naturelles". Attack et Release sont des positions
        de potard (0..1) : leur traduction en millisecondes depend du modele
        (voir attackMs() / releaseMs()). */
    struct Settings
    {
        Mode  mode         = Mode::vca;
        float thresholdDb  = -18.0f;
        float ratio        = 4.0f;    // 1..20
        bool  allButtons   = false;
        float attack       = 0.6f;    // position 0..1
        float release      = 0.45f;   // position 0..1
        bool  autoRelease  = false;
        float kneeDb       = 6.0f;
        float detect       = 0.0f;    // 0 = Peak, 1 = RMS
        float scHpfHz      = 20.0f;
        float stereoLink   = 1.0f;    // 0..1
        float color        = 0.4f;    // 0..1
        float makeupDb     = 0.0f;
        bool  autoMakeup   = false;
        float mix          = 1.0f;    // 0..1
        float outputDb     = 0.0f;
        bool  bypass       = false;
    };

    CompProcessor();
    ~CompProcessor();

    //==========================================================================
    /** Ajoute les parametres de la brique au layout de l'hote. */
    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);

    /** Plages "musicales" pour le bouton RND. Output, bypass, Auto Makeup,
        Stereo Link (et makeup) ne sont jamais tires au sort. All Buttons
        ne peut s'allumer que si Amount est eleve. */
    static void addRandomRanges (Randomizer& r);

    /** Branche la brique sur les parametres de l'hote (une fois, apres la creation de l'APVTS). */
    void attach (juce::AudioProcessorValueTreeState& state);

    /** Fixe les reglages directement (tests, ou hote sans APVTS). */
    void setSettings (const Settings& s) noexcept { manual = s; }

    //==========================================================================
    /** CCB Rack : intensite 0..1 (Amount du module x Amount general). 1 = reglages tels
        quels, 0 = module neutre (en bypass). Fil quelconque, sans verrou. */
    void setIntensity (float k) noexcept { intensity.store (juce::jlimit (0.0f, 1.0f, k), std::memory_order_relaxed); }
    /** Rapproche les reglages du neutre selon l'intensite (publique pour les tests). */
    static void applyIntensity (Settings& s, float k) noexcept;
    /** CCB Rack, mode zero latence (avant prepare) : couleur sans suréchantillonnage. */
    void setZeroLatency (bool z) noexcept { opto.setOversampling (! z); vca.setOversampling (! z); fet.setOversampling (! z); }

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    /** Latence (filtres du suréchantillonnage 2x de l'etage couleur). Constante
        apres prepare(), lisible depuis n'importe quel fil. */
    int getLatencySamples() const noexcept { return latency.load (std::memory_order_relaxed); }

    //==========================================================================
    // Mesures pour les vu-metres (et plus tard le rack), lisibles depuis
    // n'importe quel fil. Mises a jour a chaque bloc audio.
    /** Reduction de gain courante, en dB positifs (0 = aucune compression). */
    float getGainReductionDb() const noexcept { return grDb.load (std::memory_order_relaxed); }
    /** Niveau d'entree / de sortie (RMS du dernier bloc, dBFS, canal le plus fort). */
    float getInputLevelDb()  const noexcept { return inDb.load (std::memory_order_relaxed); }
    float getOutputLevelDb() const noexcept { return outDb.load (std::memory_order_relaxed); }
    /** Modele effectivement entendu (apres le fondu). */
    Mode getActiveMode() const noexcept { return (Mode) activeModeAtomic.load (std::memory_order_relaxed); }

    //==========================================================================
    // Conversions potard -> temps, propres a chaque modele (affichage et tests)
    static float attackMs  (Mode m, float position) noexcept;
    static float releaseMs (Mode m, float position) noexcept;
    static float attackPositionForMs  (Mode m, float ms) noexcept;
    static float releasePositionForMs (Mode m, float ms) noexcept;
    /** Ratio FET cranté : 4, 8, 12 ou 20. */
    static float fetRatio (float ratio) noexcept { return comp::fetRatioStep (ratio); }

private:
    using Smoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;

    Settings readSettings() const noexcept;
    Settings readRawSettings() const noexcept;
    std::atomic<float> intensity { 1.0f };
    void setTargets (const Settings& s, bool immediate) noexcept;
    void processChunk (float* const* ch, int numCh, int n) noexcept;
    void startModeChange (Mode newMode) noexcept;
    comp::Engine& engine (Mode m) noexcept;

    struct Attached
    {
        std::atomic<float>* mode = nullptr;
        std::atomic<float>* threshold = nullptr;
        std::atomic<float>* ratio = nullptr;
        std::atomic<float>* allButtons = nullptr;
        std::atomic<float>* attack = nullptr;
        std::atomic<float>* release = nullptr;
        std::atomic<float>* autoRelease = nullptr;
        std::atomic<float>* knee = nullptr;
        std::atomic<float>* detect = nullptr;
        std::atomic<float>* scHpf = nullptr;
        std::atomic<float>* stereoLink = nullptr;
        std::atomic<float>* color = nullptr;
        std::atomic<float>* makeup = nullptr;
        std::atomic<float>* autoMakeup = nullptr;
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
    std::atomic<float> grDb { 0.0f }, inDb { -100.0f }, outDb { -100.0f };
    std::atomic<int> activeModeAtomic { (int) Mode::vca };

    // Moteurs (un par modele) et fondu entre deux moteurs
    comp::OptoEngine opto;
    comp::VcaEngine vca;
    comp::FetEngine fet;
    Mode activeMode = Mode::vca;
    Mode fadingMode = Mode::vca;
    bool fading = false;
    float fadePos = 1.0f, fadeStep = 0.0f;

    // Parametres lisses
    Smoother thresholdSm, ratioSm, fetRatioSm, abmSm, attackSm, releaseSm, autoRelSm, kneeSm,
             detectSm, scHpfSm, linkSm, colorSm, makeupSm, autoMakeupSm, mixSm, outputSm, bypassSm;

    // Tampons de travail, alloues dans prepare()
    comp::BlockParams block;
    std::vector<float> pThr, pRatio, pFetRatio, pAbm, pAtt, pRel, pAutoRel, pKnee, pDetect,
                       pHpf, pLink, pColor, pMakeup, pAutoMk;
    juce::AudioBuffer<float> wetA, wetB;
    std::vector<float> grA, grB;

    // Dry retarde de la latence (mix et bypass en phase)
    std::vector<float> dryRing[2];
    int dryMask = 0, dryWrite = 0, dryDelay = 0;
    juce::AudioBuffer<float> dryOut;
};

} // namespace ccb
