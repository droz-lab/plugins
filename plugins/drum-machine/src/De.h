// Varier (le de) : tire autre chose pour une piste. Petit ecart : les macros bougent un peu. Grand ecart : un autre son
// de la meme machine, d'abord parmi les plus proches. Meme graine, meme tirage. Fil des messages seulement (rend des coups).
#pragma once

#include "Modele.h"

namespace ddm::de
{
/** Vrai si le de peut toucher a cette piste. */
inline bool libre (const Modele& k, int i) noexcept { return k.r.pistes[(size_t) i].active != 0 && ! k.extra[(size_t) i].cadenas; }

/** Tire pour toutes les pistes de `lesquelles` qui sont libres, change `k` et `macros` ; rend les pistes changees. */
std::vector<int> varier (Modele& k, std::array<Macros, nbPistes>& macros, std::vector<int> lesquelles, float ecart, juce::Random& hasard);

/** Les sons d'usine du plus proche au plus lointain d'une empreinte. machine : Machine::nb = toutes. */
std::vector<const usine::Son*> proches (const std::array<uint8_t, 128>& e, Machine machine);
} // namespace ddm::de
