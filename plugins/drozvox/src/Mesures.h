#pragma once
// Droz Vox : ce que le fil audio met a disposition des ecrans, et l'EQ 4 bandes des voix d'harmonie.
// Ecriture par le fil audio seulement, lecture par l'interface sans verrou : une valeur a moitie a jour
// ne fait qu'une image un peu fausse, jamais un blocage.

#include "Eq.h"

#include <atomic>

namespace vox
{
// Un anneau d'echantillons : l'interface en lit les derniers pour faire un spectre ou une trace.
struct Sonde
{
    static constexpr int taille = 8192;
    void ecrire (float v)
    {
        tampon[(size_t) (w & (taille - 1))].store (v, std::memory_order_relaxed);
        ++w;
        fin.store (w, std::memory_order_release);
    }
    // copie les n derniers echantillons (n <= taille)
    void lire (float* dst, int n) const
    {
        const int64_t e = fin.load (std::memory_order_acquire);
        for (int i = 0; i < n; ++i)
        {
            const int64_t k = e - n + i;
            dst[i] = k < 0 ? 0.0f : tampon[(size_t) (k & (taille - 1))].load (std::memory_order_relaxed);
        }
    }
    int64_t ecrits() const { return fin.load (std::memory_order_acquire); }

private:
    std::array<std::atomic<float>, taille> tampon {};
    int64_t w = 0;
    std::atomic<int64_t> fin { 0 };
};

// Historique du comp : par morceau de 256 echantillons, crete d'entree, crete de sortie, reduction de chaque etage.
struct HistoComp
{
    static constexpr int taille = 1024, morceau = 256;
    void pas (double entree, double sortie, double g1, double g2, double g3)
    {
        ci = std::max (ci, std::abs (entree));
        co = std::max (co, std::abs (sortie));
        r[0] = std::max (r[0], g1);
        r[1] = std::max (r[1], g2);
        r[2] = std::max (r[2], g3);
        if (++n < morceau)
            return;
        auto& c = cases[(size_t) (w & (taille - 1))];
        c[0].store ((float) ci, std::memory_order_relaxed);
        c[1].store ((float) co, std::memory_order_relaxed);
        for (size_t k = 0; k < 3; ++k)
            c[k + 2].store ((float) r[k], std::memory_order_relaxed);
        ++w;
        fin.store (w, std::memory_order_release);
        n = 0;
        ci = co = 0;
        r = {};
    }
    std::array<std::array<std::atomic<float>, 5>, taille> cases {};
    std::atomic<int64_t> fin { 0 };

private:
    int64_t w = 0;
    int n = 0;
    double ci = 0, co = 0;
    std::array<double, 3> r {};
};

// EQ d'une voix d'harmonie : plateau bas, deux cloches, plateau haut (comme la tranche du prototype).
constexpr int typeEqVoix[4] = { plateauBas, cloche, cloche, plateauHaut };

struct ReglageEqVoix
{
    double f = 1000, g = 0, q = 1;
};

class EqVoix
{
public:
    void preparer (double frequence, const std::array<ReglageEqVoix, 4>& r)
    {
        fs = frequence;
        a = 1 - std::exp (-16.0 / (0.02 * fs));
        for (size_t b = 0; b < 4; ++b)
        {
            l[b] = r[b];
            ic1[b] = ic2[b] = 0;
            calculer (b);
        }
        n = 0;
    }
    double pas (double x, const std::array<ReglageEqVoix, 4>& r)
    {
        if ((n++ & 15) == 0)
            for (size_t b = 0; b < 4; ++b)
            {
                l[b].f *= std::pow (clamp (r[b].f, 20.0, 20000.0) / l[b].f, a);
                l[b].g += a * (clamp (r[b].g, -18.0, 18.0) - l[b].g);
                l[b].q += a * (clamp (r[b].q, 0.3, 8.0) - l[b].q);
                calculer (b);
            }
        for (size_t b = 0; b < 4; ++b)
        {
            const auto& o = c[b];
            const double v3 = x - ic2[b], v1 = o.a1 * ic1[b] + o.a2 * v3, v2 = ic2[b] + o.a2 * ic1[b] + o.a3 * v3;
            ic1[b] = fini (2 * v1 - ic1[b]);
            ic2[b] = fini (2 * v2 - ic2[b]);
            x = o.m0 * x + o.m1 * v1 + o.m2 * v2;
        }
        return x;
    }

private:
    void calculer (size_t b) { coefsEq (typeEqVoix[b], fs, l[b].f, l[b].g, l[b].q, 1.0, true, c[b]); }
    double fs = 48000, a = 0;
    uint32_t n = 0;
    std::array<ReglageEqVoix, 4> l {};
    std::array<CoefsSvf, 4> c {};
    std::array<double, 4> ic1 {}, ic2 {};
};
} // namespace vox
