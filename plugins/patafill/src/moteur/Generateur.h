// Generation et mutation des fills. Sans allocation : utilisable dans le fil audio (mode "nouveau fill a chaque note").
// Meme seed + memes reglages + meme pool = meme fill, au bit pres.
#pragma once

#include "Types.h"

namespace pf
{
/** Longueur du fill en tics, selon la signature (num / den) et le reglage longueur. */
int ticsFill (int longueur, int sigNum, int sigDen) noexcept;

/** Pas d'une grille fixe en tics (mixte : 6, la double croche). */
int pasGrille (int grille) noexcept;

/** Genere un fill complet. */
void generer (Fill& out, const ParamsGen& p, const InfoPool& pool, std::uint32_t seed) noexcept;

/** Variante du fill `in` : intensite 0 = presque rien, 1 = variation franche. */
void muter (Fill& out, const Fill& in, float intensite, const ParamsGen& p, const InfoPool& pool, std::uint32_t graine) noexcept;

/** Tire les valeurs aleatoires d'un coup a partir des reglages de son son. La graine vient du fill et de la
    place du coup : retirer apres un changement de reglage redonne le meme hasard. */
void tirerReglages (Coup& c, const ReglagesSon& r, std::uint32_t graine) noexcept;

/** Retire les valeurs de tous les coups du son `son` (apres un changement de ses reglages). */
void retirerSon (Fill& f, int son, const ReglagesSon& r) noexcept;

/** Seed suivante dans la suite du mode "nouveau fill a chaque note" (deterministe). */
std::uint32_t seedSuivante (std::uint32_t seed) noexcept;

/** Trie les coups par position (insertion, stable). */
void trierCoups (Fill& f) noexcept;

/** Les des des courbes du break : tirent au hasard (seme par `graine`) la courbe d'accents, de pitch ou de
    tightness, repetitions des ratchets comprises. */
void aleaAccents (Fill& f, int sigDen, std::uint32_t graine) noexcept;
void aleaPitchs (Fill& f, std::uint32_t graine) noexcept;
void aleaSerres (Fill& f, std::uint32_t graine) noexcept;
void aleaHaas (Fill& f, std::uint32_t graine) noexcept;

/** Index du coup qui occupe l'instant `tic` (sa case le couvre), -1 si le pas est libre. `sauf` : coup ignore. */
int coupA (const Fill& f, int tic, int sauf = -1) noexcept;
/** Premier pas libre de la grille du fill a partir de `depuis` (compris), -1 s'il n'y en a pas. */
int pasLibre (const Fill& f, int depuis) noexcept;

/** Remplace le son `ancien` par `nouveau` dans tous ses coups (valeurs aleatoires retirees pour le nouveau son). */
void remplacerSon (Fill& f, int ancien, int nouveau, const InfoPool& pool) noexcept;

/** Garde les courbes (accents, pitch, tightness) et les valeurs des ratchets de `ancien` dans `f` quand la grille
    n'a pas change (regeneration en direct depuis le pad). */
void garderCourbes (Fill& f, const Fill& ancien) noexcept;

/** Generation locale (selection du break) : `out` = `base` dont les coups qui partent dans [debut, fin[ sont
    remplaces par ceux de `neuf` dans la meme plage. Le cadre (longueur, grille, courbes) reste celui de `base`. */
void fusionnerPlage (Fill& out, const Fill& base, const Fill& neuf, int debut, int fin) noexcept;

/** Un son tirable pour ce tag, tire selon les poids (-1 si aucun). `u` dans [0, 1). */
int choisirSon (const InfoPool& pool, Tag tag, float u) noexcept;
} // namespace pf
