// 0.22 (Zomban, 22/12) : structure dessinee et interactions entre roles et pistes du live.
// Chaque role (pouls, backbeat, clave, reponse, accompagnement) a un rang (1 = il mene, 5 = il suit),
// une piste du live avec qui il joue (un Orbiter : basse, arpege...) et comment (suit, evite, unisson, reponse),
// et ce qu'il fait en fin de phrase. Tout est deterministe (graine, mesure, pas) : l'export sonne comme l'ecoute.
#pragma once

#include "Generateur.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace dds
{
/** L'onglet Structure et l'onglet Interactions : garde hors des memoires (c'est le morceau, pas le pattern). */
struct Structure
{
    uint8_t version = 1;
    uint8_t main = 0;       // 1 = arc et fills dessines au crayon (sinon l'arc du reglage et les cases Fill)
    uint8_t phrase = 8;     // longueur de phrase en mesures (0 = celle de la grille de Cosmogony, 8 sinon)
    uint8_t arc32 = 0;      // 1 = arc de 32 mesures (le reglage « arc » dit 16)
    int8_t drop = -1;       // mesure de l'arc ou tombe l'impact d'un drop (-1 = aucune)
    uint8_t forme = 0;      // derniere forme posee (0 montee, 1 vague, 2 plateau, 3 descente, 4 escalier)
    uint8_t padC = 0, padD = 0; // 0.23 : pads 3 et 4 (0 = defaut, sinon mode + 1) ; etaient reserve0[2]
    int8_t arc[32] {};      // energie de chaque mesure de l'arc, -100..100
    uint8_t fill[32] {};    // fill en fin de mesure : 0 = aucun, t + 1 = type t (NOMS_FILL)
    // interactions, par role 1..5 (indice role - 1)
    uint8_t rang[5] {};     // 0 = le rang par defaut du role
    uint8_t relation[5] {}; // 0 ignore, 1 suit, 2 evite, 3 unisson, 4 reponse
    uint8_t fin[5] {};      // 0 continue, 1 simplifie, 2 se tait, 3 ornemente, 4 repond, 5 varie
    uint8_t autreAdapte = 0; // Drum Machine, lien miroir : bit i = la piste liee s'adapte au role i + 1, le role joue comme sans lien ; etait reserve1[1]
    uint32_t lien[5] {};    // piste du live (hash de son nom) avec qui le role joue : 0 = aucune
    char lienNom[5][32] {}; // son nom, pour l'affichage
    // pads de jeu (0.22) : densite des hats et des percus (50 = telle quelle), son des coups (hauteur, decay)
    uint8_t densHats = 50, densPercs = 50;
    int8_t sonPitch = 0;    // demi-tons, -12..12
    uint8_t sonDecay = 50;  // 0..100, 50 = tel quel
    uint8_t padA = 0, padB = 1; // pads affiches (0 forme, 1 energie, 2 rolls, 3 densite, 4 groove, 5 son, 6 clave)
};

/** Densite d'un groupe (pad Densite) : en dessous de 50, les coups hors des temps s'en vont ; au-dessus, des coups doux
    s'ajoutent sur la premiere piste du groupe. */
inline Pas densifier (Pas x, int dens, int v, int s, int bt, int bar, uint32_t graine, bool premiere) noexcept
{
    const double d = std::clamp (dens, 0, 100) / 100.0;
    const double h = hash (static_cast<int64_t> (graine), bar * 64 + s, v, 4420);
    if (d < 0.5 && x.on && bt > 0 && s % bt != 0 && h < (0.5 - d) * 2.0)
        x.on = false;
    else if (d > 0.5 && ! x.on && premiere && h < (d - 0.5) * 1.6)
    {
        x = note (50 + 20 * hash (static_cast<int64_t> (graine), bar * 64 + s, v, 4421));
        x.ajout = true;
    }
    return x;
}

namespace inter
{
enum Relation : uint8_t { ignore = 0, suit, evite, unisson, reponse, nbRelations };
enum Fin : uint8_t { continuer = 0, simplifier, taire, orner, repondre, varier, nbFins };

inline const char* nomRelation (int r) noexcept
{
    static const char* const n[] = { "Ignore", "Suit", "Évite", "Unisson", "Réponse" };
    return n[r >= 0 && r < nbRelations ? r : 0];
}
inline const char* nomFin (int f) noexcept
{
    static const char* const n[] = { "Continue", "Simplifie", "Se tait", "Ornemente", "Répond", "Varie" };
    return n[f >= 0 && f < nbFins ? f : 0];
}

/** Rang par defaut d'un role : la clave mene, le kick et la snare la portent, la reponse dialogue, l'accompagnement suit. */
inline int rangDefaut (int role) noexcept
{
    switch (role)
    {
        case roles::clave: return 1;
        case roles::pouls: case roles::backbeat: return 2;
        case roles::reponse: return 3;
        case roles::accompagnement: return 4;
        default: return 3;
    }
}
/** Fin de phrase par defaut : la clave ornemente, la reponse repond, les autres continuent. */
inline int finDefaut (int role) noexcept
{
    return role == roles::clave ? orner : (role == roles::reponse ? repondre : continuer);
}

/** 25/12 (Zomban : « ce qu'on met dans Clave passe en rang 1 ; Clave vide : Kick + Snare prennent le rang 1. Et basta. »)
    Le rang n'est plus reglable : il vient de la presence d'une piste Clave. */
inline int rangAuto (int role, bool claveOccupee) noexcept
{
    switch (role)
    {
        case roles::clave: return 1;
        case roles::pouls: case roles::backbeat: return claveOccupee ? 2 : 1;
        case roles::reponse: return 3;
        case roles::accompagnement: return 4;
        default: return 3;
    }
}

inline int rang (const Structure& st, int role) noexcept
{
    if (role < roles::pouls || role > roles::accompagnement)
        return 3;
    const int r = st.rang[role - 1];
    return r >= 1 && r <= 5 ? r : rangDefaut (role);
}
inline int fin (const Structure& st, int role) noexcept
{
    if (role < roles::pouls || role > roles::accompagnement)
        return continuer;
    const int f = st.fin[role - 1];
    return f >= 1 && f <= nbFins ? f - 1 : finDefaut (role); // 0 = celle du role, k = fin k - 1
}
inline int relation (const Structure& st, int role) noexcept
{
    if (role < roles::pouls || role > roles::accompagnement || st.lien[role - 1] == 0 || (st.autreAdapte >> (role - 1) & 1) != 0)
        return ignore;
    return std::min<int> (st.relation[role - 1], nbRelations - 1);
}

/** Hash du nom d'une piste (FNV-1a, sans la casse ni les espaces de bord) : 0 reserve a « aucune ». */
inline uint32_t hashNom (const char* s) noexcept
{
    uint32_t h = 2166136261u;
    for (; s != nullptr && *s != 0; ++s)
    {
        char c = *s;
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char> (c - 'A' + 'a');
        h = (h ^ static_cast<uint8_t> (c)) * 16777619u;
    }
    return h == 0 ? 1u : h;
}

/** Mesure de fin de phrase ? (phrase en mesures, 0 = 8 par defaut). */
inline bool finDePhrase (int bar, int phrase) noexcept
{
    const int L = phrase > 0 ? phrase : 8;
    return bar >= 0 && bar % L == L - 1;
}

/** Ce que fait le role en fin de phrase (Varie : un tirage par phrase et par role). */
inline int finJouee (const Structure& st, int role, int bar, uint32_t graine) noexcept
{
    int f = fin (st, role);
    if (f == varier)
    {
        const int L = st.phrase > 0 ? st.phrase : 8;
        f = 1 + entier (hash (static_cast<int64_t> (graine), bar / L, role, 4410) * 4.0); // simplifie, se tait, ornemente, repond
    }
    return f;
}

/** Part des coups de fill et de variation gardee selon le rang : 1 et 2 tout, 3 les trois quarts, 4 la moitie, 5 un quart. */
inline double partOrnements (int rg) noexcept { return rg <= 2 ? 1.0 : (rg == 3 ? 0.75 : (rg == 4 ? 0.5 : 0.25)); }

/** Le coup x de la piste v (role ro) au pas s de la mesure bar, apres le rang (ornements), la fin de phrase et la relation
    avec la piste liee. base = le coup sans fill ni variation ; orne = x vient d'un fill ou d'une variation ;
    masque = attaques de la piste liee a la mesure d'avant (bit par pas, 0 = rien d'entendu) ; leadIci = le role de rang 1
    joue a ce pas ; primaire = premiere piste du role (c'est elle qui ajoute des coups). Renvoie le coup joue (on = faux : silence). */
inline Pas appliquer (const Structure& st, Pas x, const Pas& base, bool orne, int v, int ro, int s, int N, int bt, int bar,
                      uint32_t graine, uint64_t masque, bool leadIci, bool primaire) noexcept
{
    if (ro < roles::pouls || ro > roles::accompagnement)
        return x;
    const auto H = [&] (int k) { return hash (static_cast<int64_t> (graine), bar * 64 + s, v, k); };
    const int rg = rang (st, ro);
    // 1. rang : un suiveur garde moins d'ornements (fills, variations)
    if (orne && x.on && H (4401) >= partOrnements (rg)) // un retrait reste un retrait
        x = base;
    const bool surTemps = bt > 0 && s % bt == 0;
    const bool ancre = (ro == roles::pouls && s == 0) || (ro == roles::backbeat && bt > 0 && s % (2 * bt) == bt); // jamais retirees
    // 2. fin de phrase
    if (finDePhrase (bar, st.phrase))
    {
        switch (finJouee (st, ro, bar, graine))
        {
            case simplifier:
                if (s >= N / 2)
                {
                    if (x.on && ! surTemps && ! ancre)
                        x.on = false;
                    x.roll = std::min<uint8_t> (x.roll, 1);
                }
                break;
            case taire:
                if (s >= N - bt && ! ancre)
                    x.on = false;
                break;
            case orner:
                if (s >= N - bt)
                {
                    if (x.on && surTemps)
                        x.roll = std::max<uint8_t> (x.roll, 2);
                    else if (! x.on && primaire && (s % 2) == 1 && H (4402) < 0.7)
                    {
                        x = note (45);
                        x.ajout = true;
                    }
                }
                break;
            case repondre:
                if (s >= N - 2 * bt)
                {
                    if (x.on && leadIci && ! ancre)
                        x.on = false;
                    else if (! x.on && primaire && ! leadIci && (s % 2) == 1 && H (4403) < 0.5)
                    {
                        x = note (70);
                        x.ajout = true;
                    }
                }
                break;
            default: break;
        }
    }
    // 3. relation avec la piste liee (ce qu'elle a joue a la mesure d'avant)
    if (masque != 0 && s < 64)
    {
        const bool la = ((masque >> s) & 1u) != 0;
        const bool juste = s > 0 && ((masque >> (s - 1)) & 1u) != 0;
        switch (relation (st, ro))
        {
            case suit:
                if (x.on && ! la && ! surTemps && ! ancre && H (4404) < 0.4)
                    x.on = false;
                else if (! x.on && la && primaire && H (4405) < 0.5)
                {
                    x = note (80);
                    x.ajout = true;
                }
                break;
            case evite:
                if (x.on && la && ! ancre)
                    x.on = false;
                break;
            case unisson:
                if (! x.on && la && primaire && (bt < 2 || s % (bt / 2) == 0))
                {
                    x = note (90);
                    x.ajout = true;
                }
                break;
            case reponse:
                if (x.on && la && ! ancre)
                    x.on = false;
                else if (! x.on && ! la && juste && primaire && H (4406) < 0.6)
                {
                    x = note (75);
                    x.ajout = true;
                }
                break;
            default: break;
        }
    }
    return x;
}

/** Formes de l'onglet Structure : elles dessinent l'arc (-100..100) et posent les fills des fins de phrase. */
inline void poserForme (Structure& st, int forme, int L, int phrase, bool toms) noexcept
{
    L = std::clamp (L, 1, 32);
    const int ph = phrase > 0 ? phrase : 8;
    for (int b = 0; b < 32; ++b)
    {
        const double p = L > 1 ? std::min (b, L - 1) / double (L - 1) : 0.0;
        double a = 0.0;
        switch (forme)
        {
            case 1: a = -0.8 * std::cos (2.0 * 3.141592653589793 * p); break;           // vague
            case 2: a = p < 0.2 ? -0.6 + 3.0 * p : (p > 0.85 ? 0.2 : 0.0); break;        // plateau
            case 3: a = 0.8 - 1.6 * p; break;                                           // descente
            case 4: a = -0.8 + 1.6 * std::min (3.0, std::floor (p * 4.0)) / 3.0; break; // escalier (4 marches)
            default: a = -0.8 + 1.6 * p; break;                                         // montee
        }
        st.arc[b] = static_cast<int8_t> (std::clamp (static_cast<int> (std::lround (a * 100.0)), -100, 100));
        st.fill[b] = 0;
    }
    // fill du batteur a chaque fin de phrase, et un fill plus fort (toms, sinon caisse) a la fin de l'arc
    for (int b = ph - 1; b < L; b += ph)
        st.fill[b] = 9; // batteur
    st.fill[L - 1] = toms ? 2 : 1;
    st.forme = static_cast<uint8_t> (forme);
    st.main = 1;
}
} // namespace inter
} // namespace dds
