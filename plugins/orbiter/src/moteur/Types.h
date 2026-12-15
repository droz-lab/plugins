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

constexpr int maxNotes = 1024;

/** La table que lit le fil audio : taille fixe, copiable telle quelle. */
struct Table
{
    int nb = 0;
    double cycle = 16.0;          // longueur en noires (la grille)
    uint32_t version = 0;
    std::array<Note, maxNotes> notes {};
};
} // namespace gen
