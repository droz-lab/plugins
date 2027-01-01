// Le niveau de sortie des kits de batterie puis des jeux de FX, en dB, dans leur ordre (SonsVoix.h). Ecrit par
// outils/calibrer.py : ne pas modifier a la main.
#pragma once

namespace humus::detail
{
constexpr float niveauxDesFrappes[124] = {
    1.7f, // Blues lent (12/8)
    4.5f, // Ballade jazz
    1.8f, // Soul (6/8)
    1.3f, // Prélude (arpèges)
    0.1f, // Metal lent (doom)
    1.2f, // Ambient
    1.6f, // Ballade pop
    2.8f, // Reggae (one drop)
    3.1f, // Lo-fi hip-hop
    2.3f, // Dub (steppers)
    1.6f, // Trip-hop
    2.1f, // Blues
    3.5f, // Hip-hop (boom bap)
    2.8f, // Chillout et downtempo
    -0.4f, // Reggaeton
    1.7f, // Classique
    2.8f, // Folk
    1.0f, // Metal (6/8)
    1.2f, // Soul et funk
    1.9f, // Country (boom-chicka)
    1.9f, // Pop rock
    2.4f, // Afrobeat
    -0.7f, // Pop synthé
    2.1f, // Country (train)
    1.7f, // Blues rock
    -2.9f, // Deep house
    -1.0f, // Dub techno
    1.1f, // Electro (house)
    -0.1f, // Bossa nova
    0.4f, // Techno
    0.1f, // Techno roulante
    5.8f, // Goa
    1.0f, // Metal
    4.9f, // Jazz
    -1.7f, // Trap
    0.2f, // Ska
    1.0f, // Psytrance
    1.7f, // Jazz valse
    -1.3f, // Dark psy
    -0.1f, // Valse
    3.2f, // Drum and bass
    0.6f, // Punk
    2.2f, // Pop punk
    2.1f, // Son et salsa (montuno)
    -0.6f, // Hardcore
    -1.6f, // Psychill
    -0.2f, // Psybient
    -0.7f, // Chillgressive
    -1.6f, // Psy progressive
    0.0f, // Psy groovy (offbeat)
    -0.5f, // Full-on
    0.6f, // Forest
    0.3f, // Hitech
    -1.5f, // Mentalcore
    -1.4f, // Acidcore
    -0.6f, // Tribe
    1.4f, // Disco
    0.7f, // Synthwave
    1.2f, // Cloud rap
    1.9f, // Post-rock
    0.5f, // Rock psyché
    0.1f, // Acid
    -1.9f, // Blues lent (12/8)
    -1.9f, // Ballade jazz
    -1.8f, // Soul (6/8)
    -1.8f, // Prélude (arpèges)
    -5.6f, // Metal lent (doom)
    -2.4f, // Ambient
    -1.9f, // Ballade pop
    -5.1f, // Reggae (one drop)
    -5.2f, // Lo-fi hip-hop
    -5.0f, // Dub (steppers)
    -5.2f, // Trip-hop
    -1.9f, // Blues
    -5.2f, // Hip-hop (boom bap)
    -2.4f, // Chillout et downtempo
    -6.3f, // Reggaeton
    -1.8f, // Classique
    -1.8f, // Folk
    -5.6f, // Metal (6/8)
    -1.8f, // Soul et funk
    -1.9f, // Country (boom-chicka)
    -5.4f, // Pop rock
    -5.5f, // Afrobeat
    -5.4f, // Pop synthé
    -1.9f, // Country (train)
    -5.5f, // Blues rock
    -2.4f, // Deep house
    -5.1f, // Dub techno
    -5.4f, // Electro (house)
    -1.8f, // Bossa nova
    -5.8f, // Techno
    -5.8f, // Techno roulante
    -6.7f, // Goa
    -5.6f, // Metal
    -1.9f, // Jazz
    -6.2f, // Trap
    -5.4f, // Ska
    -6.6f, // Psytrance
    -1.9f, // Jazz valse
    -5.9f, // Dark psy
    -1.8f, // Valse
    -6.1f, // Drum and bass
    -5.5f, // Punk
    -5.4f, // Pop punk
    -1.8f, // Son et salsa (montuno)
    -5.5f, // Hardcore
    -2.4f, // Psychill
    -2.4f, // Psybient
    -2.3f, // Chillgressive
    -6.6f, // Psy progressive
    -6.6f, // Psy groovy (offbeat)
    -6.6f, // Full-on
    -6.0f, // Forest
    -6.6f, // Hitech
    -6.1f, // Mentalcore
    -6.1f, // Acidcore
    -5.8f, // Tribe
    -1.8f, // Disco
    -6.2f, // Synthwave
    -2.3f, // Cloud rap
    -2.3f, // Post-rock
    -5.1f, // Rock psyché
    -5.8f, // Acid
};
}
