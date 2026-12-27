// Metiers (25/12, Zomban) : le Drum Sequencer ecrit pour le son pose sur la piste, plus seulement pour sa place.
// Chaque son commun avec la Drum Machine (droz/kit.h, meme ordre, fige) a un metier : une facon de jouer.
// Une piste dont le son est celui du style garde exactement le jeu d'avant (identite avec le prototype).
#pragma once

#include "Types.h"

#include <cstdint>
#include <cstring>

namespace dds::metiers
{
/** Les sons de droz/kit.h, dans le meme ordre (verifie par un static_assert cote plugin). */
enum Son : int8_t
{
    kick = 0, kickFantome, snare, snareFantome, rim, clap, hatFerme, hatPedale, hatOuvert, shaker, cabasa, tambourin,
    ride, clocheRide, crash, tomAigu, tom, tomBasse, conga, woodblock, clave, cloche, triangle, peau, metal, glitch, nbSons
};

enum Metier : uint8_t { pouls = 0, backbeat, charley, nappe, grain, timeline, peaux, ponctuation, rimshot, nbMetiers };

inline const char* nomMetier (int m) noexcept
{
    static const char* const n[] = { "Pouls", "Backbeat", "Charley", "Ride", "Grain", "Timeline", "Peaux", "Ponctuation", "Rim" };
    return n[m >= 0 && m < nbMetiers ? m : 0];
}

inline Metier metierDe (int son) noexcept
{
    switch (son)
    {
        case kick: case kickFantome: return pouls;
        case snare: case snareFantome: case clap: return backbeat;
        case rim: return rimshot;
        case hatFerme: case hatPedale: case hatOuvert: return charley;
        case shaker: case cabasa: case tambourin: return grain;
        case ride: case clocheRide: return nappe;
        case crash: case metal: case glitch: return ponctuation;
        case tomAigu: case tom: case tomBasse: case conga: case peau: return peaux;
        case woodblock: case clave: case cloche: case triangle: return timeline;
        default: return grain;
    }
}

/** La cle du son dans le vocabulaire des styles (donnees/styles.json) : fills, hauteurs et roles la lisent. */
inline const char* cle (int son) noexcept
{
    switch (son)
    {
        case kick: case kickFantome: return "kick";
        case snare: case snareFantome: return "snare";
        case rim: return "rim";
        case clap: return "clap";
        case hatFerme: return "ch";
        case hatPedale: return "ch2";
        case hatOuvert: return "oh";
        case shaker: return "shk";
        case cabasa: return "cab";
        case tambourin: return "tamb";
        case ride: case clocheRide: return "ride";
        case crash: case metal: return "crash";
        case glitch: return "glitch";
        case tomAigu: return "tomh";
        case tom: return "tom";
        case tomBasse: return "toml";
        case conga: return "conga";
        case peau: return "doum";
        case woodblock: return "wood";
        case clave: return "clave";
        case cloche: return "bell";
        case triangle: return "tri";
        default: return "tom";
    }
}

/** Le son qu'une cle des styles designe (pour reconnaitre la voix d'un style qui joue deja ce son). */
inline int sonDeCle (const char* c) noexcept
{
    if (c == nullptr)
        return -1;
    struct E
    {
        const char* c;
        int8_t s;
    };
    static constexpr E t[] = { { "kick", kick },   { "snare", snare }, { "rim", rim },       { "rim2", rim },       { "clap", clap },
                               { "ch", hatFerme }, { "ch2", hatPedale }, { "oh", hatOuvert }, { "shk", shaker },   { "cab", cabasa },
                               { "tamb", tambourin }, { "ride", ride }, { "crash", crash },  { "glitch", glitch }, { "tomh", tomAigu },
                               { "tom", tom },     { "toml", tomBasse }, { "conga", conga }, { "doum", peau },      { "ka", peau },
                               { "log", peau },    { "wood", woodblock }, { "clave", clave }, { "bell", cloche },   { "tri", triangle },
                               { "zill", triangle } };
    for (const auto& e : t)
        if (std::strcmp (e.c, c) == 0)
            return e.s;
    return -1;
}

/** Place de base qui joue deja ce son dans tous les styles (kick 0, ghost kick 1... ride 7), sinon -1. */
inline int placeDe (int son) noexcept
{
    switch (son)
    {
        case kick: return 0;
        case kickFantome: return 1;
        case snare: return 2;
        case snareFantome: return 3;
        case hatFerme: return 4;
        case hatPedale: return 5;
        case hatOuvert: return 6;
        case ride: case clocheRide: return 7;
        default: return -1;
    }
}

/** Le son que la place v joue dans un style (cles de son des pistes du style). */
inline int sonNaturel (int v, const char* cleStyle) noexcept
{
    if (v == 1)
        return kickFantome;
    if (v == 3)
        return snareFantome;
    return sonDeCle (cleStyle);
}

/** Choix du son d'une piste : -1 = celui du style. */
inline int sonChoisi (const Reglages& r, int v) noexcept
{
    return v >= 0 && v < maxPistes && r.son[v] >= 0 && r.son[v] < nbSons ? r.son[v] : -1;
}
} // namespace dds::metiers
