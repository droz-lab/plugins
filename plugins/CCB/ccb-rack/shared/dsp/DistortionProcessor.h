#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "DspCommon.h"
#include "util/Randomizer.h"
#include <atomic>
#include <memory>
#include <vector>

namespace ccb
{

/** Brique DSP "distorsion de coloration" de la suite CCB.

    Aucune dependance a l'interface graphique : elle s'utilise telle quelle
    dans CCB Distortion, dans les tests, et plus tard dans CCB Rack.

    Contrat commun a toutes les briques CCB (identique a TapeProcessor) :
      - addParameters()  : declare ses parametres (IDs prefixes "dist_")
      - addRandomRanges(): plages musicales pour le bouton RND
      - attach()         : se branche sur l'AudioProcessorValueTreeState de l'hote
      - prepare()/reset()/process()/getLatencySamples()

    Chaine : Drive -> Tight (passe-haut) -> [suréchantillonnage -> Bias +
    saturation (5 modes, Character) ] -> anti-DC 10 Hz -> Downsample ->
    Tone (tilt) -> Lowpass -> Auto Gain -> Mix (dry retarde de la latence)
    -> Output.
*/
class DistortionProcessor
{
public:
    //==========================================================================
    // Identifiants des parametres : STABLES A VIE, ne jamais les renommer.
    struct IDs
    {
        static constexpr const char* drive        = "dist_drive";
        static constexpr const char* mode         = "dist_mode";
        static constexpr const char* character    = "dist_character";
        static constexpr const char* bias         = "dist_bias";
        static constexpr const char* tight        = "dist_tight";
        static constexpr const char* downsample   = "dist_downsample";
        static constexpr const char* tone         = "dist_tone";
        static constexpr const char* lowpass      = "dist_lowpass";
        static constexpr const char* autoGain     = "dist_autoGain";
        static constexpr const char* oversampling = "dist_oversampling";
        static constexpr const char* mix          = "dist_mix";
        static constexpr const char* output       = "dist_output";
        static constexpr const char* bypass       = "dist_bypass";
    };

    // L'ordre fixe l'index des choix sauvegardes : ne jamais le changer, ajouter a la fin.
    enum class Mode { soft = 0, tube = 1, diode = 2, fuzz = 3, fold = 4 };
    enum class Oversampling { x1 = 0, x2 = 1, x4 = 2, x8 = 3 };
    static constexpr int numModes = 5;

    static juce::StringArray modeNames()         { return { "Soft", "Tube", "Diode", "Fuzz", "Fold" }; }
    static juce::StringArray oversamplingNames() { return { "1x", "2x", "4x", "8x" }; }

    /** Reglages "en clair". Utilises par les tests (sans hote) et remplis
        depuis les parametres de l'hote quand la brique est attachee. */
    struct Settings
    {
        float drive        = 0.3f;     // 0..1   (0 a +36 dB de gain interne)
        Mode  mode         = Mode::tube;
        float character    = 0.5f;     // 0..1   (durete de la courbe)
        float bias         = 0.0f;     // -1..+1 (asymetrie)
        float tightHz      = 20.0f;    // 20..500 Hz
        float downsample   = 0.0f;     // 0 (off) .. 1 (~4 kHz)
        float tone         = 0.0f;     // -1 (sombre) .. +1 (brillant)
        float lowpassHz    = 20000.0f; // 2..20 kHz
        bool  autoGain     = true;
        Oversampling oversampling = Oversampling::x4;
        float mix          = 1.0f;     // 0..1
        float outputDb     = 0.0f;     // -24..+12 dB
        bool  bypass       = false;
    };

    DistortionProcessor();
    ~DistortionProcessor();

    //==========================================================================
    /** Ajoute les parametres de la brique au layout de l'hote. */
    static void addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout);

    /** Plages "musicales" pour le bouton RND. Output, bypass, oversampling
        et auto gain ne sont jamais tires au sort ; le drive ne va pas a fond. */
    static void addRandomRanges (Randomizer& r);

    /** Recupere les pointeurs vers les valeurs des parametres de l'hote.
        A appeler une fois, apres la creation de l'AudioProcessorValueTreeState. */
    void attach (juce::AudioProcessorValueTreeState& state);

    /** Fixe les reglages directement (tests, ou hote sans APVTS). */
    void setSettings (const Settings& s) noexcept { manual = s; }

    /** Lit les reglages courants (depuis l'hote si attachee). */
    Settings readSettings() const noexcept;
    Settings readRawSettings() const noexcept;
    std::atomic<float> intensity { 1.0f };
    std::atomic<bool> zeroLatency { false };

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

    /** Latence actuelle (filtres de suréchantillonnage). Lisible depuis n'importe quel fil. */
    int getLatencySamples() const noexcept { return latency.load (std::memory_order_relaxed); }

    //==========================================================================
    // Courbe de transfert : fonctions pures, partagees par le DSP et l'affichage.

    /** Gain interne lineaire correspondant a un drive 0..1. */
    static float driveToGain (float drive) noexcept;

    /** Decalage DC ajoute avant la saturation pour un bias -1..+1. */
    static float biasToOffset (float bias) noexcept;

    /** La courbe brute d'un mode : sortie pour une entree x deja amplifiee. */
    static float shape (Mode m, float character, float x) noexcept;

    /** Saturation complete d'un echantillon d'entree : drive, bias, courbe,
        puis retrait du decalage statique. C'est ce que dessine l'interface. */
    static float transfer (Mode m, float character, float driveGain, float offset, float x) noexcept;

    /** Gain de compensation pour qu'un sinus a -12 dBFS ressorte au meme niveau RMS. */
    static float autoGainFor (Mode m, float character, float driveGain, float offset) noexcept;

    /** Frequence de l'echantillonneur-bloqueur pour un reglage Downsample 0..1 (0 = off). */
    static float downsampleToRate (float amount) noexcept;

    /** Pour l'affichage : niveau crete a l'entree depuis le dernier appel (remis a zero). */
    float takeInputLevel() noexcept { return inputLevel.exchange (0.0f, std::memory_order_relaxed); }

private:
    using Smoother = juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>;
    using OS = juce::dsp::Oversampling<float>;

    void processChunk (float* const* ch, int numCh, int n) noexcept;
    void applyOversampling (Oversampling os) noexcept;
    void setTargets (const Settings& s, bool immediate) noexcept;
    void updateControl (bool immediate) noexcept;
    void clearStates() noexcept;
    int latencyFor (Oversampling os) const noexcept;
    OS* activeOversampler() const noexcept;

    struct Attached
    {
        std::atomic<float>* drive = nullptr;
        std::atomic<float>* mode = nullptr;
        std::atomic<float>* character = nullptr;
        std::atomic<float>* bias = nullptr;
        std::atomic<float>* tight = nullptr;
        std::atomic<float>* downsample = nullptr;
        std::atomic<float>* tone = nullptr;
        std::atomic<float>* lowpass = nullptr;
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
    std::atomic<float> inputLevel { 0.0f };

    Oversampling activeOS = Oversampling::x4;

    // Parametres lisses (valeurs par echantillon)
    Smoother driveSm, charSm, biasSm, tightSm, dsSm, toneSm, lowpassSm,
             mixSm, outputSm, bypassSm, autoGainSm;

    // Changement de mode : fondu enchaine court entre l'ancienne et la nouvelle courbe
    Mode curMode = Mode::tube, oldMode = Mode::tube;
    float modeFade = 1.0f, modeFadeStep = 0.0f;

    // Grandeurs calculees au rythme de controle (tous les controlInterval echantillons,
    // compteur global : le rendu ne depend pas de la taille des blocs)
    int controlCounter = 0, controlInterval = 16;
    float compCurTarget = 1.0f, compOldTarget = 1.0f;

    /** Evite de recalculer la compensation quand rien n'a bouge. */
    struct CompCache
    {
        int mode = -1;
        float character = -1.0f, gain = -1.0f, offset = 0.0f, value = 1.0f;
        float get (Mode m, float c, float g, float off) noexcept;
    };
    CompCache cacheCur, cacheOld;
    float compCur = 1.0f, compOld = 1.0f;          // valeurs atteintes
    float compCurStep = 0.0f, compOldStep = 0.0f;  // rampe vers la cible suivante

    // Filtres
    detail::Svf tightHP, lowpassF;
    detail::Svf dcBlock;   // SVF : rejet du DC exact, meme en flottant
    float tiltLp[2] {};
    float tiltCoef = 0.0f;

    // Downsample (echantillonneur-bloqueur)
    double shPhase = 1.0;
    float shHeld[2] {};

    // Suréchantillonnage
    std::unique_ptr<OS> os2, os4, os8;

    // Dry retarde de la latence (mix et bypass en phase)
    std::vector<float> dryRing[2];
    int dryMask = 0, dryWrite = 0, dryDelay = 0;

    // Tampons de travail (par echantillon de base), alloues dans prepare()
    juce::AudioBuffer<float> dryOut;
    std::vector<float> offArr, charArr, fadeArr, compCurArr, compOldArr,
                       restCurArr, restOldArr, lpArr;
};

} // namespace ccb
