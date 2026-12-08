// Kit d'usine : sons de batterie synthetises (aucun sample sous droits), pour que le plugin joue des son ouverture.
#pragma once

#include "Types.h"

#include <vector>

namespace pf
{
struct SonUsine
{
    const char* id;  // identifiant stable, garde dans l'etat
    const char* nom;
    Tag tag;
};

inline constexpr int nbSonsUsine = 7;
const SonUsine& sonUsine (int index) noexcept;
int indexUsine (const char* id) noexcept; // -1 si inconnu

/** Synthese deterministe d'un son du kit, mono, a 48 kHz. */
std::vector<float> synthetiserUsine (int index, double sr = 48000.0);
} // namespace pf
