// Droz Snare, moteur : analyses hors temps reel (transitoire, niveau, alignement de phase). C++ pur.
#pragma once

#include "Moteur.h"

#include <vector>

namespace snare
{
/** Indice du debut de l'attaque : premier depassement de 10 % de la crete, recule jusqu'au calme qui precede
    (5 ms au plus). Un sample qui commence sur son attaque renvoie 0. */
int detecterTransitoire (const float* x, int n, double sr) noexcept;

/** Remplit transitoire et niveauDb d'un sample fraichement decode. */
void analyserEchantillon (Echantillon& e);

struct ResultatAlignement
{
    int layer = -1;
    bool applique = false;
    float decalageMs = 0.0f;   // ajoute au reglage d'alignement du layer
    bool inverse = false;      // polarite retournee
    float gainDb = 0.0f;       // gain du cumul avec la reference
};

/** Aligne les layers actifs sur une reference (le plus fort dans le grave si reference < 0).
    seul >= 0 : n'aligne que ce layer. Ecrit dans m.l[k].alignMs / alignInverse quand le gain vaut la peine. */
std::vector<ResultatAlignement> alignerPhases (const Params& p, Modele& m, double sr, int seul = -1, int reference = -1,
                                               float maxMs = 5.0f, float seuilDb = 0.3f);

/** Layer de reference choisi automatiquement (le plus d'energie sous 200 Hz), -1 si aucun layer ne sonne. */
int referenceGrave (const Params& p, const Modele& m, double sr);
} // namespace snare
