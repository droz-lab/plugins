#pragma once

#include "compost/accords.h"
#include "compost/savoir.h"

#include <cstdint>
#include <string>
#include <vector>

// Generateur de progressions (paliers/PALIER-1.md, module 7 ; regles progression-contraintes et
// surprise-inclinaison).
//
// 1. Les contraintes dures d'abord : chaque accord libre est un accord du mode (ou un emprunt
//    declare), deux accords qui se suivent different, les cases imposees sont respectees, et par
//    defaut la progression part d'un accord pose sur la tonique et se rejoue en boucle.
// 2. Puis le style : parmi les progressions permises, chacune pese P^b, ou P est sa probabilite
//    dans le modele du profil et b = (1 - surprise) / surprise.
//    Surprise 0 : la progression la plus probable, toujours la meme. 0,5 : le style tel qu'il est
//    mesure. 1 : toutes les progressions permises a egalite, seules les contraintes dures bornent.
//    Le contenu d'information moyen monte avec le reglage.
// 3. Le hasard est a compteur : meme base, meme demande, meme graine = memes accords.
//    Verifie a chaque PR sur Linux et Windows (x86-64) ; pas encore sur Mac.
//
// La progression d'une section se calcule toujours entiere : elle depend de sa longueur et de ses
// cases imposees, pas du point ou on commence a la jouer.
namespace compost
{
struct Demande
{
    std::string profil;                // identifiant du profil de style
    std::string mode;                  // identifiant ou alias du mode
    int sons = 3;                      // 3 : triades. 4 : triades et accords de quatre sons
    // Une case par accord, dans l'ordre. "?" : libre. Sinon un chiffrage classique lu dans le mode ("V7").
    // Des cases voisines qui portent le meme accord impose n'en font qu'un, tenu.
    std::vector<std::string> cases;
    std::vector<std::string> emprunts; // accords permis en plus de ceux du mode, memes chiffrages
    bool departTonique = true;         // une premiere case libre prend un accord pose sur le premier degre
    bool boucle = true;                // la progression se rejoue : le dernier accord revient au premier
    double surprise = 0.5;             // de 0 a 1
    std::uint64_t graine = 0;
    std::uint32_t section = 0;         // rang de la section dans la recette
};

struct Pas
{
    Accord accord;
    std::string chiffrage;      // l'accord ecrit dans le mode
    bool impose = false;
    bool tenu = false;          // meme accord que la case d'avant : rien de nouveau, 0 bit
    // bits : -log2 de sa probabilite dans le style, parmi les accords du mode et les emprunts (moins l'accord
    // d'avant). Le depart sur la tonique et les cases imposees filtrent sans changer cette mesure.
    double information = 0.0;
    double entropie = 0.0;      // bits : incertitude du style avant ce choix
    int candidats = 0;          // nombre d'accords parmi lesquels cette probabilite se lit
    int ordre = -1;             // accords de contexte qui ont servi : 2, 1, 0, ou -1 sans aucune donnee
    bool repli = false;         // le contexte complet n'a jamais ete prolonge dans les tables
    bool uniforme = false;      // aucun accord permis n'a ete compte : tirage a egalite
    std::vector<std::string> fonctions; // etiquettes de la theorie du profil, s'il en a une
};

struct Progression
{
    std::vector<Pas> pas;                 // un par case de la demande
    double information = 0.0;             // total, en bits
    std::vector<std::string> remarques;   // ce que le rapport doit dire
    std::string erreur;                   // non vide : rien n'a ete produit, le message nomme le champ

    explicit operator bool() const { return erreur.empty(); }
};

Progression progression (const Base&, const Demande&);
}
