// Ce que Canopee sait regler : le role de la piste, les durees calees sur le tempo, et les doses de chaque arbre.
#pragma once

#include "Arbres.h"

namespace canopee
{
/** Les huit voix de Compost, dans son ordre, puis Libre. Numeros stables : le futur plugin seul les gardera. */
enum class Role : int { basse, accords, arpege, melodie, nappe, contrechant, batterie, fx, libre };

/** Duree d'une repetition du saule, ou d'un tour du tremble en tremolo, en noires. Numeros stables. */
constexpr int nombreDePas = 11;
inline double noires (int pas) noexcept
{
    static constexpr double n[nombreDePas] = { 4.0, 2.0, 1.5, 1.0, 0.75, 2.0 / 3.0, 0.5, 0.375, 1.0 / 3.0, 0.25, 0.125 };
    return n[std::clamp (pas, 0, nombreDePas - 1)];
}

/** En unites lisibles. Toutes les doses a zero : le son passe sans etre touche, au bit pres. */
struct Reglages
{
    Role role = Role::libre;
    float ouverture = 0.0f; // 0 a 1 : une montee (Cosmogony) ouvre les queues, jusqu'au double
    bool direct = true; // faux sur une piste de retour : seules les queues sortent
    float espace = 0.5f; // la macro Espace : 0 = pas de queue, 0,5 = les doses telles quelles, 1 = le double

    struct { float dose = 0.0f, couleur = 0.5f; int sorte = Chene::chaude; } chene;
    struct { float dose = 0.0f, hertz = 0.6f; int pas = 6, sorte = Tremble::choeur; } tremble;
    struct { float dose = 0.0f, retours = 0.4f, couleur = 0.5f; int pas = 4, sorte = Saule::pingPong; } saule;
    struct { float dose = 0.0f, taille = 0.5f, couleur = 0.5f, recul = 0.02f; } sequoia; // recul en secondes
    struct { float dose = 0.0f, retour = 0.5f; bool chaqueTemps = false, tout = false; } pompe; // retour en noires

    // Les arbres de JeunesArbres.h : sans effet tant qu'ils ne sont pas greffes (Humus).
    struct { float dose = 0.0f, finesse = 0.6f, couleur = 0.5f; int sorte = 0; } erable;
    struct { float dose = 0.0f, resonance = 0.3f, balayage = 0.0f; int pas = 0, sorte = 0; } hetre; // dose de -1 (sombre) a 1 (sans grave)
    struct { float dose = 0.0f, longueur = 0.55f, pente = 0.2f; int pas = 9, sorte = 0, motif = 0x5249; } bouleau; // motif : bit 0 = premier pas
    struct { float dose = 0.0f, chute = 0.3f; int pas = 6, sorte = 0; bool tenu = false; } ginkgo;
    bool graveProtege = false, volumeCompense = false, morceauEntier = false;
};
} // namespace canopee
