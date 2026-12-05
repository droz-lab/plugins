#pragma once

#include "compost/motifs.h"

#include <vector>

// Ternaire et swing (chaine 6, etape AG ; questions 6 b et 25 a de Fx ; regle rythme-ternaire de
// savoir/regles/batterie.json).
//
// Un seul calcul commun, applique au dernier moment (export MIDI de la ligne de commande, table du plugin), sur des
// notes ecrites droit : la composition, la partition MusicXML et le rapport restent ecrits droit, comme une partition
// de jazz porte "swing" sans noter les triolets (Open Music Theory, "Swing rhythms").
//
// Dans chaque temps (une noire), la seconde croche passe de la moitie du temps a p = 1/2 + swing / 6 : swing 0 = droit
// (1:1), swing 1 = ternaire (2:1, la croche au tiers de temps qui suit, "quasi-triolet"). Le reste du temps suit, lineaire
// par morceaux : la double croche du "e" (1/4) va a p / 2, celle du "a" (3/4) a (1 + p) / 2. Les valeurs longues
// (noire et plus) ne bougent pas : seules les subdivisions du temps changent.
//
// Une note dont l'attaque n'est pas sur la grille des doubles croches (triolets, shuffle deja ternaire, attaques deja
// deplacees) ne bouge pas : le calcul ne s'applique jamais deux fois. Sa fin suit le meme calcul que l'attaque (une
// note liee jusqu'a l'attaque suivante y reste liee) et reste apres elle.
namespace compost
{
// La date (en noires depuis le debut) deplacee par le swing (0 a 1, borne).
double placerTernaire (double noires, double swing);

// Vrai si la date tombe sur la grille des doubles croches (a un millionieme de noire pres).
bool surGrilleDoubles (double noires);

// Deplace les notes d'une ligne (dates en noires), sans les retrier. swing <= 0 : rien ne change, a l'octet.
void ternariser (std::vector<NoteRythmee>& notes, double swing);
}
