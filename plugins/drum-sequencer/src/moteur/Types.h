// Types du moteur : C++ pur, sans JUCE, sans allocation. Teste par tests/moteur_tests.cpp.
#pragma once

#include <cstdint>

namespace dds
{
constexpr int nbPistes = 12;   // kick, ghost kick, snare, ghost snare, 4 hats, 4 percus
constexpr int maxPas = 32;     // pas par mesure au plus

namespace donnees
{
struct PisteBase
{
    const char* nom;
    const char* son;
    int note;
    int vel;
    char groupe; // 'K' kick+snare, 'H' hats, 'P' percus
};

/** Un groove complet ecrit d'un bloc : une chaine de 16 pas par piste (nullptr = piste vide).
    Caracteres : 'x' coup (kick, snare), '1'..'9' velocite, 'g' ghost, '?' une fois sur deux,
    'r' 'R' 'q' rolls de 2, 3, 4 coups, 't' 'T' rolls de 3 et 6 coups etales sur 2 pas. */
struct Groove
{
    const char* nom;
    int intensite; // 1 (nu) a 5 (sommet)
    const char* voies[12];
};

struct KickSnare
{
    const char* kick;
    const char* snare;
};

struct Cellules
{
    const char* const* liste;
    int nb;
};

struct Percu
{
    const char* nom;
    const char* son;
    int note;
};

struct Style
{
    const char* nom;
    const char* famille;
    int bpm, swing, pas;
    bool cache;      // retire du catalogue (gardé pour relire les anciens projets)
    bool quatre;     // kick a chaque temps
    bool contretemps; // snare / clap qui s'echangent les contretemps
    bool rolls;      // famille a rolls de charley
    bool kickFixe;   // kick intouchable (rythmes traditionnels, dembow, metal)
    float humain;    // facteur d'humanisation de la famille
    int toucher[12]; // decalage fixe par piste, en ms
    const Groove* grooves;
    int nbGrooves;
    const KickSnare* ks;
    int nbKs;
    Cellules cellules[12];
    const char* ornements[12];
    bool timeline[12]; // pulsation protegee (clave, cloche...)
    Percu percus[4];
    const char* fill[12]; // fill ecrit du style : se cale sur la fin de la mesure
};
} // namespace donnees

/** Un pas de la grille. on == false : pas vide. */
struct Pas
{
    bool on = false;
    uint8_t vel = 100;   // 1..127
    uint8_t prob = 100;  // 0..100
    uint8_t ecart = 4;   // ecart de velocite aleatoire
    uint8_t roll = 1;    // 1 = coup simple, 2.. = roll
    uint8_t span = 1;    // le roll s'etale sur 1 ou 2 pas
    uint8_t dg = 6;      // force ecrite dans la cellule (1..9), sert aux gestes
    bool deplace = false;
    bool ajout = false;  // note ajoutee par un calque (variation)
};

struct Ligne
{
    Pas pas[maxPas];
};

/** Une partie (A ou B) : 12 pistes de N pas. */
struct Motif
{
    Ligne pistes[nbPistes];
};

/** Ce que la personne a ecrit a la main, et les pistes verrouillees.
    def = 1 : le pas a ete ecrit (pas[..].on == false : efface a la main). Le generateur respecte ces pas
    (comme "edits" et "locked" dans le prototype) ; une piste verrouillee garde sa copie figee. */
struct Editions
{
    uint8_t def[2][nbPistes][maxPas] {};
    Pas pas[2][nbPistes][maxPas] {};
    bool verrou[nbPistes] {};
    Pas fige[2][nbPistes][maxPas] {};
    // 0.6 : ajoute a la fin (les etats plus anciens se relisent, ces champs gardent leur valeur par defaut)
    int32_t fillVerrou = 0; // break garde : graine + type
    int32_t fillSd = 0;
    int32_t fillTy = 0;
    int32_t varVerrou = -1; // cycle dont les variations sont gardees
    int32_t groove = 0;     // groove importe d'un clip .mid
    int32_t grooveNotes = 0;
    float grooveVel[16] {}; // ecart de velocite par double-croche (0 = inchange)
    float grooveDecal[16] {}; // avance / retard en fraction de pas
    float grooveDose = 1.0f;
    char grooveNom[48] {};
    // 0.7 : longueur de chaque piste en pas (0 = la mesure), polymetrie
    int32_t longueur[nbPistes] {};
};

/** Editions des versions 0.2 a 0.6 (16 pas par piste) : relues puis converties. */
struct Editions06
{
    uint8_t def[2][nbPistes][16] {};
    Pas pas[2][nbPistes][16] {};
    bool verrou[nbPistes] {};
    Pas fige[2][nbPistes][16] {};
    // 0.6 : ajoute a la fin (les etats plus anciens se relisent, ces champs gardent leur valeur par defaut)
    int32_t fillVerrou = 0; // break garde : graine + type
    int32_t fillSd = 0;
    int32_t fillTy = 0;
    int32_t varVerrou = -1; // cycle dont les variations sont gardees
    int32_t groove = 0;     // groove importe d'un clip .mid
    int32_t grooveNotes = 0;
    float grooveVel[16] {}; // ecart de velocite par double-croche (0 = inchange)
    float grooveDecal[16] {}; // avance / retard en fraction de pas
    float grooveDose = 1.0f;
    char grooveNom[48] {};
};

/** Reglages qui decident la generation. */
struct Reglages
{
    int style = 0;
    int intensite = 3;     // 1..5
    double densite = 0.5;  // gestes, 0..1 (double : memes seuils que le prototype)
    double complexite = 0.4;
    double symetrie = 0.6;
    double energie = 0.5;
    double variation = 0.5;
    double dialogue = 0.4; // 0.6 : dialogue entre les pistes (0 = aucun)
    int pas = 16;          // 0.7 : pas par mesure (16 = 4/4, 12 = 12/8, 6 = 6/8, 20 = 5/4, 14 = 7/8, 18 = 9/8, 10 = 5/8)
    int longueur[nbPistes] {}; // longueur de chaque piste en pas (0 = la mesure) : polymetrie
    int forme = 0;         // 0 AABA, 1 AAAB, 2 ABAB, 3 AABB, 4 AAAA
    uint32_t graine = 1;
    int decalage[nbPistes] {}; // "ls" du prototype : graine propre a chaque piste (mutation piste par piste)
};

/** Editions 0.2-0.6 -> actuelles (les 16 pas en tete de chaque piste). */
inline void convertir (const Editions06& a, Editions& b) noexcept
{
    b = Editions {};
    for (int ab = 0; ab < 2; ++ab)
        for (int v = 0; v < nbPistes; ++v)
            for (int s = 0; s < 16; ++s)
            {
                b.def[ab][v][s] = a.def[ab][v][s];
                b.pas[ab][v][s] = a.pas[ab][v][s];
                b.fige[ab][v][s] = a.fige[ab][v][s];
            }
    for (int v = 0; v < nbPistes; ++v)
        b.verrou[v] = a.verrou[v];
    b.fillVerrou = a.fillVerrou;
    b.fillSd = a.fillSd;
    b.fillTy = a.fillTy;
    b.varVerrou = a.varVerrou;
    b.groove = a.groove;
    b.grooveNotes = a.grooveNotes;
    for (int s = 0; s < 16; ++s)
    {
        b.grooveVel[s] = a.grooveVel[s];
        b.grooveDecal[s] = a.grooveDecal[s];
    }
    b.grooveDose = a.grooveDose;
    for (int i = 0; i < 48; ++i)
        b.grooveNom[i] = a.grooveNom[i];
}

inline const char* formeTexte (int f) noexcept
{
    static const char* const F[] = { "AABA", "AAAB", "ABAB", "AABB", "AAAA" };
    return F[(f < 0 || f > 4) ? 0 : f];
}
} // namespace dds
