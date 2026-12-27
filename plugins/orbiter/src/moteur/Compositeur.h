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
    ReglagesRole reglages;
};

/** Les jeux de basse ecrits par Orbiter lui-meme (au bout de la liste des jeux de Compost). */
constexpr int premierJeuOrbiter = 25;

struct Idee
{
    std::vector<NoteFonction> notes;
    double cycle = 16.0;
    std::string erreur;
    explicit operator bool() const { return erreur.empty(); }
};

/** Les roles de la 0.5 (acid, percs, ear candy, transitions) : moteurs de libs/droz_gen et FX de Compost. */
Idee composerNouveau (const Demande&);

/** Ecrit l'idee (notes brutes du moteur, puis traduites en fonctions sur la grille qui a servi). */
Idee composer (const compost::Base&, const Demande&);

/** Rejoue chaque note sur sa duree en notes de `pas` noires (la meme hauteur). Sert a la Subdivision des basses. */
void subdiviser (std::vector<Note>&, double pas);

/** Traduit des notes en fonctions de la grille (voir NoteFonction). */
std::vector<NoteFonction> enFonctions (const Harmonie&, const std::vector<Note>&);

/** Transitions (0.5) : la montee et l'impact d'un drop de Cosmogony, ecrits par la voix FX de Compost (frappes 36 a 41
    sur un Drum Rack, et la courbe en CC sur `ccA` de notes sans hauteur). Dates en noires depuis l'impact (negatives
    avant). jeu : 0 discret, 1 transitions, 2 plein ; intensite 1 a 5 (celle du drop de Cosmogony). */
std::vector<Note> composerDrop (int jeu, int monteeMesures, int intensite);
} // namespace gen
