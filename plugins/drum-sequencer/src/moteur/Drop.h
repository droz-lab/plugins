#pragma once
#include <array>
// Drop et Freeze (0.12) : ce que la batterie joue pendant une montee, la respiration et l'impact.
// Fonctions pures du pas (rendu deterministe) : la meme montee rejoue toujours pareil a graine egale.
#include "Generateur.h"

#include <cmath>
#include <cstring>

namespace dds::drop
{
/** Ou en est la lecture au pas n : le pas de contenu (cycle recale sur le dernier drop, boucle du freeze)
    et, pendant une montee, sa progression. */
struct Temps
{
    int64_t m = 0;          // pas de contenu
    double montee = -1.0;   // 0..1 pendant la montee, -1 sinon
    bool souffle = false;   // respiration : silence juste avant l'impact
    bool impact = false;    // premier pas apres la montee
    int intensite = 3;      // 1 tres leger .. 5 abuse
    uint32_t sd = 1;        // graine du drop (chaque drop est un peu different)
};

/** Respiration en pas : aucune, 1 croche, 1 temps, 2 temps, 1 mesure. */
inline int pasRespiration (int choix, int N) noexcept
{
    const int bt = pasParTemps (N);
    switch (choix)
    {
        case 1: return std::max (1, bt / 2);
        case 2: return bt;
        case 3: return 2 * bt;
        case 4: return N;
        default: return 0;
    }
}

inline bool estCrash (const Kit& kit, int v) noexcept { return kit.son[v] != nullptr && std::strcmp (kit.son[v], "crash") == 0; }

/** La piste qui porte l'impact (crash du kit, sinon l'open hat). */
inline int pisteCrash (const Kit& kit) noexcept
{
    for (int v = 8; v < nbPistes; ++v)
        if (estCrash (kit, v))
            return v;
    return 6;
}

/** Montee : le kick s'efface, la caisse se resserre (noires, croches, doubles, rolls), les hats montent,
    les ghosts et les percus s'en vont. u = progression (0..1), I = intensite (1..5). */
inline Pas monter (Pas x, bool joue, int v, int s, int N, double t, int I, uint32_t sd, int crash) noexcept
{
    if (! joue)
        x.on = false;
    const int bt = pasParTemps (N);
    const double k = 0.75 + 0.5 * hash (static_cast<int64_t> (sd), 1, 1501); // chaque drop a sa propre courbe
    const double u = std::pow (borne (t, 0.0, 1.0), k);
    const auto vel = [] (double a) { return static_cast<uint8_t> (std::max (1.0, std::min (127.0, std::floor (a + 0.5)))); };
    if (v == 0 || v == 1)
    {
        if (I <= 1)
            return x;
        if (v == 1 && (u > 0.3 || I >= 5))
            x.on = false; // ghost kick (meme note que le kick, souvent)
        if (I >= 5)
        {
            // abuse : plus de kick pendant la montee, puis le kick suit la caisse sur le dernier quart
            x.on = false;
            if (v == 0 && u > 0.75 && s % std::max (1, bt / (u > 0.9 ? 4 : 2)) == 0)
            {
                x.on = true;
                x.vel = vel (70 + 57 * u);
                x.prob = 100;
                x.cd = 0;
                x.roll = 1;
            }
            return x;
        }
        // 0.12 (Zomban) : 4 juste au-dessus de 3, seul 5 est abuse
        static constexpr double coupe[5] = { 1.0, 1.0, 0.9, 0.78, 0.5 }, maigre[5] = { 1.0, 1.0, 0.7, 0.48, 0.15 };
        if (u >= coupe[I - 1])
            x.on = false;
        else if (u >= maigre[I - 1] && s % bt != 0)
            x.on = false;
        return x;
    }
    if (v == 2 || v == 4)
        x.span = 1; // un roll etale sur 2 pas tomberait sur les coups ajoutes au pas suivant
    if (v == 2)
    {
        static constexpr double depart[5] = { 0.82, 0.6, 0.32, 0.18, 0.0 }, force[5] = { 0.62, 0.7, 0.79, 0.89, 1.0 };
        const double d = depart[I - 1];
        if (u >= d)
        {
            const double w = (u - d) / std::max (1.0e-6, 1.0 - d);
            const int niv = std::min (I, 1 + static_cast<int> (std::floor (w * I)));
            const int entre = niv == 1 ? bt : (niv == 2 ? std::max (1, bt / 2) : 1);
            if (s % entre == 0)
            {
                x.on = true;
                x.prob = 100;
                x.cd = 0;
                x.span = 1;
                x.ecart = 0;
                x.roll = static_cast<uint8_t> (niv >= 5 ? 4 : (niv == 4 ? 2 : 1));
                x.vel = vel (45 + 82 * w * force[I - 1]);
                x.gl = 0;
            }
        }
        return x;
    }
    if (v == 3)
    {
        // la ghost note partage souvent la note MIDI de la caisse : elle se tait des que la caisse ajoute des coups
        static constexpr double depart[5] = { 0.82, 0.6, 0.32, 0.18, 0.0 };
        if (u >= depart[I - 1] || (I >= 2 && u > (I <= 3 ? 0.5 : 0.4)))
            x.on = false;
        return x;
    }
    if (v >= 4 && v <= 7)
    {
        if (v == crash)
            return x;
        if (v == 6 && I >= 3 && u > (I == 3 ? 0.7 : 0.6))
            x.on = false;
        if (v == 4 && I >= 4 && ! x.on && u > 0.5 && hash (static_cast<int64_t> (sd), s, 1502) < u * (I >= 5 ? 0.6 : 0.3))
        {
            x.on = true;
            x.prob = 100;
            x.cd = 0;
            x.roll = 1;
            x.vel = 60;
        }
        if (x.on)
        {
            static constexpr double monte[5] = { 0.3, 0.38, 0.45, 0.5, 0.5 };
            x.vel = vel (x.vel * (0.6 + monte[I - 1] * u));
        }
        return x;
    }
    if (v >= 8 && v < nbPistes && v != crash && x.on && hash (static_cast<int64_t> (sd), v * 64 + s, 1503) < u * std::array<double, 5> { 0.7, 1.4, 2.4, 3.6, 5.0 }[(size_t) (I - 1)] / 6.0)
        x.on = false;
    return x;
}

/** Impact : kick plein et crash (ou open hat) sur le premier pas ; a 5, tout cogne plus fort. */
inline Pas impacter (Pas x, int v, int I, int crash) noexcept
{
    if (v == 0 || (v == crash && I >= 2))
    {
        x.on = true;
        x.prob = 100;
        x.cd = 0;
        x.roll = 1;
        x.vel = static_cast<uint8_t> (v == 0 ? 127 : (I <= 3 ? 104 : 110) + 4 * I);
    }
    if (I >= 5 && x.on)
        x.vel = static_cast<uint8_t> (std::min (127, x.vel + 20));
    return x;
}

/** Courbes CC pendant la montee : elles s'ouvrent vers le haut (filtre, effet), d'autant plus que l'intensite est forte. */
inline int courbe (int val, double t, int I) noexcept
{
    if (t < 0.0)
        return val;
    static constexpr double ouverture[5] = { 0.1, 0.22, 0.36, 0.55, 0.75 };
    const double a = std::pow (borne (t, 0.0, 1.0), 1.3) * ouverture[std::clamp (I, 1, 5) - 1];
    return static_cast<int> (std::floor (val + (127 - val) * a + 0.5));
}
} // namespace dds::drop
