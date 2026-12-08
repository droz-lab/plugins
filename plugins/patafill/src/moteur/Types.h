// Types du moteur de Patafill : sons du pool, coups, fills. C++ pur, tailles fixes (utilisables dans le fil audio).
#pragma once

#include <cstdint>

namespace pf
{
//==============================================================================
// Tags : le role d'un son dans le fill.
enum class Tag : std::uint8_t { kick = 0, snare, tom, hat, cymbale, perc };
inline constexpr int nbTags = 6;
inline const char* nomTag (Tag t) noexcept
{
    static const char* noms[nbTags] = { "Kick", "Snare", "Tom", "Hat", "Cymbale", "Perc" };
    return noms[static_cast<int> (t) % nbTags];
}

//==============================================================================
// Une valeur de base et une plage de random (tiree a la generation, gardee dans le fill).
struct Plage
{
    float base = 0.0f;
    float alea = 0.0f;
};

/** Reglages propres a un son du pool. Unites :
    pitch en demi-tons (largeur = ecart type de la gaussienne), coupure en Hz (alea en octaves), resonance en Q,
    transient shaper de -1 a 1, enveloppe en ms (alea en fraction : 0,5 = +/- 50 %), enveloppe de pitch en
    demi-tons et en ms, volume en dB. */
struct ReglagesSon
{
    Plage pitch { 0.0f, 0.0f };
    int filtreMode = 0; // 0 passe-bas, 1 passe-haut, 2 passe-bande
    Plage coupure { 20000.0f, 0.0f };
    Plage reso { 0.7f, 0.0f };
    Plage tsAttaque { 0.0f, 0.0f };
    Plage tsMaintien { 0.0f, 0.0f };
    Plage envA { 0.0f, 0.0f };
    Plage envD { 4000.0f, 0.0f };
    Plage envR { 60.0f, 0.0f };
    Plage pitchEnv { 0.0f, 0.0f };
    Plage pitchEnvDuree { 80.0f, 0.0f };
    Plage volume { 0.0f, 0.0f };
};

// Bornes des reglages par son (interface, tirages, etat).
namespace bornes
{
inline constexpr float pitchMax = 12.0f, largeurMax = 12.0f;
inline constexpr float coupureMin = 20.0f, coupureMax = 20000.0f, coupureAleaMax = 4.0f;
inline constexpr float resoMin = 0.5f, resoMax = 10.0f;
inline constexpr float envAMax = 200.0f, envDMin = 5.0f, envDMax = 4000.0f, envRMin = 2.0f, envRMax = 2000.0f;
inline constexpr float pitchEnvMax = 24.0f, pitchEnvDureeMin = 5.0f, pitchEnvDureeMax = 1000.0f;
inline constexpr float volumeMin = -48.0f, volumeMax = 12.0f;
} // namespace bornes

//==============================================================================
// Pool vu par le generateur : seulement ce qui sert a choisir les sons.
inline constexpr int maxSons = 64;

struct InfoSon
{
    Tag tag = Tag::perc;
    float poids = 1.0f;   // 0..1
    bool tirable = false; // one-shot ou tranche, non exclu, poids > 0
    float hauteur = 0.0f; // centroide spectral (Hz) : range les toms du plus aigu au plus grave
    ReglagesSon reglages;
};

struct InfoPool
{
    int nb = 0;
    InfoSon sons[maxSons];
};

//==============================================================================
// Temps musical : 24 tics par noire (multiple de 2, 3, 4, 6 et 8 : croches, triolets, triples croches).
inline constexpr int ticsParNoire = 24;
inline constexpr int maxTics = 16 * ticsParNoire; // 16 noires au plus (2 mesures de 8/4)
inline constexpr int maxCoups = 192;
inline constexpr int maxAccents = 128;

/** Un coup du fill, avec les valeurs tirees a la generation (un fill rejoue sonne toujours pareil). */
struct Coup
{
    std::int16_t tic = 0;   // depart, en tics depuis le debut du fill
    std::int16_t duree = 6; // duree de sa case, en tics (les ratchets s'y repartissent)
    std::uint8_t son = 0;   // index dans le pool
    std::uint8_t ratchet = 1; // 1 a 4 coups sur la case
    std::uint8_t filtreMode = 0;
    std::uint8_t fantome = 0; // ghost note
    float velocite = 0.8f;  // 0..1, avant la courbe d'accents

    // Tirages
    float pitch = 0.0f, coupure = 20000.0f, reso = 0.7f, tsA = 0.0f, tsM = 0.0f;
    float envA = 0.0f, envD = 4000.0f, envR = 60.0f, pitchEnv = 0.0f, pitchEnvDuree = 80.0f, volumeDb = 0.0f;
};

struct Fill
{
    std::uint32_t seed = 1;
    std::uint32_t mutation = 0;  // 0 = fill genere ; sinon numero de la graine de mutation
    int tics = 4 * ticsParNoire; // longueur totale
    int caseTics = 6;            // pas de la grille affichee (et de la courbe d'accents)
    int uniteSwing = 6;          // tics de l'unite swinguee (0 = pas de swing : triolets)
    int nbCoups = 0;
    Coup coups[maxCoups];
    int nbAccents = 0;
    float accents[maxAccents] {};

    float accentA (int tic) const noexcept
    {
        if (nbAccents <= 0 || caseTics <= 0)
            return 1.0f;
        int i = tic / caseTics;
        i = i < 0 ? 0 : (i >= nbAccents ? nbAccents - 1 : i);
        return accents[i];
    }
};

//==============================================================================
// Reglages de generation (parametres automatisables).
enum class Grille : int { croche = 0, double_, triple, crocheT, doubleT, mixte };
inline constexpr int nbGrilles = 6;

struct ParamsGen
{
    float densite = 0.5f;
    float complexite = 0.4f;
    int grille = 1;
    int longueur = 2; // 0 = 1 temps, 1 = 2 temps, 2 = 1 mesure, 3 = 2 mesures
    float ratchetProb = 0.15f;
    int ratchetMax = 4;
    int sigNum = 4, sigDen = 4;
};
} // namespace pf
