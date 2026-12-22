// Clave du morceau (0.7.1, Zomban 21/12) : Cosmogony peut imposer une clave a tout le live (zone Boson droz/clave.h).
// Les modeles sont ceux du Drum Sequencer (plugins/drum-sequencer/src/moteur/Roles.h), meme ordre et memes noms :
// a deplacer dans libs/ par une PR commun: le jour ou un troisieme plugin en a besoin.
#pragma once

#include <cstdint>
#include <cstring>

namespace cosmo::clave
{
struct Modele
{
    const char* nom;
    const char* motif; // 16 pas, x = accent
};

// 0 = suivre le Drum Sequencer (rien d'impose)
inline constexpr Modele modeles[] = {
    { "Suivre le DS", nullptr },
    { "Quatre temps", "x...x...x...x..." },
    { "Contretemps", "..x...x...x...x." },
    { "Backbeat", "....x.......x..." },
    { "Tresillo 3-3-2", "x..x..x.x..x..x." },
    { "3-3-3-3-2-2", "x..x..x..x..x.x." },
    { "Son 3-2", "x..x..x...x.x..." },
    { "Rumba 3-2", "x..x...x..x.x..." },
    { "Bossa", "x..x..x...x..x.." },
    { "Two-step", "x...x.....x.x..." },
    { "Skip garage", "x.....x...x..x.." },
    { "Trap", "x......x.x......" },
    { "Cloche afro", "x.x.x..x.x.x..x." },
};
inline constexpr int nbModeles = (int) (sizeof (modeles) / sizeof (modeles[0]));

/** Accents d'un modele sur 16 pas (bit s = accent au pas s). 0 pour « Suivre le DS ». */
inline uint32_t masque (int m) noexcept
{
    if (m <= 0 || m >= nbModeles)
        return 0;
    uint32_t r = 0;
    for (int s = 0; s < 16 && modeles[m].motif[s] != 0; ++s)
        if (modeles[m].motif[s] == 'x')
            r |= 1u << s;
    return r;
}

/** Le modele qui a ces accents sur 16 pas, sinon 0. */
inline int reconnaitre (uint32_t accents16) noexcept
{
    for (int m = 1; m < nbModeles; ++m)
        if (masque (m) == accents16)
            return m;
    return 0;
}
} // namespace cosmo::clave
