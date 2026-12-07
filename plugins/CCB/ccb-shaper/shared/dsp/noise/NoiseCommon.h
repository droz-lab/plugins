#pragma once

// Briques de base des generateurs de bruit CCB.
// Tout est temps reel : aucune allocation, aucun verrou, aucune dependance UI.
// Toutes les grandeurs sont exprimees en Hz / secondes / evenements par seconde,
// jamais "par echantillon" : le caractere est le meme de 44.1 a 192 kHz.

#include <cmath>
#include <cstdint>
#include <algorithm>

namespace ccb::noise
{

constexpr float kPi    = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float dbToGain (float db) noexcept { return std::exp (db * 0.11512925f); }
inline float gainToDb (float g) noexcept  { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }
inline float clamp01 (float v) noexcept   { return std::min (1.0f, std::max (0.0f, v)); }
inline float lerp (float a, float b, float t) noexcept { return a + (b - a) * t; }

/** Coefficient d'un filtre / lissage a un pole pour une constante de temps en secondes. */
inline float timeCoef (float seconds, float fs) noexcept
{
    return seconds <= 0.0f ? 1.0f : 1.0f - std::exp (-1.0f / (seconds * fs));
}

/** Coefficient d'un passe-bas a un pole pour une frequence de coupure en Hz. */
inline float freqCoef (float hz, float fs) noexcept
{
    return 1.0f - std::exp (-kTwoPi * std::min (hz, 0.49f * fs) / fs);
}

//==============================================================================
/** Generateur pseudo-aleatoire xorshift32 : rapide, sans etat global, seme.
    Meme graine = meme bruit (rendu identique a l'ecoute et a l'export). */
struct Rng
{
    uint32_t state = 0x9E3779B9u;

    void seed (uint32_t s) noexcept { state = s != 0 ? s : 0x9E3779B9u; }

    inline uint32_t nextU32() noexcept
    {
        state ^= state << 13; state ^= state >> 17; state ^= state << 5;
        return state;
    }
    /** [-1, 1[ */
    inline float bipolar() noexcept { return (float) (int32_t) nextU32() * (1.0f / 2147483648.0f); }
    /** [0, 1[ */
    inline float uni() noexcept { return (float) (nextU32() >> 8) * (1.0f / 16777216.0f); }
    /** Approximation gaussienne (somme de 4 uniformes), ecart-type ~1. */
    inline float gauss() noexcept { return (bipolar() + bipolar() + bipolar() + bipolar()) * 0.8660254f; }
};

//==============================================================================
/** Filtre a variables d'etat (Cytomic / TPT). Stable meme quand on module
    sa frequence a chaque bloc : ideal pour les tone et l'Env -> Tone. */
struct Svf
{
    float g = 0.0f, k = 1.4142f, a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
    float ic1 = 0.0f, ic2 = 0.0f;

    void reset() noexcept { ic1 = ic2 = 0.0f; }

    void set (float hz, float q, float fs) noexcept
    {
        hz = std::min (std::max (hz, 1.0f), 0.49f * fs);
        g  = std::tan (kPi * hz / fs);
        k  = 1.0f / std::max (q, 0.05f);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    struct Out { float lp, bp, hp; };

    inline Out tick (float v0) noexcept
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return { v2, v1, v0 - k * v1 - v2 };
    }

    inline float lp (float x) noexcept { return tick (x).lp; }
    inline float hp (float x) noexcept { return tick (x).hp; }
    inline float bp (float x) noexcept { return tick (x).bp; }

    /** Securite : un etat non fini (ne devrait jamais arriver) est remis a zero. */
    void sanitize() noexcept
    {
        if (! std::isfinite (ic1) || ! std::isfinite (ic2)) reset();
        if (std::abs (ic1) < 1.0e-15f) ic1 = 0.0f;
        if (std::abs (ic2) < 1.0e-15f) ic2 = 0.0f;
    }
};

//==============================================================================
/** Passe-bas a un pole. */
struct OnePole
{
    float a = 1.0f, z = 0.0f;
    void reset() noexcept { z = 0.0f; }
    void setHz (float hz, float fs) noexcept { a = freqCoef (hz, fs); }
    inline float lp (float x) noexcept { z += a * (x - z); return z; }
    inline float hp (float x) noexcept { return x - lp (x); }
};

//==============================================================================
/** Valeur aleatoire lente : nouvelle cible a intervalles aleatoires
    (en secondes), rejointe en douceur par deux lissages en serie.
    Sert aux variations d'intensite, au "souffle qui vit", aux derives. */
struct SlowRandom
{
    Rng rng;
    float target = 0.0f, s1 = 0.0f, s2 = 0.0f;
    float countdown = 0.0f;

    void reset (uint32_t seed) noexcept { rng.seed (seed); target = s1 = s2 = 0.0f; countdown = 0.0f; }

    /** rateHz : nombre moyen de nouvelles cibles par seconde. Sortie dans [-1, 1]. */
    inline float next (float rateHz, float fs) noexcept
    {
        countdown -= 1.0f;
        if (countdown <= 0.0f)
        {
            target = rng.bipolar();
            countdown = fs / std::max (rateHz, 0.01f) * (0.5f + rng.uni());
        }
        const float c = freqCoef (rateHz * 0.9f, fs);
        s1 += c * (target - s1);
        s2 += c * (s1 - s2);
        return s2;
    }
};

//==============================================================================
/** Evenement bref (clic, pop, crepitement) : impulsion a decroissance
    exponentielle definie en secondes. La forme d'onde est donc la meme
    quelle que soit la frequence d'echantillonnage. Plusieurs voix pour
    que les clics puissent se chevaucher. */
template <unsigned NumVoices>
struct ClickBank
{
    struct Voice { float ampL = 0.0f, ampR = 0.0f, decay = 0.0f; };
    Voice voices[NumVoices];
    unsigned nextVoice = 0;

    void reset() noexcept
    {
        for (auto& v : voices) v = {};
        nextVoice = 0;
    }

    void trigger (float ampL, float ampR, float tauSeconds, float fs) noexcept
    {
        auto& v = voices[nextVoice];
        nextVoice = (nextVoice + 1u) % NumVoices;
        v.ampL = ampL;
        v.ampR = ampR;
        v.decay = std::exp (-1.0f / std::max (1.0f, tauSeconds * fs));
    }

    inline void tick (float& l, float& r) noexcept
    {
        l = r = 0.0f;
        for (auto& v : voices)
        {
            l += v.ampL; r += v.ampR;
            v.ampL *= v.decay; v.ampR *= v.decay;
            if (std::abs (v.ampL) < 1.0e-6f) v.ampL = 0.0f;
            if (std::abs (v.ampR) < 1.0e-6f) v.ampR = 0.0f;
        }
    }
};

/** Probabilite par echantillon d'un evenement de Poisson de taux `perSecond`. */
inline float eventProbability (float perSecond, float fs) noexcept
{
    return std::min (1.0f, std::max (0.0f, perSecond) / fs);
}

} // namespace ccb::noise
