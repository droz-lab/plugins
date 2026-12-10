#pragma once
// Droz Vox, module EQ dynamique (port de drozvox-eq.js). 8 bandes en serie, SVF TPT (Simper).
// Bande dynamique (cloche, plateaux) : detecteur passe-bande sur l'entree, 2:1 avec genou de 6 dB, bornee par la Plage.
// Reglages lisses, coefficients tous les 16 echantillons (compteur global : independant de la taille des blocs).
// Changement de type, de pente, allumage : fondu de 5 ms. Latence nulle.

#include "Outils.h"

namespace vox
{
constexpr int nbBandesEq = 8;
enum TypeEq { cloche = 0, plateauBas, plateauHaut, coupeBas, coupeHaut, coupeBande };

struct BandeEq
{
    bool on = false;
    int type = cloche;
    double f = 1000, g = 0, q = 1;
    int pente = 24;
    bool dyn = false;
    double plage = -6, seuil = -30;
};

struct ReglagesEq
{
    bool on = true;
    double sortie = 0;
    std::array<BandeEq, nbBandesEq> b {};
};

inline bool estCoupe (int t) { return t == coupeBas || t == coupeHaut; }
inline bool estDynamique (int t) { return t == cloche || t == plateauBas || t == plateauHaut; }
inline int etagesPente (int pente) { return pente == 12 ? 1 : (pente == 48 ? 4 : 2); }
inline double qEtage (int pente, int s)
{
    static const double q12[1] = { 0.70710678 }, q24[2] = { 0.5412, 1.3066 }, q48[4] = { 0.5098, 0.6013, 0.9000, 2.5629 };
    return pente == 12 ? q12[0] : (pente == 48 ? q48[s] : q24[s]);
}

struct CoefsSvf
{
    double g = 0, k = 1, a1 = 1, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0;
};

inline void coefsEq (int type, double fs, double f, double gDb, double q, double qEt, bool dernier, CoefsSvf& o)
{
    const double fc = clamp (f, 10.0, 0.49 * fs), t = std::tan (pi * fc / fs);
    double g = t, k = 1.0 / std::max (0.025, q), m0 = 1, m1 = 0, m2 = 0;
    if (type == cloche)
    {
        const double A = std::pow (10.0, gDb / 40.0);
        k = 1.0 / (std::max (0.025, q) * A);
        m1 = k * (A * A - 1);
    }
    else if (type == plateauBas)
    {
        const double A = std::pow (10.0, gDb / 40.0);
        g = t / std::sqrt (A);
        k = 1.0 / std::max (0.025, q);
        m1 = k * (A - 1);
        m2 = A * A - 1;
    }
    else if (type == plateauHaut)
    {
        const double A = std::pow (10.0, gDb / 40.0);
        g = t * std::sqrt (A);
        k = 1.0 / std::max (0.025, q);
        m0 = A * A;
        m1 = k * (1 - A) * A;
        m2 = 1 - A * A;
    }
    else if (type == coupeBande)
        m1 = -k;
    else
    {
        const double qq = dernier ? qEt * std::max (0.1, q) / 0.70710678 : qEt;
        k = 1.0 / qq;
        if (type == coupeBas)
        {
            m0 = 1;
            m1 = -k;
            m2 = -1;
        }
        else
        {
            m0 = 0;
            m1 = 0;
            m2 = 1;
        }
    }
    o.g = g;
    o.k = k;
    o.a1 = 1 / (1 + g * (g + k));
    o.a2 = g * o.a1;
    o.a3 = g * o.a2;
    o.m0 = m0;
    o.m1 = m1;
    o.m2 = m2;
}

// Reponse en amplitude d'une bande a la frequence fr (pour l'ecran ; meme calcul que l'audio).
inline double reponseEq (const BandeEq& b, double fr, double fs, double gDb)
{
    const int nEt = estCoupe (b.type) ? etagesPente (b.pente) : 1;
    double mag = 1;
    CoefsSvf o;
    for (int s = 0; s < nEt; ++s)
    {
        coefsEq (b.type, fs, b.f, gDb, b.q, estCoupe (b.type) ? qEtage (b.pente, s) : 1.0, s == nEt - 1, o);
        const double W = std::tan (pi * std::min (fr, 0.4999 * fs) / fs) / o.g;
        const double dr = 1 - W * W, di = o.k * W, d2 = dr * dr + di * di;
        const double v1r = (W * di) / d2, v1i = (W * dr) / d2, v2r = dr / d2, v2i = -di / d2;
        const double hr = o.m0 + o.m1 * v1r + o.m2 * v2r, hi = o.m1 * v1i + o.m2 * v2i;
        mag *= std::sqrt (hr * hr + hi * hi);
    }
    return mag;
}

class EqDyn
{
public:
    static constexpr int sous = 16;

    void preparer (double frequence, const ReglagesEq& r)
    {
        fs = frequence;
        aS = alphaFor (0.02, fs);
        aSub = 1 - std::exp (-sous / (0.02 * fs));
        pasFondu = 1 / (0.005 * fs);
        aDyn = 1 - std::exp (-sous / (0.002 * fs));
        att = alphaFor (0.005, fs);
        rel = alphaFor (0.08, fs);
        k = 0;
        on = r.on ? 1 : 0;
        sortieG = dbToGain (clamp (r.sortie, -24.0, 24.0));
        for (int i = 0; i < nbBandesEq; ++i)
        {
            auto& B = bd[(size_t) i];
            B = Bande();
            B.r = r.b[(size_t) i];
            if (! B.r.on)
                continue;
            structure (B);
            B.f = B.r.f;
            B.g = B.r.g;
            B.q = B.r.q;
            B.mix = B.vise = 1;
            coefsBande (B, B.g);
        }
    }

    // Echantillon stereo en place.
    void pas (double& x0, double& x1, const ReglagesEq& r)
    {
        if (--k <= 0)
        {
            k = sous;
            controle (r);
        }
        on += aS * ((r.on ? 1.0 : 0.0) - on);
        sortieG += aS * (dbToGain (clamp (r.sortie, -24.0, 24.0)) - sortieG);
        double y0 = x0, y1 = x1;
        for (auto& B : bd)
        {
            if (B.mix != B.vise)
                B.mix = B.mix < B.vise ? std::min (B.vise, B.mix + pasFondu) : std::max (B.vise, B.mix - pasFondu);
            if (B.mix <= 0)
                continue;
            if (estDynamique (B.type))
            {
                const double a = std::max (std::abs (B.det.run (x0, 0)), std::abs (B.det.run (x1, 1)));
                B.env += (a > B.env ? att : rel) * (a - B.env);
            }
            double z0 = y0, z1 = y1;
            for (int s = 0; s < B.nEt; ++s)
            {
                z0 = B.et[(size_t) s].run (z0, 0);
                z1 = B.et[(size_t) s].run (z1, 1);
            }
            y0 += B.mix * (z0 - y0);
            y1 += B.mix * (z1 - y1);
        }
        x0 = fini (x0 + on * (y0 * sortieG - x0));
        x1 = fini (x1 + on * (y1 * sortieG - x1));
    }

    // Mesures pour l'ecran : gain effectif (statique + dynamique) de chaque bande.
    double gainEffectif (int i) const { return bd[(size_t) i].gEff; }

private:
    struct Bande
    {
        BandeEq r;
        std::array<Svf, 4> et {};
        Svf det;
        int type = cloche, pente = 24, nEt = 1;
        double mix = 0, vise = 0, f = 1000, g = 0, q = 1, env = 0, dyn = 0, gEff = 0, niv = -120;
    };

    void structure (Bande& B)
    {
        B.type = B.r.type;
        B.pente = B.r.pente;
        B.nEt = estCoupe (B.type) ? etagesPente (B.pente) : 1;
        for (auto& e : B.et)
            e.vider();
        B.det.vider();
        B.env = 0;
    }

    void coefsBande (Bande& B, double gDb)
    {
        CoefsSvf o;
        for (int s = 0; s < B.nEt; ++s)
        {
            coefsEq (B.type, fs, B.f, gDb, B.q, estCoupe (B.type) ? qEtage (B.pente, s) : 1.0, s == B.nEt - 1, o);
            auto& e = B.et[(size_t) s];
            e.g = o.g; e.k = o.k; e.a1 = o.a1; e.a2 = o.a2; e.a3 = o.a3; e.m0 = o.m0; e.m1 = o.m1; e.m2 = o.m2;
        }
        coefsEq (coupeBande, fs, B.f, 0, B.q, 1, true, o);
        auto& d = B.det;
        d.g = o.g; d.k = o.k; d.a1 = o.a1; d.a2 = o.a2; d.a3 = o.a3; d.m0 = 0; d.m1 = o.k; d.m2 = 0; // passe-bande, 0 dB au centre
    }

    void controle (const ReglagesEq& reg)
    {
        for (int i = 0; i < nbBandesEq; ++i)
        {
            auto& B = bd[(size_t) i];
            B.r = reg.b[(size_t) i];
            const auto& r = B.r;
            const double cibleB = r.on ? 1.0 : 0.0;
            if (B.mix > 0)
                B.niv = gainToDb (B.env);
            bool change = r.on && (r.type != B.type || (estCoupe (r.type) && r.pente != B.pente));
            if (change && B.mix <= 0)
            {
                structure (B);
                B.f = r.f; B.g = r.g; B.q = r.q; B.dyn = 0;
                change = false;
            }
            B.vise = change ? 0 : cibleB;
            if (B.mix <= 0 && B.vise <= 0)
            {
                B.gEff = 0;
                continue;
            }
            if (B.mix <= 0)
            {
                structure (B);
                B.f = r.f; B.g = r.g; B.q = r.q; B.dyn = 0;
            }
            B.f *= std::pow (clamp (r.f, 10.0, 0.49 * fs) / B.f, aSub);
            B.g += aSub * (clamp (r.g, -30.0, 30.0) - B.g);
            B.q *= std::pow (clamp (r.q, 0.1, 40.0) / B.q, aSub);
            double dd = 0;
            if (estDynamique (B.type) && r.dyn)
            {
                const double over = B.niv - r.seuil, kn = 6;
                dd = over <= -kn / 2 ? 0 : (over < kn / 2 ? (over + kn / 2) * (over + kn / 2) / (4 * kn) : over * 0.5);
                dd = std::min (std::abs (r.plage), dd) * sgn (r.plage);
            }
            B.dyn += aDyn * (dd - B.dyn);
            const double gd = B.g + B.dyn;
            B.gEff = estDynamique (B.type) ? gd : 0;
            coefsBande (B, clamp (gd, -36.0, 36.0));
            for (auto& e : B.et)
                e.nettoyer();
            B.det.nettoyer();
            if (! std::isfinite (B.env))
                B.env = 0;
            if (! std::isfinite (B.dyn))
                B.dyn = 0;
        }
    }

    double fs = 48000, aS = 0, aSub = 0, pasFondu = 0, aDyn = 0, att = 0, rel = 0, on = 1, sortieG = 1;
    int k = 0;
    std::array<Bande, nbBandesEq> bd {};
};
} // namespace vox
