// Memes gestes partout (24/12, Zomban) : ce qui doit marcher pareil dans tous les generateurs du live (Cosmogony, Drum
// Sequencer, Orbiter, Biocycles, et les suivants). Regle ecrite : docs/HABILLAGE.md, « La serie du live ».
//  - lireNote : la carte des notes MIDI de commande. Une note fait la meme chose dans tous les plugins.
//  - Quand : le moment ou tombe un changement, dans le meme ordre partout.
//  - LongueurFreeze : la boucle du flocon.
//  - Relation : ce qu'une piste fait face a une autre, et sa traduction en Facon de Boson v2.
// C++ pur, sans JUCE ni allocation : utilisable dans processBlock.
#pragma once

#include <droz/boson2.h>

#include <cmath>
#include <cstdint>

namespace droz::gestes
{
//======================================================================================================================
// Notes MIDI de commande

enum class Commande : uint8_t
{
    aucune = 0,
    memoire,        // numero 0-15 : la case de la Galaxy affichee (Cosmogony : la scene)
    varier,         // tirer autre chose (RND, Regenerer)
    drop,           // lancer ; un second appui pendant la montee annule
    freeze,         // allumer / eteindre
    varierPartie,   // numero 0-2 : une partie seulement (Drum Sequencer : kick+snare, hats, percus ; Orbiter : rythme, hauteurs, timbre)
    garder,         // ranger ce qui joue dans la case choisie
    developper,
    contraster,
    depouiller,
    revenir,        // a l'idee d'avant
    annulerDrop,
    octaveBas,
    octaveHaut,
    muter           // Orbiter : changer un peu l'idee. 67 et au-dela : libres pour les gestes propres a un plugin
};

struct Lue
{
    Commande commande = Commande::aucune;
    int numero = 0;
};

constexpr int notePremiereMemoire = 36, noteVarier = 52, noteDrop = 53, noteFreeze = 54, notePremierePartie = 55, noteGarder = 58,
              noteDevelopper = 59, noteContraster = 60, noteDepouiller = 61, noteRevenir = 62, noteAnnulerDrop = 63,
              noteOctaveBas = 64, noteOctaveHaut = 65, noteMuter = 66;
/** Canal d'ecoute par defaut. Reglable dans chaque plugin ; 0 = aucune commande. */
constexpr int canalParDefaut = 16;

inline Lue lireNote (int note) noexcept
{
    if (note >= notePremiereMemoire && note < notePremiereMemoire + 16)
        return { Commande::memoire, note - notePremiereMemoire };
    if (note >= notePremierePartie && note < notePremierePartie + 3)
        return { Commande::varierPartie, note - notePremierePartie };
    switch (note)
    {
        case noteVarier: return { Commande::varier, 0 };
        case noteDrop: return { Commande::drop, 0 };
        case noteFreeze: return { Commande::freeze, 0 };
        case noteGarder: return { Commande::garder, 0 };
        case noteDevelopper: return { Commande::developper, 0 };
        case noteContraster: return { Commande::contraster, 0 };
        case noteDepouiller: return { Commande::depouiller, 0 };
        case noteRevenir: return { Commande::revenir, 0 };
        case noteAnnulerDrop: return { Commande::annulerDrop, 0 };
        case noteOctaveBas: return { Commande::octaveBas, 0 };
        case noteOctaveHaut: return { Commande::octaveHaut, 0 };
        case noteMuter: return { Commande::muter, 0 };
        default: return {};
    }
}

//======================================================================================================================
// Quand tombe un changement (memoire, geste, style...). L'ordre ne change plus : ajouter en fin seulement.

enum class Quand : uint8_t { suitCosmogony = 0, immediat, temps, mesure, finDeGrille, cycle, nb };

inline const char* nomQuand (Quand q) noexcept
{
    static const char* n[] = { "Suit Cosmogony", "Immédiat", "Temps", "Mesure", "Fin de grille", "Cycle" };
    return (int) q < (int) Quand::nb ? n[(int) q] : n[0];
}

/** « Suit Cosmogony » devient la quantification de Cosmogony (champ `quantif` de l'Etat de Boson), ou Mesure quand il n'y en a pas. */
inline Quand quandEffectif (Quand choisi, bool cosmogonyPresent, Quand deCosmogony) noexcept
{
    if (choisi != Quand::suitCosmogony)
        return choisi;
    return cosmogonyPresent && deCosmogony != Quand::suitCosmogony ? deCosmogony : Quand::mesure;
}

//======================================================================================================================
// Freeze : la longueur de la boucle, ecrite a cote du flocon

constexpr int nbLongueursFreeze = 7;
constexpr int longueurFreezeParDefaut = 4; // 1 mesure

inline const char* nomLongueurFreeze (int i) noexcept
{
    static const char* n[] = { "½ temps", "1 temps", "2 temps", "½ mesure", "1 mesure", "2 mesures", "4 mesures" };
    return n[i < 0 || i >= nbLongueursFreeze ? longueurFreezeParDefaut : i];
}

/** La longueur en noires, pour une mesure de noiresParMesure noires. */
inline double noiresFreeze (int i, double noiresParMesure) noexcept
{
    const double m = noiresParMesure > 0.0 && std::isfinite (noiresParMesure) ? noiresParMesure : 4.0;
    switch (i)
    {
        case 0: return 0.5;
        case 1: return 1.0;
        case 2: return 2.0;
        case 3: return m * 0.5;
        case 5: return m * 2.0;
        case 6: return m * 4.0;
        default: return m;
    }
}

/** Montee d'un drop par defaut, en mesures (la meme partout). */
constexpr int monteeParDefaut = 2;

//======================================================================================================================
// Ce qu'une piste fait face a une autre : cinq relations communes, puis les facons propres a chaque plugin en dessous.

enum class Relation : uint8_t { ignore = 0, suit, evite, unisson, reponse, nb };

inline const char* nomRelation (Relation r) noexcept
{
    static const char* n[] = { "Ignore", "Suit", "Évite", "Unisson", "Réponse" };
    return (int) r < (int) Relation::nb ? n[(int) r] : n[0];
}

/** La relation la plus proche d'une facon de Boson v2 (« Qui mene » de Cosmogony), pour un plugin qui n'a que les cinq. */
inline Relation relationDe (boson::v2::Facon f) noexcept
{
    using F = boson::v2::Facon;
    switch (f)
    {
        case F::unisson: return Relation::unisson;
        case F::harmonise: case F::memeRythme: return Relation::suit;
        case F::reponse: case F::echo: return Relation::reponse;
        case F::contrechant: case F::pedale: return Relation::evite;
        case F::libre: case F::nb: break;
    }
    return Relation::ignore;
}
} // namespace droz::gestes
