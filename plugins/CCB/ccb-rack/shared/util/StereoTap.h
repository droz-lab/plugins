#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <vector>

namespace ccb
{

/** Prise de signal stereo pour les afficheurs (analyseur, correlateur) : copie de la
    sortie, gauche et droite, sans verrou ni allocation (un ecrivain, un lecteur ;
    si l'interface ne lit pas, le surplus est jete). Ne touche pas au son. */
class StereoTap
{
public:
    explicit StereoTap (int capacity = 1 << 15) : fifo (capacity), left ((size_t) capacity), right ((size_t) capacity) {}

    /** Fil audio. */
    void push (const juce::AudioBuffer<float>& b) noexcept
    {
        const int n = b.getNumSamples(), numCh = juce::jmin (2, b.getNumChannels());
        if (n == 0 || numCh == 0) return;
        const float* l = b.getReadPointer (0);
        const float* r = b.getReadPointer (numCh - 1);
        const int toWrite = juce::jmin (n, fifo.getFreeSpace());
        if (toWrite <= 0) return;
        int s1, n1, s2, n2;
        fifo.prepareToWrite (toWrite, s1, n1, s2, n2);
        for (int i = 0; i < n1; ++i) { left[(size_t) (s1 + i)] = l[i]; right[(size_t) (s1 + i)] = r[i]; }
        for (int i = 0; i < n2; ++i) { left[(size_t) (s2 + i)] = l[n1 + i]; right[(size_t) (s2 + i)] = r[n1 + i]; }
        fifo.finishedWrite (n1 + n2);
    }

    /** Fil de l'interface : lit au plus maxSamples echantillons par canal. */
    int read (float* l, float* r, int maxSamples) noexcept
    {
        const int num = juce::jmin (maxSamples, fifo.getNumReady());
        int s1, n1, s2, n2;
        fifo.prepareToRead (num, s1, n1, s2, n2);
        for (int i = 0; i < n1; ++i) { l[i] = left[(size_t) (s1 + i)]; r[i] = right[(size_t) (s1 + i)]; }
        for (int i = 0; i < n2; ++i) { l[n1 + i] = left[(size_t) (s2 + i)]; r[n1 + i] = right[(size_t) (s2 + i)]; }
        fifo.finishedRead (n1 + n2);
        return n1 + n2;
    }

private:
    juce::AbstractFifo fifo;
    std::vector<float> left, right;
};

} // namespace ccb
