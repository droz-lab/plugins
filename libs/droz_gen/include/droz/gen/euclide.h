// Rythmes euclidiens (Toussaint 2005, "The Euclidean Algorithm Generates Traditional Musical Rhythms") : `coups`
// frappes reparties au plus egal sur `pas` cases, tournees de `rotation`. Ecrit a la Bresenham : meme resultat que
// Bjorklund a une rotation pres (E(3,8) = x..x..x.).
#pragma once

#include <cstdint>

namespace droz::gen
{
/** Bit i (0 a pas-1) = frappe sur la case i. pas de 1 a 32 ; coups borne a [0, pas]. */
constexpr uint32_t euclide (int coups, int pas, int rotation = 0) noexcept
{
    if (pas < 1) return 0u;
    if (pas > 32) pas = 32;
    if (coups < 0) coups = 0;
    if (coups > pas) coups = pas;
    uint32_t m = 0u;
    for (int i = 0; i < pas; ++i)
    {
        // case i frappee si le compteur deborde : (i * coups) mod pas < coups, la premiere case toujours frappee
        if (((i * coups) % pas) < coups)
            m |= 1u << (uint32_t) i;
    }
    const int r = ((rotation % pas) + pas) % pas;
    if (r == 0) return m;
    const uint32_t tout = pas == 32 ? 0xffffffffu : ((1u << (uint32_t) pas) - 1u);
    return ((m << (uint32_t) r) | (m >> (uint32_t) (pas - r))) & tout;
}

constexpr bool frappe (uint32_t motif, int i) noexcept { return ((motif >> (uint32_t) i) & 1u) != 0u; }

constexpr int nombreCoups (uint32_t m) noexcept
{
    int n = 0;
    for (; m != 0u; m &= m - 1u) ++n;
    return n;
}

static_assert (euclide (3, 8) == 0b01001001u);   // x..x..x.
static_assert (nombreCoups (euclide (5, 16)) == 5);
} // namespace droz::gen
