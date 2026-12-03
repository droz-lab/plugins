#pragma once

#include "compost/savoir.h"

#include <string>
#include <utility>
#include <vector>

// Formes du morceau (paliers/PALIER-4.md 6 ; regles forme-classement, forme-filtre-style, forme-emplacements). Les
// formes et leurs sources sont dans savoir/formes/formes.json ; ici seulement leur classement et leurs emplacements.
// Rien n'est tire au hasard. La lecture enchainee de la forme entiere n'est pas faite (PALIER-4.md, question 5).
namespace compost
{
// Les formes de la base, de la plus courante a la plus rare (ordre du fichier, regle forme-classement). Avec des poids
// de style (profil, poids ; regle forme-filtre-style) : la boucle d'abord, puis les formes qui ont au moins un style de
// poids non nul, puis les autres, chaque groupe dans l'ordre du fichier. Poids vides ou tous nuls : l'ordre du fichier.
std::vector<const Forme*> formesClassees (const Base&, const std::vector<std::pair<std::string, double>>& poids = {});

// La forme d'un numero (le reglage "forme" du plugin), ou nullptr.
const Forme* formeDeNumero (const Base&, int numero);

// Les emplacements d'une forme (regle forme-emplacements).
struct PlanForme
{
    std::vector<std::string> emplacements;   // nom affiche de chaque emplacement, 8 au plus ("Couplet", "Partie 1")
    std::vector<std::string> parties;        // identifiant de partie de chaque emplacement ("couplet" ; "boucle")
    std::vector<int> suite;                  // pour chaque partie jouee, dans l'ordre : son emplacement, de 0 a 7
};

inline constexpr int emplacementsMax = 8;
PlanForme planForme (const Forme&);

// Le nom affiche d'une partie ("pre-refrain" -> "Pre-refrain") ; inconnue : l'identifiant tel quel.
std::string nomPartie (const std::string& partie);
}
