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
    bool leger = false;     // dans la Drum Machine : 5 reste 5, les autres descendent d'un cran, 1 s'entend a peine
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
    // 0.35 : sans crash, la ride (cloche ou tip) avant l'open hat
    for (int v = 4; v < nbPistes; ++v)
        if (kit.son[v] != nullptr && std::strcmp (kit.son[v], "ride") == 0)
            return v;
    return 6;
}

/** 28/12 (Zomban : « garde 5 a 5, baisse tous les autres, a 1 il faut que ce soit vraiment subtil ») : l'intensite jouee.
    0 : frole() a la place de la montee. */
inline int intensiteLegere (int I) noexcept { return I >= 5 ? 5 : std::max (0, I - 1); }

/** Le drop qu'on devine : le groove continue, les hats montent un peu, le kick se retire sur le dernier temps. */
inline Pas frole (Pas x, bool joue, int v, int s, int N, double u, bool dernierTemps, uint32_t sd) noexcept
{
    if (! joue)
        x.on = false;
    const int bt = pasParTemps (N);
    if (dernierTemps && v < 2)
        x.on = false;
    if (x.on && v >= 4 && v < 8)
        x.vel = static_cast<uint8_t> (borne (x.vel * (0.92 + 0.2 * u) + 0.5, 1.0, 127.0));
    if (dernierTemps && v == 3 && ! x.on && s % bt == bt - 1 && hash (static_cast<int64_t> (sd), 1, 1504) < 0.6)
        x = note (46, 100, 4);
    return x;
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
// 0.13 (Zomban 2026-12-12) : la montee jouee comme un batteur. Le fil : la densite monte d'un bout a l'autre (depart,
// force et intensite de monter() gardes). Par-dessus, des jeux de batteur (Jeux.h, 13 jeux en 4 niveaux) remplacent
// le roulement de caisse : chaque cellule de 2 temps joue un jeu, choisi comme les roles de Patafill selon la place dans
// la montee (hats, ride et ghosts au debut, caisse, lineaire et paradiddle au milieu, toms, flas et unissons vers la fin).
// Une phrase s'ecrit sur une unite de 1, 2 ou 4 mesures : un jeu theme sur les cellules paires, un jeu qui se developpe
// sur les impaires, une relance sur la derniere cellule de l'unite. Les unites suivent A A B A (meme graine pour les A).
// La fin de la montee (1/2 mesure a 2 mesures) est tiree parmi six fins : roulement, break, cascade de toms, stop,
// unisson, hats ; le roulement n'est qu'une fin parmi d'autres.

enum Fin : int { finRoulement, finBreak, finCascade, finStop, finUnisson, finHats, nbFins };

/** Mesures par unite de phrase. */
inline int mesuresParUnite (int nb) noexcept { return nb >= 8 ? 4 : (nb >= 4 ? 2 : 1); }

/** Graine de l'unite qui contient la mesure k : les unites A partagent la graine du theme, le B (3e unite sur 4) a la sienne. */
inline int64_t graineUnite (uint32_t sd, int k, int nb) noexcept
{
    const int G = mesuresParUnite (nb), nu = std::max (1, (nb + G - 1) / G), u = std::min (k / G, nu - 1);
    return static_cast<int64_t> (sd) * 7 + ((nu > 2 && u % 4 == 2) ? 2 : 1);
}

inline int finDe (uint32_t sd, int I, const batteur::Voix& V) noexcept
{
    // aux intensites douces, des fins legeres (stop, hats, roulement) ; break et unisson montent avec l'intensite
    const double w[nbFins] = { 0.8, 0.5 + 0.4 * I, (V.nToms + V.nPercus) > 0 ? 0.6 + 0.2 * I : 0.0, 1.6 - 0.2 * I, 0.2 + 0.25 * I, 1.6 - 0.15 * I };
    double somme = 0.0;
    for (double x : w)
        somme += x;
    double u = hash (static_cast<int64_t> (sd), 1630) * somme;
    for (int i = 0; i < nbFins; ++i)
        if ((u -= w[i]) < 0.0)
            return i;
    return finBreak;
}

/** Longueur de la fin en pas. */
inline int pasDeFin (int nb, int I, int N) noexcept { return nb >= 8 ? 2 * N : (nb >= 2 || I >= 4 ? N : N / 2); }

/** Les pistes que la couche de batteur tient pendant la montee : caisse, ghost, toms, clap, et les percus qu'elle joue. */
inline bool tenue (const batteur::Voix& V, int v) noexcept
{
    if (v == 2 || v == 3 || v == V.clap)
        return true;
    for (int i = 0; i < V.nToms; ++i)
        if (V.toms[i] == v)
            return true;
    return false;
}

inline Pas frappeVers (const jeux::Frappe& F, int v, double echelle) noexcept
{
    for (int i = 0; i < F.n; ++i)
        if (F.piste[i] == v)
            return note (borne (F.vel[i] * echelle, 1.0, 127.0), 100, 4, static_cast<uint8_t> (std::clamp (F.roll[i], 1, 4)));
    return Pas {};
}

/** La montee de batteur, appliquee a ce que monter() a fait de la piste v (x0 : le pas avant la montee). */
inline Pas phraser (const Reglages& R, const Kit& K, Pas x, const Pas& x0, bool joue0, int v, int s, int N, double t, const Temps& T, int crash) noexcept
{
    (void) x0;
    (void) joue0;
    if (v >= nbPistes || v == crash)
        return x;
    const int I = std::clamp (T.intensite, 1, 5);
    static constexpr double depart[5] = { 0.82, 0.6, 0.32, 0.18, 0.0 }, force[5] = { 0.62, 0.7, 0.79, 0.89, 1.0 };
    const double d = depart[I - 1];
    if (t < d)
        return x; // avant le depart, la montee ne fait que retenir le groove (comme avant)
    const double w = (t - d) / std::max (1.0e-6, 1.0 - d);
    const double echelle = 0.75 + 0.25 * force[I - 1] / force[2];
    const auto V = batteur::voixDu (K);
    const int bt = pasParTemps (N), Lc = 2 * bt;
    const int nb = std::max (1, T.nbMesures), k = std::clamp (T.mesure, 0, nb - 1);
    const int64_t g = static_cast<int64_t> (k) * N + s, Ltot = static_cast<int64_t> (nb) * N;
    const int zone = pasDeFin (nb, I, N);
    const double cx = borne (R.complexite, 0.0, 1.0);
    const int64_t sdU = graineUnite (T.sd, k, nb);
    // les percus que la montee joue sont tenues elles aussi
    const auto percuTenue = [&] {
        if (V.nPercus == 0)
            return false;
        const int p1 = V.percus[static_cast<int> (hash (sdU, 1711) * V.nPercus) % V.nPercus];
        const int p2 = V.percus[static_cast<int> (hash (sdU, 1712) * V.nPercus) % V.nPercus];
        return v == p1 || v == p2;
    };
    const double niveauF = borne (std::pow (w, 0.75) * (0.65 + 0.1 * I), 0.0, 0.999);
    const int niveau = static_cast<int> (niveauF * 4);

    if (g >= Ltot - zone)
    {
        const int fin = finDe (T.sd, I, V);
        const int z = static_cast<int> (g - (Ltot - zone)); // pas dans la fin
        const double fz = z / static_cast<double> (zone);
        const int64_t sdF = static_cast<int64_t> (T.sd) * 13 + 5;
        static constexpr double eFin[5] = { 0.72, 0.82, 0.92, 0.98, 1.05 }; // la fin suit l'echelle d'intensite de Zomban
        const double echelleFin = eFin[I - 1];
        switch (fin)
        {
            case finRoulement:
                if (v == 3 || (tenue (V, v) && v != 2))
                    return Pas {};
                return x; // la caisse de monter() roule
            case finStop:
            {
                // tout s'arrete : un coup kick + tom grave au debut, deux ghosts pour relancer juste avant l'impact
                jeux::Frappe F;
                if (z == 0)
                    F = jeux::frapper ('+', V, 0.8, sdF, z, crash);
                else if (z >= zone - 2)
                    F = jeux::frapper ('s', V, 0.5, sdF, z, crash);
                return frappeVers (F, v, echelleFin);
            }
            case finHats:
            {
                if (v == 0 || tenue (V, v))
                    return Pas {};
                const auto F = jeux::frapper (jeux::symbole (jeux::iHats, std::min (3, 2 + static_cast<int> (fz * 2)), z, bt), V, 0.5 + 0.5 * fz, sdF, z, crash);
                const Pas p = frappeVers (F, v, echelleFin);
                return p.on ? p : (v == 4 ? Pas {} : x);
            }
            default:
            {
                // break, cascade, unisson : la fin tient toutes les pistes
                int idee = fin == finCascade ? jeux::iCascade : (fin == finUnisson ? jeux::iUnisson : -1);
                if (idee < 0)
                {
                    static constexpr int B[] = { jeux::iParadiddle, jeux::iFlas, jeux::iCascade, jeux::i332, jeux::iLineaire, jeux::iUnisson, jeux::iClap };
                    idee = B[static_cast<int> (hash (sdF, z / Lc, 1641) * 7) % 7];
                    if (idee == jeux::iClap && V.clap < 0)
                        idee = jeux::iRoulement;
                }
                auto F = jeux::frapper (jeux::symbole (idee, I <= 1 ? 1 : (I == 2 ? 2 : 3), z, bt), V, 0.6 + 0.4 * fz, sdF, z, crash);
                const double a = jeux::accent (sdF, z, bt);
                for (int i = 0; i < F.n; ++i)
                    F.vel[i] = borne (F.vel[i] + a, 20.0, 127.0);
                return frappeVers (F, v, echelleFin);
            }
        }
    }

    // le corps de la montee : cellules de jeux, phrase sur l'unite
    const int G = mesuresParUnite (nb);
    const int p = (k % G) * N + s, j = p / Lc, nbC = std::max (1, G * N / Lc);
    const double tU = static_cast<double> ((k / G) * G) / nb;
    const double wU = borne ((tU - d) / std::max (1.0e-6, 1.0 - d), 0.0, 1.0);
    int idee;
    if (j == nbC - 1 && nbC > 1)
        idee = jeux::choisir (sdU, 50, std::max (0.7, wU + 0.3), cx, V, -1); // relance
    else if (j % 2 == 0)
        idee = jeux::choisir (sdU, 0, 0.5, cx, V, jeux::iHats); // theme
    else
        idee = jeux::choisir (sdU, 10 + j, 0.15 + 0.7 * wU, cx, V, -1); // developpement
    auto F = jeux::frapper (jeux::symbole (idee, niveau, p, bt), V, w, sdU, p, crash);
    const double a = jeux::accent (sdU, p, bt);
    for (int i = 0; i < F.n; ++i)
    {
        F.vel[i] = borne (F.vel[i] + a, 20.0, 127.0);
        if (F.roll[i] == 1 && F.piste[i] != 0 && hash (sdU, p, 1731) < (0.03 + 0.2 * cx) * (0.3 + w))
            F.roll[i] = 2; // ratchets
    }
    const Pas coup = frappeVers (F, v, echelle);
    if (coup.on)
        return coup;
    if (tenue (V, v) || percuTenue())
        return Pas {};
    return x;
}

/** Impact : kick plein et crash (ou open hat) sur le premier pas ; a 5, tout cogne plus fort. */
inline Pas impacter (Pas x, int v, int I, int crash, uint32_t sd = 0, bool leger = false) noexcept
{
    if (leger && I <= 0)
        return x; // rien ne s'ajoute : le kick revient, c'est tout
    // 0.35 (Zomban : « pas systematique, juste possible, en fonction de l'intensite, organique ») : la crash du 1 apres le drop
    // a une chance qui monte avec l'intensite ; l'open hat de secours, un peu moins souvent
    // 0.36 (Zomban) : 1 fois sur 10 a l'intensite 1, 1 fois sur 4 a 3, chaque fois a 5
    static constexpr double chanceCrash[5] = { 0.1, 0.17, 0.25, 0.5, 1.0 };
    static constexpr double chanceHat[5] = { 0.0, 0.1, 0.2, 0.4, 1.0 };
    const int i = std::clamp (I, 1, 5) - 1;
    const bool cymbale = v == crash && (! leger || I >= 5) && hash (static_cast<int64_t> (sd), 0, 1601) < (crash != 6 ? chanceCrash[i] : chanceHat[i]);
    if (v == 0 || cymbale)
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
