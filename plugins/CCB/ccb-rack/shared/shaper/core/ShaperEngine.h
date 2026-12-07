#pragma once

#include "Pattern.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <memory>

namespace shaper
{

/** Pattern "compile" pour le fil audio : chaque pas est une table de valeurs
    (forme de base, sans ratchet), lue avec interpolation lineaire. Aucune
    allocation ni calcul couteux dans le fil audio. */
struct CompiledSlot
{
    static constexpr int tableSize = 256;
    int numSteps = 16;
    double stepBeats = 0.25;
    int ratchet[maxSteps] {};
    float table[maxSteps][tableSize + 1] {};

    void compile (const Pattern&);
    float lookup (int step, float x) const noexcept;
};

struct CompiledBank
{
    CompiledSlot slots[numBanks];
};

/** Triple tampon sans verrou : un seul ecrivain (fil de l'interface), un seul
    lecteur (fil audio). Le lecteur voit toujours un etat complet. */
template <typename T>
class TripleBuffer
{
public:
    TripleBuffer() { for (auto& b : bufs) b = std::make_unique<T>(); }

    T& writeBuffer() noexcept { return *bufs[back]; }
    void publish() noexcept { back = middle.exchange (back | dirtyBit) & indexMask; }

    const T& read() noexcept
    {
        if (middle.load (std::memory_order_acquire) & dirtyBit)
            front = middle.exchange (front) & indexMask;
        return *bufs[front];
    }

private:
    static constexpr int dirtyBit = 4, indexMask = 3;
    std::unique_ptr<T> bufs[3];
    std::atomic<int> middle { 1 };
    int front = 0, back = 2;
};

/** Le moteur audio de CCB Shaper.

    - Position calee sur la position de lecture de l'hote (ppq) : lancer la lecture
      au milieu d'un morceau ou boucler une section tombe toujours juste.
    - A l'arret, il continue sur une horloge interne au tempo de l'hote (on entend
      le pattern pendant qu'on le regle).
    - Gain = 1 - Mix x (1 - courbe). Mix 100 % : silence total dans les creux.
      Trim (outputDb) remonte le volume d'ensemble.
    - Smooth : lissage du gain (anti-clic), Swing : un pas sur deux retarde. */
class ShaperEngine
{
public:
    struct Settings
    {
        float mix = 1.0f;         // 0..1 (100 % : un creux a 0 = silence total)
        float smoothMs = 2.0f;    // 0..50
        float swing = 0.0f;       // 0..1 (0 = droit, 1 = swing maximal, 75 %)
        float outputDb = 0.0f;
        bool bypass = false;
        int slot = 0;             // 0 = edition, 1..8 = slots
    };

    struct Transport
    {
        bool playing = false;
        double ppq = 0.0;         // position en noires au debut du bloc
        double bpm = 120.0;
    };

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    /** Fil audio. */
    void process (juce::AudioBuffer<float>&, const Settings&, const Transport&);

    /** Fil audio, mode LFO (CCB Rack) : meme lecture du pattern (tempo, swing, ratchets,
        Smooth) mais rien n'est applique au son ; la courbe lissee (0..1) est ecrite dans
        dest (n valeurs). Avance la position comme process(). */
    void renderCurve (float* dest, int n, const Settings&, const Transport&) noexcept;
    /** Derniere valeur de la courbe (0..1), pour l'affichage. */
    float getCurrentValue() const noexcept { return currentGain.load (std::memory_order_relaxed); }

    /** Fil de l'interface : publie de nouveaux patterns (copie complete). */
    void publish (const std::array<Pattern, numBanks>& patterns);

    /** Calcul pur de la position : pas et position dans le pas (swing compris).
        Expose pour les tests. */
    static void locate (double posInBeats, const CompiledSlot&, float swing, int& step, float& local) noexcept;

    //==========================================================================
    // Pour l'affichage (lus par l'interface, ecrits par le fil audio)
    static constexpr int numBins = 384;
    std::atomic<float> playhead { -1.0f };   // 0..1 du pattern affiche, -1 = rien
    std::atomic<int> playingSlot { 0 };
    std::atomic<float> inBins[numBins] {}, outBins[numBins] {};
    std::atomic<float> currentGain { 1.0f };

private:
    TripleBuffer<CompiledBank> bank;
    double sampleRate = 44100.0;
    double freePpq = 0.0;
    float gainState = 1.0f;
    juce::SmoothedValue<float> amount, outGain;
    int lastBin = -1;
    float binIn = 0.0f, binOut = 0.0f;
};

} // namespace shaper
