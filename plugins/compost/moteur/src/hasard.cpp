#include "compost/hasard.h"

#include <cstddef>

// Philox4x32-10, ecrit d'apres l'article de Salmon, Moraes, Dror et Shaw (SC'11). Les constantes
// et les vecteurs de reference des tests sont ceux de la bibliotheque Random123 des auteurs
// (Copyright 2010-2012 D. E. Shaw Research, licence BSD 3 clauses : voir ../NOTICE.md).
namespace compost
{
namespace
{
constexpr std::uint32_t multiplicateur0 = 0xD2511F53u;
constexpr std::uint32_t multiplicateur1 = 0xCD9E8D57u;
constexpr std::uint32_t pasCle0 = 0x9E3779B9u; // nombre d'or
constexpr std::uint32_t pasCle1 = 0xBB67AE85u; // racine de 3, moins 1

struct Produit
{
    std::uint32_t haut, bas;
};

Produit multiplier (std::uint32_t a, std::uint32_t b)
{
    const std::uint64_t p = static_cast<std::uint64_t> (a) * b;
    return { static_cast<std::uint32_t> (p >> 32), static_cast<std::uint32_t> (p) };
}
}

std::array<std::uint32_t, 4> philox4x32 (std::array<std::uint32_t, 4> c, std::array<std::uint32_t, 2> k)
{
    constexpr int tours = 10;
    for (int tour = 0; tour < tours; ++tour)
    {
        if (tour > 0) // la cle avance entre deux tours
        {
            k[0] += pasCle0;
            k[1] += pasCle1;
        }
        const auto p0 = multiplier (multiplicateur0, c[0]);
        const auto p1 = multiplier (multiplicateur1, c[2]);
        c = { p1.haut ^ c[1] ^ k[0], p1.bas, p0.haut ^ c[3] ^ k[1], p0.bas };
    }
    return c;
}

std::uint64_t Tirage::entier (int rang) const
{
    const std::size_t i = rang == 1 ? 2 : 0;
    return (static_cast<std::uint64_t> (mots[i]) << 32) | mots[i + 1];
}

double Tirage::unite (int rang) const
{
    // Les 53 bits de poids fort : tout double de [0, 1) de la forme k / 2^53 est atteint, 1 jamais.
    return static_cast<double> (entier (rang) >> 11) * (1.0 / 9007199254740992.0);
}

Tirage tirer (const Cle& cle)
{
    const std::array<std::uint32_t, 4> compteur {
        (static_cast<std::uint32_t> (cle.role) << 16) | static_cast<std::uint32_t> (cle.usage),
        cle.section, cle.mesure, cle.pas
    };
    const std::array<std::uint32_t, 2> graine { static_cast<std::uint32_t> (cle.graine),
                                                 static_cast<std::uint32_t> (cle.graine >> 32) };
    return { philox4x32 (compteur, graine) };
}
}
