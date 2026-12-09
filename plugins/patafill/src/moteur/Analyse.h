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

/** Empreinte d'un coup pour reperer les doublons : enveloppe (dB, 40 fenetres de 5 ms) et spectre de l'attaque
    (dB, 24 bandes de 40 Hz a 16 kHz), plus la duree. */
struct Empreinte
{
    float enveloppe[40] {};
    float spectre[24] {};
    float duree = 0.0f;
};
Empreinte empreinte (const float* mono, int n, double sr);
/** Ressemblance 0..1 : la plus faible des correlations (enveloppe, spectre), 0 si les durees different trop.
    Au-dessus de 0,95, deux tranches sont le meme coup (decoupe d'une boucle : une seule est gardee). */
float ressemblance (const Empreinte& a, const Empreinte& b) noexcept;
} // namespace pf
