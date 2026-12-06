#pragma once

#include "compost/recette.h"
#include "compost/savoir.h"

#include <string>
#include <vector>

// Etape AJ de la chaine 6 (paliers/CHAINE-6.md) : le critique d'une composition entiere, rassemble pour etre montre
// (voyants du plugin, outil MCP critiquer_composition) et une reparation proposee.
//
// Le critique n'invente aucune regle : il rassemble les verdicts que le moteur rend deja, role par role (regle
// critique-piece) :
//  - Accords : les verdicts de la conduite des voix (Realisation::verdicts : quintes et octaves paralleles, croisements,
//    ecarts, sensible non resolue...) ;
//  - Basse : ceux de la ligne de basse posee contre les voix d'accord (LigneRole::verdicts de la basse) ;
//  - Melodie : ceux de la melodie contre la basse (regle melodie-critique) et les avis "melodie contre accords"
//    (regles critique-doublure, critique-croisement, critique-seconde, critique-densite).
// Les licences (voulues par la texture ou le style) ne coutent rien et ne sont pas des remarques.
// Chaque remarque porte la regle de la base : son niveau de savoir (P prouve, C convention, I imaginaire perso), son
// titre et sa source, pour que l'interface et Claude disent d'ou vient la remarque.
namespace compost
{
struct Remarque
{
    std::string role;     // "accords", "basse", "melodie" ou "contrechant" (etape AO)
    std::string regle;    // identifiant dans la base
    Gravite gravite = Gravite::avertissement; // erreur ou avertissement (jamais licence)
    int case_ = 0;        // case de la composition (rang de l'accord)
    double date = -1.0;   // en noires depuis le debut ; -1 : toute la case
    int voix = -1;        // voix de la realisation en cause (0 = la plus grave), -1 : aucune
    std::string texte;    // ce qui est constate, en clair
};

// Toutes les remarques d'une composition, dans l'ordre : accords, basse, melodie ; dans un role, par case puis par
// date. Vide si la composition a echoue.
std::vector<Remarque> critiquerPiece (const Base&, const Composition&);

// Le compte d'une critique : ce qui departage deux versions d'une piece (erreurs d'abord).
struct Bilan
{
    int erreurs = 0;
    int avertissements = 0;
    auto operator<=> (const Bilan&) const = default;
    int total() const noexcept { return erreurs + avertissements; }
};
Bilan bilanDe (const std::vector<Remarque>&);

// La notice d'une regle telle que l'interface la montre : niveau en clair ("prouvé", "convention", "imaginaire
// perso"), lettre (P, C, I), titre et source. Regle absente de la base : niveau vide, titre = l'identifiant.
struct Notice
{
    std::string lettre;   // "P", "C", "I" ; vide si la regle est absente
    std::string niveau;   // "prouve", "convention", "imaginaire perso" (sans accents : l'interface les ajoute)
    std::string titre;
    std::string source;   // la reference, puis l'adresse si elle existe
};
Notice noticeDe (const Base&, const std::string& regle);

// Une reparation proposee (regle critique-reparation) : un changement de la recette, la piece refaite et re-critiquee.
// "changements" : les champs de la recette a poser (chemin pointe -> valeur JSON ecrite telle quelle : "graine" ->
// "20261204", "voix.texture" -> "\"fusion\"", "voix.tessitures" -> "null" pour retirer le champ). Vide : un conseil qui
// ne s'ecrit pas dans la recette (baisser les accords dans le DAW) ou "laisser".
struct Reparation
{
    std::string id;       // accords-octave-bas, voix-elastiques, autre-graine, texture-en-bloc, laisser
    std::string texte;    // ce qu'elle change, en clair, et ce qu'elle coute
    Bilan avant, apres;
    std::vector<std::pair<std::string, std::string>> changements;
};

// Les reparations d'une composition, de la plus douce a la plus forte, chacune mesuree en refaisant la piece ; seules
// celles qui retirent au moins une remarque sans ajouter d'erreur sont gardees, puis "laisser" (toujours la, en
// dernier). "conseillee" recoit le rang de celle qui laisse le moins de remarques (erreurs d'abord ; a egalite la plus
// douce ; jamais "texture-en-bloc", qui change la regle au lieu de corriger) ; celui de "laisser" sinon. La piece est
// refaite depuis Composition::lue. Vide si la composition a echoue. Sans hasard : memes
// reparations pour la meme recette.
// "graines" : combien d'autres graines essayer pour "autre-graine" (0 : aucune).
std::vector<Reparation> reparer (const Base&, const Composition&, int& conseillee, int graines = 8);
} // namespace compost
