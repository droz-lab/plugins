// Types du moteur de Patafill : sons du pool, coups, fills. C++ pur, tailles fixes (utilisables dans le fil audio).
#pragma once

#include <cstdint>

namespace pf
{
//==============================================================================
// Tags : le role d'un son dans le fill.
// Misc (vague 5) : un son importe que l'analyse ne reconnait pas comme batterie (melodique, tenu, tonal).
// Ajoute en dernier : les valeurs des autres tags ne bougent pas (etats et presets deja enregistres).
enum class Tag : std::uint8_t { kick = 0, snare, tom, hat, cymbale, perc, glitch, misc };
inline constexpr int nbTags = 8;
inline constexpr int nbTagsMoteur = 7; // le generateur ne voit jamais Misc : il joue le role d'une percussion
inline const char* nomTag (Tag t) noexcept
{
    static const char* noms[nbTags] = { "Kick", "Snare", "Tom", "Hat", "Cymbale", "Perc", "Glitch", "Misc" };
    return noms[static_cast<int> (t) % nbTags];
}
/** La categorie cymbale n'existe plus (tri du kit, 2026-12-09) : la valeur reste pour lire les anciens etats,
    elle devient charleston. L'interface ne montre que les six types ci-dessous. */
inline constexpr Tag sansCymbale (Tag t) noexcept { return t == Tag::cymbale ? Tag::hat : t; }
inline constexpr int nbTypes = 7;
inline constexpr Tag types[nbTypes] = { Tag::kick, Tag::snare, Tag::tom, Tag::hat, Tag::perc, Tag::glitch, Tag::misc };
inline constexpr std::uint8_t tousLesTypes = 0xFF; // masque des types tirables (un bit par tag)
/** Role d'un son pour le generateur : Misc joue comme une percussion. */
inline constexpr Tag roleMoteur (Tag t) noexcept { return t == Tag::misc ? Tag::perc : t; }

//==============================================================================
// Une valeur de base et une plage de random (tiree a la generation, gardee dans le fill).
struct Plage
{
    float base = 0.0f;
    float alea = 0.0f;
};

/** Reglages propres a un son du pool. Unites :
    pitch en demi-tons (largeur = ecart type de la gaussienne), coupe-bas et coupe-haut en Hz (alea en octaves),
    enveloppe en ms (alea en fraction : 0,5 = +/- 50 %), volume en dB. */
struct ReglagesSon
{
    Plage pitch { 0.0f, 0.0f };
    Plage coupeBas { 20.0f, 0.0f };
    Plage coupeHaut { 20000.0f, 0.0f };
    Plage envA { 0.0f, 0.0f };
    Plage envD { 4000.0f, 0.0f };
    Plage envR { 60.0f, 0.0f };
    Plage volume { 0.0f, 0.0f };
    Plage envS { 1.0f, 0.0f }; // niveau de maintien 0..1 (0 = forme pointue ; alea en fraction)
    Plage haas { 0.0f, 0.0f }; // ms, -20..20 : < 0 la gauche est retardee, > 0 la droite (alea = ecart type)
};

// Bornes des reglages par son (interface, tirages, etat).
namespace bornes
{
inline constexpr float pitchMax = 12.0f, largeurMax = 12.0f;
inline constexpr float coupureMin = 20.0f, coupureMax = 20000.0f, coupureAleaMax = 4.0f;
inline constexpr float envAMax = 200.0f, envDMin = 5.0f, envDMax = 4000.0f, envRMin = 2.0f, envRMax = 2000.0f;
inline constexpr float volumeMin = -48.0f, volumeMax = 12.0f;
inline constexpr float haasMax = 20.0f;
} // namespace bornes

//==============================================================================
// Pool vu par le generateur : seulement ce qui sert a choisir les sons.
inline constexpr int maxSons = 128;
inline constexpr int maxSonsFill = 8; // sons differents dans un fill genere (lisible : une lane par son)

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
inline constexpr int maxTics = 32 * ticsParNoire; // 32 noires au plus (4 mesures de 8/4)
inline constexpr int maxCoups = 384;
inline constexpr int maxAccents = 256;

/** Un coup du fill, avec les valeurs tirees a la generation (un fill rejoue sonne toujours pareil). */
struct Coup
{
    std::int16_t tic = 0;   // depart, en tics depuis le debut du fill
    std::int16_t duree = 6; // duree de sa case, en tics (les ratchets s'y repartissent)
    std::uint8_t son = 0;   // index dans le pool
    std::uint8_t ratchet = 1; // 1 a 4 coups sur la case
    std::uint8_t fantome = 0; // ghost note
    float velocite = 0.8f;  // 0..1, avant la courbe d'accents
    // Pitch (demi-tons) et tightness (-1..1) des repetitions 2 a 4 d'un ratchet ; la premiere suit les courbes du fill.
    float pitchRatchet[4] {};
    float serreRatchet[4] {};
    float haasRatchet[4] {}; // ms
    // Accent des repetitions 2 a 4 (0..1) ; negatif = suit l'accent du pas (fills d'avant la vague 5).
    float accentRatchet[4] { -1.0f, -1.0f, -1.0f, -1.0f };

    // Tirages
    float pitch = 0.0f, coupeBas = 20.0f, coupeHaut = 20000.0f;
    float envA = 0.0f, envD = 4000.0f, envR = 60.0f, volumeDb = 0.0f;
    float envS = 1.0f, haas = 0.0f;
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
    // Courbes par pas de grille (meme nombre de pas que les accents) : pitch en demi-tons, tightness -1..1.
    float pitchs[maxAccents] {};
    float serres[maxAccents] {};
    float haass[maxAccents] {}; // Haas par pas, en ms (-20..20)

    int pasA (int tic) const noexcept
    {
        if (nbAccents <= 0 || caseTics <= 0)
            return 0;
        const int i = tic / caseTics;
        return i < 0 ? 0 : (i >= nbAccents ? nbAccents - 1 : i);
    }
    /** Pitch et tightness de la repetition k (0..3) du coup c. */
    float pitchDe (const Coup& c, int k) const noexcept { return k == 0 ? pitchs[pasA (c.tic)] : c.pitchRatchet[k & 3]; }
    float serreDe (const Coup& c, int k) const noexcept { return k == 0 ? serres[pasA (c.tic)] : c.serreRatchet[k & 3]; }
    float haasDe (const Coup& c, int k) const noexcept { return k == 0 ? haass[pasA (c.tic)] : c.haasRatchet[k & 3]; }

    float accentA (int tic) const noexcept { return nbAccents <= 0 ? 1.0f : accents[pasA (tic)]; }
    /** Accent de la repetition k (0..3) du coup c : la premiere suit le pas, les suivantes ont le leur. */
    float accentDe (const Coup& c, int k) const noexcept
    {
        return k == 0 || c.accentRatchet[k & 3] < 0.0f ? accentA (c.tic) : c.accentRatchet[k & 3];
    }
};

//==============================================================================
// Reglages de generation (parametres automatisables).
enum class Grille : int { croche = 0, double_, triple, crocheT, doubleT, mixte, mixteT };
inline constexpr int nbGrilles = 7; // mixte : binaire (1/8, 1/16, 1/32) ; mixteT : ternaire

struct ParamsGen
{
    float densite = 0.5f;
    float complexite = 0.4f;
    int grille = 1;
    int longueur = 2; // 0 = 1 temps, 1 = 2 temps, 2 = 1 mesure, 3 = 2 mesures, 4 = 4 mesures
    float ratchetProb = 0.15f;
    int ratchetMax = 4;
    int sonsMax = maxSonsFill;
    bool genPitch = false, genSerre = false, genHaas = false; // la generation tire aussi ces courbes
    int sigNum = 4, sigDen = 4;
};
} // namespace pf
