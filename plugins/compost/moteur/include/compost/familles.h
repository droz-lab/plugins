#pragma once

#include "compost/accords.h"
#include "compost/hauteurs.h"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Familles de fonctions (paliers/CADRAGE-CATALOGUE.md, section 4 ; etape I de la chaine). Deuxieme entree du catalogue :
// on part d'une famille (cadence, schema de pop, emprunt...) et on voit ses progressions, de la plus commune a la plus
// rare. Chaque famille est une regle de la base (savoir/regles/familles-fonctions.json : identifiant, definition, source,
// niveau) reconnue ici sur les accords, de facon deterministe. Une progression peut porter plusieurs familles.
//
// Lecture d'une progression (commune a toutes les regles) :
// - les accords sont lus par leur fondamentale (classe de hauteur relative a la tonique, et nom de degre) et leur
//   qualite (tierce majeure ou mineure, quinte juste ou diminuee, septieme mineure), calculees dans le systeme : aucun
//   intervalle ecrit en dur ;
// - deux accords voisins egaux n'en font qu'un (une case tenue) ; en boucle, le dernier enchaine sur le premier, et
//   un dernier egal au premier se fond avec lui ;
// - "tonique" : un accord majeur ou mineur pose sur le premier degre ; "V" : un accord a tierce majeure pose sur le
//   cinquieme degre (avec ou sans septieme), qui porte la sensible.
namespace compost
{
struct FamilleFonctions
{
    const char* id;    // identifiant de la regle dans la base ("famille-andalouse")
    const char* nom;   // tel qu'on le lit dans un menu ("Cadence andalouse")
    const char* court; // tel qu'on le lit dans une ligne de la liste ("andalouse")
};

// Dans l'ordre d'affichage : les schemas nommes d'abord (les plus parlants), puis les cadences, puis les procedes.
inline constexpr int nbFamilles = 18;
const std::array<FamilleFonctions, nbFamilles>& familles();
int familleDe (std::string_view id); // rang de la famille, -1 si inconnue

// Les familles d'une progression : bit k = famille k. "mode" : les degres du mode, la tonique en tete (il dit ce qui
// est un emprunt). Accords invalides dans le systeme : ignores. Moins de deux accords distincts : aucune famille.
std::uint32_t famillesDe (const Systeme&, const std::vector<Degre>& mode, const std::vector<Accord>&, bool boucle);

// Le filtre par famille (regle famille-filtre) : les rangs, dans la liste, des progressions qui portent cette famille.
// Rien n'est retire du catalogue ; famille hors des bornes : toutes.
std::vector<int> filtrerFamille (const std::vector<std::uint32_t>& familles, int famille);

// Les noms courts des familles d'un masque, dans l'ordre d'affichage, separes par ", ".
std::string nomsFamilles (std::uint32_t masque);
}
