#pragma once
// 0.24 (Zomban) : carte de notes. Le DS sort des notes GM ; un kit comme Addictive Drums 2 range ses sons ailleurs
// (son 42 = sidestick, pas le hat ferme). La carte remplace la note du kit de chaque piste ; la note choisie a la main
// dans l'engrenage de la piste passe toujours devant.
#include "Generateur.h"

#include <cstring>

namespace dds
{
// 0.29 : drozDrumMachine = notes GM, et le DS suit le kit de la Drum Machine (son et note de chacune de ses 16 pistes)
enum class Carte : int { gm = 0, addictiveDrums2, drozDrumMachine, nb };

inline const char* nomCarte (Carte c) noexcept
{
    static const char* n[] = { "GM (General MIDI)", "Addictive Drums 2", "Droz Drum Machine (suit son kit)" };
    return (int) c >= 0 && (int) c < (int) Carte::nb ? n[(int) c] : n[0];
}

/** Note d'une piste dans la carte (son = cle du kit : kick, snare, ch, oh, ride, clap, rim, tom, conga...). */
inline int noteCarte (Carte c, int v, const char* son, int noteGm) noexcept
{
    if (c != Carte::addictiveDrums2 || son == nullptr)
        return noteGm;
    // Carte officielle XLN (Addictive Drums 2 Keymap, 2021, do3 = 60). Positions ouvertes du hat et toms : a verifier a l'oreille.
    const auto est = [son] (const char* k) { return std::strcmp (son, k) == 0; };
    if (est ("kick"))
        return 36;
    if (est ("snare"))
        return v == 3 ? 43 : 38;                  // ghost snare : coup leger (shallow hit)
    if (est ("ch"))
        return 49;                                // closed 1 tip
    if (est ("ch2"))
        return 51;                                // closed 2 tip
    if (est ("oh"))
        return 56;                                // ouvert (entre 54 et 58)
    if (est ("ride"))
        return 60;                                // ride 1 tip
    if (est ("bell") || est ("zill") || est ("tri"))
        return 61;                                // ride 1 bell
    if (est ("clap"))
        return 37;                                // rimshot ouvert (AD2 n'a pas de clap)
    if (est ("rim") || est ("rim2"))
        return 42;                                // sidestick
    if (est ("wood") || est ("log") || est ("clave") || est ("ka") || est ("cab"))
        return 44;                                // rim click
    if (est ("shk") || est ("tamb"))
        return 50;                                // closed 1 shaft
    if (est ("tomh"))
        return 71;
    if (est ("tom") || est ("conga"))
        return 69;
    if (est ("toml") || est ("doum"))
        return 65;
    if (est ("crash"))
        return 77;                                // cymbale 1
    return noteGm;
}

/** 24/12 (Zomban) : les sons qu'on peut donner a une piste (clic droit sur son nom). Pour l'instant le son choisit
    la note MIDI de la piste (dans la carte de notes) ; la boite a rythme jouera ce son. */
struct SonKit
{
    const char* nom;
    const char* son;
    int gm;
};
inline constexpr SonKit sonsDuKit[] = {
    { "Kick", "kick", 36 },        { "Snare", "snare", 38 },     { "Clap", "clap", 39 },        { "Rim", "rim", 37 },
    { "Closed hat", "ch", 42 },    { "Pedal hat", "ch2", 44 },   { "Open hat", "oh", 46 },      { "Ride", "ride", 51 },
    { "Ride bell", "bell", 53 },   { "Crash", "crash", 49 },     { "Tom aigu", "tomh", 50 },    { "Tom", "tom", 47 },
    { "Tom basse", "toml", 43 },   { "Shaker", "shk", 70 },      { "Tambourin", "tamb", 54 },   { "Cabasa", "cab", 69 },
    { "Conga", "conga", 63 },      { "Clave", "clave", 75 },     { "Wood block", "wood", 76 },  { "Triangle", "tri", 81 },
};
inline constexpr int nbSonsKit = (int) (sizeof (sonsDuKit) / sizeof (sonsDuKit[0]));

inline void appliquerCarte (Kit& k, Carte c) noexcept
{
    if (c == Carte::gm)
        return;
    for (int v = 0; v < maxPistes; ++v)
        k.note[v] = noteCarte (c, v, k.son[v], k.note[v]);
}
} // namespace dds
