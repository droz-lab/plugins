// Launchpad Mini (MK3, mode Programmer) : page master de Cosmogony.
// Pads (notes 11 a 88, 11 = en bas a gauche) :
//   rangees 1 et 2 : snapshots 1-8 et 9-16 (appui = rappel ; Garder tenu + appui = garder ici)
//   rangee 3       : verrous des 8 bus
//   rangee 8       : Drop, Annuler, Rec geste, Effacer le geste
//   bouton de cote du bas (CC 19) : Garder (a tenir)
// Voyants : note-on canal 1 = couleur fixe, canal 2 = clignote, canal 3 = pulse (palette du Launchpad).
#pragma once

#include <array>
#include <cstdint>

namespace cosmo::launchpad
{
enum Couleur : uint8_t { eteint = 0, gris = 1, blanc = 3, rouge = 5, orange = 9, jaune = 13, vert = 21, bleu = 45, violet = 53 };

enum class Action : uint8_t { rien, snapshot, garder, verrou, drop, annuler, rec, effacer };
struct Appui { Action action = Action::rien; int index = 0; };

constexpr int noteDe (int rangee, int colonne) noexcept { return (rangee + 1) * 10 + colonne + 1; } // rangee/colonne de 0

/** Ce que fait un pad (note-on). garderTenu : le bouton Garder est tenu. */
inline Appui lire (int note, bool garderTenu) noexcept
{
    const int rangee = note / 10 - 1, colonne = note % 10 - 1;
    if (rangee < 0 || rangee > 7 || colonne < 0 || colonne > 7)
        return {};
    if (rangee <= 1)
        return { garderTenu ? Action::garder : Action::snapshot, rangee * 8 + colonne };
    if (rangee == 2)
        return { Action::verrou, colonne };
    if (rangee == 7)
    {
        static constexpr Action haut[] = { Action::drop, Action::annuler, Action::rec, Action::effacer };
        return colonne < 4 ? Appui { haut[colonne], 0 } : Appui {};
    }
    return {};
}

constexpr int ccGarder = 19;

/** Un voyant : couleur et canal (1 fixe, 2 clignote, 3 pulse). 0 = eteint. */
struct Voyant
{
    uint8_t couleur = 0, canal = 1;
    bool operator== (const Voyant&) const = default;
};

/** Etat a afficher, rempli par le processeur. */
struct Etat
{
    uint32_t pleins = 0;
    int courant = -1, arme = -1;
    std::array<bool, 8> verrous {};
    int phaseDrop = 0;  // 0 rien, 1 montee, 2 respiration, 3 impact
    int phaseGeste = 0; // 0 vide, 1 attente, 2 enregistre, 3 boucle
    bool garderTenu = false;
};

/** Les 100 voyants (indice = note) pour cet etat. */
inline std::array<Voyant, 100> voyants (const Etat& e) noexcept
{
    std::array<Voyant, 100> v {};
    for (int i = 0; i < 16; ++i)
    {
        auto& p = v[(size_t) noteDe (i / 8, i % 8)];
        const bool plein = (e.pleins >> i) & 1u;
        if (i == e.arme) p = { blanc, 2 };
        else if (i == e.courant) p = { jaune, 1 };
        else if (plein) p = { orange, 1 };
        else p = { e.garderTenu ? gris : eteint, 1 };
    }
    for (int b = 0; b < 8; ++b)
        v[(size_t) noteDe (2, b)] = e.verrous[(size_t) b] ? Voyant { bleu, 1 } : Voyant { gris, 1 };
    v[(size_t) noteDe (7, 0)] = e.phaseDrop == 1 ? Voyant { rouge, 3 } : e.phaseDrop == 2 ? Voyant { blanc, 2 }
                              : e.phaseDrop == 3 ? Voyant { rouge, 1 } : Voyant { rouge, 1 };
    v[(size_t) noteDe (7, 1)] = { gris, 1 };
    v[(size_t) noteDe (7, 2)] = e.phaseGeste == 3 ? Voyant { vert, 1 } : (e.phaseGeste == 1 || e.phaseGeste == 2) ? Voyant { rouge, 2 } : Voyant { gris, 1 };
    v[(size_t) noteDe (7, 3)] = { gris, 1 };
    return v;
}

/** SysEx : passer le Launchpad Mini MK3 en mode Programmer. */
constexpr uint8_t sysexProgrammer[] = { 0xF0, 0x00, 0x20, 0x29, 0x02, 0x0D, 0x0E, 0x01, 0xF7 };
} // namespace cosmo::launchpad
