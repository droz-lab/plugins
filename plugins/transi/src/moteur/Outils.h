#pragma once

// Petites briques de calcul du moteur : hasard seme, filtre a variable d'etat, un pole. Les trois premieres viennent
// du synthe IDGems de yoy (Core/Dsp.h, avec son accord).

#include <juce_core/juce_core.h>
#include <cmath>
#include <cstdint>

namespace transi
{
struct Rng
{
    uint32_t s = 0x9E3779B9u;
    void seed (uint32_t v) noexcept { s = v ? v : 0x1234567u; }
    uint32_t next() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() noexcept { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
    float bi() noexcept { return uni() * 2.0f - 1.0f; }
};

inline float hash01 (uint32_t x) noexcept
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return (float) (x >> 8) * (1.0f / 16777216.0f);
}

/** Bruit lisse, 0..1 (derives lentes). */
inline float smoothNoise (double t, uint32_t seed) noexcept
{
    const auto i = (int64_t) std::floor (t);
    const float f = (float) (t - (double) i);
    const float a = hash01 ((uint32_t) i * 747796405u + seed * 2891336453u);
    const float b = hash01 ((uint32_t) (i + 1) * 747796405u + seed * 2891336453u);
    return a + (b - a) * (f * f * (3.0f - 2.0f * f));
}

/** Filtre a variable d'etat (TPT), stereo. */
struct SVF
{
    float g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0, ic1[2] {}, ic2[2] {}, lp = 0, bp = 0, hp = 0;
    void set (double sr, float fc, float q) noexcept
    {
        fc = juce::jlimit (5.0f, (float) (sr * 0.49), fc);
        g = (float) std::tan (juce::MathConstants<double>::pi * fc / sr);
        k = 1.0f / juce::jmax (0.05f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void reset() noexcept { ic1[0] = ic1[1] = ic2[0] = ic2[1] = 0; }
    void tick (int ch, float v0) noexcept
    {
        const float v3 = v0 - ic2[ch], v1 = a1 * ic1[ch] + a2 * v3, v2 = ic2[ch] + a2 * ic1[ch] + a3 * v3;
        ic1[ch] = 2.0f * v1 - ic1[ch];
        ic2[ch] = 2.0f * v2 - ic2[ch];
        lp = v2; bp = v1; hp = v0 - k * v1 - v2;
    }
    float lowpass (int ch, float x) noexcept { tick (ch, x); return lp; }
    float highpass (int ch, float x) noexcept { tick (ch, x); return hp; }
    float bandpass (int ch, float x) noexcept { tick (ch, x); return bp; }
};

struct OnePole
{
    float z[2] {}, a = 0.0f; // a : ce qui reste de l'ancien a chaque echantillon
    void setCutoff (double sr, float hz) noexcept { a = (float) std::exp (-juce::MathConstants<double>::twoPi * juce::jmax (1.0f, hz) / sr); }
    float lp (int ch, float x) noexcept { z[ch] = x + (z[ch] - x) * a; return z[ch]; }
    void reset() noexcept { z[0] = z[1] = 0; }
};

/** Lecture entre deux echantillons (Hermite, 4 points). Hors du son : silence. */
inline float hermite (const float* d, int len, double pos) noexcept
{
    const double fl = std::floor (pos);
    if (fl < -2.0 || fl > (double) len)
        return 0.0f;
    const int i = (int) fl;
    const float f = (float) (pos - fl);
    auto at = [d, len] (int k) { return k >= 0 && k < len ? d[k] : 0.0f; };
    const float xm1 = at (i - 1), x0 = at (i), x1 = at (i + 1), x2 = at (i + 2);
    const float c1 = 0.5f * (x1 - xm1), c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
}

inline float gainDe (float db, float bas = -60.0f) noexcept { return db <= bas + 0.01f ? 0.0f : std::pow (10.0f, db * 0.05f); }
} // namespace transi
