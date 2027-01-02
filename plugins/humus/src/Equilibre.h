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
    { -1.5f, -1.5f, -4.0f, -1.5f, -7.0f, -1.5f, -1.5f, 6.0f }, // blues-lent
    { -2.0f, -2.0f, -3.0f, -2.0f, -2.0f, -2.0f, -2.0f, -1.0f }, // jazz-ballade
    { -2.0f, -4.0f, -4.0f, -2.0f, -2.0f, -2.0f, -2.0f, 4.0f }, // soul-ballade
    { 0.0f, 0.0f, -3.0f, 0.0f, -6.5f, 0.0f, -2.0f, 0.0f }, // classique-prelude
    { -1.0f, -1.0f, -1.5f, -1.0f, -1.0f, -1.0f, -1.0f, 3.0f }, // metal-lent
    { 4.5f, -2.0f, -0.5f, -0.5f, -0.5f, -0.5f, 1.0f, 1.5f }, // ambient
    { -4.0f, -4.0f, -4.0f, -4.0f, -4.0f, -4.0f, -4.0f, 5.5f }, // pop-ballade
    { 0.5f, -4.5f, -6.5f, -6.5f, -6.0f, -4.5f, 2.5f, 0.5f }, // reggae
    { 1.0f, -4.5f, -7.5f, -4.5f, -4.5f, -10.0f, 0.5f, 4.0f }, // lofi
    { 2.0f, -1.5f, -1.5f, -5.5f, -2.5f, -6.0f, -2.5f, 5.5f }, // dub
    { 4.0f, -6.5f, -5.0f, -4.5f, -4.5f, -10.0f, 1.0f, 2.5f }, // trip-hop
    { -2.0f, -2.0f, -2.5f, -2.0f, -5.0f, -2.0f, -3.0f, 5.0f }, // blues
    { -5.0f, -5.0f, -5.5f, -5.0f, -5.0f, -5.5f, -6.0f, 3.5f }, // hip-hop
    { -0.5f, -1.0f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, 1.0f }, // chillout
    { -2.5f, -2.5f, -2.5f, -2.5f, -2.5f, -3.5f, -2.5f, 1.5f }, // reggaeton
    { -0.5f, -0.5f, -0.5f, -0.5f, -4.5f, -0.5f, -2.0f, -5.0f }, // classique
    { -3.5f, -3.5f, -4.0f, -3.5f, -6.5f, -3.5f, -3.5f, 4.5f }, // folk
    { -2.0f, -2.0f, -1.0f, -2.0f, -2.0f, -2.0f, -2.0f, 2.5f }, // metal-six-huit
    { -6.0f, -8.0f, -9.0f, -8.0f, -8.0f, -8.0f, 1.5f, 1.0f }, // soul-funk
    { -5.0f, -5.0f, -6.5f, -5.0f, -4.5f, -5.0f, -6.0f, 4.5f }, // country-boom-chicka
    { -3.0f, -3.0f, -2.5f, -3.0f, -3.0f, -3.0f, -3.0f, 3.0f }, // pop-rock
    { -1.5f, -3.5f, -3.5f, -1.5f, -8.0f, -1.5f, -1.5f, 4.5f }, // afrobeat
    { -2.5f, -2.5f, -2.5f, -2.5f, -2.5f, -2.5f, -2.5f, 3.5f }, // pop-synthe
    { -5.0f, -5.0f, -7.5f, -5.0f, -6.0f, -5.0f, -6.5f, 3.5f }, // country
    { -1.0f, -1.0f, -2.0f, -1.0f, -2.5f, -1.0f, -2.0f, 5.0f }, // blues-rock
    { 3.0f, -8.0f, -9.5f, -8.0f, -8.0f, -8.5f, 0.5f, -1.5f }, // deep-house
    { 0.5f, -2.5f, 3.5f, -1.5f, -1.0f, -3.0f, 0.5f, 4.5f }, // dub-techno
    { -2.5f, -10.0f, -10.0f, -10.0f, -10.0f, -12.0f, -0.5f, -10.0f }, // house
    { -2.5f, -2.5f, -2.5f, -2.5f, -4.0f, -2.5f, -3.0f, 5.0f }, // bossa
    { 0.5f, -12.0f, -12.0f, -11.0f, -12.0f, -12.0f, -1.5f, -11.0f }, // techno
    { -1.5f, -10.5f, -8.0f, -8.0f, -11.0f, -8.5f, 3.0f, -8.0f }, // techno-roulante
    { -6.5f, -4.0f, -5.5f, -6.5f, -5.5f, -5.5f, -1.5f, -5.5f }, // goa
    { -2.0f, -2.0f, -5.0f, -2.0f, -2.0f, -2.0f, -2.0f, 2.0f }, // metal
    { -0.5f, -0.5f, -2.5f, -0.5f, -1.0f, -0.5f, -0.5f, 6.0f }, // jazz
    { -2.5f, -1.0f, -2.5f, -2.5f, -2.5f, -4.5f, -2.5f, -4.5f }, // trap
    { -6.5f, -5.0f, -8.0f, -7.0f, -7.0f, -5.0f, 0.5f, -1.0f }, // ska
    { -1.0f, -6.5f, -9.0f, -10.0f, -9.0f, -9.5f, -0.5f, -8.0f }, // psytrance
    { -4.0f, -4.0f, -4.5f, -4.0f, -4.0f, -4.0f, -5.0f, 4.0f }, // jazz-valse
    { -1.0f, -9.0f, -9.5f, -12.0f, -10.0f, -10.5f, -1.0f, -0.5f }, // dark-psy
    { -1.5f, -1.5f, -2.5f, -1.5f, -1.5f, -1.5f, -1.5f, -5.0f }, // classique-valse
    { -3.0f, -8.5f, -8.5f, -8.5f, -8.5f, -9.0f, 0.5f, -7.0f }, // drum-and-bass
    { -1.0f, -1.0f, -2.0f, -1.0f, -1.0f, -2.0f, -1.0f, 1.5f }, // punk
    { -2.0f, -2.5f, -2.5f, -2.0f, -0.5f, -2.0f, -2.0f, 4.0f }, // pop-punk
    { -4.0f, -4.0f, -5.5f, -4.0f, -6.5f, -4.0f, -4.0f, 5.0f }, // salsa
    { -1.0f, -1.0f, -2.0f, -1.0f, -1.0f, -1.5f, -1.0f, 1.0f }, // punk-hardcore
    { 3.0f, -4.0f, -7.0f, -8.5f, -7.0f, -9.0f, 1.0f, -3.0f }, // psychill
    { 1.0f, -4.5f, -3.5f, -3.5f, -3.5f, -3.5f, 3.5f, -1.0f }, // psybient
    { 1.5f, -2.5f, -3.5f, -5.5f, -3.5f, -2.5f, 0.0f, 2.0f }, // chillgressive
    { -0.5f, -5.0f, -8.0f, -9.0f, -7.0f, -7.5f, 0.0f, 2.0f }, // psy-progressive
    { 1.0f, -5.5f, -7.5f, -10.0f, -10.0f, -7.5f, -1.5f, -1.5f }, // psy-groovy
    { -1.0f, -8.5f, -11.0f, -12.0f, -10.0f, -10.0f, -0.5f, -10.0f }, // full-on
    { 2.5f, -6.5f, -5.5f, -6.5f, -7.5f, -8.0f, -0.5f, -0.5f }, // forest
    { -1.5f, -9.5f, -11.5f, -12.0f, -10.5f, -10.0f, -1.5f, -7.0f }, // hitech
    { 3.0f, -12.0f, -11.5f, -12.0f, -12.0f, -12.0f, 1.5f, -7.5f }, // mentalcore
    { 3.5f, -12.0f, -11.5f, -12.0f, -12.0f, -12.0f, 0.5f, -5.0f }, // acidcore
    { 2.5f, -10.5f, -10.0f, -12.0f, -12.0f, -12.0f, -0.5f, -1.0f }, // tribe
    { -9.5f, -4.5f, -6.5f, -4.5f, -4.5f, -4.5f, -2.5f, 4.5f }, // disco
    { -4.5f, -7.0f, -5.5f, -5.5f, -5.5f, -5.5f, -0.5f, 2.5f }, // synthwave
    { 3.5f, -2.5f, -4.5f, -4.5f, -4.5f, -7.0f, 2.5f, 1.5f }, // cloud
    { 1.0f, -2.0f, -4.5f, -2.0f, -2.0f, -2.0f, 0.5f, 1.5f }, // post-rock
    { 1.5f, -5.0f, -4.5f, -5.0f, -5.0f, -5.0f, -1.0f, 1.5f }, // rock-psyche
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
