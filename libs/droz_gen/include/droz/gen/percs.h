// Percussions synthe (plucks, percussions melodiques, bruits) : deux couches euclidiennes ou des cellules par mesure,
// qui evitent les places du kick et de la caisse claire, une phrase A A B A (la 4e mesure a des fantomes), et pour
// chaque coup deux CC : le bruit (le grain du son) et la longueur (court = haut). Pour le bus 4 du live.
#pragma once

#include "euclide.h"
#include "hasard.h"

#include <algorithm>
#include <array>
#include <vector>

namespace droz::gen
{
enum class CouleurPercs : int { pluck = 0, boisEtPeau, bruit };

struct DemandePercs
{
    int jeu = 0;                 // voir nomsJeuxPercs
    int mesures = 4;             // longueur de la phrase (1 a 16), mesures de 4 noires
    CouleurPercs couleur = CouleurPercs::pluck;
    bool evite = true;           // laisse les temps 1 et 3 (kick) et 2 et 4 (caisse claire)
    uint64_t graine = 1;
};

inline constexpr int nbJeuxPercs = 8;
inline constexpr const char* nomsJeuxPercs[nbJeuxPercs] = { "Euclide 3/8", "Euclide 5/16", "Euclide 7/16", "Tresillo",
                                                             "Contretemps", "Cellules", "Polym\xC3\xA9trie 3", "Polym\xC3\xA9trie 5" };

namespace detail
{
struct CouchesPercs
{
    uint32_t a = 0, b = 0; // couche principale, couche d'appoint (16 doubles croches)
};

inline CouchesPercs couchesPercs (int jeu, int mesure, uint64_t graine) noexcept
{
    const auto deuxFois = [] (uint32_t huit) { return huit | (huit << 8u); };
    switch (jeu)
    {
        case 0: return { deuxFois (euclide (3, 8, 0)), euclide (2, 16, 6) };
        case 1: return { euclide (5, 16, 2), euclide (3, 16, 9) };
        case 2: return { euclide (7, 16, 1), euclide (4, 16, 3) };
        case 3: return { deuxFois (euclide (3, 8, 0)), euclide (5, 16, 0) & ~deuxFois (euclide (3, 8, 0)) };
        case 4: return { 0b0100010001000100u, euclide (3, 16, 13) };
        case 5:
        {
            // quatre cellules d'une mesure, tirees une fois par graine ; la phrase les joue A A B A
            static constexpr uint32_t cellules[8] = { 0b0010010000100100u, 0b1001000010010000u, 0b0100100101001000u, 0b0010001000101010u,
                                                      0b0110000001100000u, 0b0001001000010010u, 0b1010000010100100u, 0b0100010010010001u };
            const int quelle = (mesure % 4) == 2 ? 1 : 0;
            const int i = (int) (hacher (graine ^ (0xCE11ull + (uint64_t) quelle)) % 8u);
            return { cellules[i], euclide (2, 16, 7 + quelle * 4) };
        }
        case 6:
        case 7:
        {
            // une frappe toutes les 3 (ou 5) doubles croches qui court d'une mesure a l'autre : la phrase tourne
            const int periode = jeu == 6 ? 3 : 5;
            uint32_t m = 0u;
            for (int s = 0; s < 16; ++s)
                if (((mesure * 16 + s) % periode) == 0)
                    m |= 1u << (uint32_t) s;
            return { m, euclide (3, 16, 10) };
        }
        default: break;
    }
    return { euclide (5, 16, 2), 0u };
}
} // namespace detail

/** La phrase : des coups sur `voix` 0 (couche principale), 1 (appoint), 2 (fantomes de la 4e mesure). `pas` vaut 0 : le
    plugin choisit la hauteur selon la couleur et la voix. cc = bruit, cc2 = court (0-127). */
inline std::vector<Evenement> percs (const DemandePercs& d)
{
    std::vector<Evenement> r;
    const int mesures = std::clamp (d.mesures, 1, 16);
    const int jeu = std::clamp (d.jeu, 0, nbJeuxPercs - 1);
    static constexpr int bruitBase[3] = { 18, 52, 104 };
    static constexpr int courtBase[3] = { 70, 55, 85 };
    const int c = std::clamp ((int) d.couleur, 0, 2);
    const auto interdit = [&] (int s) { return d.evite && (s % 4) == 0; };
    for (int m = 0; m < mesures; ++m)
    {
        const auto co = detail::couchesPercs (jeu, m, d.graine);
        std::array<int, 16> voix {};
        voix.fill (-1);
        for (int s = 0; s < 16; ++s)
        {
            if (frappe (co.a, s)) voix[(size_t) s] = 0;
            else if (frappe (co.b, s)) voix[(size_t) s] = 1;
        }
        // eviter : un coup sur un temps glisse a la double croche suivante si elle est libre, sinon il part
        if (d.evite)
            for (int s = 0; s < 16; ++s)
                if (voix[(size_t) s] >= 0 && interdit (s))
                {
                    if (s + 1 < 16 && voix[(size_t) s + 1] < 0)
                        voix[(size_t) s + 1] = voix[(size_t) s];
                    voix[(size_t) s] = -1;
                }
        // la 4e mesure de chaque groupe de 4 : des fantomes dans les trous (fin de phrase)
        if ((m % 4) == 3)
            for (int s = 9; s < 16; ++s)
                if (voix[(size_t) s] < 0 && ! interdit (s) && tirage (d.graine, 0xF00Dull + (uint64_t) m, (uint64_t) s) < 0.35)
                    voix[(size_t) s] = 2;
        for (int s = 0; s < 16; ++s)
        {
            const int v = voix[(size_t) s];
            if (v < 0)
                continue;
            Evenement e;
            e.debut = m * 4.0 + s * 0.25;
            e.voix = v;
            const bool contre = (s % 4) == 2;
            const double t = tirage (d.graine, (uint64_t) (m * 16 + s), 3);
            e.force = std::clamp ((v == 0 ? 96 : (v == 1 ? 76 : 52)) + (contre ? 14 : 0) + (int) (t * 12.0) - 6, 1, 127);
            const double longueur = c == (int) CouleurPercs::pluck ? 0.24 : (c == (int) CouleurPercs::bruit ? 0.12 : 0.2);
            e.fin = e.debut + longueur;
            e.cc = std::clamp (bruitBase[c] + (int) ((tirage (d.graine, (uint64_t) (m * 16 + s), 5) * 2.0 - 1.0) * 18.0), 0, 127);
            e.cc2 = std::clamp (courtBase[c] + (contre ? -12 : 8) + (int) ((tirage (d.graine, (uint64_t) (m * 16 + s), 7) * 2.0 - 1.0) * 22.0), 0, 127);
            e.poids = v == 0 ? (contre || s == 2 ? 0 : 1) : (v == 1 ? 2 : 3);
            r.push_back (e);
        }
    }
    return r;
}
} // namespace droz::gen
