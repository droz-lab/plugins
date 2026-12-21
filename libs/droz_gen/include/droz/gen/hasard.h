// Hasard deterministe des moteurs de generateurs (splitmix64) : meme graine, meme tirage, sur toutes les machines.
#pragma once

#include <cstdint>

namespace droz::gen
{
inline uint64_t hacher (uint64_t x) noexcept
{
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

/** Un tirage dans [0, 1) pour (graine, a, b). */
inline double tirage (uint64_t graine, uint64_t a, uint64_t b) noexcept
{
    return (double) (hacher (graine ^ hacher (a * 0x100000001B3ull + b)) >> 11) * (1.0 / 9007199254740992.0);
}

/** Un evenement produit par un moteur : en noires depuis le debut de la phrase. `pas` = pas de gamme au-dessus de la
    fondamentale de l'accord (le plugin le realise sur sa grille), `octave` = octave en plus du registre du role.
    `note` faux : seulement le CC (une rafale). `cc` : valeur 0-127 a envoyer avec l'attaque, -1 aucune ; `cc2` pareil
    pour un second CC (percussions : longueur du son). `voix` : la couche (percussions) ; `groupe` : l'objet dont
    l'evenement fait partie (ear candy : un objet se joue ou se tait en entier), 0 = aucun. `poids` : 0 structure,
    plus = ornement (part le premier quand l'energie baisse). */
struct Evenement
{
    double debut = 0.0, fin = 0.0;
    int pas = 0, octave = 0;
    int force = 90;
    int cc = -1, cc2 = -1;
    int voix = 0;
    int groupe = 0;
    int poids = 1;
    bool note = true;
};
} // namespace droz::gen
