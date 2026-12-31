// L'equilibre entre les huit voix d'un preset, en dB, mesure les huit ensemble (tools/banc/mesurer.js). S'ajoute au bout de la
// chaine, apres les effets : le timbre ne bouge pas. Ecrit par outils/equilibrer.py : ne pas modifier a la main.
#pragma once

#include "Effets.h"

namespace humus
{
namespace detail
{
// basse, accords, arpege, melodie, nappe, contrechant, batterie, fx : l'ordre de canopee::Role
constexpr float equilibres[nombreDePresets][8] = {
    { -0.5f, -0.5f, 0.0f, -0.5f, 0.0f, -0.5f, -0.5f, 0.0f }, // blues-lent
    { -0.5f, -0.5f, 0.0f, -0.5f, -0.5f, -0.5f, -0.5f, 0.0f }, // jazz-ballade
    { -1.0f, -1.0f, 0.0f, -1.0f, -1.0f, -1.0f, -1.0f, 0.0f }, // soul-ballade
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, // classique-prelude
    { -0.5f, -0.5f, 0.0f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f }, // metal-lent
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, // ambient
    { -3.5f, -3.5f, -3.5f, -3.5f, -3.5f, -3.5f, -3.5f, -3.5f }, // pop-ballade
    { 2.0f, 0.5f, 0.0f, -1.5f, 0.0f, 0.5f, 0.5f, 0.5f }, // reggae
    { -2.5f, -2.5f, 0.0f, -2.5f, -2.5f, 0.0f, -2.5f, 0.0f }, // lofi
    { 3.5f, 0.0f, 0.0f, -4.0f, -1.0f, 0.0f, 0.0f, 0.0f }, // dub
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, // trip-hop
    { 0.5f, 0.5f, 0.0f, 0.5f, 0.0f, 0.5f, 0.5f, 0.0f }, // blues
    { -1.5f, -1.5f, 0.0f, -1.5f, -1.5f, 0.0f, -1.5f, -1.5f }, // hip-hop
    { 0.5f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f }, // chillout
    { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 0.0f, -1.0f, -1.0f }, // reggaeton
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, // classique
    { -2.0f, -2.0f, 0.0f, -2.0f, 0.0f, -2.0f, -2.0f, 0.0f }, // folk
    { -1.0f, -1.0f, 0.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f }, // metal-six-huit
    { -3.0f, -3.0f, 0.0f, -3.0f, -3.0f, -3.0f, -3.0f, 0.0f }, // soul-funk
    { -3.5f, -3.5f, 0.0f, -3.5f, 0.0f, -3.5f, -3.5f, 0.0f }, // country-boom-chicka
    { -2.0f, -2.0f, 0.0f, -2.0f, -2.0f, -2.0f, -2.0f, -2.0f }, // pop-rock
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, // afrobeat
    { -2.5f, -2.5f, -2.5f, -2.5f, -2.5f, -2.5f, -2.5f, -2.5f }, // pop-synthe
    { -2.5f, -2.5f, 0.0f, -2.5f, 0.0f, -2.5f, -2.5f, 0.0f }, // country
    { 0.5f, 0.5f, 0.0f, 0.5f, 0.0f, 0.5f, 0.5f, 0.0f }, // blues-rock
    { -0.5f, -0.5f, 0.0f, -0.5f, -0.5f, 0.0f, -0.5f, -0.5f }, // deep-house
    { 2.0f, 1.0f, 0.0f, 0.0f, 0.5f, 0.0f, 2.0f, 2.0f }, // dub-techno
    { -2.5f, -2.5f, -2.5f, -2.5f, -2.5f, 0.0f, -2.5f, -2.5f }, // house
    { -1.5f, -1.5f, 0.0f, -1.5f, 0.0f, -1.5f, -1.5f, 0.0f }, // bossa
    { -2.0f, -3.0f, -3.0f, 0.0f, -3.0f, 0.0f, -0.5f, -2.0f }, // techno
    { 0.0f, 0.0f, 0.0f, 0.0f, -3.0f, 0.0f, 1.0f, 0.0f }, // techno-roulante
    { 0.0f, 0.0f, -1.5f, -2.5f, -1.5f, -1.5f, -1.0f, -1.5f }, // goa
    { -1.5f, -1.5f, 0.0f, -1.5f, -1.5f, -1.5f, -1.5f, -1.5f }, // metal
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, // jazz
    { -1.5f, -1.5f, -1.5f, -1.5f, -1.5f, 0.0f, -1.5f, -1.5f }, // trap
    { 0.0f, 0.0f, 0.0f, -2.0f, 0.0f, 0.0f, 3.0f, 0.0f }, // ska
    { -0.5f, 0.0f, -2.5f, -3.5f, -2.5f, 0.0f, -1.5f, -1.5f }, // psytrance
    { -2.0f, -2.0f, 0.0f, -2.0f, 0.0f, -2.0f, -2.0f, 0.0f }, // jazz-valse
    { 1.0f, 0.0f, -0.5f, 0.0f, 0.0f, 0.0f, -0.5f, -0.5f }, // dark-psy
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, // classique-valse
    { -3.0f, -3.0f, 0.0f, -3.0f, -3.0f, 0.0f, -3.0f, -3.0f }, // drum-and-bass
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, // punk
    { -1.5f, -1.5f, 0.0f, -1.5f, 0.0f, -1.5f, -1.5f, 0.0f }, // pop-punk
    { -2.5f, -2.5f, 0.0f, -2.5f, 0.0f, -2.5f, -2.5f, 0.0f }, // salsa
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, // punk-hardcore
    { 0.0f, 0.0f, -1.0f, -2.5f, -1.0f, 0.0f, 0.0f, -1.0f }, // psychill
    { 1.0f, 0.0f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f }, // psybient
    { 2.0f, 0.0f, 0.0f, -2.0f, 0.0f, 0.0f, 1.0f, 0.0f }, // chillgressive
    { -1.5f, 0.0f, -3.5f, -4.5f, -2.5f, 0.0f, -2.5f, -2.5f }, // psy-progressive
    { 0.5f, 0.0f, -2.5f, -6.5f, 0.0f, -2.5f, -2.5f, -2.5f }, // psy-groovy
    { -0.5f, 0.0f, -2.5f, -3.5f, -1.5f, -1.5f, -1.5f, -1.5f }, // full-on
    { 1.5f, 0.0f, 1.0f, 0.0f, -1.0f, 0.0f, 1.0f, 1.0f }, // forest
    { -1.5f, 0.0f, -4.0f, -7.0f, 0.0f, 0.0f, -0.5f, -4.0f }, // hitech
    { 2.0f, 0.0f, 0.5f, 0.0f, -2.5f, 0.0f, 3.5f, 0.5f }, // mentalcore
    { 4.0f, 0.0f, 3.5f, 0.0f, 0.0f, 0.0f, 3.5f, 3.5f }, // acidcore
    { 2.0f, 0.0f, 0.5f, 0.0f, -2.5f, 0.0f, 2.5f, 0.5f }, // tribe
    { -2.5f, -2.5f, 0.0f, -2.5f, -2.5f, -2.5f, -2.5f, -2.5f }, // disco
    { -2.5f, 0.0f, -2.5f, -2.5f, -2.5f, 0.0f, -2.5f, -2.5f }, // synthwave
    { 0.5f, 0.0f, 0.5f, 0.5f, 0.5f, 0.0f, 0.5f, 0.5f }, // cloud
    { -1.0f, -1.0f, 0.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f }, // post-rock
    { -0.5f, -0.5f, 0.0f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f }, // rock-psyche
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, // acid
};
} // namespace detail

/** L'equilibre d'un son d'usine. Un son vide (preset 0) : 0 dB. */
inline float equilibreDuSon (const SonUsine& son) noexcept
{
    if (son.preset <= 0 || son.preset > nombreDePresets || son.role == Role::libre)
        return 0.0f;
    return detail::equilibres[son.preset - 1][static_cast<int> (roleDeCanopee (son.role))];
}
} // namespace humus
