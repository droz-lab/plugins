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

/** Un son tirable pour ce tag, tire selon les poids (-1 si aucun). `u` dans [0, 1). */
int choisirSon (const InfoPool& pool, Tag tag, float u) noexcept;
} // namespace pf
