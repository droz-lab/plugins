#pragma once

#include "compost/lignes.h"
#include "compost/messages.h"

#include <string>
#include <vector>

// Voix FX / Transitions (etape CF de la chaine 8, retour R1 de Fx du 09/12 : "montees, impacts, balayages de bruit, en
// notes et en courbes MIDI, calees sur la forme (fin de partie, break, drop). Canal 8, portee rythmique" ; regles
// fx-passage, fx-montee, fx-impact, fx-retombee, fx-egal, fx-frappes de savoir/regles/lignes.json).
//
// Chaque passage d'une partie de la forme a la suivante se lit sur l'energie de leurs profils (compost::profilSelon,
// regle forme-profil) : vers une partie plus forte (couplet -> refrain, montee -> drop, break -> montee) c'est une
// montee, vers une plus faible (drop -> break, refrain -> couplet) une retombee, sinon un passage egal (une partie qui
// boucle sur elle-meme). Les frappes, une hauteur par effet (lignes.h : noteImpact a noteBruitDescendant, do1 a fa1) :
//   36 Impact (coup grave a l'entree d'une partie plus forte), 37 Coup inverse (finit sur le temps fort de la partie
//   suivante), 38 Roulement (double de vitesse a chaque quart de la montee), 39 Montee (tenue toute la montee),
//   40 Bruit montant (toute la montee), 41 Bruit descendant (retombee, ou crash de bruit apres l'impact).
// La courbe (un CC, 74 par defaut) monte de 0 a 127 pendant chaque montee (en x^2 : le filtre s'ouvre surtout a la fin),
// tombe a 0 sur l'impact, et redescend de 127 a 0 pendant une retombee. Hors de ces rampes : 0.
// Rien n'est tire au hasard : meme forme, meme sortie.
namespace compost
{
struct Composition;

// Une partie de la forme, en noires depuis le debut de la piece.
struct SectionFx
{
    double debut = 0.0, fin = 0.0;
    std::string partie = "boucle"; // compost::partiesConnues ; inconnue : profil de la boucle
    double energie = -1.0;         // -1 : celle du profil
};

struct ContexteFx
{
    std::vector<SectionFx> sections;
    // Les parties avant la premiere section et apres la derniere ("" : aucune, debut ou fin du morceau). Le plugin, qui
    // compose une partie a la fois, les tire de la suite de la forme ; une piece en boucle prend la derniere et la premiere.
    std::string precedente, suivante;
    double energiePrecedente = -1.0, energieSuivante = -1.0;
    double mesure = 4.0; // longueur d'une mesure en noires
};

enum class PassageFx { egal, montee, retombee };
inline constexpr double seuilPassageFx = 0.1; // ecart d'energie qui fait une montee ou une retombee (SUPPOSE, regle fx-passage)
PassageFx passageFx (double energieDepuis, double energieVers) noexcept;
double energieFx (const std::string& partie, double energie); // l'energie du profil (profilSelon)

// Une rampe de la courbe : de "de" a "a" (0 a 1) entre debut et fin (noires). Montee (de < a) en x^2, descente en 1 - (1 - x)^2.
struct RampeFx
{
    double debut = 0.0, fin = 0.0, de = 0.0, a = 0.0;
    bool operator== (const RampeFx&) const = default;
};

struct ResultatFx
{
    LigneRole ligne;             // les frappes (hauteur 36 a 41, voix 0), triees par date puis hauteur
    std::vector<RampeFx> rampes; // triees par debut
    int montees = 0, retombees = 0, egaux = 0, impacts = 0; // pour le rapport et les mesures
    explicit operator bool() const { return ligne.erreur.empty(); }
};

ResultatFx composerFx (const ContexteFx&, const ReglagesFx&);
// La piece d'une recette : ses sections et leurs parties ; une recette en boucle enchaine la derniere sur la premiere.
ResultatFx composerFx (const Composition&, const ReglagesFx&);

// Niveau de la courbe (0 a 1) a la date : la plus haute des rampes qui la contiennent, 0 hors des rampes. Sans allocation.
double niveauFx (const RampeFx* rampes, int nb, double date) noexcept;
// Les messages d'une piece de longueur "duree" sur la grille "pas" (0 : pasMessages) : un a la date 0, puis un a chaque
// changement de valeur.
std::vector<MessageCC> messagesFx (const std::vector<RampeFx>&, double duree, double pas = 0.0);

// Nom court d'une frappe ("Impact"...), nullptr hors de 36 a 41.
const char* nomFrappeFx (int hauteur) noexcept;
inline constexpr int nbFrappesFx = 6;
}
