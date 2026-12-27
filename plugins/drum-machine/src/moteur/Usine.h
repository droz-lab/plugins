// Sons et kits d'usine. Un son = une machine, sa variante, six macros (et la page Kick pour les kicks).
#pragma once

#include "Voix.h"

#include <vector>

namespace ddm::usine
{
struct Son
{
    const char* id;     // stable : garde dans les kits et les etats
    const char* nom;    // UTF-8
    Machine machine;
    uint8_t variante;
    std::array<uint8_t, nbBase> macros;   // en % ; les autres macros sont neutres
    const char* etiquettes;               // separees par des virgules
    int forme = -1;                       // kicks : forme de la page Kick
};

const std::vector<Son>& sons();
const Son* trouverSon (const char* id) noexcept;
/** Le son qu'une piste neuve recoit, selon ce qu'on doit y entendre. */
const Son& sonDeDepart (droz::kit::Son s) noexcept;
/** La forme d'un kick (courbes, click, saturation). */
Kick formeKick (int forme) noexcept;

struct Kit
{
    const char* id;
    const char* nom;
    const char* famille;                 // la famille de styles du Drum Sequencer
    const char* etiquettes;              // caracteres et matiere
    int energie;                         // 1 a 5
    const char* sons[nbPistes];          // id des sons, nullptr = piste libre
    float niveaux[nbPistes];             // en dB, par rapport au poids normal
    float reverb, delai;                 // envois de depart, 0 a 1 (adaptes a chaque piste)
    float taille, ton;                   // la piece
};
const std::vector<Kit>& kits();
const Kit* trouverKit (const char* id) noexcept;
/** L'elan d'origine d'une piste d'un kit d'usine (souvent aucun). */
Elan elanDuKit (const char* kit, int piste) noexcept;

/** Ce que joue chaque piste d'un kit d'usine, dans l'ordre du Drum Sequencer : son, note. */
droz::kit::Son roleSon (int piste, const Son* s) noexcept;

/** Remplit une piste avec un son d'usine ; rend ses macros (0 a 1). Garde note, groupe et sortie si garderPlace. */
Macros poserSon (Piste& p, const Son& s, bool garderPlace) noexcept;

/** Poids vise d'un son (dB, mesure `poids`) : c'est ce qui rend un kit deja mixe. */
float poidsVise (droz::kit::Son son, Machine m) noexcept;
/** Poids d'un son stereo : la fenetre de 60 ms la plus forte, ponderee comme l'oreille. */
float poids (const float* g, const float* d, int n, double sr) noexcept;
/** Regle trimDb pour que le son pese ce qu'il doit. Rend un coup complet : fil de l'interface seulement. */
/** Ce que la mesure entend, avant de viser un poids : le meme son peut aller sur une snare ou sur un shaker. */
struct Pesee { float poids = 0.0f, crete = 1.0f; };
Pesee mesurerPoids (Piste p, const Macros& m, const Piste* mere, const Macros* mMere, Son2 sample = {}, float trimDb = 0.0f);
float trimPour (droz::kit::Son son, Machine machine, const Pesee& q) noexcept;
void peser (Piste& p, const Macros& m, const Piste* mere, const Macros* mMere, Son2 sample = {});
/** Rend un coup seul (interface, mesures). */
void rendreCoup (const Piste& p, const Macros& m, const Piste* mere, const Macros* mMere, double sr, std::vector<float>& g, std::vector<float>& d, float secondes, int coucheSeule = -1, float force = 0.8f, Son2 sample = {});
} // namespace ddm::usine
