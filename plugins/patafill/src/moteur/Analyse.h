// Analyse des samples du pool, hors fil audio : transitoires (decoupe des boucles), one-shot ou boucle, tag.
#pragma once

#include "Types.h"

#include <vector>

namespace pf
{
struct Caracteristiques
{
    float duree = 0.0f;       // s
    float decay = 0.0f;       // s pour tomber 30 dB sous la crete
    float centroide = 0.0f;   // Hz, sur l'attaque
    float graves = 0.0f;      // part de l'energie sous 150 Hz
    float platitude = 0.0f;   // 0 tonal .. 1 bruit
    float chute = 0.0f;        // le centroide baisse-t-il (grosse caisse, tom) : rapport fin / debut
    float fondamentale = 0.0f; // Hz, pic du spectre apres l'attaque
    int transitoires = 0;
};

/** Points de coupe (en echantillons) sur les transitoires. sensibilite 0..1 : 1 = coupe le moindre coup.
    Le premier point est toujours 0. */
std::vector<int> detecterTransitoires (const float* mono, int n, double sr, float sensibilite);

Caracteristiques analyser (const float* mono, int n, double sr);

/** Une boucle (plusieurs coups, assez longue) ou un one-shot. */
bool estBoucle (const Caracteristiques& c) noexcept;

/** Tag le plus probable d'apres les caracteristiques. */
Tag classer (const Caracteristiques& c) noexcept;
} // namespace pf
