// Le niveau de sortie de chaque son d'usine, en dB, dans l'ordre de `sonsDUsine()`. Ecrit par outils/calibrer.py :
// ne pas modifier a la main.
#pragma once

namespace humus::detail
{
constexpr float niveauxDesSons[186] = {
    2.0f, -1.5f, -6.7f, // Blues lent (12/8)
    2.2f, 0.2f, 1.1f, // Ballade jazz
    -2.5f, -0.9f, 0.0f, // Soul (6/8)
    -4.0f, 1.2f, 4.0f, // Prélude (arpèges)
    0.3f, -1.7f, -0.0f, // Metal lent (doom)
    -6.3f, 1.7f, -0.5f, // Ambient
    -4.0f, 1.7f, -0.2f, // Ballade pop
    2.0f, -2.7f, -0.0f, // Reggae (one drop)
    0.7f, 3.4f, -0.6f, // Lo-fi hip-hop
    -5.6f, -3.0f, -0.5f, // Dub (steppers)
    -1.3f, -2.1f, -7.5f, // Trip-hop
    1.8f, -1.2f, -7.2f, // Blues
    5.7f, 5.1f, 1.0f, // Hip-hop (boom bap)
    2.5f, 4.0f, 0.0f, // Chillout et downtempo
    6.0f, 1.7f, 2.4f, // Reggaeton
    -4.0f, 0.7f, 0.0f, // Classique
    2.8f, 2.7f, -1.6f, // Folk
    -1.3f, -2.1f, -3.6f, // Metal (6/8)
    0.9f, -2.0f, -0.0f, // Soul et funk
    3.6f, 0.3f, -0.7f, // Country (boom-chicka)
    -4.9f, -1.3f, -6.9f, // Pop rock
    -2.6f, -3.7f, 2.0f, // Afrobeat
    0.8f, -8.0f, 0.0f, // Pop synthé
    3.3f, 0.7f, -0.1f, // Country (train)
    -7.5f, -1.9f, -3.1f, // Blues rock
    -3.4f, -4.6f, 4.9f, // Deep house
    -3.3f, 4.7f, -0.4f, // Dub techno
    6.0f, -0.4f, -0.8f, // Electro (house)
    2.2f, -0.5f, 2.0f, // Bossa nova
    0.2f, 1.1f, -0.0f, // Techno
    -3.8f, 0.8f, -5.5f, // Techno roulante
    0.4f, -6.4f, -4.8f, // Goa
    0.7f, -2.2f, -0.0f, // Metal
    2.5f, -2.1f, 1.7f, // Jazz
    -0.4f, -0.3f, 0.0f, // Trap
    4.9f, -4.3f, -1.1f, // Ska
    0.5f, -5.1f, 0.0f, // Psytrance
    3.2f, 1.6f, 2.2f, // Jazz valse
    -4.6f, 0.4f, -6.6f, // Dark psy
    2.6f, -2.2f, 6.0f, // Valse
    -2.3f, -4.8f, -1.0f, // Drum and bass
    -3.0f, -2.9f, -5.2f, // Punk
    -5.2f, -4.6f, -6.4f, // Pop punk
    3.3f, -0.3f, -3.6f, // Son et salsa (montuno)
    -0.1f, -2.0f, -3.3f, // Hardcore
    -4.6f, -3.2f, -6.0f, // Psychill
    -6.4f, 0.3f, -7.6f, // Psybient
    -4.9f, -7.1f, -7.5f, // Chillgressive
    -2.9f, -6.6f, -5.9f, // Psy progressive
    -6.0f, 3.2f, -4.6f, // Psy groovy
    -1.2f, -5.2f, -7.7f, // Full-on
    -4.5f, 4.8f, -6.6f, // Forest
    -2.8f, 4.1f, -5.4f, // Hitech
    -3.5f, -4.1f, -6.0f, // Mentalcore
    -3.6f, -2.1f, -6.5f, // Acidcore
    0.1f, -1.0f, -7.1f, // Tribe
    3.2f, -3.6f, -3.2f, // Disco
    1.2f, -6.6f, -4.8f, // Synthwave
    -4.0f, -0.5f, -7.0f, // Cloud rap
    -4.1f, -8.8f, -9.5f, // Post-rock
    -1.8f, 0.1f, -7.3f, // Rock psyché
    3.3f, -4.7f, -0.1f, // Acid
};
}
