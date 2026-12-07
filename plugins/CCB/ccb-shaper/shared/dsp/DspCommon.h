#pragma once

// Petites briques DSP communes a toute la suite CCB.
// Aucune allocation, aucune dependance a l'interface : utilisables dans le fil audio.

#include <juce_core/juce_core.h>
#include <cmath>
#include <cstdint>

namespace ccb
{
namespace detail
{
    inline float dbToGain (float db) noexcept { return std::exp (db * 0.11512925f); }

    inline int nextPow2 (int v) noexcept { int p = 1; while (p < v) p <<= 1; return p; }

    /** Biquad en forme directe transposee II, coefficients RBJ ("Audio EQ Cookbook").
        Deux canaux. Pour des filtres fixes ou rarement modifies. */
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float s1[2] {}, s2[2] {};

        void reset() noexcept { s1[0] = s1[1] = s2[0] = s2[1] = 0.0f; }

        inline float process (float x, int ch) noexcept
        {
            const float y = b0 * x + s1[ch];
            s1[ch] = b1 * x - a1 * y + s2[ch];
            s2[ch] = b2 * x - a2 * y;
            return y;
        }

        void setIdentity() noexcept { b0 = 1.0f; b1 = b2 = a1 = a2 = 0.0f; }

        void setLowPass (double fs, double f, double q) noexcept
        {
            const double w = juce::MathConstants<double>::twoPi * clampFreq (fs, f) / fs;
            const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
            set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
        }

        void setHighPass (double fs, double f, double q) noexcept
        {
            const double w = juce::MathConstants<double>::twoPi * clampFreq (fs, f) / fs;
            const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
            set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
        }

        void setPeak (double fs, double f, double q, double gainDb) noexcept
        {
            const double A = std::pow (10.0, gainDb / 40.0);
            const double w = juce::MathConstants<double>::twoPi * clampFreq (fs, f) / fs;
            const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
            set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
        }

        void setHighShelf (double fs, double f, double gainDb) noexcept
        {
            // Pente S = 1. Avec +g puis -g a la meme frequence, les deux filtres
            // s'annulent exactement.
            const double A = std::pow (10.0, gainDb / 40.0);
            const double w = juce::MathConstants<double>::twoPi * clampFreq (fs, f) / fs;
            const double c = std::cos (w), al = std::sin (w) / 2.0 * std::sqrt (2.0);
            const double sq = 2.0 * std::sqrt (A) * al;
            set (A * ((A + 1) + (A - 1) * c + sq),
                 -2 * A * ((A - 1) + (A + 1) * c),
                 A * ((A + 1) + (A - 1) * c - sq),
                 (A + 1) - (A - 1) * c + sq,
                 2 * ((A - 1) - (A + 1) * c),
                 (A + 1) - (A - 1) * c - sq);
        }

    private:
        static double clampFreq (double fs, double f) noexcept { return juce::jlimit (5.0, 0.45 * fs, f); }

        void set (double nb0, double nb1, double nb2, double a0, double na1, double na2) noexcept
        {
            b0 = (float) (nb0 / a0); b1 = (float) (nb1 / a0); b2 = (float) (nb2 / a0);
            a1 = (float) (na1 / a0); a2 = (float) (na2 / a0);
        }
    };

    /** Filtre a variable d'etat "TPT" (Zavalishin / Simper), deux canaux.
        Reste stable quand on module sa frequence en continu : c'est lui qu'on
        utilise pour les filtres reglables par l'utilisateur. */
    struct Svf
    {
        float g = 0.0f, k = 1.414f, a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
        float ic1[2] {}, ic2[2] {};

        void reset() noexcept { ic1[0] = ic1[1] = ic2[0] = ic2[1] = 0.0f; }

        void set (double fs, double f, double q) noexcept
        {
            const double fc = juce::jlimit (5.0, 0.49 * fs, f);
            g  = (float) std::tan (juce::MathConstants<double>::pi * fc / fs);
            k  = (float) (1.0 / q);
            a1 = 1.0f / (1.0f + g * (g + k));
            a2 = g * a1;
            a3 = g * a2;
        }

        /** Calcule les deux sorties a la fois. */
        inline void tick (float x, int ch, float& low, float& high) noexcept
        {
            const float v3 = x - ic2[ch];
            const float v1 = a1 * ic1[ch] + a2 * v3;
            const float v2 = ic2[ch] + a2 * ic1[ch] + a3 * v3;
            ic1[ch] = 2.0f * v1 - ic1[ch];
            ic2[ch] = 2.0f * v2 - ic2[ch];
            low  = v2;
            high = x - k * v1 - v2;
        }

        inline float lowPass  (float x, int ch) noexcept { float l, h; tick (x, ch, l, h); return l; }
        inline float highPass (float x, int ch) noexcept { float l, h; tick (x, ch, l, h); return h; }
    };

    /** Generateur pseudo-aleatoire seme : meme graine = meme bruit.
        Le rendu est donc identique a l'ecoute et a l'export. */
    struct Noise
    {
        uint32_t state = 0x9E3779B9u;
        void seed (uint32_t s) noexcept { state = s != 0 ? s : 0x9E3779B9u; }
        inline float next() noexcept // [-1, 1]
        {
            state ^= state << 13; state ^= state >> 17; state ^= state << 5;
            return (float) (state * (1.0 / 2147483648.0)) - 1.0f;
        }
    };
} // namespace detail
} // namespace ccb
