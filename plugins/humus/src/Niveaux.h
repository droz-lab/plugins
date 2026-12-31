// Le niveau de sortie de chaque son d'usine, en dB, dans l'ordre de `sonsDUsine()`. Ecrit par outils/calibrer.py :
// ne pas modifier a la main.
#pragma once

namespace humus::detail
{
constexpr float niveauxDesSons[186] = {
    -0.2f, -1.5f, -6.7f, // Blues lent (12/8)
    -0.4f, -0.6f, 1.1f, // Ballade jazz
    -5.2f, -0.9f, 0.0f, // Soul (6/8)
    -8.0f, 1.2f, 4.0f, // Prélude (arpèges)
    -3.9f, -1.7f, -0.0f, // Metal lent (doom)
    -0.0f, 1.7f, -0.5f, // Ambient
    -6.8f, 1.7f, -0.2f, // Ballade pop
    0.0f, -2.7f, -0.0f, // Reggae (one drop)
    -6.4f, 3.4f, -0.6f, // Lo-fi hip-hop
    -5.0f, -3.0f, -0.5f, // Dub (steppers)
    -5.6f, -2.1f, -7.5f, // Trip-hop
    0.0f, -1.2f, -7.2f, // Blues
    -5.6f, 4.2f, 1.0f, // Hip-hop (boom bap)
    0.0f, 1.4f, 0.0f, // Chillout et downtempo
    4.0f, 0.9f, 2.4f, // Reggaeton
    -8.0f, -0.0f, 0.0f, // Classique
    0.6f, 1.9f, -1.6f, // Folk
    -5.3f, -2.1f, -3.6f, // Metal (6/8)
    0.5f, -2.0f, -0.0f, // Soul et funk
    1.6f, 0.3f, -0.7f, // Country (boom-chicka)
    -8.1f, -1.3f, -6.9f, // Pop rock
    -4.7f, -3.7f, 2.0f, // Afrobeat
    0.0f, -8.0f, 0.0f, // Pop synthé
    1.2f, 0.7f, -0.1f, // Country (train)
    -8.8f, -1.9f, -3.1f, // Blues rock
    -1.4f, -4.6f, 4.9f, // Deep house
    -6.2f, 3.7f, -0.4f, // Dub techno
    0.0f, -0.4f, -0.8f, // Electro (house)
    -1.3f, -0.5f, 2.0f, // Bossa nova
    1.4f, 1.1f, -0.0f, // Techno
    -3.8f, 0.8f, -5.1f, // Techno roulante
    -1.3f, -6.4f, -4.8f, // Goa
    -3.9f, -2.2f, -0.0f, // Metal
    -0.0f, -2.1f, 1.7f, // Jazz
    -3.6f, -0.3f, 0.0f, // Trap
    -4.8f, -4.3f, -1.1f, // Ska
    -0.9f, -5.1f, 0.0f, // Psytrance
    0.5f, 0.7f, 2.2f, // Jazz valse
    -5.2f, 0.4f, -6.6f, // Dark psy
    -0.3f, -2.2f, 6.0f, // Valse
    -5.7f, -4.8f, -1.0f, // Drum and bass
    -5.9f, -2.9f, -5.2f, // Punk
    -8.0f, -6.2f, -6.4f, // Pop punk
    1.2f, -1.1f, -3.6f, // Son et salsa (montuno)
    -3.9f, -2.0f, -3.3f, // Hardcore
    -6.7f, -3.2f, -6.0f, // Psychill
    -8.5f, 0.3f, -7.6f, // Psybient
    -4.2f, -7.1f, -7.5f, // Chillgressive
    -4.7f, -6.6f, -5.9f, // Psy progressive
    -5.0f, 3.2f, -4.6f, // Psy groovy (offbeat)
    -1.3f, -5.2f, -7.7f, // Full-on
    -4.2f, 4.8f, -5.1f, // Forest
    -4.3f, 4.1f, -5.4f, // Hitech
    -3.6f, -4.1f, -5.2f, // Mentalcore
    -4.5f, -2.1f, -6.5f, // Acidcore
    -3.9f, -1.0f, -6.0f, // Tribe
    -4.7f, -3.6f, -3.2f, // Disco
    1.4f, -6.6f, -4.8f, // Synthwave
    -7.7f, -0.5f, -7.0f, // Cloud rap
    -9.1f, -8.8f, -9.5f, // Post-rock
    -8.2f, 0.1f, -7.3f, // Rock psyché
    -0.1f, -4.7f, -0.1f, // Acid
};
}
