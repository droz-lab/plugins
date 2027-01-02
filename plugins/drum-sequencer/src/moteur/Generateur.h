// Moteur de generation de Droz Drum Sequencer : C++ pur, sans JUCE, sans allocation.
// Portage du prototype web (prototype-grille.html 0.0.59, fonctions gen0, celLane, gshape, xover, cellAt, fillX).
// Tout est tire d'un hash seme : memes reglages = meme grille, meme lecture, meme export.
#pragma once

#include "Donnees.h"
#include "Types.h"
#include "Imprevu.h"
#include "Metiers.h"
#include "Ecritures.h"
#include "Roles.h"

#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace dds
{
//==============================================================================
// Outils

/** Hash du prototype (meme suite de multiplications), resultat dans [0, 1). */
template <typename... T>
inline double hash (T... a) noexcept
{
    uint32_t h = 0x9e3779b9u;
    for (const int64_t x : { static_cast<int64_t> (a)... })
    {
        h = (h ^ static_cast<uint32_t> (x)) * 0x85ebca6bu;
        h ^= h >> 13;
        h *= 0xc2b2ae35u;
        h ^= h >> 16;
    }
    h = (h ^ (h >> 15)) * 0x2c1b3c6du;
    h = (h ^ (h >> 12)) * 0x297a2d39u;
    h ^= h >> 15;
    return static_cast<double> (h) / 4294967296.0;
}

inline int arrondi (double x) noexcept { return static_cast<int> (std::floor (x + 0.5)); }
inline double borne (double x, double a, double b) noexcept { return x < a ? a : (x > b ? b : x); }
inline uint8_t vel127 (double x) noexcept { return static_cast<uint8_t> (arrondi (borne (x, 1.0, 127.0))); }
inline int entier (double x) noexcept { return static_cast<int> (std::floor (x)); }

/** Mesures ternaires (12/8, 6/8) : temps divise en 3. */
inline bool ternaire (int N) noexcept { return N == 12 || N == 6; }
/** BT du prototype : pas par temps. */
inline int pasParTemps (int N) noexcept { return ternaire (N) ? 3 : 4; }

/** Hierarchie metrique (Longuet-Higgins et Lee) : 0 = le plus fort (MW du prototype, W12 en ternaire). */
inline int poidsMetrique (int s, int N = 16) noexcept
{
    static constexpr int W16[16] = { 0, 4, 3, 4, 2, 4, 3, 4, 1, 4, 3, 4, 2, 4, 3, 4 };
    static constexpr int W12[12] = { 0, 3, 3, 2, 3, 3, 1, 3, 3, 2, 3, 3 };
    return ternaire (N) ? W12[((s % 12) + 12) % 12] : W16[((s % 16) + 16) % 16];
}

/** Rythme euclidien (Toussaint) : k coups sur n pas, rotation r. */
inline bool euclide (int k, int n, int r, int i) noexcept { return ((((i + r) % n) * k) % n) < k; }

inline bool memeTexte (const char* a, const char* b) noexcept { return a != nullptr && b != nullptr && std::strcmp (a, b) == 0; }

inline const char* const vide16 = "................";
inline const char* ou16 (const char* s) noexcept { return s != nullptr ? s : vide16; }

inline int coupsTexte (const char* s) noexcept
{
    int n = 0;
    for (; s != nullptr && *s != 0; ++s)
        n += *s != '.';
    return n;
}

inline char caractere (const char* str, int s) noexcept
{
    const int L = static_cast<int> (std::strlen (str));
    return L > 0 ? str[s % L] : '.';
}

/** cch du prototype : une cellule de 16 pas lue en N pas (ternaire : 4 doubles-croches -> 3 croches de triolet). */
inline char cch (const char* str, int s, int N) noexcept
{
    const int L = static_cast<int> (std::strlen (str));
    if (L == 0)
        return '.';
    if (L == N)
        return s < L ? str[s] : '.';
    if (L == 16 && ternaire (N))
    {
        const int t = s % N, i = (t / 3) % 4, j = t % 3;
        if (j < 2)
            return str[4 * i + j];
        return str[4 * i + 2] != '.' ? str[4 * i + 2] : str[4 * i + 3];
    }
    return str[s % L];
}

/** PI du prototype (kick et caisse) : comme cch, mais un coup ('x') sur la 3e ou 4e double-croche tombe sur la 3e croche. */
inline char pi (const char* str, int s, int N) noexcept
{
    const int L = static_cast<int> (std::strlen (str));
    if (L == 0)
        return '.';
    if (L == N)
        return str[s % N];
    if (L == 16 && ternaire (N))
    {
        const int t = s % N, i = t / 3, j = t % 3;
        if (j < 2)
            return str[4 * i + j];
        const char c = str[4 * i + 2], d = str[4 * i + 3];
        if (c == 'x' || d == 'x')
            return 'x';
        if (c == '.')
            return d;
        const int a = (c >= '0' && c <= '9') ? c - '0' : 0, b = (d >= '0' && d <= '9') ? d - '0' : 0;
        return static_cast<char> ('0' + std::max (a, b));
    }
    return str[s % L];
}

inline Pas note (double vel, uint8_t prob = 100, uint8_t ecart = 4, uint8_t roll = 1) noexcept
{
    Pas p;
    p.on = true;
    p.vel = vel127 (vel);
    p.prob = prob;
    p.ecart = ecart;
    p.roll = roll;
    return p;
}

/** Un caractere de cellule ou de groove devient un pas (cnote du prototype). */
inline Pas lireNote (char ch, int V, double e) noexcept
{
    (void) V;
    Pas p;
    const double ve = 0.6 + 0.6 * e;
    if (ch >= '1' && ch <= '9')
    {
        const int d = ch - '0';
        p = note ((14 * d + 2) * ve, 100, 5);
        p.dg = static_cast<uint8_t> (d);
        return p;
    }
    if (ch == 'g')
    {
        p = note (30 * ve, 75, 8);
        p.dg = 2;
        return p;
    }
    if (ch == '?')
    {
        p = note (60 * ve, 50, 5);
        p.dg = 4;
        return p;
    }
    int roll = 0, v = 0, span = 1;
    switch (ch)
    {
        case 'r': roll = 2; v = 70; break;
        case 'R': roll = 3; v = 70; break;
        case 'q': roll = 4; v = 66; break;
        case 't': roll = 3; v = 80; span = 2; break;
        case 'T': roll = 6; v = 74; span = 2; break;
        default: return p; // '.', 'x' ou inconnu : rien
    }
    p = note (v * ve, 100, 5, static_cast<uint8_t> (roll));
    p.span = static_cast<uint8_t> (span);
    return p;
}

//==============================================================================
// Catalogue et kit

namespace detail
{
inline bool famille (const donnees::Style& st, const char* f) noexcept { return std::strcmp (st.famille, f) == 0; }

/** Liste de chaines tiree au hasard dans une table par famille. */
struct ListeFamille
{
    const char* famille;
    const char* const* liste;
    int nb;
};

template <int N>
inline const ListeFamille& chercher (const ListeFamille (&table)[N], const donnees::Style& st) noexcept
{
    for (int i = 0; i < N - 1; ++i)
        if (famille (st, table[i].famille))
            return table[i];
    return table[N - 1]; // la derniere entree = defaut
}

// Modes du hat 2 par famille (H2M).
inline constexpr const char* h2Trap[] = { "contre", "rafale", "accent", "echo" };
inline constexpr const char* h2Hip[] = { "contre", "echo", "accent", "lineaire" };
inline constexpr const char* h2House[] = { "contre", "echo", "accent", "nappe" };
inline constexpr const char* h2Techno[] = { "poly3", "poly5", "nappe", "contre", "accent", "reponse", "eucl" };
inline constexpr const char* h2Trance[] = { "nappe", "contre", "poly3", "accent" };
inline constexpr const char* h2Bass[] = { "rafale", "contre", "echo", "accent", "poly3" };
inline constexpr const char* h2Rock[] = { "contre", "accent", "lineaire" };
inline constexpr const char* h2Funk[] = { "lineaire", "contre", "echo", "lineaire" };
inline constexpr const char* h2Sync[] = { "accent", "contre", "echo", "poly3", "eucl" };
inline constexpr const char* h2Down[] = { "echo", "contre", "accent", "lineaire" };
inline constexpr const char* h2Trib[] = { "accent", "contre", "echo" };
inline constexpr const char* h2Def[] = { "contre", "accent", "echo" };
inline constexpr ListeFamille H2M[] = {
    { "Trap / Drill", h2Trap, 4 }, { "Hip-hop", h2Hip, 4 },     { "House / Garage", h2House, 4 },
    { "Techno", h2Techno, 7 },     { "Trance / Psy", h2Trance, 4 }, { "Bass music", h2Bass, 5 },
    { "Rock / M\xc3\xa9tal", h2Rock, 3 }, { "Funk / Soul", h2Funk, 4 }, { "Syncopes", h2Sync, 5 },
    { "Downtempo", h2Down, 4 }, { "Tribal", h2Trib, 3 }, { "", h2Def, 3 },
};

// Profils d'accent des hats par famille (HACC).
inline constexpr const char* acTrap[] = { "temps", "332", "temps" };
inline constexpr const char* acHouse[] = { "contre", "vague" };
inline constexpr const char* acTechno[] = { "vague", "contre", "temps" };
inline constexpr const char* acTrance[] = { "contre", "vague" };
inline constexpr const char* acBass[] = { "temps", "vague", "332" };
inline constexpr const char* acDef[] = { "temps", "vague" };
inline constexpr ListeFamille HACC[] = {
    { "Trap / Drill", acTrap, 3 }, { "House / Garage", acHouse, 2 }, { "Techno", acTechno, 3 },
    { "Trance / Psy", acTrance, 2 }, { "Bass music", acBass, 3 },  { "Downtempo", acDef, 2 }, { "", acDef, 2 },
};

// Hauteur (0.8) : gammes, part de rolls de hats qui glissent (PGL), part de percus melodiques (PMEL), par famille.
inline constexpr int GAMMES[6][12] = { { 0, 3, 5, 7, 10 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 4, 5, 7, 9, 11 },
                                       { 0, 1, 3, 5, 7, 8, 10 }, { 0, 2, 4, 7, 9 }, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } };
inline constexpr int NB_GAMME[6] = { 5, 7, 7, 7, 5, 12 };
struct ValeurFamille
{
    const char* famille;
    double v;
};
inline constexpr ValeurFamille PGL[] = { { "Trap / Drill", 0.75 }, { "Bass music", 0.35 }, { "Hip-hop", 0.25 } };
inline constexpr ValeurFamille PMEL[] = { { "Trap / Drill", 0.35 }, { "Downtempo", 0.45 }, { "Afro / Amapiano", 0.85 }, { "House / Garage", 0.45 },
                                          { "Techno", 0.35 },       { "Syncopes", 0.6 },   { "Bass music", 0.3 },        { "Hip-hop", 0.25 },
                                          { "Trance / Psy", 0.3 },  { "Funk / Soul", 0.3 }, { "Doum-tek", 0.4 }, { "Tribal", 0.35 } };
template <size_t N>
inline double valeurFamille (const ValeurFamille (&t)[N], const char* f, double defaut) noexcept
{
    for (const auto& x : t)
        if (std::strcmp (x.famille, f) == 0)
            return x.v;
    return defaut;
}
/** deg() du prototype : k-ieme degre de la gamme (negatif = en dessous). */
inline int degre (int k, int gamme) noexcept
{
    const int g = gamme < 0 || gamme > 5 ? 0 : gamme, n = NB_GAMME[g];
    const int o = static_cast<int> (std::floor (k / double (n))), r = ((k % n) + n) % n;
    return GAMMES[g][r] + 12 * o;
}

// Types de fill par famille (FTY).
inline constexpr const char* fRock[] = { "toms", "toms", "unisson", "caisse", "break", "batteur", "batteur" };
inline constexpr const char* fFunk[] = { "toms", "caisse", "coupure", "break", "batteur", "batteur" };
inline constexpr const char* fHip[] = { "coupure", "caisse", "hats", "silence", "break", "batteur" };
inline constexpr const char* fTrap[] = { "hats", "coupure", "hats", "caisse", "silence", "batteur" };
inline constexpr const char* fBass[] = { "caisse", "hats", "coupure", "silence", "batteur" };
inline constexpr const char* fHouse[] = { "caisse", "coupure", "percus", "silence", "batteur" };
inline constexpr const char* fTechno[] = { "caisse", "coupure", "percus", "silence", "batteur" };
inline constexpr const char* fTrance[] = { "caisse", "caisse", "coupure", "silence", "batteur" };
inline constexpr const char* fSync[] = { "caisse", "percus", "coupure", "break", "batteur", "batteur" };
inline constexpr const char* fDown[] = { "coupure", "percus", "hats", "silence", "batteur" };
inline constexpr const char* fTrib[] = { "percus", "toms", "percus", "coupure", "batteur", "batteur" };
inline constexpr const char* fDef[] = { "caisse", "coupure", "silence", "batteur" };
inline constexpr ListeFamille FTY[] = {
    { "Rock / M\xc3\xa9tal", fRock, 7 }, { "Funk / Soul", fFunk, 6 }, { "Hip-hop", fHip, 6 },
    { "Trap / Drill", fTrap, 6 },          { "Bass music", fBass, 5 }, { "House / Garage", fHouse, 5 },
    { "Techno", fTechno, 5 },              { "Trance / Psy", fTrance, 5 }, { "Syncopes", fSync, 6 },
    { "Downtempo", fDown, 5 }, { "Tribal", fTrib, 6 }, { "", fDef, 4 },
};

inline bool familleEuclide (const donnees::Style& st) noexcept
{
    return famille (st, "Techno") || famille (st, "Trance / Psy") || famille (st, "Syncopes") || famille (st, "House / Garage")
           || famille (st, "Bass music");
}
} // namespace detail

/** Styles proposes en V1 : 4/4 en 16 pas, avec des grooves complets, pas retires du catalogue. */
struct Catalogue
{
    int index[64] {};
    int nb = 0;

    Catalogue() noexcept
    {
        for (int i = 0; i < donnees::nbStyles && nb < 64; ++i)
        {
            const auto& st = donnees::styles[i];
            if (! st.cache && st.nbGrooves > 0 && st.pas == 16)
                index[nb++] = i;
        }
    }
};

inline const Catalogue& catalogue() noexcept
{
    static const Catalogue c;
    return c;
}

/** Style reel (index dans donnees::styles) a partir du rang dans le catalogue. */
inline const donnees::Style& styleDuRang (int rang) noexcept
{
    const auto& c = catalogue();
    const int r = rang < 0 ? 0 : (rang >= c.nb ? c.nb - 1 : rang);
    return donnees::styles[c.index[r]];
}

/** Le kit du style : nom, son et note MIDI de chaque piste (les percus changent avec le style). */
struct Kit
{
    const char* nom[maxPistes] {};
    const char* son[maxPistes] {};
    int note[maxPistes] {};
    int vel[maxPistes] {};
    bool toms = false; // le kit a des toms (fills "toms")
    int clap = -1;     // piste du clap, ou -1
    // 0.29 (metiers) : la voix du style que joue chaque piste. place[v] == v : la piste joue sa propre voix (jeu d'avant) ;
    // autre place : elle joue la voix de cette place (meme son ou meme metier) ; -1 : aucune voix du style, le metier ecrit seul.
    int8_t place[maxPistes] { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, -1, -1, -1, -1 };
    int8_t sonV[maxPistes] {};    // son joue par la piste (metiers::Son)
    uint8_t metier[maxPistes] {}; // son metier (metiers::Metier)
    const char* sonStyle[maxPistes] {}; // les cles du style avant les sons choisis (roles des voix)
};

inline Kit kitDu (const donnees::Style& st) noexcept
{
    Kit k;
    for (int v = 0; v < nbPistes; ++v)
    {
        k.nom[v] = donnees::pistesBase[v].nom;
        k.son[v] = donnees::pistesBase[v].son;
        k.note[v] = donnees::pistesBase[v].note;
        k.vel[v] = donnees::pistesBase[v].vel;
    }
    for (int j = 0; j < 4; ++j)
        if (st.percus[j].nom != nullptr)
        {
            k.nom[8 + j] = st.percus[j].nom;
            k.son[8 + j] = st.percus[j].son;
            k.note[8 + j] = st.percus[j].note;
        }
    for (int v = 8; v < 12; ++v)
    {
        if (std::strcmp (k.son[v], "tomh") == 0 || std::strcmp (k.son[v], "toml") == 0)
            k.toms = true;
        if (k.clap < 0 && std::strcmp (k.son[v], "clap") == 0)
            k.clap = v;
    }
    // pistes ajoutees (addLane du prototype) : hors styles, note 60 + k
    // 0.29 : les places 13 a 16 de la Drum Machine (rim, tom, crash, peau), avec leurs notes
    static constexpr const char* libres[] = { "Rim", "Tom", "Crash", "Peau" };
    static constexpr const char* sonsLibres[] = { "rim", "tom", "crash", "doum" };
    static constexpr int notesLibres[] = { 37, 45, 49, 60 };
    static constexpr int velLibres[] = { 80, 92, 100, 88 };
    for (int v = nbPistes; v < maxPistes; ++v)
    {
        k.nom[v] = libres[v - nbPistes];
        k.son[v] = sonsLibres[v - nbPistes];
        k.note[v] = notesLibres[v - nbPistes];
        k.vel[v] = velLibres[v - nbPistes];
    }
    for (int v = 0; v < maxPistes; ++v)
    {
        k.sonV[v] = static_cast<int8_t> (metiers::sonNaturel (v, k.son[v]));
        if (k.sonV[v] < 0)
            k.sonV[v] = metiers::peau;
        k.metier[v] = metiers::metierDe (k.sonV[v]);
    }
    for (int v = 0; v < maxPistes; ++v)
        k.sonStyle[v] = k.son[v]; // roles des voix, meme sans appliquerSons
    return k;
}

/** 0.29 (metiers) : les sons choisis remplacent ceux du style ; chaque piste trouve la voix du style qu'elle joue.
    Une voix deja jouee par sa propre piste n'est pas doublee (sauf kick, snare, hats et ride, places fixes) :
    la piste ecrit alors la partie de son metier. Une voix liberee (sa piste a pris un autre son) va au premier
    qui joue ce son, sinon au premier du meme metier. */
inline void appliquerSons (Kit& k, const Reglages& r) noexcept
{
    const char* sty[maxPistes];
    bool naturel[maxPistes] {}, prise[maxPistes] {};
    for (int v = 0; v < maxPistes; ++v)
    {
        sty[v] = k.son[v];
        k.sonStyle[v] = k.son[v];
        const int s = metiers::sonChoisi (r, v);
        if (s >= 0 && s != k.sonV[v])
        {
            k.sonV[v] = static_cast<int8_t> (s);
            k.metier[v] = metiers::metierDe (s);
            k.son[v] = metiers::cle (s);
        }
        naturel[v] = v < nbPistes && k.sonV[v] == (metiers::sonNaturel (v, sty[v]) >= 0 ? metiers::sonNaturel (v, sty[v]) : metiers::peau);
        k.place[v] = static_cast<int8_t> (naturel[v] ? v : -1);
        if (naturel[v])
            prise[v] = true;
    }
    for (int v = 0; v < maxPistes; ++v)
        if (! naturel[v])
            k.place[v] = static_cast<int8_t> (metiers::placeDe (k.sonV[v]));
    // 1) une voix libre qui joue exactement ce son ; 2) une voix libre du meme metier (un clap : seulement un clap)
    for (int passe = 0; passe < 2; ++passe)
        for (int v = 0; v < maxPistes; ++v)
        {
            if (naturel[v] || k.place[v] >= 0)
                continue;
            const int m = k.metier[v];
            for (int u = 8; u < nbPistes; ++u)
            {
                if (prise[u])
                    continue;
                const int su = metiers::sonDeCle (sty[u]);
                const bool ok = passe == 0 ? su == k.sonV[v]
                                           : (m == metiers::backbeat ? su == metiers::clap
                                                                     : su != metiers::clap && su >= 0 && metiers::metierDe (su) == m);
                if (ok)
                {
                    k.place[v] = static_cast<int8_t> (u);
                    prise[u] = true;
                    break;
                }
            }
        }
    // velocite : celle de la voix jouee, sinon celle du metier
    static constexpr int velMetier[metiers::nbMetiers] = { 110, 100, 90, 84, 76, 84, 90, 105, 80 };
    const int vel0[maxPistes] = { k.vel[0], k.vel[1], k.vel[2], k.vel[3], k.vel[4], k.vel[5], k.vel[6], k.vel[7],
                                  k.vel[8], k.vel[9], k.vel[10], k.vel[11], k.vel[12], k.vel[13], k.vel[14], k.vel[15] };
    for (int v = 0; v < maxPistes; ++v)
        if (! naturel[v] && metiers::sonChoisi (r, v) >= 0)
            k.vel[v] = k.place[v] >= 0 ? vel0[k.place[v]] : velMetier[k.metier[v]];
    k.toms = false;
    for (int v = 0; v < maxPistes; ++v)
        if (std::strcmp (k.son[v], "tomh") == 0 || std::strcmp (k.son[v], "toml") == 0)
            k.toms = true;
    if (k.clap >= 0 && std::strcmp (k.son[k.clap], "clap") != 0)
        k.clap = -1;
}

/** 0.29 (metiers) : roles des pistes. Une piste qui joue sa voix garde le role du style ; une piste qui joue la voix
    d'une autre place en prend le role ; une piste sans voix prend celui de son metier. Puis les choix a la main. */
inline void rolesDuKit (const donnees::Style& st, const Kit& k, const uint8_t* choix, roles::Role* out) noexcept
{
    roles::Role nat[maxPistes];
    roles::resoudre (st, k.sonStyle, nullptr, nat);
    bool porteur = false;
    for (int v = 0; v < maxPistes; ++v)
    {
        const int u = k.place[v];
        out[v] = u == v ? nat[v] : (u >= 0 ? nat[u] : roles::libre);
        if (u >= 0 && out[v] == roles::clave)
            porteur = true;
    }
    for (int v = 0; v < maxPistes; ++v)
    {
        if (k.place[v] < 0)
            switch (k.metier[v])
            {
                case metiers::pouls: out[v] = roles::pouls; break;
                case metiers::backbeat: out[v] = k.sonV[v] == metiers::snareFantome ? roles::accompagnement : roles::backbeat; break;
                case metiers::timeline: out[v] = porteur ? roles::reponse : roles::clave; porteur = true; break;
                case metiers::peaux: case metiers::rimshot: out[v] = roles::reponse; break;
                case metiers::ponctuation: out[v] = roles::libre; break;
                default: out[v] = roles::accompagnement; break;
            }
        if (choix != nullptr && choix[v] > 0 && choix[v] < roles::nbRoles)
            out[v] = static_cast<roles::Role> (choix[v]);
    }
}

/** Kit du pattern : les percus (noms, sons, notes) viennent du style du groupe Percussions, sinon du style principal (applyPerc du prototype). */
inline Kit kitDe (const Reglages& r) noexcept
{
    Kit k = kitDu (styleDuRang (r.style));
    const int sp = r.styleGroupe[2] >= 0 ? r.styleGroupe[2] : (r.stylePrincipal >= 0 ? r.stylePrincipal : r.style);
    if (sp == r.style)
    {
        appliquerSons (k, r);
        return k;
    }
    const auto& P = styleDuRang (sp);
    const Kit kp = kitDu (P);
    k.toms = false;
    k.clap = -1;
    for (int v = 8; v < 12; ++v)
    {
        k.nom[v] = kp.nom[v];
        k.son[v] = kp.son[v];
        k.note[v] = kp.note[v];
        if (std::strcmp (k.son[v], "tomh") == 0 || std::strcmp (k.son[v], "toml") == 0)
            k.toms = true;
        if (k.clap < 0 && std::strcmp (k.son[v], "clap") == 0)
            k.clap = v;
    }
    for (int v = 8; v < 12; ++v)
    {
        k.sonV[v] = static_cast<int8_t> (metiers::sonNaturel (v, k.son[v]) >= 0 ? metiers::sonNaturel (v, k.son[v]) : metiers::peau);
        k.metier[v] = metiers::metierDe (k.sonV[v]);
    }
    appliquerSons (k, r);
    return k;
}

//==============================================================================
// Generation d'une partie (A ou B)

/** 0.16 (Zomban) : styles dont le kick tombe sur tous les temps, quoi qu'il arrive (fills et variations compris). */
inline bool kickChaqueTemps (const donnees::Style& st) noexcept { return std::strcmp (st.nom, "Psytrance") == 0; }

/** Drum Machine : ce pattern prend-il les grooves a kick sur chaque temps que son style a en plus ? Tire sur la graine du
    pattern seul : le de d'une piste n'y change rien. */
inline bool grooveDroit (const Reglages& r, const donnees::Style& st) noexcept
{
    return r.leger && st.nbDroits > 0 && hash (static_cast<int64_t> (r.graine), 0, 603) < st.partDroits;
}

class Generateur
{
public:
    Generateur (const Reglages& r, bool partieB, const Editions* editions = nullptr) noexcept
        : R (r), st (styleDuRang (r.style)), kit (kitDe (r)), isB (partieB), ed (editions)
    {
        // B un peu plus dense et plus complexe que A, selon la forme (fB du prototype).
        static constexpr double fB[5][2] = { { 0.10, 0.15 }, { 0.15, 0.25 }, { 0.05, 0.10 }, { 0.12, 0.20 }, { 0.08, 0.15 } };
        const int f = (r.forme < 0 || r.forme > 4) ? 0 : r.forme; // formes libres (24/12) : le dosage de AABA
        sym = r.symetrie;
        e = r.energie;
        d = isB ? std::fmin (1.0, r.densite + fB[f][0]) : r.densite;
        c = isB ? std::fmin (1.0, r.complexite + fB[f][1]) : r.complexite;
        if (r.leger) // Drum Machine : les passes d'avant restent au reglage de depart, tournure() fait le reste
        {
            sym = 0.6;
            c = isB ? 0.4 + fB[f][1] : 0.4;
        }
        ec = 0.5;
        seed = static_cast<int64_t> (r.graine);
        N = (r.pas >= 2 && r.pas <= maxPas) ? r.pas : 16;
        bt = pasParTemps (N);
        gFin = st.nbGrooves;
        quatre = st.quatre;
        if (grooveDroit (r, st))
        {
            gDeb = gFin;
            gFin = gDeb + st.nbDroits;
            quatre = true;
        }
    }

    void generer (Motif& out) noexcept
    {
        o = &out;
        for (auto& l : out.pistes)
            for (auto& p : l.pas)
                p = Pas {};
        for (int v = 0; v < nbPistes; ++v)
        {
            piste (v);
            if (v != 0 && v != 2)
                fin (v);
        }
        contretemps();
        if (! verrou (5))
        {
            hat2();
            fin (5);
        }
        if (! verrou (0))
        {
            anticipations();
            fin (0);
        }
        euclidePercus();
        respiration();
        extremes();
        conditions();
        ouvertFerme();
        accentsHats();
        hauteurs();
        dialogue();
        gestesSurDessin();
        ecrireMetiers();
        if (kit.place[2] == 2)
            snareSousLeClap();
        appliquerRoles();
        tournure();
        mesRegles();
        if (kit.place[0] == 0)
            kickSurLesTemps();
    }

private:
    const Reglages& R;
    const donnees::Style& st;
    Kit kit;
    bool isB;
    const Editions* ed = nullptr;
    double d = 0.5, c = 0.4, e = 0.5, sym = 0.6, ec = 0.5;
    int64_t seed = 1;
    int N = 16, bt = 4;
    int gDeb = 0, gFin = 0; // grooves tires : ceux du style, ou (Drum Machine) ceux a kick sur chaque temps
    bool quatre = false;    // le kick tombe sur chaque temps : par le style, ou par le groove tire
    Motif* o = nullptr;
    bool Kh[maxPas] {}, Sh[maxPas] {};
    Pas copieK_[maxPas] {}, copieS_[maxPas] {}; // kick et snare du style, avant ecrireMetiers
    bool copieKS_ = false;
    int pv_ = -1; // 0.29 (metiers) : voix du style ecrite sur une autre piste (-1 : la piste joue sa propre voix)

    Pas* L (int v) noexcept { return o->pistes[v].pas; }
    /** Place dont la piste joue la voix (regles propres a une place : hats, percus, open hat...). */
    int P (int v) const noexcept { return pv_ >= 0 ? pv_ : v; }
    /** Longueur de la piste (polymetrie) : la mesure par defaut. */
    int lenV (int v) const noexcept { return (R.longueur[v] >= 2 && R.longueur[v] <= maxPas) ? R.longueur[v] : N; }
    /** out[v][s] du prototype : rien au-dela de la longueur de la piste. */
    bool on (int v, int s) noexcept { return s >= 0 && s < lenV (v) && L (v)[s].on; }
    const Pas* at (int v, int s) noexcept { return on (v, s) ? &L (v)[s] : nullptr; }
    bool verrou (int v) const noexcept { return ed != nullptr && ed->verrou[v]; }
    /** Pas libre : ni piste verrouillee, ni pas ecrit a la main (les passes ne le touchent pas). */
    bool libre (int v, int s) const noexcept { return ed == nullptr || (! ed->verrou[v] && ed->def[isB ? 1 : 0][v][s] == 0); }
    /** Remet la copie figee (piste verrouillee) puis les pas ecrits a la main ("fin" du prototype). */
    void fin (int v) noexcept
    {
        if (ed == nullptr)
            return;
        const int ab = isB ? 1 : 0;
        Pas* lane = L (v);
        const int len = lenV (v);
        if (ed->verrou[v])
            for (int s = 0; s < len; ++s)
                lane[s] = ed->fige[ab][v][s];
        for (int s = 0; s < len; ++s)
            if (ed->def[ab][v][s] != 0)
                lane[s] = ed->pas[ab][v][s];
    }
    int V (int v) const noexcept { return kit.vel[v]; }
    int64_t sdPiste (int v) const noexcept { return seed + static_cast<int64_t> (R.decalage[v]) * 7919; }
    int intensite() const noexcept { return R.intensite < 1 ? 1 : (R.intensite > 5 ? 5 : R.intensite); }

    // Choix du groove : A au niveau d'intensite vise, B = un frere du meme niveau ou un cran au-dessus.
    const donnees::Groove* gpick (int64_t sd) const noexcept
    {
        if (st.nbGrooves <= 0)
            return nullptr;
        const int t = intensite();
        int dmin = 99;
        for (int i = gDeb; i < gFin; ++i)
            dmin = std::min (dmin, std::abs (st.grooves[i].intensite - t));
        const donnees::Groove* C[32];
        int nc = 0;
        for (int i = gDeb; i < gFin && nc < 32; ++i)
            if (std::abs (st.grooves[i].intensite - t) == dmin)
                C[nc++] = &st.grooves[i];
        const auto* a = C[entier (hash (sd, 0, 601) * nc)];
        if (! isB)
            return a;
        const donnees::Groove* P[32];
        int np = 0;
        for (int i = gDeb; i < gFin && np < 32; ++i)
        {
            const auto* g = &st.grooves[i];
            if (g != a && (g->intensite == a->intensite || g->intensite == a->intensite + 1))
                P[np++] = g;
        }
        return np > 0 ? P[entier (hash (sd, 0, 602) * np)] : a;
    }

    /** Recombinaison : chaque temps peut etre emprunte a une autre cellule du style. */
    void xover (const char* main, const char* const* pool, int npool, int64_t sd, int v, double cc, char* out) const noexcept
    {
        const int Lm = static_cast<int> (std::strlen (main));
        std::memcpy (out, main, static_cast<size_t> (Lm) + 1);
        const int mh = coupsTexte (main);
        const char* autres[48];
        int na = 0, nf = 0;
        for (int i = 0; i < npool; ++i)
        {
            const char* q = pool[i];
            const int h = coupsTexte (q);
            const bool garde = memeTexte (q, main) || (h > 0 && mh > 0 && h <= mh * 1.6 + 1 && h >= mh * 0.5 - 1);
            if (! garde)
                continue;
            ++nf;
            if (! memeTexte (q, main) && static_cast<int> (std::strlen (q)) == Lm && na < 48)
                autres[na++] = q;
        }
        if (nf < 2)
            return;
        const int B = (Lm % 3 == 0 && Lm != 16) ? 3 : 4, nb = (Lm + B - 1) / B, hb = nb >> 1;
        int dec[maxPas];
        for (int b = 0; b < nb && b < maxPas; ++b)
        {
            int pick = -1;
            if (b >= hb && hb > 0 && hash (sd, v, b, 531) < sym * 0.8)
                pick = dec[b - hb];
            else if (hash (sd, v, b, isB ? 533 : 532) < 0.12 + 0.45 * cc)
            {
                if (na > 0)
                    pick = entier (hash (sd, v, b, 534) * na);
            }
            dec[b] = pick;
            if (pick >= 0 && pick < na)
                for (int s = b * B; s < std::min (Lm, b * B + B); ++s)
                    out[s] = autres[pick][s];
        }
        for (int s = 0; s < Lm; ++s)
            if (out[s] == 't' || out[s] == 'T')
            {
                if (s + 1 < Lm)
                    out[s + 1] = '.';
                else
                    out[s] = 'R';
            }
    }

    /** Gestes appliques aux grooves : densite, complexite (rolls, decalages), symetrie, energie. */
    void gshape (int v, Pas* lane, int len, int64_t sd, bool pulse) noexcept
    {
        const int pv = P (v);
        const bool RL = st.rolls, isH = pv == 4 || pv == 5 || pv == 7, isP = pv >= 8 && pv < 12;
        const int hl = len >> 1;
        for (int s = 0; s < len; ++s)
        {
            Pas& x = lane[s];
            if (! x.on || x.deplace)
                continue;
            const int dg = x.dg;
            const double r = hash (sd, v, s, 611);
            const bool tombe = pulse ? (dg <= 3 && d < 0.35 && r > d * 2) : (dg <= 3 ? r > d * 1.3 - 0.1 : (dg <= 6 ? r > 0.3 + d * 1.1 : false));
            if (tombe)
            {
                x = Pas {};
                continue;
            }
            if (isH && x.span <= 1 && x.roll == 1 && dg <= 6 && hash (sd, v, s, 612) < c * (pulse && ! RL ? 0.05 : 0.22) * (isB ? 1.3 : 1.0))
                x.roll = hash (sd, v, s, 613) < 0.7 ? 2 : 3;
            if (isP && ! pulse && dg < 7 && s % 8 != 4 && poidsMetrique (s, len) <= 3 && hash (sd, v, s, 614) < c * 0.25)
            {
                const int t = s - 1;
                if (t >= 0 && ! lane[t].on && ! (t >= 1 && lane[t - 1].on && lane[t - 1].span > 1))
                {
                    lane[t] = x;
                    lane[t].deplace = true;
                    x = Pas {};
                }
            }
        }
        if (len >= 8 && ! pulse)
            for (int s = hl; s < len; ++s)
            {
                if (hash (sd, v, s, 616) > (1 - sym) * 0.45)
                    continue;
                Pas& x = lane[s];
                if (x.on)
                {
                    if (x.dg < 7 && x.span <= 1)
                        x = Pas {};
                }
                else if (! (lane[s - 1].on && lane[s - 1].span > 1))
                {
                    const Pas& y1 = lane[s - hl + 1];
                    const Pas* y = y1.on ? &y1 : (s - hl - 1 >= 0 ? &lane[s - hl - 1] : nullptr);
                    if (y != nullptr && y->on && y->span <= 1)
                    {
                        x = *y;
                        x.vel = vel127 (y->vel * 0.8);
                    }
                }
            }
        if (pv == 6 && ! pulse)
        {
            if (e > 0.65 && ! lane[len - 2].on && hash (sd, v, 617) < (e - 0.65) * 2)
                lane[len - 2] = note (V (v) * 0.8, 100, 5);
            if (e < 0.3)
                for (int s = 0; s < len; ++s)
                    if (lane[s].on)
                        lane[s].prob = static_cast<uint8_t> (std::min<int> (lane[s].prob, arrondi (50 + e * 150)));
        }
    }

    /** Une piste ecrite depuis une liste de cellules (la premiere = celle du groove si fixe). */
    bool celLane (const char* const* liste, int nb, const char* orn, int v, Pas* lane, int len, int64_t sd, bool fixe) noexcept
    {
        if (nb <= 0)
            return false;
        int a = 0;
        if (! fixe)
        {
            a = entier (hash (sd, v, 501) * nb);
            if (isB && nb > 1)
                a = (a + 1 + entier (hash (sd, v, 502) * (nb - 1))) % nb;
        }
        const char* m0 = liste[a];
        const int nh = coupsTexte (m0);
        int mods = 0;
        for (int i = 0; m0[i] != 0; ++i)
            if (m0[i] != '.')
                mods |= 1 << (i % 4);
        const int nmods = ((mods & 1) != 0) + ((mods & 2) != 0) + ((mods & 4) != 0) + ((mods & 8) != 0);
        const bool pulse = nh >= 8 || (nh >= 4 && nmods == 1 && std::strlen (m0) == 16) || st.timeline[P (v)];
        char str[maxPas + 1];
        if (pulse)
            std::memcpy (str, m0, std::strlen (m0) + 1);
        else
            xover (m0, liste, nb, sd, v, c, str);

        bool saute[maxPas] {};
        for (int s = 0; s < len; ++s)
            lane[s] = Pas {};
        for (int s = 0; s < len; ++s)
        {
            if (saute[s])
                continue;
            Pas x = lireNote (cch (str, s, N), V (v), e);
            if (! x.on)
                continue;
            if (x.vel < 50 && d < 0.3 && x.prob == 100)
                x.prob = 55;
            lane[s] = x;
            if (x.span == 2 && s + 1 < len)
                saute[s + 1] = true;
        }
        if (orn != nullptr)
            for (int s = 0; s < len; ++s)
                if (! lane[s].on && ! saute[s] && hash (sd, v, s, 503) < c * 0.55 * (isB ? 1.3 : 1.0) * (0.4 + d))
                {
                    Pas x = lireNote (cch (orn, s, N), V (v), e);
                    if (! x.on)
                        continue;
                    x.prob = static_cast<uint8_t> (std::max (60, x.prob - 20));
                    lane[s] = x;
                    if (x.span == 2 && s + 1 < len && ! lane[s + 1].on)
                        saute[s + 1] = true;
                }
        // densite haute : quelques doublures legeres dans les trous des hats
        if ((P (v) == 4 || P (v) == 5) && d > 0.75)
            for (int s = 1; s < len; s += 2)
                if (! lane[s].on && ! (lane[s - 1].on && lane[s - 1].span > 1) && hash (sd, v, s, 504) < (d - 0.75) * 1.2)
                    lane[s] = note (V (v) * 0.4, 70, 6);
        gshape (v, lane, len, sd, pulse);
        return true;
    }

    static const char* voieDe (const donnees::Groove& g, int v) noexcept { return g.voies[v]; }

    void piste (int v) noexcept
    {
        Pas* lane = L (v);
        const int len = lenV (v);
        const int64_t sd = sdPiste (v);
        const int hN = N >> 1;
        const auto Rr = [&] (int s, int k) {
            const int q = (s >= hN && hash (sd, v, s, 9) < sym) ? s - hN : s;
            return hash (isB && hash (sd, v, q, 123) < 0.45 ? sd + 7777 : sd, v, q, k);
        };

        const int u = P (v); // la voix du style que joue la piste
        if ((u == 0 || u == 2) && u != v)
        {
            // un second kick ou une seconde snare : la doublure de la premiere
            // (copie prise avant ecrireMetiers : la piste 0 ou 2 a pu prendre un autre son)
            const Pas* src = copieKS_ ? (u == 0 ? copieK_ : copieS_) : L (u);
            for (int s = 0; s < len; ++s)
                if (src[s % lenV (u)].on)
                {
                    lane[s] = src[s % lenV (u)];
                    lane[s].vel = vel127 (lane[s].vel * V (v) / std::max (1, V (u)));
                }
            return;
        }
        if (u == 0 || u == 2) // ici u == v : la piste joue sa propre voix de kick ou de snare
        {
            const auto* GK = gpick (sd);
            const char* k0 = GK != nullptr ? ou16 (voieDe (*GK, v)) : vide16;
            char kp[maxPas + 1];
            std::memcpy (kp, k0, std::strlen (k0) + 1);
            if (GK != nullptr && v == 0 && ! quatre)
            {
                const char* pool[48];
                int np = 0;
                pool[np++] = k0;
                for (int i = gDeb; i < gFin && np < 48; ++i)
                    if (std::abs (st.grooves[i].intensite - intensite()) <= 1)
                        pool[np++] = ou16 (st.grooves[i].voies[0]);
                xover (k0, pool, np, sd, 0, c * 0.8, kp);
                const char* gs = ou16 (GK->voies[2]);
                const char* gk = ou16 (GK->voies[0]);
                for (int i = 0; kp[i] != 0; ++i)
                    if (kp[i] == 'x' && caractere (gs, i) == 'x' && caractere (gk, i) != 'x')
                        kp[i] = '.';
            }
            for (int s = 0; s < len; ++s)
            {
                if (pi (kp, s, N) == 'x')
                    lane[s] = note (V (v) * (0.85 + 0.2 * e) + (s % 4 == 0 ? 6 : 0));
                else if (v == 0 && ! (c < 0.85)
                         && (quatre ? (s % 4 == 3 && c > 0.6 && Rr (s, 1) < (c - 0.6) * 0.25 * d)
                                       : (c > 0.5 && s % 2 == 0 && Rr (s, 1) < (c - 0.5) * 0.5 * d)))
                    lane[s] = note (92, 70, 6);
                else if (v == 2 && c > 0.6 && s % 4 == 2 && Rr (s, 1) < (c - 0.6) * 0.4)
                    lane[s] = note (80, 60, 6);
            }
            if (v == 0)
                kickDAppel (sd);
            fin (v);
            bool* H = v == 0 ? Kh : Sh;
            for (int s = 0; s < N; ++s)
                H[s] = lane[s % len].on && lane[s % len].prob >= 100;
            return;
        }

        // Autres pistes : la voie du groove choisi, recombinee avec les grooves voisins (et les cellules des styles legers).
        const bool leger = gDeb == 0 && st.nbGrooves < 8; // les grooves droits se suffisent : une voie absente se tait
        const auto& CK = st.cellules[u];
        const auto* g0 = gpick (sd);
        const bool sansVoie = g0 == nullptr || g0->voies[u] == nullptr;
        const donnees::Groove* GG = (leger && sansVoie && CK.nb > 0) ? nullptr : g0;
        if (GG != nullptr)
        {
            const char* pool[64];
            int np = 0;
            pool[np++] = ou16 (GG->voies[u]);
            for (int i = gDeb; i < gFin && np < 64; ++i)
            {
                const auto* g = &st.grooves[i];
                if (g != GG && std::abs (g->intensite - intensite()) <= 1)
                    pool[np++] = ou16 (g->voies[u]);
            }
            if (leger)
                for (int i = 0; i < CK.nb && np < 64; ++i)
                    if (std::strlen (CK.liste[i]) == 16)
                        pool[np++] = CK.liste[i];
            celLane (pool, np, st.ornements[u], v, lane, len, sd, true);
        }
        else if (! celLane (CK.liste, CK.nb, st.ornements[u], v, lane, len, sd, false))
            return;
        if (u == 1 || u == 3)
            for (int s = 0; s < len; ++s)
                if (lane[s].on && (Kh[s % N] || Sh[s % N]))
                    lane[s] = Pas {};
    }

    /** Drum Machine : un kick sur chaque temps n'est pas toujours le meme. Une figure de petits kicks, a cote des temps, tiree
        sur la graine ; la partie B en prend plus souvent une (les fins de phrase changent). Les temps ne bougent pas. */
    void kickDAppel (int64_t sd) noexcept
    {
        if (! R.leger || ! quatre || st.kickFixe || N != 16 || kickChaqueTemps (st))
            return;
        struct Figure { int8_t pas[2]; uint8_t force[2]; }; // pas -1 = rien ; force en % du kick
        static constexpr Figure techno[] = { { { 15, -1 }, { 52, 0 } }, { { 11, -1 }, { 48, 0 } }, { { 3, 11 }, { 40, 46 } }, { { 7, 15 }, { 42, 55 } }, { { 14, -1 }, { 58, 0 } }, { { 10, 15 }, { 46, 50 } } };
        static constexpr Figure house[] = { { { 15, -1 }, { 50, 0 } }, { { 7, -1 }, { 46, 0 } }, { { 14, -1 }, { 56, 0 } }, { { 10, -1 }, { 48, 0 } }, { { 6, 15 }, { 44, 50 } }, { { 13, -1 }, { 46, 0 } } };
        static constexpr Figure trance[] = { { { 15, -1 }, { 50, 0 } }, { { 14, 15 }, { 46, 56 } } };
        const bool t = detail::famille (st, "Trance / Psy"), h = detail::famille (st, "House / Garage") || detail::famille (st, "Downtempo") || detail::famille (st, "Syncopes");
        const double seuil = (t ? 0.15 : 0.25) + 0.1 * intensite() + (isB ? 0.25 : 0.0);
        if (hash (sd, isB ? 1 : 0, 605) >= seuil)
            return;
        const int nb = t ? 2 : 6;
        const Figure& f = (t ? trance : h ? house : techno)[entier (hash (sd, isB ? 1 : 0, 606) * nb) % nb];
        for (int i = 0; i < 2; ++i)
            if (f.pas[i] >= 0 && f.pas[i] < lenV (0) && ! L (0)[f.pas[i]].on)
                L (0)[f.pas[i]] = note (V (0) * f.force[i] / 100.0, 100, 4);
    }

    // contretemps : snare, clap, les deux ou alternes, selon la graine
    void contretemps() noexcept
    {
        const int ci = kit.clap;
        if (! st.contretemps || ci < 0 || verrou (2) || verrou (ci))
            return;
        Pas* sn = L (2);
        Pas* cl = L (ci);
        int P[maxPas], np = 0;
        for (int s = 0; s < std::min (lenV (2), lenV (ci)); ++s)
            if ((sn[s].on && sn[s].prob >= 100 && sn[s].vel >= 88) || (cl[s].on && cl[s].vel >= 95))
                P[np++] = s;
        if (np == 0)
            return;
        const double r = hash (seed, isB && hash (seed, 707) < 0.35 ? 1 : 0, 701);
        const char mode = r < 0.28 ? 's' : r < 0.56 ? 'c' : (r < 0.86 || np < 2) ? 'b' : 'a';
        // 0.17 (Zomban) : la snare garde son backbeat (c'est elle qui declenche Cosmogony) ; le clap s'y ajoute
        // (seul, ou un coup sur deux) au lieu de la remplacer. Le prototype la remplacait (empreintes gardees).
        const bool snareGardee = ! R.fillsPrototype;
        for (int j = 0; j < np; ++j)
        {
            const int s = P[j];
            const bool ns = snareGardee || mode == 's' || mode == 'b' || (mode == 'a' && j % 2 == 0);
            const bool nc = mode == 'c' || mode == 'b' || (mode == 'a' && j % 2 == 1);
            sn[s] = ns ? note (V (2) * (0.85 + 0.2 * e)) : Pas {};
            cl[s] = nc ? note (V (ci) * (0.85 + 0.2 * e)) : Pas {};
        }
        fin (2);
        fin (ci);
    }

    // hat 2 : moteur de variation a modes
    void hat2() noexcept
    {
        Pas* l5 = L (5);
        const Pas* h1 = L (4);
        const Pas* oh = L (6);
        const int len = lenV (5), Vh = V (5), ab = isB ? 1 : 0;
        const int lh1 = lenV (4), loh = lenV (6);
        bool any = false;
        for (int s = 0; s < len; ++s)
            any = any || l5[s].on;
        if (any && hash (seed, ab, 720) < 0.3)
            return; // on garde la voie du groove
        for (int s = 0; s < len; ++s)
            l5[s] = Pas {};
        if (! (c >= 0.2 && hash (seed, ab, 721) < (0.3 + 0.12 * intensite() + 0.4 * (d - 0.5)) * std::fmin (1.0, (c - 0.1) * 2)))
            return;
        const auto& M = detail::chercher (detail::H2M, st);
        const char* mode = M.liste[entier (hash (seed, ab, 722) * M.nb)];
        const auto Rh = [&] (int s, int k) { return hash (seed, ab + 2, s, k); };
        const auto at = [&] (int s, double vf, int pr = 100, int roll = 1) {
            if (s >= 0 && s < len && ! oh[s % loh].on && ! l5[s].on)
                l5[s] = note (Vh * vf * (0.8 + 0.4 * e), static_cast<uint8_t> (pr), 6, static_cast<uint8_t> (roll));
        };
        const auto is = [&] (const char* m) { return std::strcmp (mode, m) == 0; };
        if (is ("contre"))
            for (int s = 0; s < len; ++s)
            {
                if (! h1[s % lh1].on && Rh (s, 1) < 0.25 + 0.6 * d)
                    at (s, 0.45 + 0.15 * Rh (s, 2), Rh (s, 3) < c ? 75 : 100);
            }
        if (is ("echo"))
        {
            const int sh = 1 + entier (Rh (0, 4) * 3);
            for (int s = 0; s < len; ++s)
                if (h1[s % lh1].on && Rh (s, 5) < 0.4 + 0.5 * d)
                    at ((s + sh) % len, 0.5);
        }
        if (is ("poly3") || is ("poly5"))
        {
            const int p = is ("poly3") ? 3 : 5, o0 = entier (Rh (0, 6) * p);
            for (int s = o0; s < len; s += p)
                at (s, 0.75);
        }
        if (is ("rafale"))
        {
            static constexpr int P4[] = { 3, 7, 11, 15 }, P3[] = { 2, 5, 8, 11 };
            static constexpr int RO[] = { 2, 3, 4 };
            for (int s : (bt == 3 ? P3 : P4))
                if (Rh (s, 7) < 0.3 + 0.6 * c)
                    at (s, 0.6, 100, RO[entier (Rh (s, 8) * 3)]);
        }
        if (is ("accent"))
        {
            static constexpr int C0[] = { 1, 3, 5, 6, 9, 10, 11, 13, 14 };
            int C[9], nc = 0;
            for (int q : C0)
                if (q < len)
                    C[nc++] = q;
            const int n = 2 + entier (d * 4);
            for (int j = 0; j < n && nc > 0; ++j)
                at (C[entier (Rh (j, 9) * nc)], 0.85);
        }
        if (is ("nappe"))
        {
            const int k = 1 + entier (Rh (0, 10) * 2);
            for (int s = 0; s < len; ++s)
                at (s, 0.3 + 0.25 * (0.5 + 0.5 * std::sin (s / double (len) * 3.141592653589793 * 2 * k)), Rh (s, 11) < 0.3 ? 80 : 100);
        }
        if (is ("lineaire"))
            for (int s = 0; s < len; ++s)
                if (! (on (0, s % N) || on (2, s % N) || h1[s % lh1].on || on (3, s % N)) && Rh (s, 13) < 0.35 + 0.45 * d)
                    at (s, s % 2 ? 0.45 : 0.6);
        if (is ("eucl"))
        {
            static constexpr int K[] = { 5, 7, 9 };
            const int n = len % 3 == 0 ? 12 : 16, k = K[entier (Rh (0, 14) * 3)] % n, rot = entier (Rh (0, 15) * n);
            for (int s = 0; s < len; ++s)
                if (euclide (k, n, rot, s % n))
                    at (s, s % 4 == 0 ? 0.8 : 0.55);
        }
        if (is ("reponse"))
        {
            const int hl = len >> 1;
            for (int s = 0; s < hl; ++s)
                if (h1[s % lh1].on)
                    at (s + hl + (Rh (s, 12) < 0.4 ? 1 : 0), 0.6);
        }
    }

    // kick : anticipations (Sioros et Guedes) ; complexite basse = on desyncope
    void anticipations() noexcept
    {
        if (quatre || st.kickFixe || N != 16)
            return;
        Pas* k = L (0);
        const int len = lenV (0), na = arrondi (c * c * 2.5 + (isB ? 0.4 : 0.0));
        int done = 0;
        for (int j = 0; j < 12 && done < na; ++j)
        {
            const int s = 1 + entier (hash (seed, j, 761 + (isB ? 1 : 0)) * (len - 1));
            if (! k[s].on || poidsMetrique (s, N) > 3 || (s % 4 == 0 && s % 8 == 0))
                continue;
            const int t = s - (hash (seed, j, 762) < 0.6 ? 1 : 2);
            if (t < 1 || poidsMetrique (t, N) <= poidsMetrique (s, N) || k[t].on || (t + 1 < s && k[t + 1].on) || (on (2, t) && L (2)[t].prob >= 100))
                continue;
            k[t] = k[s];
            k[s] = Pas {};
            ++done;
        }
        if (c < 0.25)
            for (int s = 1; s < len - 1; ++s)
                if (k[s].on && poidsMetrique (s, N) == 4 && ! k[s + 1].on && ! (on (2, s + 1) && L (2)[s + 1].prob >= 100) && hash (seed, s, 763) < 0.5)
                {
                    k[s + 1] = k[s];
                    k[s] = Pas {};
                    ++s;
                }
    }

    // percussions couleur : parfois un motif euclidien de meme densite (tresillo, cinquillo...)
    void euclidePercus() noexcept
    {
        if (! detail::familleEuclide (st))
            return;
        for (int v : { 10, 11 })
        {
            Pas* ln = L (v);
            if (verrou (v) || st.timeline[v] || c < 0.3 || hash (seed, v, 771 + (isB ? 1 : 0)) >= 0.15 + 0.25 * c)
                continue;
            const int len = lenV (v);
            int nh = 0;
            for (int s = 0; s < len; ++s)
                nh += ln[s].on;
            if (nh < 2 || nh >= len / 2.0)
                continue;
            const int n = len % 3 == 0 ? 12 : (len >= 16 ? 16 : len);
            int kk = -1;
            for (int q : { 3, 5, 7 })
                if (q < n / 2.0 + 1 && (kk < 0 || std::abs (q - nh) < std::abs (kk - nh)))
                    kk = q;
            if (kk < 0)
                continue;
            const int rot = entier (hash (seed, v, 772) * n);
            for (int s = 0; s < len; ++s)
            {
                if (euclide (kk, n, rot, s % n) && ! (on (0, s) && L (0)[s].prob >= 100 && v == 11))
                    ln[s] = note (V (v) * (s % 4 == 0 ? 0.9 : 0.7) * (0.85 + 0.3 * e), 100, 6);
                else
                    ln[s] = Pas {};
            }
            fin (v);
        }
    }

    // respiration : parfois un silence juste avant un appui
    void respiration() noexcept
    {
        if (c < 0.25)
            return;
        const Pas* sn = L (2);
        const int lsn = lenV (2);
        for (int v : { 4, 5, 8, 10, 11 })
        {
            if (st.timeline[v] || verrou (v))
                continue;
            Pas* ln = L (v);
            const int len = lenV (v);
            for (int s = 1; s < len; ++s)
            {
                const int nx = (s + 1) % len;
                const bool acc = (sn[nx % lsn].on && sn[nx % lsn].vel >= 88) || nx == 0;
                if (acc && ln[s].on && libre (v, s) && ln[s].vel < 100 && hash (seed, v, s, isB ? 821 : 820) < 0.18 + 0.3 * c * (1 - sym * 0.5))
                    ln[s] = Pas {};
            }
        }
    }

    // extremes des gestes : en bout de course, l'effet doit etre franc
    void extremes() noexcept
    {
        for (int v = 0; v < nbPistes; ++v)
        {
            if (verrou (v))
                continue;
            Pas* ln = L (v);
            const int len = lenV (v);
            const bool tl = st.timeline[v];
            const auto free = [&] (int s) { return libre (v, s); };
            if (c < 0.2)
            {
                for (int s = 0; s < len; ++s)
                    if (ln[s].on && free (s) && (ln[s].roll > 1 || ln[s].span > 1))
                    {
                        ln[s].roll = 1;
                        ln[s].span = 1;
                    }
                if ((v == 1 || v == 3) && c < 0.12)
                    for (int s = 0; s < len; ++s)
                        if (free (s))
                            ln[s] = Pas {};
                if (v >= 8 && ! tl && c < 0.1)
                    for (int s = 0; s < len; ++s)
                        if (ln[s].on && free (s) && poidsMetrique (s, N) >= 4 && ln[s].vel < 100)
                            ln[s] = Pas {};
            }
            if (v == 0 && c < 0.12 && ! quatre && ! st.kickFixe)
            {
                for (int s = 1; s < len; ++s)
                {
                    int nbk = 0;
                    for (int q = 0; q < len; ++q)
                        nbk += ln[q].on;
                    if (ln[s].on && free (s) && (poidsMetrique (s, N) >= 4 || (on (2, s) && L (2)[s].vel >= 80) || (kit.clap >= 0 && on (kit.clap, s) && L (kit.clap)[s].vel >= 60)) && nbk > 2)
                        ln[s] = Pas {};
                }
            }
            if (d < 0.3 && v >= 4 && v != 6 && ! tl)
            {
                const int lim = d < 0.12 ? 2 : 3;
                for (int s = 0; s < len; ++s)
                    if (ln[s].on && free (s) && poidsMetrique (s, N) > lim && ! (v >= 8 && ln[s].vel >= 105))
                        ln[s] = Pas {};
            }
            if (d < 0.12 && v >= 8 && ! tl)
            {
                int n = 0;
                for (int s = 0; s < len; ++s)
                    if (ln[s].on && free (s) && ++n > 2 && ln[s].vel < 110)
                        ln[s] = Pas {};
            }
            if (d > 0.85 && (v == 4 || v == 5))
            {
                int n = 0;
                for (int s = 0; s < len; ++s)
                    n += ln[s].on;
                if (n >= 4)
                    for (int s = 0; s < len; ++s)
                        if (! ln[s].on && free (s) && ! L (6)[s % lenV (6)].on && hash (seed, v, s, 781) < (d - 0.85) * 5)
                            ln[s] = note (V (v) * 0.42, 100, 6);
            }
            if (e < 0.15 && v == 6)
                for (int s = 0; s < len; ++s)
                    if (free (s))
                        ln[s] = Pas {};
            if (sym >= 0.9 && len >= 8 && ! tl && ! (v == 0 && quatre) && v != 2 && v != kit.clap)
            {
                const int hl = len >> 1;
                for (int s = hl; s < len; ++s)
                {
                    if (! free (s))
                        continue;
                    const Pas y = ln[s - hl];
                    const Pas x = ln[s];
                    if (v == 0 && y.on && ((on (2, s) && L (2)[s].vel >= 80) || (kit.clap >= 0 && on (kit.clap, s) && L (kit.clap)[s].vel >= 60)))
                        continue;
                    if (! y.on && x.on && (x.vel >= 85 || poidsMetrique (s, N) <= 1))
                        continue;
                    ln[s] = y;
                }
            }
            fin (v);
        }
    }

    // conditions de declenchement sur les coups non essentiels : le motif respire sur 2 ou 4 mesures, de facon previsible
    void conditions() noexcept
    {
        static constexpr int W[] = { 3, 3, 1, 1, 1, 3, 1, 2, 2 }; // CDW du prototype (somme 17)
        for (int v : { 1, 3, 4, 5, 6, 7, 8, 9, 10, 11 })
        {
            if (verrou (v) || st.timeline[v])
                continue;
            Pas* ln = L (v);
            const int len = lenV (v);
            int nb = 0;
            for (int s = 0; s < len; ++s)
                nb += ln[s].on ? 1 : 0;
            const bool pul = nb >= 8;
            for (int s = 0; s < len; ++s)
            {
                Pas& x = ln[s];
                if (! x.on || x.cd != 0 || ! libre (v, s) || x.prob < 100 || poidsMetrique (s, N) <= 2)
                    continue;
                const bool doux = x.vel < (pul ? 45 : 90) || (pul && x.roll > 1);
                if (! doux || hash (seed, v, s, isB ? 752 : 751) >= std::max (0.0, c - 0.2) * 0.5)
                    continue;
                double t = 17.0 * hash (seed, v, s, 753);
                int i = 0;
                for (; i < 8; ++i)
                {
                    t -= W[i];
                    if (t < 0)
                        break;
                }
                x.cd = static_cast<uint8_t> (i + 1);
            }
        }
    }

    // un hi-hat ne peut pas etre ouvert et ferme au meme instant : l'open hat prend le pas
    void ouvertFerme() noexcept
    {
        for (int v : { 4, 5 })
        {
            if (verrou (v))
                continue;
            Pas* ln = L (v);
            for (int s = 0; s < lenV (v); ++s)
                if (ln[s].on && L (6)[s % lenV (6)].on && ln[s].span <= 1)
                    ln[s] = Pas {};
            fin (v);
        }
    }

    // accents des hats : profil de velocite choisi par graine selon la famille
    void accentsHats() noexcept
    {
        for (int v : { 4, 7 })
        {
            if (verrou (v))
                continue;
            Pas* ln = L (v);
            const int len = lenV (v);
            int n = 0;
            for (int s = 0; s < len; ++s)
                n += ln[s].on;
            if (n < 6)
                continue;
            const auto& A = detail::chercher (detail::HACC, st);
            const char* m = A.liste[entier (hash (seed, v, isB ? 1 : 0, 741) * A.nb)];
            const double k = (0.5 + e) * 0.5, ph = hash (seed, v, 742) * 6;
            for (int s = 0; s < len; ++s)
            {
                if (! ln[s].on)
                    continue;
                const int p = s % (bt * 4), p16 = p % 16;
                double f;
                if (std::strcmp (m, "temps") == 0)
                    f = p % bt == 0 ? 1 : -0.5;
                else if (std::strcmp (m, "contre") == 0)
                    f = p % bt == 2 ? 1 : -0.4;
                else if (std::strcmp (m, "332") == 0)
                    f = (p16 == 0 || p16 == 3 || p16 == 6 || p16 == 8 || p16 == 11 || p16 == 14) ? 1 : -0.5;
                else
                    f = std::sin (p / double (bt * 4) * 3.141592653589793 * 2 + ph);
                ln[s].vel = vel127 (ln[s].vel * (1 + 0.3 * k * f));
            }
            fin (v);
        }
    }

    static bool sonEst (const char* son, std::initializer_list<const char*> noms) noexcept
    {
        for (auto* n : noms)
            if (son != nullptr && std::strcmp (son, n) == 0)
                return true;
        return false;
    }

    // pitchPass du prototype : rolls de hats qui glissent, percus melodiques en question-reponse dans la gamme
    void hauteurs() noexcept
    {
        const char* f = st.famille;
        const bool afro = std::strstr (st.nom, "Afro") != nullptr || std::strstr (st.nom, "Amapiano") != nullptr;
        const double pg = detail::valeurFamille (detail::PGL, f, 0.0) * (0.4 + c);
        static constexpr int sauts[] = { 2, 3, 5, 7, 12 };
        for (int v : { 4, 5 })
        {
            if (verrou (v))
                continue;
            Pas* ln = L (v);
            for (int s = 0; s < lenV (v); ++s)
            {
                auto& x = ln[s];
                if (! x.on || ! libre (v, s) || x.roll < 2)
                    continue;
                if (hash (seed, v, s, isB ? 931 : 930) < pg)
                {
                    const bool up = hash (seed, v, s, 932) < 0.65;
                    x.gl = static_cast<int8_t> ((up ? 1 : -1) * sauts[entier (hash (seed, v, s, 933) * (c > 0.6 ? 5 : 3))]);
                }
            }
        }
        const double pm = (afro ? 0.9 : detail::valeurFamille (detail::PMEL, f, 0.12)) * (0.5 + 0.6 * c);
        for (int v = 8; v < 12; ++v)
        {
            const char* sn = kit.son[v];
            if (verrou (v) || st.timeline[v] || sonEst (sn, { "clap", "crash", "shk", "cab", "tamb" }))
                continue;
            Pas* ln = L (v);
            int H[maxPas], nh = 0;
            const int fin = std::min (lenV (v), N);
            for (int s = 0; s < fin; ++s)
                if (ln[s].on && libre (v, s))
                    H[nh++] = s;
            if (nh < 2 || hash (seed, v, 940) >= pm)
                continue;
            const int lo = sonEst (sn, { "tom", "conga" }) ? -2 : 0;
            int m[3];
            for (int k = 0; k < 3; ++k)
                m[k] = entier (hash (seed, v, k, 941) * 4) + lo;
            const double half = N / 2.0;
            for (int k = 0; k < nh; ++k)
            {
                const int s = H[k];
                const int q = s < half ? m[k % 3]
                                       : (s == H[nh - 1] ? (hash (seed, v, 942) < 0.5 ? 0 : 2) : m[(k + 1) % 3] + (hash (seed, v, 943) < 0.5 ? 1 : -1));
                ln[s].pt = static_cast<int8_t> (detail::degre (q, R.gamme));
                ln[s].aPt = true;
            }
        }
    }

    // 0.16 (Zomban, bug) : sur une grille dessinee a la main (Nouveau pattern, Effacer, Completer), tous les pas sont
    // « ecrits » : les passes du generateur ne les touchaient pas, et les gestes n'agissaient que sur les velocites a la
    // lecture. Ici les gestes agissent sur le dessin lui-meme, autour de leurs valeurs par defaut (aux defauts : rien ne
    // change). Densite : coups doux retires / charleys ajoutes ; Complexite : rolls, ghosts ; Symetrie : la 2e moitie
    // reprend la 1re, ou s'en ecarte ; Energie : accents, open hat. Kick du 1 et backbeat gardes. Rendu deterministe.
    void gestesSurDessin() noexcept
    {
        if (ed == nullptr || ed->sourceGrille == 0 || R.fillsPrototype)
            return;
        const int ab = isB ? 1 : 0;
        const double dD = R.densite - 0.5, dC = R.leger ? 0.0 : R.complexite - 0.4, dS = R.leger ? 0.0 : R.symetrie - 0.6, dE = R.energie - 0.5;
        if (std::abs (dD) < 1.0e-9 && std::abs (dC) < 1.0e-9 && std::abs (dS) < 1.0e-9 && std::abs (dE) < 1.0e-9)
            return;
        const auto dessine = [&] (int v, int s) { return s < lenV (v) && ! ed->verrou[v] && ed->def[ab][v][s] == 1; }; // 2 : dessine dans la Drum Machine, rien n'y touche
        const auto H = [&] (int v, int s, int k) { return hash (seed, v, s, 1600 + k); };
        const auto vel = [] (double a) { return vel127 (a); };
        const int moitie = N / 2;
        // Symetrie d'abord (elle recopie), puis le reste sur ce qui en sort
        if (dS > 0.0 && N % 2 == 0)
            for (int v = 4; v < nbPistes; ++v)
                if (lenV (v) == N && H (v, 0, 1) < dS / 0.4)
                    for (int s = moitie; s < N; ++s)
                        if (dessine (v, s) && dessine (v, s - moitie))
                            L (v)[s] = L (v)[s - moitie];
        if (dS < 0.0)
            for (int v = 4; v < nbPistes; ++v)
                for (int s = moitie; s < lenV (v) - 1; ++s)
                {
                    Pas& x = L (v)[s];
                    if (! x.on || s % bt == 0 || ! dessine (v, s) || ! dessine (v, s + 1) || L (v)[s + 1].on)
                        continue;
                    if (H (v, s, 2) < -dS / 0.6 * 0.6)
                    {
                        L (v)[s + 1] = x; // le coup glisse d'un pas : la 2e moitie ne rejoue plus la 1re
                        x = Pas {};
                        ++s;
                    }
                }
        for (int v = 0; v < nbPistes; ++v)
            for (int s = 0; s < lenV (v); ++s)
            {
                if (! dessine (v, s))
                    continue;
                Pas& x = L (v)[s];
                const bool temps = s % bt == 0;
                const bool garde = (v == 0 && s == 0) || (v == 2 && x.on && x.vel >= 80);
                // Densite
                if (dD < 0.0 && x.on && ! garde)
                {
                    const double faible = (1.0 - x.vel / 127.0) + (x.prob < 100 ? 0.3 : 0.0) + (temps ? 0.0 : 0.25)
                                          + ((v == 1 || v == 3) ? 0.3 : 0.0) + (v >= 8 ? 0.15 : 0.0);
                    if (H (v, s, 3) < -dD * 2.0 * faible)
                        x = Pas {};
                }
                else if (dD > 0.0 && ! x.on && v == 4)
                {
                    bool piste = false;
                    for (int q = 0; q < lenV (4); ++q)
                        piste = piste || L (4)[q].on;
                    if (piste && H (v, s, 4) < dD * 2.0 * (s % 2 == 0 ? 0.8 : 0.45))
                    {
                        x.on = true;
                        x.vel = vel (V (4) * (s % 2 == 0 ? 0.75 : 0.55));
                        x.prob = 100;
                        x.ecart = 6;
                        x.roll = 1;
                    }
                }
                // Complexite
                if (x.on && dC > 0.0 && v >= 4 && v < 8 && ! temps && x.roll <= 1 && H (v, s, 5) < dC * 0.9)
                {
                    x.roll = H (v, s, 6) < 0.6 ? 2 : 3;
                    x.vel = vel (x.vel * 0.85);
                }
                if (x.on && dC < 0.0)
                {
                    if (x.roll > 1 && H (v, s, 7) < -dC * 2.5)
                    {
                        x.roll = 1;
                        x.span = 1;
                        x.gl = 0;
                    }
                    if ((v == 1 || v == 3) && H (v, s, 8) < -dC * 2.0)
                        x = Pas {};
                }
                // Energie
                if (x.on && dE != 0.0)
                {
                    const double acc = temps ? 1.0 + dE * 0.5 : 1.0 + dE * 0.15;
                    x.vel = vel (x.vel * acc);
                    if (dE < 0.0 && v == 6 && H (v, s, 9) < -dE * 2.0)
                        x = Pas {};
                }
            }
        // Complexite : ghost de caisse juste avant une caisse ; Energie : open hat sur le dernier contretemps
        if (dC > 0.0)
            for (int s = 1; s < N; ++s)
                if (on (2, s) && dessine (3, s - 1) && ! on (3, s - 1) && ! on (2, s - 1) && H (3, s, 10) < dC * 1.2)
                {
                    Pas& g = L (3)[s - 1];
                    g.on = true;
                    g.vel = vel (V (3) > 0 ? V (3) : 38);
                    g.prob = 100;
                    g.ecart = 6;
                    g.roll = 1;
                }
        if (dE > 0.25)
        {
            const int s = N - std::max (1, bt >> 1);
            if (s >= 0 && dessine (6, s) && ! on (6, s) && H (6, s, 11) < (dE - 0.25) * 4.0)
            {
                Pas& o = L (6)[s];
                o.on = true;
                o.vel = vel ((V (6) > 0 ? V (6) : 100) * 0.9);
                o.prob = 100;
                o.ecart = 4;
                o.roll = 1;
                if (dessine (4, s))
                    L (4)[s] = Pas {};
            }
        }
    }

    // 0.16 (Zomban) : en psytrance le kick tombe sur tous les temps, et seulement la (pas ce qui est dessine)
    // 0.17 (Zomban) : la snare declenche Cosmogony ; un style ecrit seulement au clap (dub techno, dembow...)
    // la double sur les coups forts du clap, a peine en dessous, pour qu'elle ne disparaisse jamais.
    //==========================================================================
    // 0.29 (Zomban, 25/12) : metiers. Une piste qui ne joue pas sa propre voix (son choisi, pistes 13 a 16)
    // joue la voix du style qui a ce son (ou ce metier), sinon la partie de son metier, ecrite ici.

    void ecrireMetiers() noexcept
    {
        const int n = nbActives (ed);
        std::copy (L (0), L (0) + maxPas, copieK_);
        std::copy (L (2), L (2) + maxPas, copieS_);
        copieKS_ = true;
        for (int v = 0; v < n; ++v)
        {
            if (kit.place[v] == v)
                continue;
            Pas* lane = L (v);
            for (int s = 0; s < maxPas; ++s)
                lane[s] = Pas {};
            if (! verrou (v))
            {
                if (kit.place[v] >= 0)
                {
                    pv_ = kit.place[v];
                    piste (v);
                    pv_ = -1;
                }
                else
                    ecrireMetier (v);
            }
            fin (v);
        }
        copieKS_ = false;
    }

    /** Le metier joue seul (aucune voix du style n'a ce son ni ce metier). */
    void ecrireMetier (int v) noexcept
    {
        Pas* lane = L (v);
        const int len = lenV (v);
        const int64_t sd = sdPiste (v) + 4243 + (isB ? 911 : 0);
        const int I = intensite();
        const int sv = kit.sonV[v];
        const double vb = V (v) * (0.85 + 0.3 * e);
        const int contre = bt == 4 ? 2 : bt - 1; // la croche du contretemps (ternaire : la derniere croche du temps)
        const auto H = [&] (int s, int k) { return hash (sd, v, s, k); };
        const auto poser = [&] (int s, double vel, uint8_t prob = 100, uint8_t roll = 1) {
            if (s >= 0 && s < len && libre (v, s))
                lane[s] = note (vel * (0.94 + 0.12 * H (s, 7)), prob, 5, roll);
        };
        const int Nm = std::min (N, len);
        // 0.31 : la partie ecrite pour ce style, si elle existe (Ecritures.h)
        if (const auto* ec = ecritures::trouver (st.nom, st.famille, kit.metier[v], sv, I, hash (sdPiste (v), v, 57)))
        {
            const char* pat = (isB && ec->b != nullptr) ? ec->b : ec->a;
            for (int s = 0; s < len; ++s)
            {
                const char ch = pi (pat, s % N, N);
                if (ch == '.' || ! libre (v, s))
                    continue;
                Pas p = lireNote (ch, V (v), e);
                if (! p.on)
                    continue;
                p.vel = vel127 (p.vel * (0.94 + 0.12 * H (s, 7)));
                if (p.vel < 60 && d < 0.4 && H (s, 8) < 0.3)
                    continue; // peu de densite : les coups faibles tombent parfois
                lane[s] = p;
            }
            return;
        }
        switch (kit.metier[v])
        {
            case metiers::grain:
            {
                if (sv == metiers::tambourin)
                {
                    for (int s = 0; s < Nm; ++s)
                    {
                        if (s % bt == contre)
                            poser (s, vb);
                        else if (I >= 3 && Sh[s] && s % bt == 0)
                            poser (s, vb * 0.9);
                        else if (d > 0.6 && s % 2 == 1)
                            poser (s, vb * 0.4, 60);
                    }
                    break;
                }
                const int pas = (I >= 3 || d > 0.55 || bt != 4) ? 1 : 2;
                for (int s = 0; s < Nm; s += pas)
                {
                    const double f = s % bt == contre ? 1.0 : (s % bt == 0 ? 0.62 : 0.46);
                    poser (s, vb * f, (f < 0.5 && d < 0.5) ? 75 : 100);
                }
                break;
            }
            case metiers::timeline:
            {
                const int m = R.claveModele > 0 ? R.claveModele : roles::modeleDuStyle (st, R.graine);
                uint32_t mq = roles::masque (m, N, isB ? 1 : 0);
                if (mq == 0)
                    mq = roles::masque (4, N, 0); // tresillo
                if (sv == metiers::triangle)
                {
                    for (int s = 0; s < Nm; ++s)
                        if (s % bt == contre)
                            poser (s, vb * 0.7);
                        else if (I >= 4 && s % 2 == 1)
                            poser (s, vb * 0.4, 60);
                    break;
                }
                if (sv == metiers::woodblock)
                {
                    // la reponse a la clave : dans ses trous, une double croche apres ses coups
                    for (int s = 0; s < Nm && s < 32; ++s)
                        if ((mq >> s) & 1u)
                        {
                            const int t = s + 2;
                            if (t < Nm && ((mq >> t) & 1u) == 0 && H (s, 11) < 0.55 + 0.1 * I)
                                poser (t, vb * 0.85);
                        }
                    break;
                }
                bool premier = true;
                for (int s = 0; s < Nm && s < 32; ++s)
                    if ((mq >> s) & 1u)
                    {
                        poser (s, vb * (premier ? 1.08 : 0.95));
                        premier = false;
                    }
                break;
            }
            case metiers::peaux:
            {
                if (sv == metiers::conga && N == 16 && len >= 16)
                {
                    // tumbao : slaps sur 2 et 4, tons ouverts au bout de chaque moitie, talons-pointes en fantomes
                    static constexpr int pos[] = { 4, 7, 12, 14, 15 };
                    static constexpr double fv[] = { 1.0, 0.8, 0.6, 0.95, 0.9 };
                    for (int i = 0; i < 5; ++i)
                        if (I >= 2 || i != 1)
                            poser (pos[i], vb * fv[i]);
                    if (I >= 3)
                        for (int s : { 0, 2, 8, 10 })
                            poser (s, vb * 0.35, d < 0.4 ? 70 : 100);
                    break;
                }
                const bool grave = sv == metiers::tomBasse || sv == metiers::peau;
                static constexpr int kA[] = { 5, 5, 6, 7, 7 }, kM[] = { 3, 3, 5, 5, 6 }, kG[] = { 2, 2, 3, 3, 4 };
                const int k = std::max (1, (sv == metiers::tomAigu ? kA : (grave ? kG : kM))[I - 1] * N / 16);
                const int rot = entier (hash (sdPiste (v), v, 21) * N) + (isB ? 2 : 0);
                for (int s = 0; s < Nm; ++s)
                    if (euclide (k, N, rot, s) && ! (sv != metiers::tomAigu && Kh[s]))
                    {
                        const bool fort = s % bt == 0;
                        poser (s, vb * (fort ? 1.0 : 0.76), (! fort && d < 0.35) ? 70 : 100);
                    }
                break;
            }
            case metiers::ponctuation:
            {
                if (sv != metiers::glitch)
                    break; // crash, metal : le 1 de la phrase, l'apres-fill et le drop (caseJouee)
                const int nb = 1 + I / 2;
                for (int i = 0; i < nb; ++i)
                {
                    const int s = entier (H (i, 31) * Nm);
                    if (! Kh[s % N] && ! lane[s].on)
                        poser (s, vb * (0.6 + 0.4 * H (i, 32)), 85, static_cast<uint8_t> (H (i, 33) < 0.6 ? 3 : 2));
                }
                break;
            }
            case metiers::rimshot:
            {
                const bool croise = detail::famille (st, "Downtempo") || detail::famille (st, "Hip-hop") || std::strcmp (st.nom, "Reggae one drop") == 0;
                bool sh = false;
                for (int s = 0; s < Nm; ++s)
                    sh = sh || Sh[s];
                if (croise && sh)
                {
                    for (int s = 0; s < Nm; ++s)
                        if (Sh[s] && s % bt == 0)
                            poser (s, vb);
                    break;
                }
                // la reponse a la snare : sur le dernier quart de quelques temps, jamais sur elle
                int n = 0;
                const int maxi = 2 + I / 2;
                for (int s = bt - 1; s < Nm && n < maxi; s += bt)
                    if (! Sh[s] && H (s, 41) < 0.45 + 0.08 * I)
                    {
                        poser (s, vb * (0.8 + 0.2 * H (s, 42)));
                        ++n;
                    }
                if (n == 0 && Nm >= bt)
                    poser (Nm - 1, vb * 0.9); // au moins l'appel de la mesure suivante
                break;
            }
            case metiers::backbeat:
            {
                // un clap sans clap dans le style : pose sur les coups forts de la snare (2 et 4 sinon)
                bool sh = false;
                for (int s = 0; s < Nm; ++s)
                    if (Sh[s] && s % bt == 0)
                    {
                        poser (s, vb);
                        sh = true;
                    }
                if (! sh)
                    for (int s = bt; s < Nm; s += 2 * bt)
                        poser (s, vb);
                break;
            }
            default: // pouls, charley, ride ont toujours une voix (kick, hats, ride)
                break;
        }
    }

    void snareSousLeClap() noexcept
    {
        int ci = kit.clap;
        for (int v = 8; v < nbPistes && ci < 0; ++v)
            if (kit.son[v] != nullptr && std::strcmp (kit.son[v], "rim") == 0)
                ci = v; // pas de clap (organic house...) : le rim
        if (R.fillsPrototype || verrou (2))
            return;
        Pas* sn = L (2);
        for (int s = 0; s < lenV (2); ++s)
            if (sn[s].on)
                return; // la snare joue deja : rien a faire
        bool posee = false;
        if (ci >= 0 && ! verrou (ci))
        {
            const Pas* cl = L (ci);
            const int n = std::min (lenV (2), lenV (ci));
            for (int s = 0; s < n; ++s)
                if (cl[s].on && cl[s].vel >= 50 && libre (2, s))
                {
                    Pas x = cl[s];
                    x.vel = vel127 (cl[s].vel * 0.9);
                    x.ajout = false;
                    sn[s] = x;
                    posee = true;
                }
        }
        if (! posee) // ni clap ni rim : une snare douce sur les temps pairs
            for (int s = bt; s < lenV (2); s += 2 * bt)
                if (libre (2, s))
                    sn[s] = note (V (2) * 0.75);
    }

    // 0.17 (Zomban) : la hierarchie des roles. La clave (modele du style ou choisi, ou imposee par Cosmogony) est
    // jouee par sa piste ; la reponse s'ecarte de ses accents et repond juste apres ; l'accompagnement accentue avec
    // elle ; kick et snare appuient ses accents. Sans piste « clave », le kick la porte avec la snare (composite).
    uint32_t masqueClave() const noexcept
    {
        if ((R.claveExt[0] | R.claveExt[1]) != 0)
            return isB && R.claveExt[1] != 0 ? R.claveExt[1] : R.claveExt[0];
        const int m = R.claveModele > 0 ? R.claveModele : roles::modeleDuStyle (st, R.graine);
        return roles::masque (m, N, isB ? 1 : 0);
    }

    void appliquerRoles() noexcept
    {
        const double k = R.claveDose;
        if (R.fillsPrototype || k <= 0.0)
            return;
        const uint32_t M = masqueClave();
        if (M == 0)
            return;
        roles::Role ro[maxPistes];
        rolesDuKit (st, kit, R.role, ro);
        const auto acc = [&] (int s) { return ((M >> (s % N)) & 1u) != 0; };
        bool porteur = false;
        const int na = nbActives (ed); // 0.29 : les pistes 13 a 16 suivent aussi leur role
        for (int v = 0; v < na; ++v)
            porteur = porteur || ro[v] == roles::clave;
        for (int v = 0; v < na; ++v)
        {
            if (verrou (v))
                continue;
            Pas* l = L (v);
            const int n = lenV (v);
            switch (ro[v])
            {
                case roles::clave:
                    for (int s = 0; s < n; ++s)
                    {
                        if (! libre (v, s))
                            continue;
                        if (acc (s))
                        {
                            if (! l[s].on && hash (seed, v, s, 901) < 0.35 + 0.65 * k)
                                l[s] = note (V (v) * (0.95 + 0.1 * e));
                            else if (l[s].on)
                                l[s].vel = vel127 (std::max<double> (l[s].vel, V (v) * (0.9 + 0.15 * k)));
                        }
                        else if (l[s].on)
                        {
                            if (hash (seed, v, s, 902) < k)
                                l[s] = Pas {};
                            else
                                l[s].vel = vel127 (l[s].vel * (1.0 - 0.4 * k));
                        }
                    }
                    break;
                case roles::reponse:
                {
                    for (int s = 0; s < n; ++s)
                        if (libre (v, s) && l[s].on && acc (s) && hash (seed, v, s, 903) < 0.8 * k)
                            l[s] = Pas {};
                    for (int s = 0; s < n; ++s)
                    {
                        if (! acc (s))
                            continue;
                        const int r = acc (s + 2) ? s + 1 : s + 2; // juste apres l'accent, dans le trou
                        if (r < n && ! acc (r) && libre (v, r) && ! l[r].on && hash (seed, v, s, 904) < 0.5 * k)
                            l[r] = note (V (v) * (0.6 + 0.15 * e));
                    }
                    break;
                }
                case roles::accompagnement:
                    for (int s = 0; s < n; ++s)
                        if (libre (v, s) && l[s].on)
                            l[s].vel = vel127 (l[s].vel * (acc (s) ? 1.0 + 0.18 * k : 1.0 - 0.1 * k));
                    break;
                case roles::pouls:
                case roles::backbeat:
                    for (int s = 0; s < n; ++s)
                        if (libre (v, s) && l[s].on && acc (s))
                            l[s].vel = vel127 (l[s].vel * (1.0 + 0.12 * k));
                    if (v == 0 && ! porteur) // le kick seul (pas le ghost kick)
                    {
                        // composite : le kick prend les accents de la clave qui ne tombent ni sur la snare ni a cote
                        for (int s = 0; s < n; ++s)
                            if (acc (s) && ! l[s].on && libre (v, s) && ! on (2, s) && ! on (2, s + 1) && ! on (2, s - 1)
                                && hash (seed, v, s, 905) < 0.45 * k)
                                l[s] = note (V (v) * 0.9);
                    }
                    break;
                default:
                    break;
            }
        }
    }

    void kickSurLesTemps() noexcept
    {
        if (R.fillsPrototype || ! kickChaqueTemps (st) || verrou (0))
            return;
        for (int s = 0; s < lenV (0); ++s)
            if (libre (0, s))
            {
                if (s % bt != 0)
                    L (0)[s] = Pas {};
                else if (! L (0)[s].on)
                {
                    Pas x;
                    x.on = true;
                    x.vel = vel127 (kit.vel[0] > 0 ? kit.vel[0] : 112);
                    x.prob = 100;
                    x.ecart = 4;
                    x.roll = 1;
                    L (0)[s] = x;
                }
            }
    }

    /** Complexite et Asymetrie de la Drum Machine (Imprevu.h), sur le motif fini. Rien d'ecrit a la main ne bouge. */
    void tournure() noexcept
    {
        const auto cote = [] (double x, double depart) { return x < depart ? (x - depart) / depart : (x - depart) / (1.0 - depart); };
        const double cx = cote (borne (R.complexite, 0.0, 1.0), 0.4), as = cote (borne (1.0 - R.symetrie, 0.0, 1.0), 0.4);
        if (! R.leger || (std::abs (cx) < 1.0e-6 && std::abs (as) < 1.0e-6))
            return;
        using Z = imprevu::Sorte;
        imprevu::Demande q;
        q.nb = nbActives (ed);
        q.N = N;
        q.bt = bt;
        q.graine = seed;
        q.partie = isB ? 1 : 0;
        q.complexite = cx;
        q.asymetrie = as;
        q.tirer = [] (int64_t a, int64_t b, int64_t s, int64_t k) { return hash (a, b, s, k); };
        for (int v = 0; v < q.nb; ++v)
        {
            q.piste[v] = L (v);
            q.longueur[v] = lenV (v);
            const int w = kit.place[v];
            switch (kit.metier[v])
            {
                case metiers::pouls: q.sorte[v] = w == 1 || kit.sonV[v] == metiers::kickFantome ? Z::kick : (quatre || st.kickFixe) ? Z::fixe : Z::kick; break;
                case metiers::backbeat: q.sorte[v] = kit.sonV[v] == metiers::snareFantome ? Z::fantome : Z::snare; break;
                case metiers::charley: case metiers::nappe: case metiers::grain: q.sorte[v] = Z::hat; break;
                case metiers::peaux: case metiers::rimshot: q.sorte[v] = Z::percu; break;
                default: q.sorte[v] = Z::fixe; break; // claves et ponctuations
            }
            if (w >= 0 && w < nbPistes && st.timeline[w])
                q.sorte[v] = Z::fixe;
            for (int s = 0; s < q.longueur[v]; ++s)
            {
                const int def = ed == nullptr ? 0 : ed->def[q.partie][v][s];
                if (ed == nullptr || (! ed->verrou[v] && (def == 0 || (def == 1 && ed->sourceGrille != 0))))
                    q.libre[v] |= 1u << s;
            }
        }
        imprevu::Passe (q).appliquer();
    }

    // Mes regles (applyRules du prototype), apres le dialogue
    void mesRegles() noexcept
    {
        const uint32_t M = R.regles;
        if (M == 0)
            return;
        if (M & regles::basique)
        {
            // 0.16 : pattern basique, seulement kick, snare et charley
            for (int v = 0; v < nbPistes; ++v)
                if (! regles::pisteBasique (v))
                    for (int s = 0; s < lenV (v); ++s)
                        if (libre (v, s))
                            L (v)[s] = Pas {};
        }
        if (M & (regles::deuxMains | regles::pasKickPercus))
        {
            // 0.16 : deux mains comme un batteur, kick et percus jamais ensemble
            for (int s = 0; s < N; ++s)
            {
                bool jouent[nbPistes] {}, garde[nbPistes] {};
                uint8_t roll[nbPistes] {};
                for (int v = 0; v < nbPistes; ++v)
                {
                    jouent[v] = on (v, s);
                    garde[v] = ! libre (v, s);
                    roll[v] = jouent[v] ? L (v)[s].roll : 1;
                }
                bool apres[nbPistes];
                std::memcpy (apres, jouent, sizeof (apres));
                regles::filtrerPas (M, apres, roll, garde, nbPistes);
                for (int v = 0; v < nbPistes; ++v)
                    if (jouent[v] && ! apres[v])
                        L (v)[s] = Pas {};
            }
        }
        const auto ok = [&] (int v, int s) { return s < lenV (v) && libre (v, s); };
        const auto at = [&] (int v, int s) -> Pas* { return s < lenV (v) && on (v, s) ? &L (v)[s] : nullptr; };
        const auto hit = [&] (int v, int s) { const Pas* x = at (v, s); return x != nullptr && x->prob >= 50; };
        const auto del = [&] (int v, int s) { if (ok (v, s)) L (v)[s] = Pas {}; };
        const auto pose = [&] (int v, int s, int vel) {
            Pas x; x.on = true; x.vel = vel127 (vel); x.prob = 100; x.ecart = 4; x.roll = 1;
            L (v)[s] = x;
        };
        if ((M & regles::kick1) && at (0, 0) == nullptr && ok (0, 0))
            pose (0, 0, kit.vel[0] > 0 ? kit.vel[0] : 110);
        for (int s = 0; s < N; ++s)
        {
            if ((M & regles::pasKickSurCaisse) && hit (2, s))
                del (0, s);
            if ((M & regles::pasHatSurKick) && hit (0, s))
            {
                del (4, s);
                del (5, s);
            }
            if ((M & regles::pasGhostAvantCaisse) && hit (2, (s + 1) % N))
                del (3, s);
            if (M & regles::pasRollHats)
                for (int v : { 4, 5, 6, 7 })
                    if (Pas* x = at (v, s); x != nullptr && x->roll > 1 && ok (v, s))
                    {
                        x->roll = 1;
                        x->span = 1;
                        x->gl = 0;
                    }
        }
        if (M & regles::pasPercuSur1)
            for (int v = 8; v < 12; ++v)
                del (v, 0);
        if (M & regles::openHatFin)
        {
            const int s = N - std::max (1, bt >> 1);
            if (s >= 0 && ok (6, s))
            {
                pose (6, s, arrondi ((kit.vel[6] > 0 ? kit.vel[6] : 100) * 0.85));
                del (4, s);
                del (5, s);
            }
        }
    }

    // dialogue entre les pistes : la caisse respire, appel-reponse des charleys, percus apres le kick
    void dialogue() noexcept
    {
        const double D = R.dialogue;
        if (D <= 0)
            return;
        const auto ok = [&] (int v, int s) { return s < lenV (v) && ! st.timeline[v] && libre (v, s); };
        const auto at = [&] (int v, int s) -> Pas* { return on (v, s) ? &L (v)[s] : nullptr; };
        const auto hit = [&] (int v, int s) { const Pas* x = at (v, s); return x != nullptr && x->prob >= 90; };
        const int64_t ab = isB ? 2 : 1;
        // le prototype tire le dialogue sur S.seed (la graine du pattern), meme quand gen() recoit une autre graine (evolution)
        const int64_t seed = R.graineDialogue != 0 ? static_cast<int64_t> (R.graineDialogue) : this->seed;
        for (int s = 0; s < N; ++s)
        {
            if (hit (2, s))
            {
                if (Pas* x = at (4, s); x != nullptr && ok (4, s))
                    x->vel = static_cast<uint8_t> (std::max (20, arrondi (x->vel * (1 - 0.3 * D))));
                if (at (5, s) != nullptr && ok (5, s) && hash (seed, ab, 5, s, 71) < D * 0.7)
                    L (5)[s] = Pas {};
            }
            if (at (4, s) != nullptr && at (5, s) != nullptr && ok (5, s) && hash (seed, ab, 5, s, 72) < D * 0.6)
                L (5)[s] = Pas {};
            if (hit (0, s))
                for (int v = 8; v < 12; ++v)
                {
                    Pas* x = at (v, s);
                    if (x == nullptr || ! ok (v, s) || hash (seed, ab, v, s, 73) >= D * 0.6)
                        continue;
                    for (int k = 1; k <= 3; ++k)
                    {
                        const int t = s + k;
                        if (t < lenV (v) && at (v, t) == nullptr && ! hit (0, t) && ok (v, t))
                        {
                            L (v)[t] = *x;
                            L (v)[t].vel = vel127 (x->vel * 0.9);
                            L (v)[s] = Pas {};
                            break;
                        }
                    }
                }
            if (at (1, s) != nullptr && at (3, s) != nullptr && ok (3, s) && hash (seed, ab, 3, s, 74) < D * 0.5)
                L (3)[s] = Pas {};
        }
    }
};

/** Formes ABAB et AAAB : la premiere moitie de B reprend A (B = une reponse, pas un autre morceau). */
inline int longueurPiste (const Reglages& r, int v) noexcept
{
    const int N = (r.pas >= 2 && r.pas <= maxPas) ? r.pas : 16;
    return (r.longueur[v] >= 2 && r.longueur[v] <= maxPas) ? r.longueur[v] : N;
}

inline void fusionForme (const Reglages& r, int forme, const Motif& a, Motif& b, const Editions* ed = nullptr) noexcept
{
    if (forme != 1 && forme != 2)
        return;
    for (int v = 0; v < nbPistes; ++v)
    {
        if (ed != nullptr && ed->verrou[v])
            continue;
        for (int s = 0; s < (longueurPiste (r, v) >> 1); ++s)
            if (ed == nullptr || ed->def[1][v][s] == 0)
                b.pistes[v].pas[s] = a.pistes[v].pas[s];
    }
}

/** Genere les deux parties d'un pattern. */
/** gen() du prototype : la partie, puis chaque groupe qui a son propre style (G1) prend ses pistes de ce style. */
inline void genererPartie (const Reglages& r, bool isB, const Editions* ed, Motif& out) noexcept
{
    Generateur (r, isB, ed).generer (out);
    static constexpr int groupes[3][2] = { { 0, 4 }, { 4, 8 }, { 8, 12 } };
    for (int g = 0; g < 3; ++g)
    {
        const int k = r.styleGroupe[g];
        if (k < 0 || k == r.style)
            continue;
        Reglages rk = r;
        rk.style = k;
        rk.stylePrincipal = r.style;
        Motif o;
        Generateur (rk, isB, ed).generer (o);
        for (int v = groupes[g][0]; v < groupes[g][1]; ++v)
            out.pistes[v] = o.pistes[v];
    }
    // pistes ajoutees : seulement ce qui est ecrit a la main (ou fige par le verrou)
    if (ed != nullptr)
    {
        const int ab = isB ? 1 : 0;
        for (int v = nbPistes; v < nbActives (ed); ++v)
        {
            const int len = longueurPiste (r, v);
            for (int s = 0; s < len; ++s)
            {
                if (ed->verrou[v])
                    out.pistes[v].pas[s] = ed->fige[ab][v][s];
                if (ed->def[ab][v][s] != 0)
                    out.pistes[v].pas[s] = ed->pas[ab][v][s];
            }
        }
    }
}

inline void generer (const Reglages& r, Motif& a, Motif& b, const Editions* ed = nullptr) noexcept
{
    genererPartie (r, false, ed, a);
    genererPartie (r, true, ed, b);
    fusionForme (r, r.forme, a, b, ed);
}

/** Une partie (A ou B) pour chaque mesure du cycle de 4. */
inline char partieDe (int forme, int mesureDuCycle) noexcept
{
    return formeTexte (forme)[((mesureDuCycle % 4) + 4) % 4];
}

//==============================================================================
// Lecture : la case jouee a la mesure `bar`, pas `s`, avec les calques variation et fill.

struct Calques
{
    bool variation[4] { false, false, true, false }; // mesures du cycle avec variation
    bool fill[4] { false, false, false, true };      // mesures du cycle avec un fill en fin
    int longueurFill = 4;                            // pas : 4 = 1 temps, 8 = une demi-mesure, 16 = la mesure
    int arc = 0;                                     // 0, 8 ou 16 mesures
    int arcForme = 0;                                // 0 montee, 1 montee sur la 2e moitie, 2 vague, 3 montee puis chute
    double arcProfondeur = 0.2;                    // deplacement du point Densite / Energie (+ et -)
    int modeFill = 0;                                // 0 auto, 1 type qui tourne, 2.. type fixe (NOMS_FILL[modeFill - 2])
    bool fillVerrou = false;                         // garder un break (graine + type)
    int64_t fillSd = 0;
    int fillTy = 0;
    bool varChangent = true;                         // les variations changent a chaque cycle
    int varVerrou = -1;                              // cycle garde (-1 = aucun)
    bool fillsFixes = false;                         // 0.12 (Vie basse) : chaque fill rejoue le meme break d'un cycle a l'autre
    // 0.16 (Zomban) : dosage des types de fill et de variation, 1 = tel quel (0 a 2)
    double doseFill[9] { 1, 1, 1, 1, 1, 1, 1, 1, 1 };
    double doseVar[4] { 1, 1, 1, 1 }; // ajouts, trou d'un temps, rolls / retraits, hauteur
    // 0.22 (Zomban) : structure dessinee au crayon (onglet Structure). Quand main est vrai et l'arc actif,
    // l'arc suit arcMain (-100..100) et les fills tombent la ou fillMain les pose (type t + 1), plus de fill automatique.
    bool main = false;
    int8_t arcMain[32] {};
    uint8_t fillMain[32] {};
    uint32_t aLaMain[2][maxPistes] {}; // Drum Machine : les pas dessines (Editions::def == 2), un bit chacun ; aucune variation n'y touche
    bool fillsDoses() const noexcept
    {
        for (double d : doseFill)
            if (d != 1.0)
                return true;
        return false;
    }
};

/** arcAt du prototype : -1..1 selon la mesure dans l'arc. */
inline double arcA (const Calques& cq, int bar) noexcept
{
    if (cq.arc <= 1)
        return 0.0;
    if (cq.main)
        return std::clamp (cq.arcMain[((bar % cq.arc) + cq.arc) % cq.arc % 32] / 100.0, -1.0, 1.0);
    const double p = (bar % cq.arc) / double (cq.arc - 1);
    switch (cq.arcForme)
    {
        case 1: return p < 0.5 ? -0.5 : -0.5 + 1.4 * (p - 0.5) / 0.5;
        case 2: return -0.8 * std::cos (2.0 * 3.141592653589793 * p);
        case 3: return p < 0.75 ? -0.6 + 1.6 * p / 0.75 : -0.9;
        default: return -0.8 + 1.6 * p;
    }
}

/** arcQ du prototype : deplacement du point Densite / Energie pour cette mesure, par pas de 5 %. */
inline double arcQ (const Calques& cq, int bar) noexcept
{
    return cq.arc ? std::floor (arcA (cq, bar) * cq.arcProfondeur * 20.0 + 0.5) / 20.0 : 0.0; // Math.round du prototype
}

/** Motifs A et B deplaces par l'arc (ARCC du prototype), calcules a la demande, sans allocation. */
struct CacheArc
{
    static constexpr int nb = 21; // q de -0.5 a +0.5 par pas de 0.05
    Motif a[nb], b[nb];
    bool pret[nb] {};
    void vider() noexcept
    {
        for (auto& p : pret)
            p = false;
    }
    /** Renvoie la paire (A, B) pour le deplacement q ; base = motifs sans arc. */
    void motifs (const Reglages& r, const Editions* ed, double q, const Motif& baseA, const Motif& baseB, const Motif*& outA, const Motif*& outB) noexcept
    {
        const int k = static_cast<int> (std::lround (q * 20.0));
        if (k == 0 || k < -10 || k > 10)
        {
            outA = &baseA;
            outB = &baseB;
            return;
        }
        const int i = k + 10;
        if (! pret[i])
        {
            Reglages rq = r;
            rq.densite = borne (r.densite + q, 0.0, 1.0);
            rq.energie = borne (r.energie + q, 0.0, 1.0);
            generer (rq, a[i], b[i], ed);
            pret[i] = true;
        }
        outA = &a[i];
        outB = &b[i];
    }
};

/** 0.22 : la mesure bar finit-elle par un fill ? Structure dessinee (arc actif) : fillMain ; sinon les cases Fill du cycle. */
inline bool fillA (const Calques& cq, int bar) noexcept
{
    if (cq.main && cq.arc > 0)
        return cq.fillMain[((bar % cq.arc) + cq.arc) % cq.arc % 32] != 0;
    return cq.fill[((bar % 4) + 4) % 4];
}

enum class Origine : uint8_t { base, variation, fill };

struct Case
{
    Pas x;
    Origine origine = Origine::base;
};

inline constexpr int nbTypesFill = 9;
inline constexpr const char* NOMS_FILL[nbTypesFill] = { "caisse", "toms", "hats", "coupure", "percus", "unisson", "silence", "break", "batteur" };
inline constexpr int ENERGIE_FILL[nbTypesFill] = { 5, 6, 3, 1, 4, 7, 0, 2, 8 }; // FE du prototype ; batteur (0.13, Patafill) le plus fort

inline int indexFill (const char* t) noexcept
{
    for (int i = 0; i < nbTypesFill; ++i)
        if (std::strcmp (NOMS_FILL[i], t) == 0)
            return i;
    return 0;
}

/** Graine du fill joue a cette mesure : chaque fill est un nouveau break. */
inline int64_t graineFill (const Reglages& r, int bar) noexcept { return entier (hash (static_cast<int64_t> (r.graine), bar, 820) * 1e9); }

/** fillTypeRaw du prototype : auto, type qui tourne (aller-retour du plus calme au plus fort) ou type fixe. */
inline int typeFill (const Reglages& r, const Kit& kit, const Calques& cq, int bar, int64_t sd) noexcept
{
    const auto& F = detail::chercher (detail::FTY, styleDuRang (r.style));
    int T0[16];
    int n0 = 0;
    for (int i = 0; i < F.nb && n0 < 16; ++i)
    {
        const int t = indexFill (F.liste[i]);
        if (r.fillsPrototype && t == 8)
            continue;
        if (t != 1 || kit.toms)
            T0[n0++] = t;
    }
    int ty = 0;
    if (cq.modeFill >= 2)
        ty = std::clamp (cq.modeFill - 2, 0, nbTypesFill - 1);
    else if (cq.modeFill == 1)
    {
        int T[nbTypesFill];
        int L = 0;
        if (n0 == 0)
            T[L++] = 0;
        for (int i = 0; i < n0; ++i)
        {
            bool deja = false;
            for (int k = 0; k < L; ++k)
                deja = deja || T[k] == T0[i];
            if (! deja)
                T[L++] = T0[i];
        }
        for (int i = 1; i < L; ++i) // tri par energie (types tous differents : ordre unique)
            for (int k = i; k > 0 && ENERGIE_FILL[T[k]] < ENERGIE_FILL[T[k - 1]]; --k)
                std::swap (T[k], T[k - 1]);
        int nb = 0, pos = -1;
        for (int k = 0; k < 4; ++k)
            if (cq.fill[k])
            {
                if (k == ((bar % 4) + 4) % 4)
                    pos = nb;
                ++nb;
            }
        const int64_t j = static_cast<int64_t> (bar / 4) * std::max (1, nb) + std::max (0, pos);
        const int64_t o = entier (hash (static_cast<int64_t> (r.graine), 805) * L);
        const int64_t q = L > 1 ? (j + o) % (2 * L - 2) : 0;
        ty = T[q < L ? q : 2 * L - 2 - q];
    }
    else if (cq.fillsDoses())
    {
        // 0.16 : dosage. Chaque type du style pese sa dose (0 a 200 %) ; au-dessus de 100 %, un type absent du style
        // entre avec le surplus. Tout a 100 % : le tirage du prototype (plus bas).
        double P[nbTypesFill] {};
        for (int i = 0; i < n0; ++i)
            P[T0[i]] += cq.doseFill[T0[i]];
        for (int t = 0; t < nbTypesFill; ++t)
            if (P[t] == 0.0 && cq.doseFill[t] > 1.0 && (t != 1 || kit.toms) && ! (r.fillsPrototype && t == 8))
                P[t] = cq.doseFill[t] - 1.0;
        double tot = 0.0;
        for (double x : P)
            tot += x;
        if (tot <= 0.0)
            ty = n0 > 0 ? T0[entier (hash (sd, 801) * n0)] : 0;
        else
        {
            double h = hash (sd, 801) * tot;
            ty = 0;
            for (int t = 0; t < nbTypesFill; ++t)
                if (P[t] > 0.0)
                {
                    ty = t;
                    if (h < P[t])
                        break;
                    h -= P[t];
                }
        }
    }
    else
        ty = n0 > 0 ? T0[entier (hash (sd, 801) * n0)] : 0;
    if (ty == 1 && ! kit.toms)
        ty = 0;
    return ty;
}

/** fd du prototype : le break joue a cette mesure (ou celui qui est verrouille). */
struct DescFill
{
    int64_t sd;
    int ty;
};
inline DescFill descFill (const Reglages& r, const Kit& kit, const Calques& cq, int bar) noexcept
{
    if (cq.fillVerrou)
        return { cq.fillSd, cq.fillTy };
    if (cq.main && cq.arc > 0)
        if (const int t = cq.fillMain[((bar % cq.arc) + cq.arc) % cq.arc % 32]; t > 0) // 0.22 : type pose a la main
            return { graineFill (r, cq.fillsFixes ? bar % cq.arc : bar), std::min (t - 1, nbTypesFill - 1) };
    const int b = cq.fillsFixes ? ((bar % 4) + 4) % 4 : bar;
    const int64_t sd = graineFill (r, b);
    return { sd, typeFill (r, kit, cq, b, sd) };
}

} // namespace dds
#include "Batteur.h"
namespace dds
{
namespace detail
{
/** fillX du prototype. Retour : 0 = ne touche pas, 1 = remplace par `out` (vide = silence). */
inline int fillX (const Reglages& r, const Kit& kit, const DescFill& D, int v, int s, double fr, int FL, const Pas& x, Pas& out) noexcept
{
    const int N = (r.pas >= 2 && r.pas <= maxPas) ? r.pas : 16, bt = pasParTemps (N);
    const int64_t sd = D.sd;
    const char* ty = NOMS_FILL[D.ty];
    const auto R = [&] (int k) { return hash (sd, k); };
    const int t = s - (N - FL);
    const bool last = s >= N - bt;
    const bool isClap = v >= 8 && v < 12 && std::strcmp (kit.son[v], "clap") == 0;
    const bool crash = std::strcmp (kit.son[v], "crash") == 0;
    const double e = r.energie;
    const auto mk = [] (double vel, int roll = 1) { return note (vel, 100, 5, static_cast<uint8_t> (roll)); };
    const auto is = [&] (const char* m) { return std::strcmp (ty, m) == 0; };
    out = Pas {};
    if (is ("batteur"))
        return batteur::jouer (r, kit, sd, v, s, N, FL, fr, x, out);
    if (is ("caisse"))
    {
        if (v == 2)
        {
            const int vr = entier (R (1) * 4), step = vr == 1 ? 2 : (FL >= 2 * bt && fr < 0.5 ? 2 : 1);
            if (t % step != 0)
                return 1;
            if (vr == 3 && t > 0 && R (10 + t) < 0.22)
                return 1;
            const double acc = vr == 2 ? ((t % 8 == 0 || t % 8 == 3 || t % 8 == 6) ? 1 : 0.55) : 1;
            out = mk ((55 + 60 * fr * (0.8 + 0.4 * e)) * acc, fr > 0.78 && R (2) < 0.7 ? 2 : (vr == 1 && fr > 0.6 ? 3 : 1));
            return 1;
        }
        if (isClap)
        {
            if (fr > 0.5 && t % 2 == 0)
                out = mk (70 + 40 * fr);
            else
                out = x;
            return 1;
        }
        if (v == 3 || v == 1)
            return 1;
        if (v == 4 || v == 5)
        {
            if (x.on && fr <= 0.6)
                out = x;
            return 1;
        }
        return 0;
    }
    if (is ("toms"))
    {
        const bool th = std::strcmp (kit.son[v], "tomh") == 0, tl = std::strcmp (kit.son[v], "toml") == 0;
        if (v == 2)
        {
            if (t < 2 || (FL <= bt && t == 0))
                out = mk (95);
            return 1;
        }
        if (th || tl)
        {
            const int o = entier (R (3) * 3);
            const bool hi = o == 0 ? fr < 0.5 : (o == 1 ? fr >= 0.5 : t % 2 == 0);
            if ((t < 2 && FL > bt) || th != hi)
                return 1;
            out = mk ((s % bt == 0 ? 100 : 78) + 20 * fr);
            return 1;
        }
        if (v == 0)
        {
            if (s % bt == 0 && R (4) < 0.75)
                out = mk (100);
            return 1;
        }
        if ((v >= 3 && v <= 7) || v == 1)
            return 1;
        return 0;
    }
    if (is ("hats"))
    {
        if (v == 4)
        {
            static constexpr int SQ[4][4] = { { 2, 3, 4, 6 }, { 3, 3, 6, 6 }, { 2, 2, 4, 4 }, { 4, 3, 2, 6 } };
            const int RR = SQ[entier (R (5) * 4)][std::min (3, entier (fr * 4))];
            if (t % (fr > 0.5 ? 1 : 2) == 0)
                out = mk (60 + 45 * fr, RR);
            return 1;
        }
        if (v == 6 && s == N - 1 && R (6) < 0.4)
        {
            out = mk (95);
            return 1;
        }
        if (v == 0)
        {
            if (! last)
                out = x;
            return 1;
        }
        if (v == 5 || v == 6)
            return 1;
        if (v == 2)
        {
            out = s == N - 1 ? mk (96) : x;
            return 1;
        }
        return 0;
    }
    if (is ("coupure"))
    {
        if (! last)
            return 0;
        if (v == 4)
        {
            out = x;
            return 1;
        }
        if (v == 2 && s == N - 1 && hash (static_cast<int64_t> (r.graine), sd, 803) < 0.5)
            out = mk (70, 2);
        return 1;
    }
    if (is ("percus"))
    {
        if (v >= 8 && v < 12 && ! isClap && ! crash)
        {
            int k[4], nk = 0;
            for (int q = 8; q < 12; ++q)
                if (std::strcmp (kit.son[q], "clap") != 0 && std::strcmp (kit.son[q], "crash") != 0)
                    k[nk++] = q;
            const int who = k[(t + entier (hash (static_cast<int64_t> (r.graine), sd, 804) * nk)) % nk];
            if (who == v)
                out = mk (70 + 45 * fr, fr > 0.85 ? 2 : 1);
            return 1;
        }
        if (v == 4 || v == 5)
            return 1;
        return 0;
    }
    if (is ("silence"))
    {
        const int sm = entier (R (9) * 3);
        if (v == 0)
        {
            if (sm == 2 && s == N - 2)
                out = mk (100);
            return 1;
        }
        if (v == 2)
        {
            if (s == N - 1 || (sm == 1 && s == N - 2))
                out = mk (sm == 1 && s == N - 2 ? 70 : 92);
            return 1;
        }
        return 1;
    }
    if (is ("break"))
    {
        const bool h = R (7) < 0.5 ? t % bt == 0 : (t % 8 == 0 || t % 8 == 3 || t % 8 == 6);
        if ((v == 0 || v == 2 || crash) && h)
            out = mk (108);
        return 1;
    }
    if (is ("unisson"))
    {
        const int um = entier (R (8) * 3);
        const bool on = um == 0 ? t % 2 == 0 : (um == 1 ? (t % 8 == 0 || t % 8 == 3 || t % 8 == 6) : (t % 4 == 0 || t % 4 == 3));
        if (v == 0 || v == 2 || crash)
        {
            if (on)
                out = mk (105 + 15 * fr);
            return 1;
        }
        if ((v >= 3 && v <= 7) || v == 1)
            return 1;
        out = x;
        return 1;
    }
    return 0;
}
} // namespace detail

/** 0.29 (metiers) : une piste sans voix du style (son choisi sans equivalent, pistes 13 a 16).
    Crash et metal : le 1 de la phrase (de chaque cycle a intensite haute) et le 1 apres un fill.
    Fills : les toms et les peaux jouent les fills toms et percus ; tout se tait dans coupure, silence et break. */
inline Case caseMetier (const Reglages& r, const Kit& kit, const Calques& cq, int bar, int s, int v, bool fills, bool fOn, double fr,
                        int FL, const DescFill& D, Case out) noexcept
{
    const int N = (r.pas >= 2 && r.pas <= maxPas) ? r.pas : 16, bt = pasParTemps (N);
    const int I = r.intensite < 1 ? 1 : (r.intensite > 5 ? 5 : r.intensite);
    const int sv = kit.sonV[v];
    const bool eclat = kit.metier[v] == metiers::ponctuation && sv != metiers::glitch;
    if (eclat && s == 0 && ! out.x.on)
    {
        const int phrase = cq.arc > 0 ? cq.arc : 8;
        const bool apresFill = fills && bar > 0 && fillA (cq, bar - 1);
        const bool metal = sv == metiers::metal;
        const bool debut = bar % phrase == 0 ? I >= 2 : (bar % 4 == 0 && I >= (metal ? 5 : 4));
        if ((apresFill && (! metal || I >= 3)) || debut)
        {
            out.x = note (kit.vel[v] * (0.9 + 0.1 * r.energie), 100, 4);
            out.origine = Origine::fill;
        }
        return out;
    }
    if (! fOn || eclat)
        return out;
    const char* ty = NOMS_FILL[D.ty];
    const auto is = [&] (const char* m) { return std::strcmp (ty, m) == 0; };
    const int t = s - (N - FL);
    if (is ("coupure") || is ("silence") || is ("break"))
    {
        if (out.x.on)
        {
            out.x = Pas {};
            out.origine = Origine::fill;
        }
        return out;
    }
    const bool tomV = sv == metiers::tomAigu || sv == metiers::tom || sv == metiers::tomBasse || sv == metiers::peau;
    if ((is ("toms") || is ("batteur") || is ("unisson")) && tomV)
    {
        // les toms descendent : l'aigu au debut du fill, le grave a la fin
        const double place = sv == metiers::tomAigu ? 0.0 : (sv == metiers::tom ? 0.34 : 0.67);
        const bool joue = fr >= place && fr < place + 0.4 && (t % 2 == 0 || FL <= bt);
        out.x = joue ? note ((s % bt == 0 ? 100 : 80) + 18 * fr, 100, 5) : Pas {};
        out.origine = Origine::fill;
        return out;
    }
    if (is ("percus") && kit.metier[v] != metiers::backbeat)
    {
        const bool joue = (t + entier (hash (D.sd, v, 804) * 3)) % 3 == 0;
        out.x = joue ? note (70 + 45 * fr, 100, 5, fr > 0.85 ? 2 : 1) : Pas {};
        out.origine = Origine::fill;
        return out;
    }
    return out;
}

/** cellAt du prototype. */
inline Case caseBrute (const Reglages& r, const Kit& kit, const Calques& cq, const Motif& a, const Motif& b, int bar, int s, int v,
                       bool variations = true, bool fills = true) noexcept
{
    const int N = (r.pas >= 2 && r.pas <= maxPas) ? r.pas : 16, bt = pasParTemps (N);
    const int bc = ((bar % 4) + 4) % 4;
    const Motif& G = partieDe (r.forme, bc) == 'B' ? b : a;
    // polymetrie : la piste tourne sur sa propre longueur (i = n % len du prototype)
    const int lenP = longueurPiste (r, v);
    const int64_t n = static_cast<int64_t> (bar) * N + s;
    const Pas b0 = G.pistes[v].pas[n % lenP];
    Case out { b0, Origine::base };
    // 0.29 (metiers) : la voix du style que joue la piste decide de ses fills et variations ; sans voix, le metier
    const int w = kit.place[v];
    if (w >= 0 && (r.regles & regles::basique) != 0 && ! regles::pisteBasique (w))
        return out; // 0.16 : pattern basique, ni fill ni variation sur les autres pistes
    // fin d'arc : fill deux fois plus long (et sur 2 mesures quand le fill fait deja la mesure)
    const int FL0 = cq.longueurFill == 16 ? N : (cq.longueurFill == 8 ? N / 2 : bt);  // mesure, demi-mesure (N >> 1), un temps
    const bool ae = ! cq.main && cq.arc > 0 && bar % cq.arc == cq.arc - 1; // 0.22 : structure dessinee, pas de fill de fin d'arc
    const bool ap = ! cq.main && cq.arc > 0 && FL0 == N && bar % cq.arc == cq.arc - 2;
    const int FL = ae ? std::min (N, FL0 * 2) : (ap ? N : FL0);
    const int f0 = N - FL;
    const double fr = ap ? 0.5 * s / N : ((ae && FL0 == N) ? 0.5 + 0.5 * s / N : (s - f0) / double (FL));
    const bool fOn = fills && s >= f0 && (fillA (cq, bar) || ae || ap);
    const bool vOn = variations && cq.variation[bc];
    if (w < 0)
    {
        if ((r.regles & regles::basique) != 0)
            return out;
        return caseMetier (r, kit, cq, bar, s, v, fills, fOn, fr, FL, fOn ? descFill (r, kit, cq, ap ? bar + 1 : bar) : DescFill {}, out);
    }
    if (fOn)
    {
        Pas fx;
        if (detail::fillX (r, kit, descFill (r, kit, cq, ap ? bar + 1 : bar), w, s, fr, FL, out.x, fx) != 0)
        {
            const bool change = fx.on != out.x.on || (fx.on && (fx.vel != out.x.vel || fx.roll != out.x.roll));
            out.x = fx;
            if (change)
                out.origine = Origine::fill;
        }
    }
    const auto& st = styleDuRang (r.style);
    // apres un fill : crash, ou open hat sur le 1 dans les styles a kick 4 temps
    if (fills && s == 0 && bar > 0 && fillA (cq, bar - 1) && ! out.x.on)
    {
        // 0.35 (Zomban) : pas a chaque fois ; plus souvent quand l'energie est haute
        const bool tombe = r.fillsPrototype || hash (descFill (r, kit, cq, bar - 1).sd, 1602) < 0.45 + 0.5 * borne (r.energie, 0.0, 1.0);
        if (tombe && (std::strcmp (kit.son[v], "crash") == 0 || (! kit.toms && w == 6 && v == 6 && (st.quatre || grooveDroit (r, st)))))
        {
            out.x = note (std::strcmp (kit.son[v], "crash") == 0 ? 105 : 100);
            out.origine = Origine::fill;
        }
    }
    // 4 fois sur 10, le fill ecrit du style (cale sur la fin de la mesure) prend la place des regles
    if (fOn && st.fill[w] != nullptr && hash (descFill (r, kit, cq, bar).sd, 821) < 0.4)
    {
        const char* f = st.fill[w];
        const int i = static_cast<int> (std::strlen (f)) - (N - s);
        if (i >= 0 && N - s <= FL)
        {
            const Pas avant = out.x;
            out.x = lireNote (f[i], kit.vel[v], r.energie);
            if (out.x.on && w == 3)
                out.x.ajout = true;
            if (out.x.on != avant.on || out.x.vel != avant.vel)
                out.origine = Origine::fill;
        }
    }
    // 0.17 : la piste qui porte la clave ne varie pas (elle tient la phrase), les autres varient autour
    bool porteClave = false;
    if (vOn && r.claveDose >= 0.3 && ! r.fillsPrototype && w >= 8)
    {
        roles::Role ro[maxPistes];
        rolesDuKit (st, kit, r.role, ro);
        porteClave = ro[v] == roles::clave;
    }
    if (vOn && w >= 4 && w < 12 && ! porteClave)
    {
        const int64_t VS = ! cq.varChangent ? static_cast<int64_t> (r.graine)
                                            : static_cast<int64_t> (r.graine) * 7919 + static_cast<int64_t> (cq.varVerrou >= 0 ? cq.varVerrou : bar / 4) * 131 + 17;
        const double vari = r.variation;
        const auto& lane = G.pistes[v].pas;
        bool laneVide = true;
        for (int q = 0; q < lenP; ++q)
            laneVide = laneVide && ! lane[q].on;
        const bool crash = std::strcmp (kit.son[v], "crash") == 0, clap = std::strcmp (kit.son[v], "clap") == 0;
        if (! out.x.on && ! laneVide && ! crash && hash (VS, bc, v, s, 55) < vari * (w < 8 ? 0.3 : 0.2) * cq.doseVar[0])
        {
            const int roll = hash (VS, bc, v, s, 56) < 0.35 ? (hash (VS, bc, v, s, 58) < 0.5 ? 2 : 3) : 1;
            out.x = note (kit.vel[v] * (0.45 + 0.3 * hash (VS, bc, v, s, 57)), 100, 8, static_cast<uint8_t> (roll));
            out.x.ajout = true;
            out.origine = Origine::variation;
        }
        if (out.x.on && hash (VS, bc, 808) < vari * 1.6 * cq.doseVar[1])
        {
            const int gb = entier (hash (VS, bc, 809) * (N / double (bt)));
            if (s / bt == gb && ! clap && (w < 8 || hash (VS, bc, v, 810) < 0.7))
            {
                out.x = Pas {};
                out.origine = Origine::variation;
            }
        }
        if (out.x.on && ! out.x.ajout && hash (VS, bc, v, s, 61) < vari * 0.22 * cq.doseVar[2])
        {
            const double h = hash (VS, bc, v, s, 62);
            if (h < 0.45)
                out.x = Pas {};
            else
            {
                out.x.roll = h < 0.8 ? 2 : 3;
                out.x.vel = vel127 (out.x.vel * 0.8);
            }
            out.origine = Origine::variation;
        }
        // variation de hauteur : percus deja melodiques ou rolls de hats (glisse), dans la gamme
        const char* sn = kit.son[v];
        const bool exclu = sn != nullptr && (std::strcmp (sn, "clap") == 0 || std::strcmp (sn, "crash") == 0 || std::strcmp (sn, "shk") == 0);
        if (out.x.on && ! exclu && ((w >= 8 && out.x.aPt) || (w < 8 && out.x.roll > 1)) && hash (VS, bc, v, s, 64) < vari * 0.45 * cq.doseVar[3])
        {
            const double h = hash (VS, bc, v, s, 65);
            static constexpr int glisses[] = { 3, 5, 7 }, P[] = { -5, -3, -2, 2, 3, 5, 7 };
            if (w < 8)
                out.x.gl = static_cast<int8_t> ((h < 0.5 ? -1 : 1) * glisses[entier (h * 6) % 3]);
            else
                out.x.pt = static_cast<int8_t> (out.x.pt + P[entier (h * 7)]);
            out.origine = Origine::variation;
        }
    }
    if (v == 0 && w == 0 && ! r.fillsPrototype && kickChaqueTemps (st))
        out = { b0, Origine::base }; // 0.16 : psytrance, le kick ne bouge pas dans les fills
    if (! out.x.on && ! b0.on)
        out.origine = Origine::base; // rien avant, rien apres : pas un calque (k == '' du prototype)
    return out;
}

/** 28/12 (Zomban) : les styles ou une crash a sa place. */
inline bool styleACrash (const donnees::Style& st) noexcept
{
    if (std::strcmp (st.famille, "Rock / Métal") == 0)
        return true;
    for (const char* n : { "Drum & bass", "Jungle", "Breakbeat", "Industrial" })
        if (std::strcmp (st.nom, n) == 0)
            return true;
    return false;
}

/** La grille, la lecture et l'export montrent la meme chose. Reglage leger : une crash generee ne tombe qu'au debut d'une
    phrase de 16 mesures, pas a chaque fois, et seulement dans les styles qui en vivent. Un pas ecrit a la main reste. */
inline Case caseJouee (const Reglages& r, const Kit& kit, const Calques& cq, const Motif& a, const Motif& b, int bar, int s, int v,
                       bool variations = true, bool fills = true) noexcept
{
    {
        const int ab = partieDe (r.forme, bar) == 'B' ? 1 : 0;
        const int pas = static_cast<int> ((static_cast<int64_t> (bar) * r.pas + s) % longueurPiste (r, v));
        if ((cq.aLaMain[ab][v] >> pas & 1u) != 0)
            variations = false;
    }
    auto out = caseBrute (r, kit, cq, a, b, bar, s, v, variations, fills);
    if (! r.leger || ! out.x.on || out.origine == Origine::base)
        return out;
    if ((kit.son[v] == nullptr || std::strcmp (kit.son[v], "crash") != 0) && kit.sonV[v] != metiers::crash)
        return out;
    if (s == 0 && bar > 0 && bar % 16 == 0 && styleACrash (styleDuRang (r.style))
        && hash (static_cast<int64_t> (r.graine), bar, 1604) < 0.35 + 0.5 * borne (r.energie, 0.0, 1.0))
        return out;
    const int lenP = longueurPiste (r, v);
    const auto& G = partieDe (r.forme, ((bar % 4) + 4) % 4) == 'B' ? b : a;
    const Pas ecrit = G.pistes[v].pas[(static_cast<int64_t> (bar) * r.pas + s) % lenP];
    return { ecrit, Origine::base };
}

/** Un pas incertain joue-t-il dans cette mesure ? Le tirage d'un pattern est fixe : il se repete avec la mesure, pour que le
    groove tienne. Reglage leger (Drum Machine, 02/01/2027) : une piste dont le tirage eteindrait tous les pas garde le plus
    sur, sinon elle montre des notes et se tait pour toujours ; et un pas dessine a la main est tire a chaque mesure, a la
    probabilite ecrite. L'affichage s'en sert aussi. */
inline bool pasTire (const Reglages& r, const Calques& cq, bool variations, const Motif& a, const Motif& b, int bar, int s, int v, const Pas& x,
                     int partie = -1) noexcept
{
    if (! x.on || x.prob >= 100)
        return x.on;
    // partie : 0 ou 1 = la partie A ou B seule (export), sans variations
    const auto lettre = [&] (int c) { return partie >= 0 ? (partie == 1 ? 'B' : 'A') : partieDe (r.forme, c); };
    variations = variations && partie < 0;
    const int bc = ((bar % 4) + 4) % 4, len = longueurPiste (r, v);
    const bool B = lettre (bc) == 'B', vOn = variations && cq.variation[bc];
    const int64_t debut = static_cast<int64_t> (bar - bc) * r.pas;
    if (r.leger && (cq.aLaMain[B ? 1 : 0][v] >> ((debut + bc * r.pas + s) % len) & 1u) != 0)
        return hash (static_cast<int64_t> (r.graine), bar, v * 64 + s, 32) < x.prob / 100.0;
    const auto part = [&] (const Pas& y, bool varie) {
        return y.prob / 100.0 * (y.ajout ? 1.0 : (varie ? std::min (1.0, r.variation * 1.6) : static_cast<double> (r.variation)));
    };
    const auto cle = [&] (int c, bool varie) { return varie ? c * 2 + 1 : (lettre (c) == 'A' ? 0 : 2); };
    const auto de = [&] (int k, int pas) { return hash (static_cast<int64_t> (r.graine), k, v * 64 + pas, 31); };
    const int ici = cle (bc, vOn);
    if (de (ici, s) < part (x, vOn))
        return true;
    if (! r.leger || x.ajout)
        return false;
    double mieux = 1.0e18;
    int kMieux = -1, sMieux = -1;
    for (int c = 0; c < 4; ++c)
    {
        const bool varie = variations && cq.variation[c];
        const auto& piste = (lettre (c) == 'B' ? b : a).pistes[v];
        for (int t = 0; t < r.pas; ++t)
        {
            const Pas& y = piste.pas[(debut + c * r.pas + t) % len];
            if (! y.on || y.cd != 0)
                continue;
            const int k = cle (c, varie);
            double rapport = y.prob >= 100 ? 0.0 : de (k, t) / std::max (1.0e-6, part (y, varie));
            if (rapport < 1.0)
                return false; // la piste s'entend deja
            rapport += varie ? 1.0e6 : 0.0; // une variation peut avoir change ce pas : en dernier recours
            if (rapport < mieux)
            {
                mieux = rapport;
                kMieux = k;
                sMieux = t;
            }
        }
    }
    return kMieux == ici && sMieux == s;
}

/** Mutation : dose 1..4 = quelques pistes changent de cellules ; 5 = tout est retire (nouvelle graine). */
inline void muter (Reglages& r, int dose, uint32_t alea) noexcept
{
    if (dose >= 5)
    {
        r.graine = 1 + alea % 9999;
        return;
    }
    const int n = 2 * std::max (1, dose);
    for (int j = 0; j < n; ++j)
    {
        const int v = static_cast<int> (hash (static_cast<int64_t> (alea), j, 990) * nbPistes);
        r.decalage[v] += 1;
    }
}

//==============================================================================
// Evolution (0.9) : evolve() du prototype. A chaque debut de cycle (cy = 1, 2, ...), les pistes qui evoluent
// changent un peu, comme si on ecrivait dans la partie A : notes probables effacees, notes du groove voisin
// (graine + 1000 + cy) ajoutees, velocites reprises. Cumulatif : le cycle cy part du cycle cy - 1.

/** La piste evolue-t-elle ? 0 = par defaut (toutes sauf kick et snare), 1 = oui, 2 = non. */
inline bool evolue (const Editions& ed, int v) noexcept
{
    return v >= nbPistes ? false : (ed.evolue[v] == 0 ? ! (v == 0 || v == 2) : ed.evolue[v] == 1);
}

/** Un pas d'evolution : `old` = la partie A du cycle precedent ; ecrit dans ed (partie A). */
inline void evoluer (const Reglages& r, double evo, Editions& ed, int cy, const Motif& old) noexcept
{
    if (evo <= 0.0)
        return;
    Reglages r2 = r;
    r2.graine = r.graine + 1000u + static_cast<uint32_t> (cy);
    r2.graineDialogue = r.graineDialogue != 0 ? r.graineDialogue : r.graine;
    Motif alt;
    genererPartie (r2, false, &ed, alt);
    const auto g = static_cast<int64_t> (r.graine);
    for (int v = 0; v < nbPistes; ++v)
    {
        if (! evolue (ed, v) || ed.verrou[v])
            continue;
        const int len = longueurPiste (r, v);
        for (int s = 0; s < len; ++s)
        {
            if (ed.def[0][v][s] == 2 || hash (g, cy, v, s, 5) >= evo * 0.3)
                continue;
            const Pas& x = old.pistes[v].pas[s];
            const Pas& a = alt.pistes[v].pas[s];
            if (x.on && x.prob < 100)
            {
                ed.def[0][v][s] = 1;
                ed.pas[0][v][s] = Pas {};
            }
            else if (! x.on && a.on)
            {
                ed.def[0][v][s] = 1;
                ed.pas[0][v][s] = a;
            }
            else if (x.on && a.on && x.prob == 100 && hash (cy, v, s, 6) < evo * 0.3)
            {
                ed.def[0][v][s] = 1;
                ed.pas[0][v][s] = x;
                ed.pas[0][v][s].vel = a.vel;
            }
        }
    }
}

/** Drum Machine (02/01/2027, Zomban : « on veut que ca bouge a chaque cycle ») : chaque cycle change quelque chose qu'on entend.
    Un nombre de retouches selon la dose (0 a 2), reparties sur des pistes differentes : une note entre, sort ou se decale, un
    accent passe. Les notes qui entrent sont sures (probabilite 100), et une piste garde a peu pres son nombre de coups.
    a, b : les parties A et B du cycle d'avant ; nbDepart : les coups de chaque piste dans le pattern de depart. */
inline void evoluerLeger (const Reglages& r, double dose, Editions& ed, int cy, const Motif& a, const Motif& b, const uint8_t* nbDepart) noexcept
{
    if (dose <= 0.0)
        return;
    const auto g = static_cast<int64_t> (r.graine);
    int liste[maxPistes], nb = 0;
    for (int v = 0; v < nbActives (&ed); ++v)
        if ((v < nbPistes ? evolue (ed, v) : ed.evolue[v] != 2) && ! ed.verrou[v] && nbDepart[v] > 0)
            liste[nb++] = v;
    if (nb == 0)
        return;
    Reglages r2 = r;
    r2.graine = r.graine + 1000u + static_cast<uint32_t> (cy);
    r2.graineDialogue = r.graineDialogue != 0 ? r.graineDialogue : r.graine;
    Motif alt, m = a;
    genererPartie (r2, false, &ed, alt);
    const int retouches = 2 + entier (borne (dose, 0.0, 2.0) * 6.0);
    const int depart = entier (hash (g, cy, 41) * nb), saut = nb % 3 != 0 ? 3 : (nb % 2 != 0 ? 2 : 1);
    const auto ecrire = [&] (int v, int s, const Pas& x) {
        // la partie B suit la ou elle jouait la meme chose
        for (int ab = 0; ab < 2; ++ab)
            if (ab == 0 || (b.pistes[v].pas[s].on == m.pistes[v].pas[s].on && ed.def[1][v][s] != 2))
            {
                ed.def[ab][v][s] = 1;
                ed.pas[ab][v][s] = x;
            }
        m.pistes[v].pas[s] = x;
    };
    for (int k = 0, faites = 0; k < nb * 3 && faites < retouches; ++k)
    {
        const int v = liste[(depart + k * saut) % nb], len = longueurPiste (r, v);
        int pleins[maxPas], nbPleins = 0, sures[maxPas], nbSures = 0, entrees[maxPas], nbEntrees = 0, total = 0, fort = -1;
        const auto& piste = m.pistes[v];
        for (int s = 0; s < len; ++s)
        {
            total += piste.pas[s].on;
            if (ed.def[0][v][s] == 2)
                continue;
            if (piste.pas[s].on)
            {
                pleins[nbPleins++] = s;
                if (piste.pas[s].prob >= 100 && piste.pas[s].cd == 0)
                    sures[nbSures++] = s;
                if (fort < 0 || piste.pas[s].vel > piste.pas[fort].vel)
                    fort = s;
            }
            else if (alt.pistes[v].pas[s].on)
                entrees[nbEntrees++] = s;
        }
        const double h = hash (g, cy, k, 42), q = hash (g, cy, k, 43);
        const auto sur = [] (Pas x) {
            x.prob = 100;
            x.cd = 0;
            x.ajout = x.deplace = false;
            x.vel = std::max<uint8_t> (x.vel, 64);
            return x;
        };
        if (nbEntrees > 0 && (total < nbDepart[v] || (total == nbDepart[v] && h < 0.45)))
        {
            const int s = entrees[entier (q * nbEntrees)];
            ecrire (v, s, sur (alt.pistes[v].pas[s]));
            ++faites;
            continue;
        }
        if (total > nbDepart[v] && nbSures > 1)
        {
            int s = sures[entier (q * nbSures)];
            if (s == fort)
                s = sures[(entier (q * nbSures) + 1) % nbSures];
            ecrire (v, s, Pas {});
            ++faites;
            continue;
        }
        if (nbPleins == 0)
            continue;
        const int s = pleins[entier (q * nbPleins)];
        static constexpr int cote[] = { 2, -2, 1, -1 };
        int vers = -1;
        for (int i = 0; i < 4 && vers < 0; ++i)
            if (const int t = ((s + cote[(i + entier (h * 97)) % 4]) % len + len) % len; ! piste.pas[t].on && ed.def[0][v][t] != 2)
                vers = t;
        if (vers >= 0 && (h < 0.8 || nbSures == 0))
        {
            const Pas x = sur (piste.pas[s]);
            ecrire (v, s, Pas {});
            ecrire (v, vers, x);
        }
        else if (nbSures > 0)
        {
            const int t = sures[entier (q * nbSures)];
            Pas x = piste.pas[t];
            x.vel = static_cast<uint8_t> (x.vel >= 88 ? x.vel - 36 : x.vel + 36);
            ecrire (v, t, x);
        }
        else
            continue;
        ++faites;
    }
}

/** Evolution suivie cycle apres cycle (sans allocation) : garde le cycle courant et le precedent.
    doses (Drum Machine) : la dose de chaque cycle, telle qu'elle etait quand il a commence (negative : pas encore) ; tourner le
    reglage ne change donc que les cycles a venir. */
struct Evolution
{
    static constexpr int maxCycles = 128; // au-dela, le motif reste celui du cycle 128
    Editions ed, edPrec;
    Motif a, b, aPrec, bPrec;
    int cycle = -1, cyclePrec = -1;
    uint8_t nbDepart[maxPistes] {};
    using Doses = std::array<std::atomic<float>, maxCycles + 1>;
    static double doseDe (const Doses& d, int cy, double evo) noexcept
    {
        const float x = d[static_cast<size_t> (std::min (cy, maxCycles))].load (std::memory_order_relaxed);
        return x < 0.0f ? evo : static_cast<double> (x);
    }

    /** Remet a la base (cycle 0) : motifs deja generes avec les editions de base. */
    void depart (const Editions& base, const Motif& a0, const Motif& b0) noexcept
    {
        ed = base;
        a = a0;
        b = b0;
        cycle = 0;
        cyclePrec = -1;
        for (int v = 0; v < maxPistes; ++v)
        {
            nbDepart[v] = 0;
            for (const auto& x : a0.pistes[v].pas)
                nbDepart[v] = static_cast<uint8_t> (nbDepart[v] + (x.on ? 1 : 0));
        }
    }
    /** Motifs du cycle cy (cy >= 0). Renvoie false si le cycle demande est derriere (on repart alors de la base). */
    void aller (const Reglages& r, double evo, const Editions& base, const Motif& a0, const Motif& b0, int cy, const Motif*& outA, const Motif*& outB, const Doses* doses = nullptr) noexcept
    {
        cy = std::min (std::max (0, cy), maxCycles);
        if ((evo <= 0.0 && doses == nullptr) || cy == 0)
        {
            outA = &a0;
            outB = &b0;
            return;
        }
        if (cy == cyclePrec)
        {
            outA = &aPrec;
            outB = &bPrec;
            return;
        }
        if (cycle < 0 || cy < cycle)
            depart (base, a0, b0);
        avancer (r, evo, cy, maxCycles, doses);
        outA = &a;
        outB = &b;
    }
    /** Au plus nbMax cycles de plus vers cy, apres depart(). Vrai : arrive. La partie B n'entre pas dans l'evolution : elle
        n'est ecrite que pour les derniers cycles, les seuls qu'on joue. */
    bool avancer (const Reglages& r, double evo, int cy, int nbMax, const Doses* doses = nullptr) noexcept
    {
        for (int k = 0; cycle < cy && k < nbMax; ++k)
        {
            aPrec = a;
            bPrec = b;
            edPrec = ed;
            cyclePrec = cycle;
            if (doses != nullptr && doseDe (*doses, cycle + 1, evo) <= 0.0)
            {
                ++cycle; // rien ne bouge a ce cycle : pas de calcul
                continue;
            }
            if (doses != nullptr)
                evoluerLeger (r, doseDe (*doses, cycle + 1, evo), ed, cycle + 1, a, b, nbDepart);
            else
                evoluer (r, evo, ed, cycle + 1, a);
            if (cycle + 1 >= cy - 2 || doses != nullptr)
                generer (r, a, b, &ed);
            else
                genererPartie (r, false, &ed, a);
            ++cycle;
        }
        return cycle >= cy;
    }
};
} // namespace dds
