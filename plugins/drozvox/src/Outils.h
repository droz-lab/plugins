#pragma once
// Petits outils communs aux modules de Droz Vox (traduction du prototype carnet/yoy/drozvox-prototype).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vox
{
constexpr double pi = 3.14159265358979323846;

template <typename T>
inline T clamp (T x, T a, T b) { return x < a ? a : (x > b ? b : x); }
inline double dbToGain (double db) { return std::exp (db * 0.11512925464970229); }
inline double gainToDb (double g, double plancher = 1.0e-7) { return 8.685889638065035 * std::log (std::max (g, plancher)); }
inline double alphaFor (double s, double fs) { return 1.0 - std::exp (-1.0 / (std::max (s, 1.0e-7) * fs)); }
inline double lerp (double a, double b, double t) { return a + (b - a) * t; }
inline double fini (double x) { return std::isfinite (x) ? x : 0.0; }
inline double sgn (double x) { return x > 0.0 ? 1.0 : (x < 0.0 ? -1.0 : 0.0); }
inline void sain (double& x, double petit = 1.0e-25)
{
    if (! std::isfinite (x) || std::abs (x) < petit)
        x = 0.0;
}

inline double hermite (double xm1, double x0, double x1, double x2, double t)
{
    const double c1 = 0.5 * (x1 - xm1), c2 = xm1 - 2.5 * x0 + 2.0 * x1 - 0.5 * x2, c3 = 0.5 * (x2 - xm1) + 1.5 * (x0 - x1);
    return ((c3 * t + c2) * t + c1) * t + x0;
}

inline int puissance2 (int v)
{
    int p = 1;
    while (p < v)
        p <<= 1;
    return p;
}

// Anneau d'echantillons indexe par un temps absolu (int64). Taille puissance de 2.
struct Anneau
{
    std::vector<float> d;
    int64_t masque = 0;
    void preparer (int taille)
    {
        const int n = puissance2 (std::max (16, taille));
        d.assign ((size_t) n, 0.0f);
        masque = n - 1;
    }
    void vider() { std::fill (d.begin(), d.end(), 0.0f); }
    float& operator[] (int64_t t) { return d[(size_t) (t & masque)]; }
    float at (int64_t t) const { return d[(size_t) (t & masque)]; }
    double lire (double t) const // Hermite 4 points
    {
        const double fl = std::floor (t);
        const auto i = (int64_t) fl;
        return hermite (at (i - 1), at (i), at (i + 1), at (i + 2), t - fl);
    }
};

// SVF TPT (Simper), stereo. Sortie = m0*x + m1*v1 + m2*v2.
struct Svf
{
    double ic1[2] {}, ic2[2] {};
    double g = 0, k = 1, a1 = 1, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0;
    void freq (double fs, double f, double q)
    {
        const double fc = clamp (f, 5.0, 0.49 * fs);
        g = std::tan (pi * fc / fs);
        k = 1.0 / std::max (0.05, q);
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void lp (double fs, double f, double q) { freq (fs, f, q); m0 = 0; m1 = 0; m2 = 1; }
    void hp (double fs, double f, double q) { freq (fs, f, q); m0 = 1; m1 = -k; m2 = -1; }
    void ap (double fs, double f, double q) { freq (fs, f, q); m0 = 1; m1 = -2 * k; m2 = 0; }
    double run (double x, int c)
    {
        const double v3 = x - ic2[c], v1 = a1 * ic1[c] + a2 * v3, v2 = ic2[c] + a2 * ic1[c] + a3 * v3;
        ic1[c] = 2 * v1 - ic1[c];
        ic2[c] = 2 * v2 - ic2[c];
        return m0 * x + m1 * v1 + m2 * v2;
    }
    void vider() { ic1[0] = ic1[1] = ic2[0] = ic2[1] = 0; }
    void nettoyer()
    {
        for (int c = 0; c < 2; ++c)
        {
            sain (ic1[c], 1.0e-20);
            sain (ic2[c], 1.0e-20);
        }
    }
};

// Biquad RBJ en forme transposee, 2 canaux.
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, s1[2] {}, s2[2] {};
    void passeBas (double fs, double f, double q)
    {
        const double w = 2 * pi * clamp (f, 5.0, 0.45 * fs) / fs, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
        b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    void passeHaut (double fs, double f, double q)
    {
        const double w = 2 * pi * clamp (f, 5.0, 0.45 * fs) / fs, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
        b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    double run (double x, int c)
    {
        const double y = b0 * x + s1[c];
        s1[c] = b1 * x - a1 * y + s2[c];
        s2[c] = b2 * x - a2 * y;
        return y;
    }
    void vider() { s1[0] = s1[1] = s2[0] = s2[1] = 0; }
    void nettoyer()
    {
        for (int c = 0; c < 2; ++c)
        {
            sain (s1[c], 1.0e-20);
            sain (s2[c], 1.0e-20);
        }
    }
};

// Lissage exponentiel d'une valeur.
struct Lisse
{
    double v = 0, a = 1;
    void regler (double secondes, double fs) { a = alphaFor (secondes, fs); }
    double vers (double cible) { v += a * (cible - v); return v; }
};
} // namespace vox
