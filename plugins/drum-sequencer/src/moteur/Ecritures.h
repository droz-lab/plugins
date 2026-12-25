#pragma once
// 0.31 (Zomban, 2026-12-25, etape 2 de la refonte « des patterns pour tous les sons de la Drum Machine ») :
// les parties ecrites par style pour les sons qui n'ont pas de voix dans le style (crash pose sur une piste,
// tom, peau, cloche...). Une ligne = un style (ou une famille), un metier, un son (-1 : tous les sons du metier),
// une plage d'intensite, la partie A et la partie B (nullptr : comme A). Les caracteres sont ceux des grooves
// (lireNote) : 1 a 9 = force, r R q = rolls, t T = triolets, '.' = rien.
// Sans ligne pour le style, le metier joue sa partie generique (Generateur::ecrireMetier).
// Ordre des familles : Bass music d'abord (le live de Zomban), puis Downtempo, Techno, Trance / Psy, le reste.

#include <cstdint>
#include <cstring>

#include "Metiers.h"

namespace dds::ecritures
{
struct Ecriture
{
    const char* style; // nom du style, ou nom de sa famille (le nom passe devant)
    uint8_t metier;
    int8_t son;        // -1 : tous les sons du metier (un son precis passe devant)
    uint8_t iMin, iMax;
    const char* a;
    const char* b;
};

namespace m = metiers;

// Les styles en demi-temps (caisse sur le 3) : Dubstep, Riddim, Halftime.
// Les styles a caisse sur 2 et 4 : Mid-tempo, Drum & bass, Liquid, Jungle, Breakbeat.
inline constexpr Ecriture table[] = {
    // ---- Dubstep : lourd, aere, beaucoup de vide autour de la caisse
    { "Dubstep", m::grain, -1, 1, 2, "..5...5...5...5.", nullptr },
    { "Dubstep", m::grain, -1, 3, 3, "3.5.3.5.3.5.3.6.", "3.5.3.5.3.5.3r6." },
    { "Dubstep", m::grain, -1, 4, 5, "35353535353535r6", "3535353r35353r6r" },
    { "Dubstep", m::grain, m::tambourin, 1, 3, "........7.......", nullptr },
    { "Dubstep", m::grain, m::tambourin, 4, 5, "....5...7.....5.", nullptr },
    { "Dubstep", m::timeline, -1, 1, 2, "...6......6.....", nullptr },
    { "Dubstep", m::timeline, -1, 3, 5, "...6..5...6..6..", "...6..5...6...5." },
    { "Dubstep", m::timeline, m::triangle, 1, 5, "..5...5...5...5.", nullptr },
    { "Dubstep", m::peaux, -1, 1, 2, "......5.......5.", nullptr },
    { "Dubstep", m::peaux, -1, 3, 3, "...5..5....5..5.", "...5..5....5.55." },
    { "Dubstep", m::peaux, -1, 4, 5, "..5..56...5..656", "..5..56...55.6t." },
    { "Dubstep", m::peaux, m::tomBasse, 1, 5, "6.........6.....", "6.........6...5." },
    { "Dubstep", m::peaux, m::peau, 1, 5, "7.....5.........", "7.....5...5....." },
    { "Dubstep", m::peaux, m::conga, 1, 5, "...6..5....6..5.", nullptr },
    { "Dubstep", m::rimshot, -1, 1, 3, "......4.......5.", nullptr },
    { "Dubstep", m::rimshot, -1, 4, 5, "...4..4....4..5.", "...4..4....4.45." },
    { "Dubstep", m::backbeat, -1, 1, 3, "........8.......", nullptr },
    { "Dubstep", m::backbeat, -1, 4, 5, "........8.....5.", nullptr },

    // ---- Riddim : sec, mecanique, trous francs
    { "Riddim", m::grain, -1, 1, 3, "....6.......6...", nullptr },
    { "Riddim", m::grain, -1, 4, 5, "..6...6...6...66", nullptr },
    { "Riddim", m::timeline, -1, 1, 5, "......6.......6.", "......6.....6.6." },
    { "Riddim", m::peaux, -1, 1, 3, "..........6.....", nullptr },
    { "Riddim", m::peaux, -1, 4, 5, "......6...6...66", nullptr },
    { "Riddim", m::rimshot, -1, 1, 5, "..............5.", "...........5..5." },
    { "Riddim", m::backbeat, -1, 1, 5, "........8.......", nullptr },

    // ---- Halftime : la caisse sur le 3, des doubles croches qui roulent dessous
    { "Halftime", m::grain, -1, 1, 2, "5.3.5.3.5.3.5.3.", nullptr },
    { "Halftime", m::grain, -1, 3, 5, "5353535353535r53", "5353535353r35r5r" },
    { "Halftime", m::timeline, -1, 1, 5, "...6...6..6.....", nullptr },
    { "Halftime", m::peaux, -1, 1, 3, "......5.....5...", nullptr },
    { "Halftime", m::peaux, -1, 4, 5, "...5..5...5.5.66", nullptr },
    { "Halftime", m::rimshot, -1, 1, 5, "...4.......4..4.", nullptr },
    { "Halftime", m::backbeat, -1, 1, 5, "........8.......", nullptr },

    // ---- Mid-tempo : lent et lourd, caisse sur 2 et 4
    { "Mid-tempo", m::grain, -1, 1, 3, "..5...5...5...5.", nullptr },
    { "Mid-tempo", m::grain, -1, 4, 5, "3.5.3.5.3.5.3.5.", nullptr },
    { "Mid-tempo", m::timeline, -1, 1, 5, "...6......6.....", nullptr },
    { "Mid-tempo", m::peaux, -1, 1, 3, "..........5.....", nullptr },
    { "Mid-tempo", m::peaux, -1, 4, 5, "......5...5...65", nullptr },
    { "Mid-tempo", m::rimshot, -1, 1, 5, ".......4.......4", nullptr },
    { "Mid-tempo", m::backbeat, -1, 1, 5, "....8.......8...", nullptr },

    // ---- Drum & bass, Liquid, Jungle, Breakbeat : caisse sur 2 et 4, doubles croches rapides
    { "Bass music", m::grain, -1, 1, 2, "6.6.6.6.6.6.6.6.", nullptr },
    { "Bass music", m::grain, -1, 3, 5, "6363636363636363", "636363636363r363" },
    { "Bass music", m::grain, m::tambourin, 1, 5, "....7.......7...", nullptr },
    { "Bass music", m::timeline, -1, 1, 5, "..6...6...6..6..", nullptr },
    { "Bass music", m::timeline, m::woodblock, 1, 5, "...5......5.....", "...5......5...5." },
    { "Bass music", m::timeline, m::triangle, 1, 5, "..5...5...5...5.", nullptr },
    { "Bass music", m::peaux, -1, 1, 2, "..........5.....", nullptr },
    { "Bass music", m::peaux, -1, 3, 5, "......5...5...5.", "......5...5..565" },
    { "Bass music", m::peaux, m::tomBasse, 1, 5, "..........6.....", "..........6...5." },
    { "Bass music", m::peaux, m::conga, 1, 5, "..5..5....5..5.5", nullptr },
    { "Bass music", m::rimshot, -1, 1, 5, "..4.....4.....4.", nullptr },
    { "Bass music", m::backbeat, -1, 1, 5, "....8.......8...", nullptr },
    { "Liquid", m::grain, -1, 1, 5, "5.3.5.3.5.3.5.3.", "5.3.5.3.5.3.5r3." },
    { "Liquid", m::peaux, -1, 1, 5, "..........4.....", "......4...4....." },
    { "Jungle", m::peaux, -1, 1, 5, "...5..5...5..5.5", "...5..5..55..t.." },
    { "Jungle", m::rimshot, -1, 1, 5, "..4..4....4...4.", nullptr },
};

/** La ligne qui ecrit ce son pour ce style, ou nullptr (le metier joue sa partie generique).
    Plus precise d'abord : le nom du style avant la famille, le son avant le metier. Parmi les egales, la graine choisit. */
inline const Ecriture* trouver (const char* nom, const char* famille, int metier, int son, int intensite, double alea) noexcept
{
    const Ecriture* meilleures[8] {};
    int nb = 0, rang = -1;
    for (const auto& l : table)
    {
        if (l.metier != metier || intensite < l.iMin || intensite > l.iMax)
            continue;
        const bool parNom = std::strcmp (l.style, nom) == 0;
        if (! parNom && std::strcmp (l.style, famille) != 0)
            continue;
        if (l.son >= 0 && l.son != son)
            continue;
        const int r = (parNom ? 2 : 0) + (l.son >= 0 ? 1 : 0);
        if (r > rang)
        {
            rang = r;
            nb = 0;
        }
        if (r == rang && nb < 8)
            meilleures[nb++] = &l;
    }
    if (nb == 0)
        return nullptr;
    const int i = static_cast<int> (alea * nb);
    return meilleures[i < nb ? i : nb - 1];
}
} // namespace dds::ecritures
