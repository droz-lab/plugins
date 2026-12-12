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

/** Une progression de nb accords dans le mode (rang de droz::boson::Mode), au style choisi. Meme graine = memes accords. */
Resultat generer (int style, int mode, int nb, bool quatreSons, double surprise, uint64_t graine, int dureeDoubleCroches);
}
