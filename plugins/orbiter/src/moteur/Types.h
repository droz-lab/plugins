// Types communs du moteur du generateur. C++ pur.
#pragma once

#include <array>
#include <cstdint>

namespace gen
{
/** Les roles de la 0.3 (l'ordre est celui du parametre `role` : ne jamais le changer, ajouter au bout). */
enum class Role : int { sub = 0, basse, drone, pad, accords, arpege, lead, contrechant };
constexpr int nbRoles = 8;

/** Le bus de Cosmogony suivi par defaut (0 = bus 1). */
constexpr int busDefaut (Role r) noexcept
{
    switch (r)
    {
        case Role::sub: case Role::basse: return 1;
        case Role::drone: case Role::pad: return 4;
        case Role::accords: case Role::arpege: return 5;
        case Role::lead: case Role::contrechant: return 6;
    }
    return 1;
}

/** Moteurs de la 0.3. */
enum class Moteur : int { compost = 0, markov };

/** Styles de depart (ordre du parametre `style`, 0 = suit Cosmogony). */
enum class Style : int { suit = 0, ambient, dubTechno, tech, dubstep, idm, folktronica };
constexpr int nbStyles = 7;

/** Une note brute (hauteur MIDI absolue), en noires depuis le debut du cycle. */
struct Note
{
    double debut = 0.0, fin = 0.0;
    int16_t hauteur = 60;
    uint8_t force = 90;
};

/** Une note de l'idee, ecrite en fonction de l'accord sous elle : `pas` notes de gamme au-dessus de la fondamentale
    (octaves comprises), plus un ecart chromatique. La meme idee se rejoue juste sur n'importe quelle grille. */
struct NoteFonction
{
    double debut = 0.0, fin = 0.0; // en noires depuis le debut du cycle
    int16_t pas = 0;
    int8_t reste = 0;
    uint8_t force = 90;
    int16_t hauteurOrigine = 60;   // pour garder le registre a la re-realisation
    uint8_t poids = 0;             // 0 = note de structure (temps fort, accord), plus = ornement (part la premiere)
};

constexpr int maxNotes = 2048;

/** Les reglages propres a un role (repris des reglages de Compost ; -1 = selon le jeu choisi). */
struct ReglagesRole
{
    // Sub, basse
    int subdivision = 0;      // 0 selon le jeu, 1 noires, 2 croches, 3 doubles croches, 4 triolets de croches
    int approche = 0;         // 0 selon le jeu, 1 aucune, 2 diatonique, 3 chromatique
    // Drone, pad
    int voix = 0;             // 0 selon le jeu, sinon 3 a 6
    int ouverture = 0;        // 0 selon le jeu, 1 serree, 2 ouverte, 3 large
    int rejeu = 0;            // 0 selon le jeu, 1 tenue, 2 par accord, 3 par mesure
    int place = 0;            // 0 autour, 1 dessus
    // Accords
    bool quatreSons = false;  // septiemes
    bool avecBasse = false;   // garder la voix grave (sinon le role Basse la joue)
    // Arpege
    int arpVitesse = 3;       // 0 1/4, 1 1/8, 2 1/8 triolet, 3 1/16, 4 1/16 triolet, 5 1/32
    int arpOctaves = 2;       // 1 a 4
    float arpGate = 0.8f;     // part du pas (0,1 a 1,5)
    int arpRedemarrage = 3;   // 0 accord, 1 mesure, 2 continu, 3 proche
    // Lead (et la melodie sous le contrechant)
    int melForme = 0;         // 0 selon le jeu, puis egale, ab, aaba, abac, periode, sentence, melangee
    int melPhrase = 0;        // 0 la grille, sinon 1, 2, 4 ou 8 mesures
    int melAmbitus = 12;      // 11 a 24 demi-tons
    float melOrnements = 0.2f;
    float melPassage = 0.3f;
    bool melLiees = false;
    // Contrechant
    int contrePlace = 0;      // 0 dessous, 1 dessus
    float contreContraire = 0.6f;
};

/** Le detail de Vie : une dose par sorte de variation (0 a 1), multipliee par le potard Vie. */
struct ReglagesVie
{
    float silences = 0.5f, ornements = 0.3f, tonales = 0.5f, rythme = 0.2f, velocite = 0.3f, humain = 0.0f, longueur = 0.0f;
    int evolution = 4;        // cycles du groupe A A B A (0 : pas d'evolution, la meme variation chaque tour)
    float memoire = 0.0f;     // 0 : variations neuves a chaque groupe ; 1 : les memes reviennent a chaque groupe
};

/** La table que lit le fil audio : taille fixe, copiable telle quelle. */
struct Table
{
    int nb = 0;
    double cycle = 16.0;          // longueur en noires (la grille)
    uint32_t version = 0;
    std::array<Note, maxNotes> notes {};
};
} // namespace gen
