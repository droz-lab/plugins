// Grille autonome : quand Orbiter est son propre maitre de grille, il ecrit sa progression avec le generateur de
// progressions de Compost (le meme que Cosmogony utilise), lie tel quel. Hors temps reel seulement.
#pragma once

#include "Harmonie.h"

#include <cstdint>
#include <string>

namespace compost
{
struct Base;
}

namespace gen
{
constexpr int nbStylesGrille = 12;
extern const char* const idsStylesGrille[nbStylesGrille];  // profils de la base (les memes que Cosmogony)
extern const char* const nomsStylesGrille[nbStylesGrille]; // pour l'interface (UTF-8)

struct DemandeGrille
{
    int style = 7;            // Electro
    int tonique = 9;          // la
    int rangGamme = 1;        // mineur (eolien)
    int mesures = 4;          // un accord par mesure
    bool septiemes = false;
    double surprise = 0.5;
    uint64_t graine = 1;
};

/** Ecrit la grille (une case par mesure, un accord tenu s'allonge). Faux et `erreur` si le moteur refuse. */
bool genererGrille (const compost::Base&, const DemandeGrille&, Harmonie& sortie, std::string& erreur);

/** Lit un chiffrage du moteur ("bVII", "ii7", "V/V", "vii°") en accord de Boson, dans le mode de l'harmonie. */
bool lireChiffrage (const Harmonie&, const std::string&, droz::boson::Accord&);
} // namespace gen
