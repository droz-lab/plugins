#pragma once

#include "compost/lignes.h"
#include "compost/motifs.h"

#include <string>
#include <vector>

// Grooves et grille rythmique commune (chaine 6, etape AH ; regles groove-gabarits, accents-grille-commune,
// melodie-caisse-claire de savoir/regles/batterie.json).
//
// 1. Grooves : un gabarit donne, pour chaque pas de double croche d'une mesure de 4 temps, un decalage (en noires) et un
//    facteur de force. Comme le ternaire (compost/ternaire.h), il se pose au dernier moment (export MIDI, table du
//    plugin) sur des notes ecrites droit, sur toute la piste : la partition et le rapport restent droits. Les forces se
//    lisent sur la date droite (avant le ternaire), les decalages se posent apres le ternaire, sur les seules notes
//    restees sur la grille des doubles croches (en ternaire, les contretemps ont deja bouge : un swing MPC n'y ajoute
//    rien). "Aucun" : rien ne change, a l'octet.
//    Gabarits : swing MPC de Roger Linn (la seconde double croche de chaque croche retardee : 50 % droit, 54 % "detend
//    sans sonner swing", 66 % triolet parfait ; Attack Magazine, entretien lu le 05/12/2026) ; en arriere et en avant
//    (les temps 2 et 4 un peu apres ou avant : le jeu "laid-back" ou "pushed", amplitudes SUPPOSE) ; accents
//    metriques (la force suit la hierarchie des temps : 1, 3, 2 et 4, contretemps, doubles ; amplitudes SUPPOSE).
//
// 2. Grille commune : les accords et la melodie peuvent prendre les accents de la batterie (kick, caisse claire, clap,
//    side stick, hors notes fantomes) ; la melodie peut aussi prendre les attaques des accords. Dans les styles a
//    backbeat (caisse claire ou clap sur les temps 2 et 4), la melodie evite de doubler la caisse claire et appuie plutot
//    les temps 1 et 3 ou les contretemps de croche, sauf la derniere note d'une phrase, ou les couches se rejoignent
//    (Biamonte, "Formal functions of metric dissonance in rock music", Routledge Companion to Popular Music Analysis,
//    2018, p. 192-194, lu le 05/12/2026).
namespace compost
{
enum class Groove
{
    aucun,
    mpc54, mpc58, mpc62, mpc66, mpc71, // swing MPC (Linn) : 54 a 71 %
    enArriere,                         // temps 2 et 4 en retard (laid-back)
    enAvant,                           // temps 2 et 4 en avance (pushed)
    accents                            // forces seulement : hierarchie metrique
};
constexpr int nbGrooves = 9;

struct GabaritGroove
{
    double decalage[16] {}; // en noires, par pas de double croche de la mesure de 4 temps
    double force[16] {};    // facteur de la force
};

const GabaritGroove& gabarit (Groove);
// Vrai pour les gabarits qui lisent la mesure de 4 temps (En arriere, En avant, Accents) : hors 4/4, ils ne s'appliquent
// pas (le swing MPC, lui, se lit dans chaque croche et vaut pour toute mesure).
bool grooveDeMesure (Groove);
// Le groove effectif pour une mesure de "temps" noires.
Groove grooveSelonMesure (Groove, double temps);
const char* nomGroove (Groove);
bool lireGroove (const std::string&, Groove&);

// Le pas de double croche (0 a 15) d'une date en noires sur la grille des doubles croches, -1 hors grille.
int pasDuGroove (double noires, double tolerance = 1.0e-6);
// La date deplacee (hors grille : inchangee).
double placerGroove (double noires, Groove, double tolerance = 1.0e-6);
// Le facteur de force d'une date droite (hors grille : 1).
double forceGroove (double noires, Groove, double tolerance = 1.0e-6);

// Forces (sur les dates droites) puis decalages, separes pour encadrer le ternaire.
void grooverForces (std::vector<NoteRythmee>&, Groove);
void grooverDates (std::vector<NoteRythmee>&, Groove);

// Accents de la batterie : les attaques de kick (35, 36), caisse claire (38, 40), clap (39) et side stick (37) qui ne
// sont pas des notes fantomes (force au-dessus de forceFantome), dates triees sans doublon, en noires.
std::vector<double> accentsBatterie (const LigneRole& batterie);
// Les attaques de caisse claire et de clap (hors fantomes), triees.
std::vector<double> caisseClaire (const LigneRole& batterie);
// Vrai si la batterie a un backbeat : sur sa premiere mesure de 4 temps, caisse claire ou clap aux temps 2 et 4.
bool backbeat (const LigneRole& batterie);

// Le motif d'accords pris sur les accents de la batterie (premiere mesure, "noiresMesure" noires) : une frappe de toutes
// les voix par accent, jusqu'a l'accent suivant ; force d'accent sur le kick du 1 et la caisse claire, attaque sinon.
// Vide (aucune frappe) si la batterie n'a pas d'accent.
MotifCompile motifDesAccents (const LigneRole& batterie, double noiresMesure = 4.0);

// Les dates d'attaque des accords joues avec un motif ("noires" = 0 : une frappe par case), "cases" cases de
// "noiresCase" noires, triees sans doublon.
std::vector<double> attaquesAccords (const MotifCompile&, int cases, double noiresCase);

// La melodie calee sur une grille d'accents (regles accents-grille-commune, melodie-caisse-claire). Chaque attaque qui
// n'est pas sur la grille va a l'accent le plus proche a une double croche au plus, sans sortir de sa case ni passer une
// autre note ; une attaque qui double une date "evitee" (caisse claire en backbeat) va a un accent permis, sinon au
// contretemps de croche voisin (avant d'abord), sauf la derniere note d'une phrase ("noiresPhrase" noires). La note qui
// precede suit (legato et glide gardes). Les raisons gardent leur rang. Rend le nombre d'attaques deplacees.
int calerMelodie (LigneRole& melodie, const std::vector<double>& grille, const std::vector<double>& evitees,
                  double noiresCase, double noiresPhrase);

// AccentsMelodie : compost/lignes.h (reglage de la melodie).
const char* nomAccentsMelodie (AccentsMelodie);
}
