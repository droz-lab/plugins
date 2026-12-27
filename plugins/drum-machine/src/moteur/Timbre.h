// Ressemblance des sons : une empreinte par son (16 bandes sur 8 instants), la distance entre deux, et la carte livree.
// La carte (CarteSons.inc) est une table calculee : DrozDrumMachine_tests carte <fichier>. Les tests verifient qu'elle est a jour.
#pragma once

#include "Usine.h"

#include <array>
#include <vector>

namespace ddm::timbre
{
constexpr int nbBandes = 16, nbInstants = 8, taille = nbBandes * nbInstants;
/** De 0 (silence, 48 dB sous le plus fort) a 63 (le plus fort). Le niveau du son ne compte donc pas. */
using Empreinte = std::array<uint8_t, taille>;

/** Rend un coup complet et le mesure (quelques millisecondes) : fil de l'interface seulement. */
Empreinte mesurer (const Piste& p, const Macros& m, const Piste* mere = nullptr, const Macros* mMere = nullptr, Son2 sample = {});
/** La meme mesure sur un son deja rendu a 48 kHz (`secondes` suffisent). */
constexpr double secondes = 0.64;
Empreinte mesurerSon (const float* g, const float* d, int n) noexcept;
/** Ecart moyen entre deux empreintes, en dB. */
float distance (const Empreinte& a, const Empreinte& b) noexcept;

struct Place
{
    const usine::Son* son;
    float x, y; // 0 a 1
    Empreinte e;
};
/** Les sons d'usine dans l'ordre de usine::sons(), avec leur place sur la carte. */
const std::vector<Place>& carte();
const Place* trouver (const char* id) noexcept;
/** Un son d'usine tel qu'il sort de sa table (les fantomes : sur un kick ou une snare de reference). */
Empreinte mesurerUsine (const usine::Son& s);
} // namespace ddm::timbre
