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
    int mesure = 0;         // 0.13 : mesure de la montee (0 = la premiere)
    int nbMesures = 1;      // 0.13 : longueur de la montee en mesures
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

//==============================================================================
// 0.13 (Zomban) : des phrases dans la montee, sans casser son fil. Le fil : la densite de la caisse (monter) monte
// d'un bout a l'autre de la montee, sans a-coup. Les phrases deplacent ses coups (sur les toms, en 3-3-2, en reponse...).
// Une phrase s'ecrit sur une unite de 1, 2 ou 4 mesures (4 dans une montee de 8 mesures et plus, 2 a partir de 4) :
// les toms descendent sur toute l'unite, la reponse repond a l'appel de l'unite, le 3-3-2 se poursuit d'une mesure a
// l'autre. Toute la montee a un theme (une phrase tiree une fois) ; les unites suivent une forme A A B A : le theme,
// le theme, un contraste, le theme. La derniere unite finit par un break de batteur ou par le roulement droit.

enum Phrase : int { droite, toms, troisTroisDeux, reponse, trou, batteurFin, nbPhrases };

/** Mesures par unite de phrase. */
inline int mesuresParUnite (int nb) noexcept { return nb >= 8 ? 4 : (nb >= 4 ? 2 : 1); }

inline int phraseTiree (uint32_t sd, int cle, int I, int sauf) noexcept
{
    // pas de "batteur" ni de "trou" comme theme : ils restent des ponctuations
    const double w[nbPhrases] = { 2.0, 2.0 + 0.3 * I, 1.5, 1.5, 0.0, 0.0 };
    double somme = 0.0;
    for (int i = 0; i < nbPhrases; ++i)
        somme += i == sauf ? 0.0 : w[i];
    double u = hash (static_cast<int64_t> (sd), cle, 1612) * somme;
    for (int i = 0; i < nbPhrases; ++i)
        if (i != sauf && (u -= w[i]) < 0.0)
            return i;
    return droite;
}

/** La phrase de l'unite qui contient la mesure k d'une montee de nb mesures. */
inline int phraseDe (uint32_t sd, int k, int nb, int I) noexcept
{
    const int G = mesuresParUnite (nb), nu = std::max (1, (nb + G - 1) / G), u = std::min (k / G, nu - 1);
    const int theme = phraseTiree (sd, 1, I, -1);
    if (nu == 1)
        return hash (static_cast<int64_t> (sd), 1610) < 0.3 + 0.1 * I ? batteurFin : theme;
    if (u == nu - 1)
        return hash (static_cast<int64_t> (sd), 1611) < 0.5 ? droite : batteurFin; // la fin : roulement ou break
    if (u % 4 == 2)
        return hash (static_cast<int64_t> (sd), u, 1613) < 0.35 ? trou : phraseTiree (sd, 2, I, theme); // le B de A A B A
    return theme;
}

/** La piste qui recoit le coup de caisse de la montee a la position p d'une unite de Lu pas : 2 = la caisse, -1 = rien,
    sinon un tom ou une percu. */
inline int pisteDuCoup (const batteur::Voix& V, int phrase, int p, int Lu, int N, uint32_t sd, int u) noexcept
{
    const int bt = pasParTemps (N), dernierTemps = Lu - bt;
    const int nb = V.nToms > 0 ? V.nToms : V.nPercus;
    const auto voix = [&] (int i) { return V.nToms > 0 ? V.toms[i] : V.percus[i]; };
    switch (phrase)
    {
        case toms:
            // la deuxieme moitie de l'unite part sur les toms, de l'aigu au grave
            if (p >= Lu / 2 && nb > 0)
                return voix (std::clamp ((p - Lu / 2) * nb / std::max (1, Lu - Lu / 2), 0, nb - 1));
            return 2;
        case troisTroisDeux:
        {
            const int q = p % 8;
            return (p >= dernierTemps || q == 0 || q == 3 || q == 6) ? 2 : -1;
        }
        case reponse:
            // la caisse appelle sur la premiere moitie de l'unite, toms et percus repondent sur la seconde
            if (p >= Lu / 2 && nb > 0)
                return (p / std::max (1, bt / 2)) % 2 == 0 ? 2 : voix (static_cast<int> (hash (static_cast<int64_t> (sd), u, p, 1620) * nb) % nb);
            return 2;
        case trou:
            return p >= dernierTemps ? -1 : 2;
        default:
            return 2;
    }
}

/** Applique la phrase de l'unite a ce que monter() a fait de la piste v (x0 : le pas avant la montee). */
inline Pas phraser (const Reglages& R, const Kit& K, Pas x, const Pas& x0, bool joue0, int v, int s, int N, double t, const Temps& T, int crash) noexcept
{
    if (v >= nbPistes || v == crash)
        return x;
    const int I = std::clamp (T.intensite, 1, 5);
    const int ph = phraseDe (T.sd, T.mesure, T.nbMesures, I);
    if (ph == droite)
        return x;
    const auto V = batteur::voixDu (K);
    const int bt = pasParTemps (N);
    const int G = mesuresParUnite (T.nbMesures), u = T.mesure / G;
    const bool derniereMesureUnite = T.mesure % G == G - 1 || T.mesure == T.nbMesures - 1;
    if (ph == batteurFin)
    {
        // l'unite finit en break de batteur (sur sa derniere mesure), de plus en plus long et fort avec l'intensite
        const int FL = I >= 4 ? N / 2 : bt;
        if (! derniereMesureUnite || s < N - FL)
            return x;
        Reglages r2 = R;
        r2.energie = borne (0.4 + 0.12 * I + 0.3 * t, 0.0, 1.0);
        r2.complexite = borne (R.complexite + 0.1 * I, 0.0, 1.0);
        Pas out;
        const double fr = (s - (N - FL)) / static_cast<double> (FL);
        const auto sdF = static_cast<int64_t> (T.sd) * 131 + u * 7 + 3;
        if (batteur::jouer (r2, K, sdF, v, s, N, FL, fr, joue0 ? x0 : Pas {}, out) == 0)
            return x;
        if (v == 0 && ! x.on && I <= 2)
            out.on = false; // aux intensites douces le kick ne revient pas dans la montee
        return out;
    }
    // les autres phrases deplacent les coups de caisse de la montee, a leur place dans l'unite
    const Pas g = monter (Pas {}, false, 2, s, N, t, I, T.sd, crash);
    if (! g.on)
        return x;
    const int Lu = G * N, p = (T.mesure % G) * N + s;
    const int cible = pisteDuCoup (V, ph, p, Lu, N, T.sd, u);
    if (v == 2)
    {
        if (cible != 2)
            x.on = false;
        else if (ph == troisTroisDeux && p < Lu - bt)
            x.vel = static_cast<uint8_t> (std::min (127, x.vel + 14)); // accents 3-3-2
        return x;
    }
    if (v == cible)
    {
        Pas n = g;
        n.roll = 1;
        n.vel = static_cast<uint8_t> (std::min (127, g.vel + 6));
        return n;
    }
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
