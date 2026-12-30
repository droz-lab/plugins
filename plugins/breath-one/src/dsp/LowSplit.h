#pragma once

#include "../Common.h"

namespace breath
{
    // Séparateur grave / reste (Linkwitz-Riley, 24 dB/octave, sans latence) pour le mode Kick Bass.
    // Le grave est baissé par un simple gain : il descend et remonte à l'échantillon près, là où les cloches
    // étroites de la banque mettent ~30 ms à s'installer dans le sub. Grave + reste = niveau d'origine partout.
    class LowSplit
    {
    public:
        void reset() noexcept { for (auto& ch : st) for (auto& s : ch) s = {}; }

        void setCutoff (float hz, float sampleRate) noexcept
        {
            hz = juce::jlimit (30.0f, 0.4f * sampleRate, hz);
            if (juce::exactlyEqual (hz, cutoff) && juce::exactlyEqual (sampleRate, rate)) return;
            cutoff = hz;
            rate = sampleRate;
            const float g = std::tan (juce::MathConstants<float>::pi * hz / sampleRate);
            a1 = 1.0f / (1.0f + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }
        float getCutoff() const noexcept { return cutoff; }

        inline void process (int ch, float x, float& lowOut, float& restOut) noexcept
        {
            auto& s = st[(size_t) ch];
            float lp, hp, unused;
            step (s[0], x, lp, hp);
            step (s[1], lp, lowOut, unused);
            step (s[2], hp, unused, restOut);
        }

        // Atténuation (dB positifs) à la fréquence f quand le grave est multiplié par gain.
        float reductionAt (float f, float gain) const noexcept
        {
            const float x = f / cutoff, x4 = x * x * x * x;
            return -juce::Decibels::gainToDecibels ((gain + x4) / (1.0f + x4), -100.0f);
        }

    private:
        struct State { float ic1 = 0.0f, ic2 = 0.0f; };

        inline void step (State& s, float x, float& lp, float& hp) const noexcept
        {
            const float v3 = x - s.ic2;
            const float v1 = a1 * s.ic1 + a2 * v3;
            const float v2 = s.ic2 + a2 * s.ic1 + a3 * v3;
            s.ic1 = 2.0f * v1 - s.ic1;
            s.ic2 = 2.0f * v2 - s.ic2;
            lp = v2;
            hp = x - k * v1 - v2;
        }

        static constexpr float k = 1.41421356f;
        std::array<std::array<State, 3>, 2> st {};
        float a1 = 1.0f, a2 = 0.0f, a3 = 0.0f, cutoff = 150.0f, rate = 0.0f;
    };
}
