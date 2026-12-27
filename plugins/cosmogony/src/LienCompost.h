#pragma once

#include <droz/boson.h>

#include <cstdint>
#include <string>
#include <vector>

// Le moteur de progressions de Compost (plugins/compost/moteur, de Fx), utilise tel quel par Cosmogony pour generer
// une grille. Rien n'est copie : la bibliotheque compost::moteur et la base savoir/ sont liees et embarquees.
// Jamais depuis le fil audio : le premier appel charge la base (quelques Mo de JSON).
namespace cosmo::compostlien
{
constexpr int nbStyles = 12;
extern const char* const idsStyles[nbStyles];  // profils de la base (les memes que les poids de Compost)
extern const char* const nomsStyles[nbStyles]; // pour l'interface

struct Resultat
{
    std::vector<droz::boson::Accord> accords;
    std::vector<std::string> chiffrages; // tels que le moteur les ecrit
    std::string erreur;
};

/** Une progression de la bibliotheque (bouton Choisir) : le catalogue de Compost, de la plus commune a la plus rare. */
struct Proposition
{
    std::vector<droz::boson::Accord> accords; // cases egales voisines fusionnees (un accord tenu)
    std::vector<std::string> chiffrages;      // un par case, tels que le moteur les ecrit
    double part = 0.0;                        // part du style, 0..1
    uint32_t familles = 0;                    // bit k = famille de fonctions k (cadence, andalouse...)
    // Grille de la bibliotheque de presets (Motifs > Harmonie) : vide pour le catalogue de Compost
    std::string id, nom, etiquettes;          // etiquettes separees par ", "
    int etoiles = 0;
};

struct Bibliotheque
{
    std::vector<Proposition> liste;
    double masse = 0.0; // part du style que la liste montre
    std::string erreur;
};

/** Les k progressions de nb accords les plus courantes du style, dans le mode, avec leurs familles de fonctions.
    Lecture seule du moteur de Compost (compost::catalogue, compost::famillesDe) : rien n'y est modifie. */
Bibliotheque bibliotheque (int style, int mode, int nb, bool quatreSons, int k, int dureeDoubleCroches);
int nbFamilles();
const char* nomFamille (int k);      // pour le menu de filtre
std::string nomsFamilles (uint32_t); // noms courts, separes par ", "

/** Une progression de nb accords dans le mode (rang de droz::boson::Mode), au style choisi. Meme graine = memes accords. */
Resultat generer (int style, int mode, int nb, bool quatreSons, double surprise, uint64_t graine, int dureeDoubleCroches);
}
