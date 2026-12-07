#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <atomic>
#include <vector>

namespace ccb
{

/** Prise de signal pour les ecrans (forme d'onde, oscilloscope).

    Le plugin y copie sa sortie (mono) apres le traitement, dans le fil audio :
    file a un seul ecrivain et un seul lecteur, sans verrou ni allocation
    (si l'interface ne lit pas, les echantillons en trop sont simplement jetes).
    Elle ne touche pas au son : c'est une simple copie. */
class ScopeTap
{
public:
    explicit ScopeTap (int capacity = 1 << 15) : fifo (capacity), buffer ((size_t) capacity, 0.0f) {}

    /** Fil audio. */
    void push (const juce::AudioBuffer<float>& b) noexcept
    {
        const int n = b.getNumSamples(), numCh = juce::jmin (2, b.getNumChannels());
        if (n == 0 || numCh == 0) return;

        float pk = 0.0f;
        const float* l = b.getReadPointer (0);
        const float* r = b.getReadPointer (numCh - 1);
        for (int i = 0; i < n; ++i)
            pk = juce::jmax (pk, std::abs (l[i]), std::abs (r[i]));
        peak.store (juce::jmax (pk, peak.load (std::memory_order_relaxed)), std::memory_order_relaxed);

        const int toWrite = juce::jmin (n, fifo.getFreeSpace());
        if (toWrite <= 0) return;
        int s1, n1, s2, n2;
        fifo.prepareToWrite (toWrite, s1, n1, s2, n2);
        for (int i = 0; i < n1; ++i) buffer[(size_t) (s1 + i)] = 0.5f * (l[i] + r[i]);
        for (int i = 0; i < n2; ++i) buffer[(size_t) (s2 + i)] = 0.5f * (l[n1 + i] + r[n1 + i]);
        fifo.finishedWrite (n1 + n2);
    }

    /** Fil de l'interface : lit au plus maxSamples echantillons. */
    int read (float* dest, int maxSamples) noexcept
    {
        const int num = juce::jmin (maxSamples, fifo.getNumReady());
        int s1, n1, s2, n2;
        fifo.prepareToRead (num, s1, n1, s2, n2);
        for (int i = 0; i < n1; ++i) dest[i] = buffer[(size_t) (s1 + i)];
        for (int i = 0; i < n2; ++i) dest[n1 + i] = buffer[(size_t) (s2 + i)];
        fifo.finishedRead (n1 + n2);
        return n1 + n2;
    }

    /** Fil de l'interface : crete depuis la derniere lecture (puis remise a zero). */
    float takePeak() noexcept { return peak.exchange (0.0f, std::memory_order_relaxed); }

private:
    juce::AbstractFifo fifo;
    std::vector<float> buffer;
    std::atomic<float> peak { 0.0f };
};

} // namespace ccb
