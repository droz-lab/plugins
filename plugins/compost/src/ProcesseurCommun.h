#pragma once

// Constantes et aides communes au processeur et a la lecture de l'etat (etape AA de la chaine 6 : la conversion des
// etats sortie de PluginProcessor.cpp dans Etat.cpp, sans changement de comportement). Prive au plugin.
#include "PluginProcessor.h"

#include <atomic>
#include <cmath>

namespace compost_processeur
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
// 2 (palier 2, etape 2) : role ramene a Basse, Accords ; un ancien Arpege ou Melodie devient Accords.
// 3 (palier 2, etape 4) : cases saisies du cycle (enfant CASES) et emplacements de presets (enfant EMPLACEMENTS).
//   Un etat 2 n'en a pas : cases libres, emplacements vides (le courant prend les reglages de l'etat).
// 4 (0.0.7, strumming) : "rythme" devient muet, remplace par "duree_accord" et "motif" (aussi dans les emplacements).
//   Un etat 3 : "Un par mesure" donne 1 mesure, "Deux par mesure" 1/2 mesure (ce qu'il jouait), motif plaque.
// 5 (0.0.10, rang) : "surprise" devient muet, remplace par "rang" ; la progression choisie est enregistree par ses
//   accords (enfant CHOIX, et attributs "x0" a "x7" de chaque emplacement). Un etat 4 : le chef recalcule une fois la
//   progression a l'ancienne (surprise et graine) et l'enregistre : le morceau sonne pareil (Choix::heritage).
// 6 (0.0.11, styles) : "style" devient muet, remplace par les poids "poids_..." (aussi dans les emplacements) et le
//   filtre de la liste ("filtre_style"). Un etat 5 : la famille choisie devient une ponderation
//   (compost_plugin::poidsDuStyleAncien) ; la progression choisie est gardee (ses accords), le morceau sonne pareil.
//   0.0.12 (familles de fonctions) ajoute "filtre_famille" (identifiant de regle, facultatif : absent = toutes), sans
//   changer de version : un etat 6 d'avant se relit tel quel.
//   Etape K2 (styles de Chordonomicon) ajoute cinq poids ("poids_electro" a "poids_punk", rangs 18 a 22 des
//   emplacements), sans changer de version : absents d'un etat d'avant, ils reprennent leur defaut (0 %), dans les
//   parametres comme dans les emplacements ; le melange, donc le morceau, ne change pas.
// 7 (etape N, palier 3) : le role se choisit par "partie" (Basse, Accords, Arpege, Melodie) ; "role" (Basse, Accords)
//   reste lu comme alias (ancien device Max, automations d'un Set 0.1.0). Un etat 6 : "partie" prend la valeur de
//   "role" ; les reglages des roles (basse_jeu...) prennent leur defaut, la basse "Suivre le motif" (celle du 0.1).
//   Etape W (0.1.11) ajoute "redemarrage", les cinq "muet_...", l'attribut "portees" et les reglages de la batterie
//   dans les emplacements, sans changer de version : un etat d'avant n'a pas "redemarrage" et prend Mesure (ce qu'il
//   jouait ; une instance neuve part en Instantane) ; rien de muet, toutes les portees posees ; un emplacement sans les
//   reglages de la batterie prend ceux de l'etat (ils etaient communs aux emplacements).
//   Etape WB (0.1.12) ajoute "communes_basse" (les notes communes de la basse, Rejouees pour une instance neuve), sans
//   changer de version : un etat d'avant ne l'a pas et prend la valeur de son "communes", qui valait pour la basse
//   aussi. Les nouveaux defauts (arpege 1/4 et gate 10 %, melodie sans ornement et ambitus au plus bas) ne valent que
//   pour une instance neuve : un etat 0.1.3 et plus porte ses valeurs.
// 8 (etape Y de la chaine 5) : duree et motif par case ("d0" a "d7", "m0" a "m7" dans CASES et dans chaque
//   emplacement) ; "duree_accord" gagne "4 mesures" (en fin de liste, defaut des instances neuves) ; "accords_gate"
//   (gate des accords) declare apres tous les autres et range dans les emplacements. Un etat 7 n'a ni champs par case
//   (tout "comme la progression" et "comme le role") ni gate (100 %, les frappes telles quelles) : il sonne pareil.
//   Etape YB (0.1.16) ajoute, sans changer de version : dix jeux de basse au bout de "basse_jeu" (les valeurs d'avant ne
//   changent pas) ; "batterie_vitesse" (/4 a x4) declare apres tous les autres, range dans les emplacements et suivi par
//   les pupitres. Absent d'un etat d'avant : x1, le patron lu comme avant.
// 9 (etape ZM de la chaine 5) : "melodie_densite" gagne Rondes en tete (Rondes, Blanches, Noires, Croches : du plus
//   lent au plus rapide) ; un etat 8 et moins est converti (+1, dans l'etat et chaque emplacement : Croches reste
//   Croches). Cinq reglages declares apres tous les autres, ranges dans les emplacements et suivis par les pupitres :
//   "melodie_forme" (Egale), "melodie_passage" et "melodie_silences" (0 %), "melodie_liees" (Liees pour une instance
//   neuve), "melodie_glide" (eteint). Un etat d'avant prend leur defaut (lecture tolerante).
// 10 (etape AA de la chaine 6, audit du 05/12) : "duree_accord" reordonne du plus court au plus long (1/2 mesure,
//   1 mesure, 2 mesures, 4 mesures) pour ses crans ; un etat 9 et moins est converti (2 mesures et 1/2 mesure
//   echangees, dans l'etat et chaque emplacement : la meme duree). Defaut neuf inchange (4 mesures, rang 3).
inline constexpr int stateVersion = 10;
inline constexpr double tolerancePpq = 1.0e-3;
inline constexpr double epsilonNoires = 1.0e-9;
inline constexpr int dureeUneMesure = 1;
inline constexpr int dureeDemiMesure = 0, dureeDeuxMesures = 2, dureeQuatreMesures = 3; // valeurs du reglage "duree_accord" (etat 10)
// Avant l'etat 10 : 2 mesures, 1 mesure, 1/2 mesure, 4 mesures. Echange 0 <-> 2 pour convertir.
inline float dureeVersEtat10 (float ancienne) noexcept
{
    if (! std::isfinite (ancienne))
        return ancienne;
    const int v = juce::roundToInt (ancienne);
    return static_cast<float> (v == 0 ? 2 : (v == 2 ? 0 : v));
}

inline int choix (const std::atomic<float>* p, int max) noexcept
{
    return juce::jlimit (0, max, juce::roundToInt (p->load()));
}
} // namespace compost_processeur

using namespace compost_processeur;
