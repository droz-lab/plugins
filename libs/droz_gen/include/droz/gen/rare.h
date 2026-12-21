// Ear candy : des sons rares poses dans les trous des autres pistes (bus 8 du live, « sons interessants type idgems »).
// Un objet = un petit geste (gouttes, bulle, grain, cloche, glitch) : quelques notes et/ou une rafale de CC. Le moteur
// propose deux ou trois objets par phrase, aux places les moins chargees ; le plugin decide a chaque tour lesquels
// jouent (`chanceObjet`), selon la Rarete, et deplace ou tait un objet dont la place est prise par une autre piste.
#pragma once

#include "hasard.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace droz::gen
{
enum class SorteRare : int { melange = 0, gouttes, bulle, grain, cloche, glitch };
inline constexpr int nbSortesRare = 6;
inline constexpr const char* nomsSortesRare[nbSortesRare] = { "M\xC3\xA9lange", "Gouttes", "Bulles", "Grain", "Cloches", "Glitch" };

struct DemandeRare
{
    SorteRare sorte = SorteRare::melange;
    int mesures = 4;          // 1 a 16
    uint16_t occupees = 0;    // doubles croches deja prises dans la mesure (autres pistes) : a eviter
    uint64_t graine = 1;
};

/** Chance qu'un objet joue a un tour, selon la Rarete (0 a 1) et la longueur de la phrase : rarete 0 = environ un objet
    par mesure, 1 = environ un objet toutes les 16 mesures. */
inline double chanceObjet (double rarete, int mesures, int objets) noexcept
{
    const double parMesure = 1.0 / (1.0 + 15.0 * std::clamp (rarete, 0.0, 1.0));
    return std::clamp (parMesure * std::max (1, mesures) / std::max (1, objets), 0.0, 1.0);
}

namespace detail
{
inline void objetRare (std::vector<Evenement>& r, SorteRare sorte, double t, int groupe, uint64_t g)
{
    const auto x = [&] (uint64_t a) { return tirage (g, (uint64_t) groupe, a); };
    const auto ajouter = [&] (double d, double f, int pas, int octave, int force, int cc, bool note, int poids) {
        Evenement e;
        e.debut = d;
        e.fin = f;
        e.pas = pas;
        e.octave = octave;
        e.force = std::clamp (force, 1, 127);
        e.cc = cc;
        e.note = note;
        e.groupe = groupe;
        e.poids = poids;
        r.push_back (e);
    };
    switch (sorte)
    {
        case SorteRare::gouttes:
        {
            // 3 a 6 notes hautes qui tombent en triples croches, de plus en plus douces
            const int nb = 3 + (int) (x (1) * 4.0);
            int pas = 7 + (int) (x (2) * 3.0);
            for (int k = 0; k < nb; ++k)
            {
                const double d = t + k * 0.125;
                ajouter (d, d + 0.1, pas, 1, 92 - k * 12, -1, true, k == 0 ? 0 : 2);
                pas -= 1 + (int) (x (10 + (uint64_t) k) * 2.0);
            }
            break;
        }
        case SorteRare::bulle:
        {
            // une note haute tenue un temps, une rafale de CC qui monte dessus
            const int pas = x (1) < 0.5 ? 4 : 8;
            ajouter (t, t + 1.0, pas, 1, 80, 20, true, 0);
            for (int k = 1; k <= 7; ++k)
                ajouter (t + k * 0.125, t + k * 0.125 + 0.01, 0, 0, 1, std::clamp (20 + k * 15, 0, 127), false, 1);
            break;
        }
        case SorteRare::grain:
        {
            // une note courte et douce, puis le CC qui saute au hasard en triples croches (un son qui grenaille)
            ajouter (t, t + 0.75, 0, 1, 64, 64, true, 0);
            for (int k = 1; k <= 8; ++k)
                ajouter (t + k * 0.0625, t + k * 0.0625 + 0.01, 0, 0, 1, (int) (x (20 + (uint64_t) k) * 127.0), false, 1);
            break;
        }
        case SorteRare::cloche:
        {
            // une neuvieme ou une onzieme qui sonne longtemps, seule
            const int pas = x (1) < 0.6 ? 8 : 10;
            ajouter (t, t + 2.0, pas, 1, 70, 90, true, 0);
            break;
        }
        case SorteRare::glitch:
        {
            // la meme note repetee 6 fois en triples croches, le CC qui claque 0 / 127 (un bug, un stutter)
            const int pas = (int) (x (1) * 5.0);
            for (int k = 0; k < 6; ++k)
            {
                const double d = t + k * 0.0625;
                ajouter (d, d + 0.05, pas, 1, 96 - k * 6, (k % 2) == 0 ? 127 : 0, true, k == 0 ? 0 : 2);
            }
            break;
        }
        case SorteRare::melange: break;
    }
}
} // namespace detail

/** Les objets de la phrase. Deux objets par 4 mesures (au moins un), aux places les moins chargees : fin de mesure et
    contretemps d'abord, jamais sur une double croche de `occupees`. */
inline std::vector<Evenement> rare (const DemandeRare& d)
{
    std::vector<Evenement> r;
    const int mesures = std::clamp (d.mesures, 1, 16);
    const int objets = std::max (1, mesures / 2);
    // places preferees dans la mesure (doubles croches) : les trous habituels d'un groove (fin de mesure, contretemps)
    static constexpr int places[] = { 14, 11, 7, 15, 3, 10, 6, 13, 2, 9 };
    for (int o = 0; o < objets; ++o)
    {
        const int mesure = (int) (((uint64_t) o * (uint64_t) mesures) / (uint64_t) objets)
                           + (int) (tirage (d.graine, 0xEA2ull, (uint64_t) o) * std::max (1, mesures / objets));
        int place = -1;
        const int depart = (int) (tirage (d.graine, 0xEA3ull, (uint64_t) o) * 4.0);
        for (int k = 0; k < 10 && place < 0; ++k)
        {
            const int s = places[(depart + k) % 10];
            if (((d.occupees >> (unsigned) s) & 1u) == 0u)
                place = s;
        }
        if (place < 0)
            continue; // tout est pris : pas d'objet ici
        SorteRare sorte = d.sorte;
        if (sorte == SorteRare::melange)
            sorte = (SorteRare) (1 + (int) (tirage (d.graine, 0xEA4ull, (uint64_t) o) * (nbSortesRare - 1)));
        detail::objetRare (r, sorte, std::min (mesure, mesures - 1) * 4.0 + place * 0.25, o + 1, hacher (d.graine + (uint64_t) o));
    }
    std::sort (r.begin(), r.end(), [] (const Evenement& a, const Evenement& b) { return a.debut < b.debut; });
    return r;
}
} // namespace droz::gen
