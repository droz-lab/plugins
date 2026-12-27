// Edition d'une grille au temps (demande de Zomban du 2026-12-12) : une case = une mesure, divisible en 2, 3 ou 4 ;
// un accord de 2 mesures prend 2 cases (un seul accord, tenu), un accord rejoue a chaque mesure fait 2 accords.
// C++ pur, sans JUCE, teste dans moteur_tests. Les durees sont en ticks : ticksMesure par mesure.
#pragma once

#include <droz/boson.h>

#include <algorithm>
#include <array>
#include <cstdint>

namespace cosmo
{
namespace b = droz::boson;

constexpr int ticksMesure = 48;   // dans Cosmogony, la duree d'un pas est en ticks : 48 par mesure (divisible par 2, 3, 4)
constexpr int maxPasGrille = 256; // « a l'infini » : 256 accords par grille (Boson n'en publie que 32, depuis celui qui joue)

/** Une grille d'accords en degres, au temps : chaque pas a sa duree en ticks (ticksMesure par mesure). */
struct Grille
{
    std::array<b::Accord, maxPasGrille> pas {};
    uint16_t nb = 0;

    /** Longueur en mesures (0 = grille sans pas). */
    double longueurMesures() const noexcept
    {
        int t = 0;
        for (int i = 0; i < nb; ++i)
            t += pas[(size_t) i].duree;
        return t / (double) ticksMesure;
    }
    bool operator== (const Grille& o) const noexcept
    {
        if (nb != o.nb) return false;
        for (int i = 0; i < nb; ++i)
        {
            const auto& x = pas[(size_t) i]; const auto& y = o.pas[(size_t) i];
            if (x.degre != y.degre || x.alteration != y.alteration || x.qualite != y.qualite || x.ajouts != y.ajouts
                || x.duree != y.duree || x.tenu != y.tenu || x.octave != y.octave)
                return false;
        }
        return true;
    }
};

/** Une grille neuve : 4 mesures vides (« la grille fait 4 accords de base »). */
inline Grille grilleNeuve() noexcept
{
    Grille g;
    g.nb = 4;
    for (int i = 0; i < 4; ++i)
    {
        g.pas[(size_t) i].degre = 0;
        g.pas[(size_t) i].duree = (uint16_t) ticksMesure;
    }
    return g;
}

namespace edition
{
constexpr int T = ticksMesure;

inline int total (const Grille& g) noexcept
{
    int t = 0;
    for (int i = 0; i < g.nb; ++i)
        t += g.pas[(size_t) i].duree;
    return t;
}

inline int mesures (const Grille& g) noexcept { return (total (g) + T - 1) / T; }

/** Le pas qui couvre le tick t, et son debut. -1 au-dela de la fin. */
inline int pasA (const Grille& g, int t, int& debut) noexcept
{
    int x = 0;
    for (int i = 0; i < g.nb; ++i)
    {
        const int d = g.pas[(size_t) i].duree;
        if (t < x + d) { debut = x; return i; }
        x += d;
    }
    debut = x;
    return -1;
}

/** En combien de cases la mesure b est divisee : la plus petite division (1, 2, 3, 4) qui porte toutes ses frontieres. */
inline int division (const Grille& g, int b) noexcept
{
    for (int n = 1; n <= 4; ++n)
    {
        bool ok = true;
        int x = 0;
        for (int i = 0; i < g.nb && ok; ++i)
        {
            x += g.pas[(size_t) i].duree;
            const int dans = x - b * T;
            if (dans > 0 && dans < T && dans % (T / n) != 0)
                ok = false;
        }
        if (ok)
            return n;
    }
    return 4;
}

/** Assure une frontiere de pas au tick t (le pas coupe est rejoue a partir de t). Faux si la grille est pleine. */
inline bool couper (Grille& g, int t) noexcept
{
    int debut = 0;
    const int i = pasA (g, t, debut);
    if (i < 0 || debut == t)
        return true;
    if (g.nb >= maxPasGrille)
        return false;
    for (int k = g.nb; k > i + 1; --k)
        g.pas[(size_t) k] = g.pas[(size_t) (k - 1)];
    ++g.nb;
    auto& a = g.pas[(size_t) i];
    auto& b = g.pas[(size_t) (i + 1)];
    b = a;
    b.tenu = 0;
    b.duree = (uint16_t) (debut + a.duree - t);
    a.duree = (uint16_t) (t - debut);
    return true;
}

inline void retirer (Grille& g, int i) noexcept
{
    for (int k = i; k + 1 < g.nb; ++k)
        g.pas[(size_t) k] = g.pas[(size_t) (k + 1)];
    g.pas[(size_t) (g.nb - 1)] = droz::boson::Accord {};
    --g.nb;
}

/** [t0, t1) devient un seul accord a. */
inline bool poser (Grille& g, int t0, int t1, droz::boson::Accord a) noexcept
{
    if (t1 <= t0 || ! couper (g, t0) || ! couper (g, t1))
        return false;
    int debut = 0;
    const int i = pasA (g, t0, debut);
    if (i < 0)
        return false;
    while (i + 1 < g.nb && debut + g.pas[(size_t) i].duree < t1)
    {
        g.pas[(size_t) i].duree = (uint16_t) (g.pas[(size_t) i].duree + g.pas[(size_t) (i + 1)].duree);
        retirer (g, i + 1);
    }
    a.duree = (uint16_t) (t1 - t0);
    a.tenu = 0;
    g.pas[(size_t) i] = a;
    return true;
}

/** La case [t0, t1) prolonge l'accord d'avant (tenu, pas rejoue). */
inline bool tenir (Grille& g, int t0, int t1) noexcept
{
    if (t0 <= 0 || ! couper (g, t1) || ! couper (g, t0))
        return false;
    int debut = 0;
    const int i = pasA (g, t0, debut);
    if (i <= 0)
        return false;
    // la case et ce qui la compose jusqu'a t1 rejoignent le pas d'avant
    while (i < g.nb && debut < t1)
    {
        const int d = g.pas[(size_t) i].duree;
        g.pas[(size_t) (i - 1)].duree = (uint16_t) (g.pas[(size_t) (i - 1)].duree + d);
        retirer (g, i);
        debut += d;
    }
    return true;
}

/** La case rejoue l'accord d'avant (meme accord, attaque de nouveau). */
inline bool rejouer (Grille& g, int t0, int t1) noexcept
{
    if (t0 <= 0)
        return false;
    int debut = 0;
    const int avant = pasA (g, t0 - 1, debut);
    if (avant < 0)
        return false;
    return poser (g, t0, t1, g.pas[(size_t) avant]);
}

/** Divise la mesure b en n cases : les frontieres qui ne tombent pas sur la nouvelle division disparaissent (tenu). */
inline void diviser (Grille& g, int b, int n) noexcept
{
    n = std::clamp (n, 1, 4);
    for (bool encore = true; encore;)
    {
        encore = false;
        int x = 0;
        for (int i = 0; i + 1 < g.nb; ++i)
        {
            x += g.pas[(size_t) i].duree;
            const int dans = x - b * T;
            if (dans > 0 && dans < T && dans % (T / n) != 0)
            {
                g.pas[(size_t) i].duree = (uint16_t) (g.pas[(size_t) i].duree + g.pas[(size_t) (i + 1)].duree);
                retirer (g, i + 1);
                encore = true;
                break;
            }
        }
    }
}

/** Ajoute une mesure vide apres la mesure b (b = -1 : au debut ; b >= mesures : a la fin). */
inline bool insererMesure (Grille& g, int b) noexcept
{
    const int t = std::clamp ((b + 1) * T, 0, total (g));
    if (g.nb >= maxPasGrille || ! couper (g, t))
        return false;
    int debut = 0;
    int i = pasA (g, t, debut);
    if (i < 0) i = g.nb;
    for (int k = g.nb; k > i; --k)
        g.pas[(size_t) k] = g.pas[(size_t) (k - 1)];
    ++g.nb;
    g.pas[(size_t) i] = droz::boson::Accord {};
    g.pas[(size_t) i].degre = 0;
    g.pas[(size_t) i].duree = (uint16_t) T;
    return true;
}

/** Retire la mesure b (il en reste toujours une). */
inline bool supprimerMesure (Grille& g, int b) noexcept
{
    if (mesures (g) <= 1 || ! couper (g, b * T) || ! couper (g, (b + 1) * T))
        return false;
    int debut = 0;
    int i = pasA (g, b * T, debut);
    int enleve = 0;
    while (i >= 0 && i < g.nb && enleve < T)
    {
        enleve += g.pas[(size_t) i].duree;
        retirer (g, i);
    }
    return true;
}

inline Grille neuve() noexcept { return grilleNeuve(); }

inline bool vide (const Grille& g) noexcept
{
    for (int i = 0; i < g.nb; ++i)
        if (g.pas[(size_t) i].degre != 0)
            return false;
    return true;
}
} // namespace edition
} // namespace cosmo
