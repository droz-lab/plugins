#pragma once

#include "compost/gammes.h"
#include "compost/hauteurs.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Accords en degres (paliers/PALIER-1.md, module 3). Ecriture : savoir/FORMAT.md, "Chiffrage".
// Un accord ne contient aucun nom de note : changer de tonique est une simple relecture.
// - La fondamentale est un degre relatif a la tonique, lu par rapport a la gamme des notes
//   naturelles (en 12-tet : la gamme majeure). "bVII" designe le meme accord dans tous les modes.
// - La qualite est entiere dans le symbole (casse, marque, figure) : elle ne depend pas du mode.
namespace compost
{
// Le degre vise par un accord applique : "ii" dans "V7/ii".
struct Cible
{
    Degre degre;
    bool majuscule = true;
    bool operator== (const Cible&) const = default;
};

struct Accord
{
    Degre fondamentale;        // telle qu'ecrite : relative a la cible s'il y en a une, sinon a la tonique
    int qualite = 0;           // rang dans Systeme::qualites
    int renversement = 0;      // 0 = etat fondamental, 1 = la tierce a la basse...
    std::optional<Cible> sur;
    bool operator== (const Accord&) const = default;
};

template <typename T>
struct Lu
{
    std::optional<T> valeur;
    std::string erreur; // dit ce qui n'a pas ete compris
    explicit operator bool() const { return valeur.has_value(); }
};

Lu<Accord> lireAccord (const Systeme&, std::string_view chiffrage);

// Un Accord rempli a la main peut porter un rang de qualite ou un renversement qui n'existent pas
// dans le systeme. Les fonctions ci-dessous rendent alors un texte vide ou une liste vide.
bool accordValide (const Systeme&, const Accord&);
std::string ecrireAccord (const Systeme&, const Accord&);

// Les sons de l'accord, de la basse vers le haut, en degres relatifs a la tonique (noms reduits).
std::vector<Degre> degresAccord (const Systeme&, const Accord&);
// Les memes en classes de hauteurs (0 = tonique), puis en notes pour une tonique donnee.
std::vector<int> classesAccord (const Systeme&, const Accord&);
std::vector<Degre> notesAccord (const Systeme&, Degre tonique, const Accord&);

bool accordDansGamme (const Systeme&, const Gamme&, const Accord&);

// Tous les accords de "sons" sons que la regle du systeme construit avec les seuls degres du mode :
// sur chaque degre, un son tous les "saut" noms. Un mode qui a deux degres du meme nom (b7 et 7)
// donne plusieurs accords sur une meme fondamentale. Ce qui ne peut pas se construire, ou qui
// n'a pas de qualite connue, est explique dans "refus". Moins de deux sons : rien, avec un refus.
std::vector<Accord> accordsDuMode (const Systeme&, const std::vector<Degre>& degresDuMode, int sons,
                                   std::vector<std::string>* refus = nullptr);
}
