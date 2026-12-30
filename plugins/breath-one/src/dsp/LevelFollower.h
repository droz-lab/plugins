#pragma once

#include "../Common.h"

namespace breath
{
    // Niveau crête d'une piste, sans fenêtre d'analyse : monte tout de suite, retombe environ une demi-période
    // après la dernière crête. La tenue suit la note jouée (courte dans l'aigu, longue dans le grave) :
    // assez pour ne pas trembler entre deux crêtes, pas plus.
    class LevelFollower
    {
    public:
        void prepare (double sampleRate) noexcept
        {
            sr = (float) sampleRate;
            kLow  = onePole (600.0f);
            kZero = onePole (200.0f);
            reset();
        }

        void reset() noexcept
        {
            full.fill (0.0f);
            low.fill (0.0f);
            pos = 0;
            peak = peakLow = lp1 = lp2 = z1 = z2 = 0.0f;
            sinceZero = 0;
            half[0] = half[1] = 0.0f;
            positive = false;
        }

        inline void push (float l, float r) noexcept
        {
            peak = juce::jmax (peak, std::abs (l), std::abs (r));
            const float m = 0.5f * (l + r);
            lp1 += (m - lp1) * kLow;
            lp2 += (lp1 - lp2) * kLow;
            peakLow = juce::jmax (peakLow, std::abs (lp2));

            // Durée d'une demi-période du grave : temps entre deux passages par zéro.
            z1 += (m - z1) * kZero;
            z2 += (z1 - z2) * kZero;
            ++sinceZero;
            if ((z2 > 1.0e-4f && ! positive) || (z2 < -1.0e-4f && positive))
            {
                positive = ! positive;
                half[1] = half[0];
                const float t = (float) sinceZero / sr;
                half[0] = t < 0.025f ? t : 0.0f;   // au-delà, c'est un silence, pas une note
                sinceZero = 0;
            }
        }

        // À appeler tous les kTick échantillons. 
        FastLevel tick() noexcept
        {
            pos = (pos + 1) % kSize;
            full[(size_t) pos] = peak;
            low[(size_t) pos] = peakLow;
            const float now = peak;
            peak = peakLow = 0.0f;

            const float h = juce::jlimit (0.003f, 0.014f, 1.25f * juce::jmax (half[0], half[1]));
            lowDb = toDb (maxOver (low, 2.0f * h)) + 3.0f;
            return { toDb (now), toDb (maxOver (full, h)), h };
        }

        // Plafond du niveau des graves : jamais sous le vrai niveau d'une bande.
        float lowCapDb() const noexcept { return lowDb; }

    private:
        static constexpr int kSize = 256;   // 28 ms jusqu'à 192 kHz

        float onePole (float hz) const noexcept { return 1.0f - std::exp (-juce::MathConstants<float>::twoPi * hz / sr); }
        static float toDb (float v) noexcept { return juce::Decibels::gainToDecibels (v, kSilenceDb); }
        float maxOver (const std::array<float, kSize>& a, float seconds) const noexcept
        {
            const int n = juce::jlimit (1, kSize, (int) std::ceil (seconds * sr / (float) kTick));
            float m = 0.0f;
            for (int i = 0; i < n; ++i)
                m = juce::jmax (m, a[(size_t) ((pos - i + kSize) % kSize)]);
            return m;
        }

        std::array<float, kSize> full {}, low {};
        float sr = 44100.0f, kLow = 0.0f, kZero = 0.0f;
        float peak = 0.0f, peakLow = 0.0f, lp1 = 0.0f, lp2 = 0.0f, z1 = 0.0f, z2 = 0.0f, lowDb = kSilenceDb;
        float half[2] {};
        int pos = 0, sinceZero = 0;
        bool positive = false;
    };
}
