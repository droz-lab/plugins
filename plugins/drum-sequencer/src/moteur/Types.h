// Types du moteur : C++ pur, sans JUCE, sans allocation. Teste par tests/moteur_tests.cpp.
#pragma once

#include <cstdint>

namespace dds
{
constexpr int nbPistes = 12;   // kick, ghost kick, snare, ghost snare, 4 hats, 4 percus
constexpr int maxPas = 32;     // pas par mesure au plus
constexpr int maxPistes = 16;  // 12 pistes du kit + pistes ajoutees (place reservee dans les editions)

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
    int nbDroits;    // a la suite des grooves : ceux a kick sur chaque temps, que seule la Drum Machine tire
    double partDroits; // part des patterns qui les prennent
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
    // 0.8
    bool aPt = false;    // hauteur donnee (x.pt != null du prototype, meme a 0)
    int8_t pt = 0;       // hauteur en demi-tons
    int8_t gl = 0;       // roll qui glisse : demi-tons entre le premier et le dernier coup
    uint8_t cd = 0;      // condition (0 = aucune, voir CONDITIONS)
};

/** Pas des versions 0.2 a 0.7 (sans hauteur ni condition). */
struct Pas07
{
    bool on = false;
    uint8_t vel = 100, prob = 100, ecart = 4, roll = 1, span = 1, dg = 6;
    bool deplace = false, ajout = false;
    Pas07& operator= (const Pas& p) noexcept
    {
        on = p.on; vel = p.vel; prob = p.prob; ecart = p.ecart; roll = p.roll; span = p.span; dg = p.dg; deplace = p.deplace; ajout = p.ajout;
        return *this;
    }
    operator Pas() const noexcept
    {
        Pas p;
        p.on = on; p.vel = vel; p.prob = prob; p.ecart = ecart; p.roll = roll; p.span = span; p.dg = dg; p.deplace = deplace; p.ajout = ajout;
        return p;
    }
};

struct Ligne
{
    Pas pas[maxPas];
};

/** Une partie (A ou B) : 12 pistes de N pas. */
/** Nombre de pistes affichees et jouees : les 12 du kit + les pistes ajoutees. */
struct Editions;
int nbActives (const Editions* ed) noexcept;

struct Motif
{
    Ligne pistes[maxPistes]; // 0.10 : pistes ajoutees (12 a 15), ecrites a la main seulement
};

/** Une courbe CC (0.8, newCC du prototype) : parle a une piste ou a un groupe. */
struct Courbe
{
    uint8_t on = 1, verrou = 0;
    uint8_t par = 0;    // 0 Pitch, 1 Filtre, 2 Decay, 3 Volume, 4 Pan, 5 Effet, 6 CC libre
    uint8_t cible = 0;  // 0..5 groupes (kick+snare, kicks, snares, hats, percus, tout) ; 16 + v : la piste v
    uint8_t cc = 0;     // numero de CC (Pitch : aucun)
    uint8_t forme = 0;  // 0 rampe, 1 LFO, 2 pas, 3 accents, 4 souffle, 5 dessin
    uint8_t lo = 0, hi = 127;
    uint8_t rng = 12;   // Pitch : amplitude en demi-tons
    uint8_t nbPts = 0;  // dessin : points sur le cycle (4 mesures)
    uint8_t reserve[2] {};
    double per = 1.0, k = 1.0, ph = 0.0;
    int32_t sd = 1;
    float pts[4 * maxPas] {};
};

struct Courbes
{
    static constexpr int max = 6;
    int32_t nb = 0;
    int32_t pretes = 0; // 1 une fois generees (les etats plus anciens en recoivent au chargement)
    Courbe c[max];
};

/** Editions de la version 0.7 (12 pistes, pas sans hauteur) : relues puis converties. */
struct Editions07
{
    uint8_t def[2][nbPistes][maxPas] {};
    Pas07 pas[2][nbPistes][maxPas] {};
    bool verrou[nbPistes] {};
    Pas07 fige[2][nbPistes][maxPas] {};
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

/** Ce que la personne a ecrit a la main, et les pistes verrouillees.
    def = 1 : le pas a ete ecrit (pas[..].on == false : efface a la main). Le generateur respecte ces pas
    (comme "edits" et "locked" dans le prototype) ; une piste verrouillee garde sa copie figee.
    def = 2 : pose par la main dans la Drum Machine. Ni les macros, ni les variations, ni l'evolution n'y touchent
    (un fill passe toujours par-dessus). Varier ou un nouveau pattern reecrivent 1. */
struct Editions
{
    uint8_t def[2][maxPistes][maxPas] {};
    Pas pas[2][maxPistes][maxPas] {};
    bool verrou[maxPistes] {};
    Pas fige[2][maxPistes][maxPas] {};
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
    int32_t longueur[maxPistes] {};
    // 0.8 : reglages de piste (engrenage). 0 = valeur par defaut.
    uint8_t note[maxPistes] {};        // note MIDI de la piste (0 = celle du kit)
    uint8_t sortiePitch[maxPistes] {}; // 0 = notes (la hauteur change la note), 1 = CC (note fixe, un CC porte la hauteur)
    uint8_t ccPitch[maxPistes] {};     // CC de hauteur (0 = 102 + piste)
    uint8_t ampPitch[maxPistes] {};    // demi-tons pour CC 0..127 (0 = 12)
    uint8_t solo[maxPistes] {};
    uint8_t evolue[maxPistes] {};      // la piste evolue a chaque cycle
    uint8_t styleGroupe[3] {};         // 0.10 : style par groupe (kick+snare, hats, percus) : 0 = le style principal, k + 1 = style k
    uint8_t ajoutees = 0;              // 0.10 : pistes libres ajoutees (0 a 4), hors styles
    uint8_t muetLibre[maxPistes - nbPistes] {};
    uint8_t polyAuto[maxPistes] {};    // 0.12 : longueur posee par la polymetrie du style (polyPass), reprise a la mutation suivante
    uint8_t sourceGrille = 0;          // 0.12 : la Regeneration mute autour de la grille dessinee (Nouveau pattern / Completer)
    // 0.16 : pris dans la reserve (taille inchangee : les etats et memoires plus anciens se relisent, ces champs valent 0)
    uint8_t doseFill[9] {};            // dosage des types de fill (NOMS_FILL) : 0 = 100 %, sinon (valeur - 1) % de 0 a 200
    uint8_t doseVar[4] {};             // dosage des variations (ajouts, trou, rolls / retraits, hauteur) : meme codage
    uint8_t mesuresCoupees = 0;        // bit k : la mesure k + 1 du cycle ne joue pas (petite croix) ; jamais les 4
    // 0.17 (Zomban) : roles, clave, swing et placement par groupe (pris dans la reserve, taille inchangee)
    uint8_t role[maxPistes] {};        // role de la piste (roles::Role) : 0 = celui du style
    uint8_t swingGroupe[4] {};         // swing du groupe (K+S, hats, percus, ajoutees) : 0 = le swing general, sinon (valeur - 1) % de 50 a 75
    int8_t placeGroupe[4] {};          // avance (-) ou retard (+) du groupe, en ms (-20 a +30)
    uint8_t claveModele = 0;           // 0 = clave du style, k = modele k (roles::modeles)
    uint8_t claveDose = 0;             // influence des roles : 0 = 50 %, sinon (valeur - 1) % de 0 a 100
    uint8_t claveExtPas = 0;           // clave imposee par Cosmogony (0 = aucune) : pas par mesure
    uint8_t claveExt[8] {};            // ses accents, 2 mesures x 32 bits, petit-boutiste
    uint8_t decalageLibre[maxPistes - nbPistes] {}; // 0.29 : graine propre des pistes 13 a 16 (le de de la piste)
    // Dans la Drum Machine, swing et placement sont par role (rang du role - 1) : le cinquieme est ici, a la fin de la reserve
    uint8_t swingCinq = 0;
    int8_t placeCinq = 0;
    static_assert (maxPistes * 4 - 9 - 14 - 35 - (maxPistes - nbPistes) == 2);
    uint8_t& swingDe (int i) noexcept { return i < 4 ? swingGroupe[i] : swingCinq; }
    uint8_t swingDe (int i) const noexcept { return i < 4 ? swingGroupe[i] : swingCinq; }
    int8_t& placeDe (int i) noexcept { return i < 4 ? placeGroupe[i] : placeCinq; }
    int8_t placeDe (int i) const noexcept { return i < 4 ? placeGroupe[i] : placeCinq; }
    Courbes courbes;                   // courbes CC (presets du style, ou dessinees)
};

/** 0.16 (Zomban) : mesures du cycle qui jouent (petites croix). Nombre de mesures du cycle joue (1 a 4). */
inline int mesuresDuCycle (uint8_t coupees) noexcept
{
    coupees &= 15;
    if (coupees == 15)
        return 4;
    int n = 0;
    for (int k = 0; k < 4; ++k)
        n += ((coupees >> k) & 1) == 0 ? 1 : 0;
    return n;
}

/** Pas de contenu m (cycle de L mesures jouees) -> pas du cycle de 4 (on saute les mesures coupees). */
inline int64_t pasDesMesuresJouees (int64_t m, int N, uint8_t coupees) noexcept
{
    coupees &= 15;
    if (coupees == 0 || coupees == 15 || N <= 0 || m < 0)
        return m;
    int idx[4], L = 0;
    for (int k = 0; k < 4; ++k)
        if (((coupees >> k) & 1) == 0)
            idx[L++] = k;
    const int64_t bar = m / N;
    return ((bar / L) * 4 + idx[bar % L]) * N + m % N;
}

inline int nbActives (const Editions* ed) noexcept
{
    return nbPistes + (ed == nullptr ? 0 : (ed->ajoutees <= maxPistes - nbPistes ? ed->ajoutees : maxPistes - nbPistes));
}


/** Editions des versions 0.2 a 0.6 (16 pas par piste) : relues puis converties. */
struct Editions06
{
    uint8_t def[2][nbPistes][16] {};
    Pas07 pas[2][nbPistes][16] {};
    bool verrou[nbPistes] {};
    Pas07 fige[2][nbPistes][16] {};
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
    int styleGroupe[3] { -1, -1, -1 }; // G1 : un style par groupe (kick+snare, hats, percus), -1 = le style principal
    int stylePrincipal = -1;           // generation d'un groupe : le style principal (ses percus nomment le kit)
    int intensite = 3;     // 1..5
    double densite = 0.5;  // gestes, 0..1 (double : memes seuils que le prototype)
    double complexite = 0.4;
    double symetrie = 0.6;
    double energie = 0.5;
    double variation = 0.5;
    double dialogue = 0.4; // 0.6 : dialogue entre les pistes (0 = aucun)
    int pas = 16;          // 0.7 : pas par mesure (16 = 4/4, 12 = 12/8, 6 = 6/8, 20 = 5/4, 14 = 7/8, 18 = 9/8, 10 = 5/8)
    int longueur[maxPistes] {}; // longueur de chaque piste en pas (0 = la mesure) : polymetrie
    int gamme = 0;         // 0.8 : gamme des percus melodiques (GAM du prototype)
    int forme = 0;         // 0 AABA, 1 AAAB, 2 ABAB, 3 AABB, 4 AAAA
    uint32_t graine = 1;
    uint32_t graineDialogue = 0; // 0 = graine (evolution : le dialogue garde la graine du pattern, comme le prototype)
    int decalage[maxPistes] {}; // "ls" du prototype : graine propre a chaque piste (mutation piste par piste)
    double courbesVivantes = 0.0; // 0.12 : gestes et variations modulent les courbes CC (0 = courbes du prototype, 1 = normal, 2 = fort)
    uint32_t regles = 0; // 0.12 : Mes regles (G7), un bit par regle, voir regles::
    // 0.17 : roles et clave (resolus depuis les editions par reglagesDe ; tous a 0 = moteur d'avant)
    double claveDose = 0.0;      // 0 = pas de roles, 1 = la clave mene tout
    int claveModele = 0;         // 0 = clave du style
    uint8_t role[maxPistes] {};  // roles choisis a la main (0 = celui du style)
    uint32_t claveExt[2] {};     // clave imposee par Cosmogony, deja ramenee a la mesure (0 = aucune)
    bool leger = false; // dans la Drum Machine (Zomban, 28/12) : crashs rares, seulement la ou ils ont un sens
    bool fillsPrototype = false; // 0.13 : vrai = les listes de fills du prototype (sans "batteur"), pour les tests d'empreintes
    // 0.29 (Zomban, 25/12) : son choisi pour chaque piste (metiers::Son, droz/kit.h), -1 = celui du style.
    // Le moteur ecrit alors la partie du metier de ce son (moteur/Metiers.h), quelle que soit la place.
    int8_t son[maxPistes] { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
};

/** Mes regles (G7 du prototype) : pour tous les styles, sur les notes generees. Ce qui est dessine n'est jamais touche. */
namespace regles
{
enum : uint32_t { kick1 = 1, pasKickSurCaisse = 2, pasHatSurKick = 4, pasGhostAvantCaisse = 8, openHatFin = 16, pasRollHats = 32, pasPercuSur1 = 64,
                  basique = 128, deuxMains = 256, pasKickPercus = 512 }; // 0.16 (Zomban)
constexpr int nb = 10;

/** 0.16 : pistes d'un pattern basique (kick, snare, charley). */
inline bool pisteBasique (int v) noexcept { return v == 0 || v == 2 || v == 4; }

/** 0.16 : regles qui portent sur tous les coups d'un meme pas (deux mains, kick + percus).
    on[v] : la piste joue ; roll[v] : coups du roll ; garde[v] : intouchable (dessine a la main, verrouille).
    Deux mains comme un batteur : les pieds jouent le kick, les mains au plus deux coups, par priorite
    caisse > percus > hats ; un roll prend les deux mains (rien d'autre en meme temps). */
inline void filtrerPas (uint32_t M, bool* on, const uint8_t* roll, const bool* garde, int nbV) noexcept
{
    if ((M & pasKickPercus) != 0 && nbV > 0 && on[0])
        for (int v = 8; v < 12 && v < nbV; ++v)
            if (! garde[v])
                on[v] = false;
    if ((M & deuxMains) == 0)
        return;
    static constexpr int ordre[] = { 2, 3, 8, 9, 10, 11, 4, 6, 7, 5 };
    int mains = 0;
    for (int v : ordre)
    {
        if (v >= nbV || ! on[v])
            continue;
        const int besoin = roll[v] > 1 ? 2 : 1;
        if (mains + besoin <= 2 || garde[v])
            mains += besoin;
        else
            on[v] = false;
    }
}
} // namespace regles

/** Editions 0.2-0.7 -> actuelles. */
template <typename Ancien>
inline void convertirCommun (const Ancien& a, Editions& b, int nbPasAncien) noexcept
{
    b = Editions {};
    for (int ab = 0; ab < 2; ++ab)
        for (int v = 0; v < nbPistes; ++v)
            for (int s = 0; s < nbPasAncien; ++s)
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

inline void convertir (const Editions06& a, Editions& b) noexcept { convertirCommun (a, b, 16); }

inline void convertir (const Editions07& a, Editions& b) noexcept
{
    convertirCommun (a, b, maxPas);
    for (int v = 0; v < nbPistes; ++v)
        b.longueur[v] = a.longueur[v];
}

inline constexpr int nbFormesCycle = 16;

inline const char* formeTexte (int f) noexcept
{
    // 0..4 : les formes nommees (prototype). 5..15 (24/12, Zomban : un clic sur une lettre la passe de A a B) :
    // toutes les autres suites de 4 lettres.
    static const char* const F[nbFormesCycle] = { "AABA", "AAAB", "ABAB", "AABB", "AAAA", "ABAA", "ABBA", "ABBB",
                                                  "BAAA", "BAAB", "BABA", "BABB", "BBAA", "BBAB", "BBBA", "BBBB" };
    return F[(f < 0 || f >= nbFormesCycle) ? 0 : f];
}

/** La forme dont les 4 lettres sont `t` (0 si inconnue). */
inline int formeDeTexte (const char* t) noexcept
{
    for (int f = 0; f < nbFormesCycle; ++f)
    {
        const char* x = formeTexte (f);
        if (x[0] == t[0] && x[1] == t[1] && x[2] == t[2] && x[3] == t[3])
            return f;
    }
    return 0;
}

/** La forme qu'on obtient en passant la mesure i (0..3) de A a B, ou de B a A. */
inline int formeBasculee (int f, int i) noexcept
{
    const char* x = formeTexte (f);
    char t[4] = { x[0], x[1], x[2], x[3] };
    t[i & 3] = t[i & 3] == 'A' ? 'B' : 'A';
    return formeDeTexte (t);
}
} // namespace dds
