// Le niveau de sortie des sons d'Accords, d'Arpege et de Contrechant, en dB, dans leur ordre (SonsVoix.h). Ecrit par
// outils/calibrer.py : ne pas modifier a la main.
#pragma once

namespace humus::detail
{
constexpr float niveauxDesVoix[138] = {
    3.3f, -1.8f, -3.8f, // Blues lent (12/8)
    3.1f, -0.8f, 6.0f, // Ballade jazz
    -3.2f, 3.1f, -5.3f, // Soul (6/8)
    6.0f, -0.9f, -5.2f, // Prélude (arpèges)
    -6.3f, -1.7f, -7.0f, // Metal lent (doom)
    -4.0f, 0.4f, -7.6f, // Ambient
    -0.0f, 0.0f, -5.1f, // Ballade pop
    3.9f, -1.1f, -3.0f, // Reggae (one drop)
    0.9f, 3.2f, -4.1f, // Lo-fi hip-hop
    5.0f, 1.0f, 5.9f, // Dub (steppers)
    -7.6f, -3.1f, -3.0f, // Trip-hop
    4.1f, -1.5f, -3.9f, // Blues
    0.9f, -0.5f, -6.9f, // Hip-hop (boom bap)
    -0.6f, 4.2f, -7.2f, // Chillout et downtempo
    3.4f, 3.3f, -4.8f, // Reggaeton
    3.3f, -0.3f, -3.6f, // Classique
    1.4f, 0.4f, -5.9f, // Folk
    -4.9f, 1.8f, -3.0f, // Metal (6/8)
    1.7f, -3.0f, -4.9f, // Soul et funk
    0.4f, 0.5f, -0.9f, // Country (boom-chicka)
    -7.7f, 2.5f, -8.6f, // Pop rock
    2.7f, 0.6f, -7.5f, // Afrobeat
    -4.3f, 6.0f, -5.1f, // Pop synthé
    1.3f, 0.6f, 1.4f, // Country (train)
    -6.3f, -2.5f, -5.3f, // Blues rock
    1.4f, 4.2f, -6.8f, // Deep house
    4.1f, 6.0f, -7.0f, // Dub techno
    1.6f, 4.9f, -5.7f, // Electro (house)
    1.5f, 3.3f, -1.3f, // Bossa nova
    2.2f, 2.1f, -9.4f, // Techno
    4.9f, 6.0f, -9.1f, // Techno roulante
    4.1f, 1.1f, -4.2f, // Goa
    -3.9f, 2.6f, -2.1f, // Metal
    4.9f, 3.8f, -3.5f, // Jazz
    2.7f, -1.6f, -0.9f, // Trap
    4.1f, -0.5f, -3.9f, // Ska
    3.0f, 2.0f, -9.1f, // Psytrance
    4.1f, 0.3f, -2.2f, // Jazz valse
    4.1f, 3.1f, -8.4f, // Dark psy
    1.8f, 1.7f, -5.3f, // Valse
    3.0f, 2.6f, -5.6f, // Drum and bass
    -5.4f, -3.3f, -3.1f, // Punk
    -6.5f, -1.5f, -3.2f, // Pop punk
    4.9f, 3.0f, -5.4f, // Son et salsa (montuno)
    -3.5f, -2.7f, -2.3f, // Hardcore
    1.2f, -0.6f, -9.9f, // Acid
};
}
