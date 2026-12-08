#pragma once

#include "compost/accords.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Grille texte en degres (etape BB de la chaine 7 ; regle grille-texte ; format : savoir/FORMAT.md, "La grille texte").
//
// Une grille s'ecrit comme on la note a la main : "i VI | III VII | iv | V". Une barre "|" (ou un retour a la ligne)
// separe les mesures ; dans une mesure, les accords se partagent la duree a parts egales. "." : l'accord d'avant
// continue (tenu) ; "%" : la mesure d'avant, repetee (une mesure d'un seul accord : il est tenu) ; "?" : une case libre,
// que le moteur tire. Sans aucune barre, chaque accord fait une mesure ("i VI III VII" = quatre mesures).
// Les accords s'ecrivent en chiffrage classique (lu dans le mode : "VII" = sol majeur en la mineur) ou moderne
// (rapporte a la gamme majeure de la tonique : "bVII") ; emprunts "V/V", renversements "V65", retards "V4-3".
namespace compost
{
enum class Notation
{
    classique,
    moderne
};

// Une grille lue. Chaque mesure : ses accords dans l'ordre (chiffrages classiques ecrits par le moteur), "." pour un
// accord tenu, "?" pour une case libre. Les "%" sont deja deplies.
struct Grille
{
    std::vector<std::vector<std::string>> mesures;
    bool operator== (const Grille&) const = default;
};

// Le resultat d'une lecture : la grille, ou une erreur qui dit ou (caractere, depuis 1, et mesure, depuis 1) et ce qui
// etait attendu.
struct GrilleLue
{
    std::optional<Grille> valeur;
    std::string erreur;  // le message entier : "caractere 9 (mesure 2) : \"Vx\" : attendu un accord (...)"
    int position = 0;    // caractere fautif, depuis 1 (0 : pas d'erreur)
    int mesure = 0;      // mesure fautive, depuis 1
    std::string attendu; // ce qui etait attendu, en clair
    explicit operator bool() const { return valeur.has_value(); }
};

// Lit une grille. "notation" : l'ecriture essayee d'abord ; l'autre sert de repli (comme la saisie du plugin).
GrilleLue lireGrille (const Systeme&, const std::vector<Degre>& mode, std::string_view texte,
                      Notation notation = Notation::classique);
// Ecrit une grille : mesures separees par " | ", "%" pour une mesure tenue apres une mesure d'un seul accord, ou pour la
// meme mesure de plusieurs accords que celle d'avant. Toujours
// relisible a l'identique par lireGrille dans la meme notation.
std::string ecrireGrille (const Systeme&, const std::vector<Degre>& mode, const Grille&,
                          Notation notation = Notation::classique);

// Un accord de la grille et sa duree en pas (un pas = 1 / pasParMesure de mesure). "?" : case libre.
struct AccordGrille
{
    std::string chiffrage;
    int pas = 1;
    bool operator== (const AccordGrille&) const = default;
};

// Les accords d'une grille, tenues fondues dans l'accord d'avant. Une mesure de n accords doit se couper en pas
// entiers (n divise pasParMesure) : sinon une erreur qui nomme la mesure.
Lu<std::vector<AccordGrille>> accordsDeGrille (const Grille&, int pasParMesure);
// L'inverse : chaque mesure avec le moins d'accords qui la decrivent ("i ." devient "i"). Une derniere mesure
// incomplete est completee par l'accord d'avant, tenu.
Grille grilleDAccords (const std::vector<AccordGrille>&, int pasParMesure);

// Le cycle d'une section de recette (sections[].progression) : un chiffrage par case, accordsParMesure cases par
// mesure ; un accord tenu sur plusieurs cases y est repete. Et l'inverse (une case par accord, rien de fondu).
Lu<std::vector<std::string>> progressionDeGrille (const Grille&, int accordsParMesure);
Grille grilleDeProgression (const std::vector<std::string>& progression, int accordsParMesure);
}
