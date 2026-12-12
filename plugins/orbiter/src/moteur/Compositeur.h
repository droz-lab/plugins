// Ecrit l'idee d'un role avec le moteur de Compost (plugins/compost/moteur, de Fx), lie tel quel.
// Hors temps reel seulement : alloue, et le premier appel charge la base.
#pragma once

#include "Harmonie.h"
#include "Types.h"

#include <cstdint>
#include <string>
#include <vector>

namespace compost
{
struct Base;
}

namespace gen
{
/** Les jeux proposes pour un role (libelles pour l'interface, UTF-8). */
const std::vector<const char*>& jeux (Role);
int jeuDefaut (Role);

struct Demande
{
    Role role = Role::basse;
    int jeu = 0;
    Style style = Style::suit;
    int styleCosmogony = -1;        // Jeu::styleCompost si publie, sinon -1
    uint64_t graine = 1;
    Harmonie harmonie;
};

struct Idee
{
    std::vector<NoteFonction> notes;
    double cycle = 16.0;
    std::string erreur;
    explicit operator bool() const { return erreur.empty(); }
};

/** Ecrit l'idee (notes brutes du moteur, puis traduites en fonctions sur la grille qui a servi). */
Idee composer (const compost::Base&, const Demande&);

/** Traduit des notes en fonctions de la grille (voir NoteFonction). */
std::vector<NoteFonction> enFonctions (const Harmonie&, const std::vector<Note>&);
} // namespace gen
