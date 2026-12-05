#pragma once

#include "compost/lignes.h"

#include <string>
#include <vector>

// Messages MIDI de controle (etape AK de la chaine 6 ; retour 18 du 03/12 : "courbes de messages MIDI", "sidechain /
// ducking MIDI" ; regles messages-courbes, messages-ducking, messages-sortie de savoir/regles/lignes.json).
//
// Chaque role ton (basse, accords, arpege, melodie) peut sortir, sur son canal, un message de controle (CC) dont la
// valeur suit une courbe et baisse a chaque coup de grosse caisse de la batterie (ducking : la "pompe" du sidechain,
// faite en MIDI ; le synthe ou le DAW branche ce CC sur son volume, son filtre ou ce qu'on veut).
// Tout est calcule sur la grille fixe d'un 32e de noire depuis le debut du cycle : meme entree, meme sortie, quelle que
// soit la taille des blocs (l'export sonne comme l'ecoute). Un message ne part que si sa valeur change. Aucune
// allocation dans les fonctions de valeur : le fil audio du plugin les appelle telles quelles.
namespace compost
{
// La forme de la courbe (valeur de 0 a 1, le CC va de 0 a 127) :
// - aucune : 1 (le CC reste a 127, seul le ducking le fait bouger) ;
// - tension : la courbe de tension de la piece (etape AE), d'une case a la suivante en rampe ;
// - arche : chaque phrase monte jusqu'aux deux tiers, puis redescend (comme l'arche de la melodie, etape AC) ;
// - montee : le cycle entier monte de 0 a 1 (la montee d'une partie avant le retour, "build-up") ;
// - vague : une mesure, de 0 au temps fort a 1 au milieu de la mesure, en demi-cosinus.
enum class Courbe { aucune, tension, arche, montee, vague };
inline constexpr int nbCourbes = 5;
const char* nomCourbe (Courbe);           // "aucune", "tension", "arche", "montee", "vague"
bool lireCourbe (const std::string&, Courbe&);

// Les numeros de CC proposes (le plugin les offre dans cet ordre ; la recette accepte tout numero de 1 a 119 sauf 0 et
// 32 a 63, reserves aux LSB) : 1 modulation, 11 expression, 74 brillance, 7 volume, 71 timbre.
inline constexpr int numerosProposes[] = { 1, 11, 74, 7, 71 };
inline constexpr int nbNumerosProposes = 5;
bool numeroPermis (int numero);

struct ReglagesMessages
{
    Courbe courbe = Courbe::aucune;
    int numero = 1;          // numero du CC (1 modulation par defaut : la source que tout synthe sait router)
    double ducking = 0.0;    // de 0 a 1 : part de la valeur retiree au coup de grosse caisse (0 : aucun ducking)
    bool actif() const { return courbe != Courbe::aucune || ducking > 0.0; }
};

inline constexpr double pasMessages = 1.0 / 32.0; // en noires : grille des messages (environ 16 ms a 120 BPM)
inline constexpr double retourDucking = 0.5;      // en noires : retour du ducking, une croche (SUPPOSE), plus court si le kick suivant vient avant

// Ce que les valeurs lisent, sur un cycle. Dates en noires depuis le debut du cycle. Les pointeurs restent a l'appelant.
struct ContexteMessages
{
    double cycle = 0.0;          // longueur du cycle
    double noiresParCase = 4.0;
    double mesure = 4.0;         // longueur de la mesure
    int cases = 0;               // cases du cycle
    const double* tension = nullptr; // une valeur de 0 a 1 par case ; nullptr : 0,5 partout (pas de courbe de tension)
    int casesParPhrase = 0;      // 0 : le cycle entier
    const double* kicks = nullptr;   // dates des coups de grosse caisse dans le cycle, croissantes ; nullptr : aucun
    int nbKicks = 0;
    double pas = 0.0;            // etape AL : pas de la grille des messages, en noires du cycle ; 0 : pasMessages
};

// Niveau de la courbe a la date (ramenee dans le cycle), de 0 a 1.
double niveauCourbe (Courbe, const ContexteMessages&, double date) noexcept;
// Gain du ducking a la date : 1 - profondeur x g, g = (1 - t / L)^2 pendant L apres le dernier kick (t : temps depuis le
// kick, L : retourDucking, ou l'ecart au kick suivant s'il est plus court), 0 ensuite. 1 sans kick ni profondeur.
double gainDucking (const ContexteMessages&, double date, double profondeur) noexcept;
// Valeur du CC (0 a 127) a la date : arrondi de 127 x niveau x gain.
int valeurMessage (const ReglagesMessages&, const ContexteMessages&, double date) noexcept;

// La prochaine date ou un message peut partir, a "date" ou apres (dates absolues, le cycle se repete depuis 0) : le
// prochain point de la grille, ou le prochain kick s'il vient avant ("kicks" : avec un ducking ; un kick hors de la
// grille, en ternaire ou avec un groove, a son message a sa date meme : la descente tombe avec la frappe).
double prochaineDateMessage (const ContexteMessages&, double date, bool kicks) noexcept;

// Les messages d'un cycle : un a la date 0, puis un a chaque date de prochaineDateMessage ou la valeur change.
struct MessageCC
{
    double date = 0.0; // en noires depuis le debut du cycle
    int valeur = 0;
};
std::vector<MessageCC> messagesDuCycle (const ReglagesMessages&, const ContexteMessages&);

// Les dates (en noires) des coups de grosse caisse d'une ligne de batterie (notes 35 et 36 de General MIDI), dans
// [0, cycle), croissantes, sans doublon (deux coups a moins d'un 32e de noire n'en font qu'un).
std::vector<double> datesDesKicks (const LigneRole& batterie, double cycle);
}
