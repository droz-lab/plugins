// Derive : le moteur du son. Traduction de prototype/derive-dsp.js (qui fait foi pour le son).
// C++ pur, sans JUCE. Tout est reserve dans prepare() ; process() n'alloue rien, ne verrouille rien.
// Sources reprises : IDGems Stretch (StretchEngine.h), IDGems Gate et Stutter, CCB Crush (CrushProcessor.cpp).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace derive
{
constexpr double PI = 3.14159265358979323846;

inline double clamp (double x, double a, double b) { return x < a ? a : (x > b ? b : x); }
inline double smooth01 (double t) { t = clamp (t, 0.0, 1.0); return t * t * (3.0 - 2.0 * t); }
inline double dbToGain (double db) { return std::pow (10.0, db / 20.0); }
inline int64_t floorI (double x) { return (int64_t) std::floor (x); }

inline double hash01 (uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return (double) (x >> 8) / 16777216.0;
}

//==============================================================================
/** Tampon circulaire stereo, indexe par le temps absolu (echantillons). */
class Ring
{
public:
    void allocate (int minSize)
    {
        int s = 1;
        while (s < minSize) s <<= 1;
        size = s; mask = s - 1;
        d[0].assign ((size_t) s, 0.0f);
        d[1].assign ((size_t) s, 0.0f);
    }
    void clear() { std::fill (d[0].begin(), d[0].end(), 0.0f); std::fill (d[1].begin(), d[1].end(), 0.0f); }
    void write (int64_t t, float l, float r) { const auto i = (size_t) (t & mask); d[0][i] = l; d[1][i] = r; }
    float at (int c, int64_t t) const { return d[c][(size_t) (t & mask)]; }
    /** Lecture interpolee (Hermite) a une position absolue fractionnaire. */
    double read (int c, double pos) const
    {
        const int64_t i = floorI (pos);
        const double f = pos - (double) i;
        const auto& v = d[c];
        const double xm1 = v[(size_t) ((i - 1) & mask)], x0 = v[(size_t) (i & mask)];
        const double x1 = v[(size_t) ((i + 1) & mask)], x2 = v[(size_t) ((i + 2) & mask)];
        const double c1 = 0.5 * (x1 - xm1), c2 = xm1 - 2.5 * x0 + 2 * x1 - 0.5 * x2, c3 = 0.5 * (x2 - xm1) + 1.5 * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
    int size = 0;

private:
    int64_t mask = 0;
    std::vector<float> d[2];
};

/** Filtre a variables d'etat (TPT, Cytomic) : stable meme module vite. */
struct Svf
{
    double ic1 = 0, ic2 = 0, lp = 0, bp = 0, hp = 0;
    void reset() { ic1 = ic2 = lp = bp = hp = 0; }
    double tick (double x, double g, double k)
    {
        const double a1 = 1.0 / (1.0 + g * (g + k)), v3 = x - ic2;
        const double v1 = a1 * ic1 + g * a1 * v3, v2 = ic2 + g * v1;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
        return v2;
    }
};

//==============================================================================
// La carte : 12 zones autour d'un centre propre.
enum class Type { stretch, gate, filtre, delai, stutter, crush, gatelibre, disto, filtredisto };
enum Zone { zStretch, zGate, zFiltre, zDelai, zStutter, zCrush, zGate3, zStretch2, zDisto, zGate2, zFiltreDisto, zStutter2, nZones };

struct InfoZone { const char* id; Type type; const char* nom; };
inline const std::array<InfoZone, nZones>& zones()
{
    static const std::array<InfoZone, nZones> z { {
        { "stretch", Type::stretch, "Stretch" },
        { "gate", Type::gate, "Gate" },
        { "filtre", Type::filtre, "Filtre" },
        { "delai", Type::delai, "Delai" },
        { "stutter", Type::stutter, "Stutter" },
        { "crush", Type::crush, "Crush" },
        { "gate3", Type::gatelibre, "Gate 3" },
        { "stretch2", Type::stretch, "Stretch 2" },
        { "disto", Type::disto, "Disto" },
        { "gate2", Type::gate, "Gate 2" },
        { "filtredisto", Type::filtredisto, "Filtre + Disto" },
        { "stutter2", Type::stutter, "Stutter 2" },
    } };
    return z;
}
// Ordre de la chaine : repetitions d'abord, puis couleur du son, puis decoupe rythmique a la fin.
inline const std::array<int, nZones>& ordre()
{
    static const std::array<int, nZones> o { { zStutter, zStutter2, zStretch, zStretch2, zDisto, zFiltreDisto, zFiltre,
                                               zDelai, zCrush, zGate, zGate2, zGate3 } };
    return o;
}

constexpr double CENTRE_PROPRE = 0.06, ENTREE = 0.20, PROF_DEBUT = 0.10, PROF_FIN = 0.50, MELANGE = 0.6;

/** Place d'un effet dans la chaine (petit = traite d'abord). */
inline int rangChaine (int zone)
{
    for (int i = 0; i < nZones; ++i)
        if (ordre()[(size_t) i] == zone) return i;
    return nZones;
}

//==============================================================================
// La configuration : les quartiers du pad, dans l'ordre (sens des aiguilles d'une montre depuis le haut).
// Chaque quartier joue un des 12 effets ; un effet peut manquer ou revenir plusieurs fois.
constexpr int maxQuartiers = 16;
constexpr int maxMemoire = 4; // au plus 4 Stretch et 4 Stutter (ils gardent du son en memoire)

struct Config
{
    int n = nZones;
    std::array<int8_t, maxQuartiers> zone {};

    static Config usine()
    {
        Config c;
        for (int i = 0; i < nZones; ++i) c.zone[(size_t) i] = (int8_t) i;
        return c;
    }
    int compte (Type t) const
    {
        int c = 0;
        for (int i = 0; i < n; ++i) c += zones()[(size_t) zone[(size_t) i]].type == t ? 1 : 0;
        return c;
    }
    /** Le type t peut-il revenir une fois de plus ? */
    bool place (Type t) const
    {
        if (n >= maxQuartiers) return false;
        if (t == Type::stretch || t == Type::stutter) return compte (t) < maxMemoire;
        return true;
    }
    bool valide() const
    {
        if (n < 1 || n > maxQuartiers) return false;
        for (int i = 0; i < n; ++i)
            if (zone[(size_t) i] < 0 || zone[(size_t) i] >= nZones) return false;
        return compte (Type::stretch) <= maxMemoire && compte (Type::stutter) <= maxMemoire;
    }
    bool operator== (const Config& o) const
    {
        if (n != o.n) return false;
        for (int i = 0; i < n; ++i)
            if (zone[(size_t) i] != o.zone[(size_t) i]) return false;
        return true;
    }
    bool operator!= (const Config& o) const { return ! (*this == o); }
};

/** Angle du quartier i sur n, en degres (90 = en haut, sens horaire). */
inline double angleQuartier (int i, int n) { return 90.0 - i * 360.0 / (double) n; }

/** Poids d'un quartier a la distance angulaire t (en largeurs de quartier) de son milieu.
    fondu 0 : bords nets (un seul effet a la fois, un fondu de 6 % du quartier contre les clics) ;
    0,5 : le fondu d'origine (triangle jusqu'au milieu du voisin) ; 1 : chaque effet deborde jusqu'a deux voisins. */
inline double poids (double t, double fondu)
{
    constexpr double e = 0.03;
    double plein, portee;
    if (fondu <= 0.5)
    {
        const double s = fondu / 0.5;
        plein = (0.5 - e) * (1 - s);
        portee = (0.5 + e) + (0.5 - e) * s;
    }
    else
    {
        plein = 0;
        portee = 1 + (fondu - 0.5) * 2;
    }
    const double a = clamp ((portee - t) / (portee - plein), 0.0, 1.0);
    return a > 0 ? std::pow (a, MELANGE) : 0.0;
}

/** Pour le point (x, y) (0..1, y vers le haut) : dosage k, balayage u (-1..1) de chacun des n quartiers ;
    renvoie la profondeur b. */
template <typename K, typename U>
double carte (double x, double y, int n, double fondu, K& k, U* u)
{
    const double dx = x - 0.5, dy = y - 0.5, r = std::sqrt (dx * dx + dy * dy);
    const double dose = smooth01 ((r - CENTRE_PROPRE) / (ENTREE - CENTRE_PROPRE));
    const double th = std::atan2 (dy, dx), largeur = 2 * PI / (double) n;
    for (int i = 0; i < n; ++i)
    {
        double d = th - angleQuartier (i, n) * PI / 180.0;
        d = std::atan2 (std::sin (d), std::cos (d));
        k[(size_t) i] = (float) (poids (std::abs (d) / largeur, fondu) * dose);
        if (u != nullptr) (*u)[(size_t) i] = (float) clamp (-d / largeur, -1.0, 1.0);
    }
    return clamp ((r - PROF_DEBUT) / (PROF_FIN - PROF_DEBUT), 0.0, 1.0);
}

/** Reglages internes d'une zone (seuls ceux de son type servent). */
struct Reglages
{
    double rate = 1, grain = 6;                        // stretch
    double division = 0.5, duree = 0.5; int motif = 0;  // gate
    double hz = 1, derive = 0;                         // gate libre (+ duree)
    double tranche = 0.5, hauteur = 0, jeu = 1, chute = 0; // stutter
    double forme = 0, ferme = 0, reso = 0;             // filtre (+ reso filtre+disto)
    double drive = 0, caractere = 0, coupure = 6000;   // disto, filtre+disto
    double temps = 1, feedback = 0;                    // delai
    double bits = 10, rateCrush = 12000;               // crush
};

inline double lin (double a, double b, double t) { return a + (b - a) * t; }
inline double expo (double a, double b, double t) { return a * std::pow (b / a, t); }
inline double u01 (double u) { return (u + 1) * 0.5; }
template <size_t N>
double cran (const double (&liste)[N], double t)
{
    const auto i = std::min ((int) N - 1, (int) std::floor (clamp (t, 0, 1) * (double) N));
    return liste[i];
}
constexpr int MOTIF_CODE[5] = { 4, 3, 0, 2, 1 };

/** Ce que fait chaque zone selon u (balayage) et b (profondeur). Identique a REGLAGES du prototype. */
inline Reglages reglages (int z, double u, double b)
{
    Reglages s;
    switch (z)
    {
        case zStretch: { const double r[] = { 1, 0.5, 0.25, 0.125 }; s.rate = cran (r, b); s.grain = expo (6, 300, u01 (u)); break; }
        case zStretch2: { const double r[] = { 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125 }; s.rate = cran (r, u01 (u)); s.grain = expo (8, 140, b); break; }
        case zGate: { const double d[] = { 0.5, 0.25, 1.0 / 6, 0.125 }; s.division = cran (d, b); s.motif = MOTIF_CODE[(int) std::lround ((u + 1) * 2)]; s.duree = 0.5; break; }
        case zGate2: { const double d[] = { 1, 0.5, 1.0 / 3, 0.25, 1.0 / 6 }; s.division = cran (d, u01 (u)); s.motif = 0; s.duree = lin (0.6, 0.1, b); break; }
        case zGate3: s.hz = expo (90, 0.3, u01 (clamp (u * 1.5, -1, 1))); s.derive = b; s.duree = lin (0.6, 0.3, b); break;
        case zStutter: { const double t[] = { 0.5, 0.25, 0.125, 0.0625 }; s.tranche = cran (t, b); s.hauteur = 1.5 * u; s.jeu = 1; s.chute = 0; break; }
        case zStutter2: { const double t[] = { 1, 0.5, 1.0 / 3, 0.25, 1.0 / 6 }; s.tranche = cran (t, u01 (u)); s.hauteur = -1.5 * b; s.jeu = lin (1, 0.35, b); s.chute = lin (0, 0.45, b); break; }
        case zFiltre: s.forme = u; s.ferme = b; s.reso = 0.15 + 0.5 * b * b; break;
        case zDisto: s.drive = lin (2, 26, b); s.caractere = u01 (u); break;
        case zFiltreDisto: s.coupure = expo (150, 6000, u01 (u)); s.drive = lin (3, 22, b); s.reso = 0.6 * b * b; break;
        case zDelai: s.temps = expo (0.4, 60, u01 (clamp (u * 1.8, -1, 1))); s.feedback = lin (0.3, 0.95, std::sqrt (b)); break;
        case zCrush: s.bits = lin (10, 1.5, b); s.rateCrush = expo (12000, 500, u01 (u)); break;
        default: break;
    }
    return s;
}

//==============================================================================
// Effets. Chacun recoit le bloc (L, R), n, la position en noires au debut du bloc, les echantillons par noire,
// et son dosage k echantillon par echantillon (0 = neutre, 1 = plein).

/** Stretch : port direct de IDGems Stretch (StretchEngine.h), sans ses filtres. */
class Stretch
{
public:
    static constexpr bool memoire = true;

    void prepare (double rate)
    {
        sr = rate;
        buf.allocate ((int) std::ceil (sr * 2.5) + 1024);
        maxXf = std::max (8.0, sr * 0.003);
        maxG = sr;
        const auto cap = (size_t) std::ceil (maxG + maxXf + 64);
        for (auto* lp : { &a, &b })
        {
            lp->d[0].assign (cap, 0.0f);
            lp->d[1].assign (cap, 0.0f);
        }
        cur = &a; old = &b;
        reset();
    }
    void reset() { buf.clear(); t = 0; relancer(); }
    /** Repart de zero en gardant la memoire (rien a vider : c'est sans cout, utilisable dans le fil audio). */
    void relancer()
    {
        hasStep = false; lastStep = 0; looping = false; oldActive = false;
        gSm = -1; fadePos = 0; xf = 64; loopStart = 0;
    }
    /** Hors service : la memoire suit quand meme le son, pour repartir sans rejouer du vieux son. */
    void ecrire (const float* L, const float* R, int n) { for (int i = 0; i < n; ++i) buf.write (t++, L[i], R[i]); }

    void process (float* L, float* R, int n, double beatPos, double spb, const float* k, double rateBeats, double grainHz)
    {
        const double rate = std::max (1.0 / 64, rateBeats);
        const double gTarget = clamp (sr / std::max (1.0, grainHz), 16, maxG);
        if (gSm <= 0) gSm = gTarget;
        const double gCoef = 1 - std::exp (-1 / (0.010 * sr)), logT = std::log (gTarget);
        double o[2];
        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = R[i];
            buf.write (t, inL, inR);
            const double gV = std::exp (std::log (gSm) + gCoef * (logT - std::log (gSm)));
            gSm += clamp (gV - gSm, -2, 2);
            const double Gl = gSm;
            const int64_t step = floorI ((beatPos + i / spb) / rate);
            if (! hasStep || step != lastStep)
            {
                hasStep = true; lastStep = step;
                const double capture = std::min (Gl, rate * spb * 0.5);
                xf = std::max (1.0, std::min ({ maxXf, capture * 0.5, Gl * 0.25 }));
                if (looping) { std::swap (cur, old); oldActive = true; }
                looping = false; fadePos = 0;
                loopStart = t + (int64_t) std::lround (capture);
            }
            if (! looping && t >= loopStart)
            {
                looping = true; oldActive = false; startLoop (*cur, t, xf);
            }
            feed (*cur);
            double l, r;
            if (looping)
            {
                loopSample (*cur, Gl, o); l = o[0]; r = o[1]; advance (*cur, Gl);
            }
            else
            {
                l = inL; r = inR;
                if (oldActive)
                {
                    fadePos += 1;
                    const double a1 = std::min (1.0, fadePos / xf);
                    const double gIn = std::sin (0.5 * PI * a1), gOld = std::cos (0.5 * PI * a1);
                    loopSample (*old, Gl, o); advance (*old, Gl);
                    l = inL * gIn + o[0] * gOld; r = inR * gIn + o[1] * gOld;
                    if (a1 >= 1) oldActive = false;
                }
            }
            const double w = k[i];
            L[i] = (float) (inL + (l - inL) * w); R[i] = (float) (inR + (r - inR) * w);
            ++t;
        }
    }

private:
    struct Loop
    {
        std::vector<float> d[2];
        int64_t base = 0, filled = 0, needed = 0;
        double end = 0, p = 0, xf = 1;
    };

    float at (const Loop& lp, int c, int64_t abs) const
    {
        const int64_t i = std::clamp<int64_t> (abs - lp.base, 0, std::max<int64_t> (0, lp.filled - 1));
        return lp.d[c][(size_t) i];
    }
    double readLoop (const Loop& lp, int c, double pos) const
    {
        const int64_t i = floorI (pos);
        const double f = pos - (double) i;
        const double xm1 = at (lp, c, i - 1), x0 = at (lp, c, i), x1 = at (lp, c, i + 1), x2 = at (lp, c, i + 2);
        const double c1 = 0.5 * (x1 - xm1), c2 = xm1 - 2.5 * x0 + 2 * x1 - 0.5 * x2, c3 = 0.5 * (x2 - xm1) + 1.5 * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
    void startLoop (Loop& lp, int64_t end, double fade)
    {
        lp.end = (double) end; lp.p = 0; lp.xf = fade;
        lp.base = floorI ((double) end - maxG) - 4;
        lp.needed = std::min<int64_t> ((int64_t) lp.d[0].size(), (int64_t) std::ceil (maxG + maxXf) + 12);
        lp.filled = 0;
        while (lp.filled < lp.needed && lp.base + lp.filled <= t)
        {
            const int64_t abs = lp.base + lp.filled;
            lp.d[0][(size_t) lp.filled] = buf.at (0, abs); lp.d[1][(size_t) lp.filled] = buf.at (1, abs);
            ++lp.filled;
        }
    }
    void feed (Loop& lp)
    {
        if (! looping || lp.filled >= lp.needed || lp.base + lp.filled != t) return;
        lp.d[0][(size_t) lp.filled] = buf.at (0, t); lp.d[1][(size_t) lp.filled] = buf.at (1, t);
        ++lp.filled;
    }
    void loopSample (const Loop& lp, double Gl, double* o) const
    {
        const double inLoop = lp.p * Gl, pos = lp.end - Gl + inLoop;
        double l = readLoop (lp, 0, pos), r = readLoop (lp, 1, pos);
        const double fade = std::min (lp.xf, Gl * 0.25);
        if (inLoop < fade)
        {
            const double w = 0.5 - 0.5 * std::cos (PI * (inLoop / fade));
            const double al = readLoop (lp, 0, pos + Gl), ar = readLoop (lp, 1, pos + Gl);
            l = al + (l - al) * w; r = ar + (r - ar) * w;
        }
        o[0] = l; o[1] = r;
    }
    static void advance (Loop& lp, double Gl) { lp.p += 1 / Gl; if (lp.p >= 1) lp.p -= std::floor (lp.p); }

    double sr = 48000, maxXf = 8, maxG = 48000, gSm = -1, fadePos = 0, xf = 64;
    Ring buf;
    Loop a, b;
    Loop* cur = &a;
    Loop* old = &b;
    int64_t t = 0, lastStep = 0, loopStart = 0;
    bool hasStep = false, looping = false, oldActive = false;
};

/** Stutter : d'apres IDGems Stutter (capture une tranche et la repete), relance calee au tempo. Sans clic : reglages
    figes a la capture, chaque repetition entre en fondu pendant que la precedente continue, relance en fondu croise. */
class Stutter
{
public:
    static constexpr bool memoire = true;

    void prepare (double rate) { sr = rate; buf.allocate ((int) std::ceil (sr * 6)); reset(); }
    void reset() { buf.clear(); t = 0; relancer(); }
    /** Repart de zero en gardant la memoire (rien a vider : c'est sans cout, utilisable dans le fil audio). */
    void relancer() { hasIdx = false; lastIdx = 0; cur.actif = false; old.actif = false; xo = 0; }
    /** Hors service : la memoire suit quand meme le son, pour repartir sans rejouer du vieux son. */
    void ecrire (const float* L, const float* R, int n) { for (int i = 0; i < n; ++i) buf.write (t++, L[i], R[i]); }

    void process (float* L, float* R, int n, double beatPos, double spb, const float* k, double divBeats, double relanceBeats,
                  double hauteur, double jeu, double chute)
    {
        const double fade = std::max (16.0, (double) std::lround (0.005 * sr));
        const double relance = std::max (relanceBeats, divBeats * 2);
        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = R[i];
            buf.write (t, inL, inR);
            const int64_t idx = floorI ((beatPos + i / spb) / relance);
            if (! hasIdx || idx != lastIdx)
            {
                hasIdx = true; lastIdx = idx;
                if (cur.actif) { old = cur; xo = fade; }
                cur.trig = t; cur.since = 0; cur.slice = clamp (divBeats * spb, 4 * fade, buf.size * 0.2);
                cur.h = hauteur; cur.jeu = jeu; cur.chute = chute; cur.actif = true;
            }
            const double f = std::min (fade, cur.slice * 0.25);
            double l = lire (cur, 0, f), r = lire (cur, 1, f);
            if (xo > 0)
            {
                const double w = std::sin (0.5 * PI * (1 - xo / fade)), fo = std::min (fade, old.slice * 0.25);
                l = l * w * w + lire (old, 0, fo) * (1 - w * w);
                r = r * w * w + lire (old, 1, fo) * (1 - w * w);
                old.since++; xo--;
            }
            if (cur.since < (1 << 30)) cur.since++;
            const double w = k[i];
            L[i] = (float) (inL + (l - inL) * w); R[i] = (float) (inR + (r - inR) * w);
            ++t;
        }
    }

private:
    struct Voix { int64_t trig = 0, since = 0; double slice = 0, h = 0, jeu = 1, chute = 0; bool actif = false; };

    double voix (const Voix& st, int c, int64_t rep, double local, double fade) const
    {
        if (rep == 0) return buf.read (c, (double) st.trig + local);
        const double lu = local * std::pow (2.0, st.h * (double) rep / 12), amp = std::pow (1 - st.chute, (double) rep - 1);
        double g = 1;
        if (st.jeu < 1) { const double joue = st.slice * st.jeu; g = clamp ((joue + fade - local) / fade, 0, 1); }
        return g == 0 ? 0 : amp * g * buf.read (c, (double) st.trig + lu);
    }
    double lire (const Voix& st, int c, double fade) const
    {
        if (! st.actif || (double) st.since < st.slice) return buf.at (c, st.trig + st.since);
        const auto rep = floorI ((double) st.since / st.slice);
        const double local = (double) st.since - (double) rep * st.slice;
        double v = voix (st, c, rep, local, fade);
        if (local < fade)
        {
            const double w = std::sin (0.5 * PI * local / fade);
            v = v * w * w + voix (st, c, rep - 1, st.slice + local, fade) * (1 - w * w);
        }
        return v;
    }

    double sr = 48000, xo = 0;
    Ring buf;
    Voix cur, old;
    int64_t t = 0, lastIdx = 0;
    bool hasIdx = false;
};

/** Filtre + Disto : saturation asymetrique puis passe-bas resonant qui se ferme avec k. */
class FiltreDisto
{
public:
    static constexpr bool memoire = false;
    void prepare (double rate) { sr = rate; reset(); }
    void reset() { f[0].reset(); f[1].reset(); }
    void process (float* L, float* R, int n, const float* k, double coupure, double driveDb, double reso)
    {
        const double fmax = std::min (20000.0, sr * 0.45);
        for (int i = 0; i < n; ++i)
        {
            const double w = k[i];
            const double fc = std::exp (std::log (fmax) + (std::log (std::min (coupure, fmax)) - std::log (fmax)) * w);
            const double g = std::tan (PI * fc / sr), kk = 1 / (0.7071 + 3 * w * reso);
            const double gain = dbToGain (w * driveDb), bias = 0.25 * w, comp = 1 / std::sqrt (gain), off = std::tanh (bias);
            const double wet = std::min (1.0, w * 4);
            for (int c = 0; c < 2; ++c)
            {
                float* io = c == 0 ? L : R;
                const double x = io[i];
                const double y = (std::tanh (x * gain + bias) - off) * comp;
                const double z = f[c].tick (y, g, kk);
                io[i] = (float) (x + (z - x) * wet);
            }
        }
    }

private:
    double sr = 48000;
    Svf f[2];
};

/** Filtre seul : SVF dont on fond les sorties passe-bas / passe-bande / passe-haut (forme -1..1). */
class Filtre
{
public:
    static constexpr bool memoire = false;
    void prepare (double rate) { sr = rate; reset(); }
    void reset() { f[0].reset(); f[1].reset(); }
    void process (float* L, float* R, int n, const float* k, double forme, double ferme, double reso)
    {
        const double fmax = std::min (20000.0, sr * 0.45);
        const double wl = std::max (0.0, -forme), wh = std::max (0.0, forme), wb = 1 - std::abs (forme);
        for (int i = 0; i < n; ++i)
        {
            const double w = k[i], fe = w * ferme;
            const double fl = expo (fmax, 150, fe), fh = expo (20, 5000, fe), fb = expo (1200, 700, fe);
            const double fc = std::exp (wl * std::log (fl) + wh * std::log (fh) + wb * std::log (fb));
            const double g = std::tan (PI * std::min (fc, fmax) / sr), kk = 1 / (0.7071 + 5 * w * reso * reso);
            const double wet = smooth01 (w * 3);
            for (int c = 0; c < 2; ++c)
            {
                float* io = c == 0 ? L : R;
                const double x = io[i];
                auto& sv = f[c];
                sv.tick (x, g, kk);
                const double y = wl * sv.lp + wh * sv.hp + wb * sv.bp * (1 + reso);
                io[i] = (float) (x + (y - x) * wet);
            }
        }
    }

private:
    double sr = 48000;
    Svf f[2];
};

/** Disto seule : drive puis caractere fondu entre douce (tanh), asymetrique et repli (wavefolder). */
class Saturation
{
public:
    static constexpr bool memoire = false;
    void prepare (double rate) { sr = rate; reset(); }
    void reset() { f[0].reset(); f[1].reset(); }
    void process (float* L, float* R, int n, const float* k, double driveDb, double caractere)
    {
        const double g = std::tan (PI * std::min (16000.0, sr * 0.42) / sr);
        const double c3 = caractere * 2, wDouce = std::max (0.0, 1 - c3), wAsym = std::max (0.0, 1 - std::abs (c3 - 1)),
                     wRepli = std::max (0.0, c3 - 1);
        const double t04 = std::tanh (0.4);
        for (int i = 0; i < n; ++i)
        {
            const double w = k[i], gain = dbToGain (w * driveDb), comp = 1 / std::pow (gain, 0.6);
            const double wet = std::min (1.0, w * 4);
            for (int c = 0; c < 2; ++c)
            {
                float* io = c == 0 ? L : R;
                const double x = io[i], d = x * gain;
                const double y = wDouce * std::tanh (d) + wAsym * (std::tanh (d + 0.4) - t04) + wRepli * std::sin (d * 1.3) * 0.8;
                const double z = f[c].tick (y * comp * (1 + wRepli), g, 1.2);
                io[i] = (float) (x + (z - x) * wet);
            }
        }
    }

private:
    double sr = 48000;
    Svf f[2];
};

/** Delai court a feedback : sous ~25 ms un filtre en peigne (note = 1/temps), au-dessus des echos. Sortie 100 % retardee. */
class Delai
{
public:
    static constexpr bool memoire = true;
    void prepare (double rate) { sr = rate; buf.allocate ((int) std::ceil (sr * 0.1) + 8); reset(); }
    void reset() { buf.clear(); t = 0; d = 0; fb = 0; f[0].reset(); f[1].reset(); }
    void process (float* L, float* R, int n, const float* k, double tempsMs, double feedback)
    {
        const double cible = clamp (tempsMs * 0.001 * sr, 4, buf.size - 8), a = 1 - std::exp (-1 / (0.060 * sr));
        if (d == 0) d = cible;
        const double gh = std::tan (PI * std::min (9000.0, sr * 0.42) / sr);
        for (int i = 0; i < n; ++i)
        {
            const double w = k[i];
            d = std::exp (std::log (d) + a * (std::log (cible) - std::log (d)));
            fb += a * (feedback * w - fb);
            const double comp = 0.5 + 0.5 * std::sqrt (1 - fb * 0.95);
            const double inL = L[i], inR = R[i];
            const double dl = buf.read (0, (double) t - d), dr = buf.read (1, (double) t - d * 1.006);
            const double fl = f[0].tick (dl, gh, 1.2), fr = f[1].tick (dr, gh, 1.2);
            const double sl = std::tanh (fl), sr2 = std::tanh (fr);
            buf.write (t, (float) (inL + fb * sl), (float) (inR + fb * sr2));
            const double wet = smooth01 (w * 6);
            L[i] = (float) (inL + (sl * comp - inL) * wet); R[i] = (float) (inR + (sr2 * comp - inR) * wet);
            ++t;
        }
    }

private:
    double sr = 48000, d = 0, fb = 0;
    Ring buf;
    Svf f[2];
    int64_t t = 0;
};

/** Gate libre : hachage en Hz, sans tempo. Vitesse qui glisse (~0,4 s) et derive seule (bruit lisse seme). */
class GateLibre
{
public:
    static constexpr bool memoire = false;
    void prepare (double rate) { sr = rate; reset(); }
    void reset() { ph = 0; v = 0; g = 1; t = 0; }
    static double bruit (double x)
    {
        const double i = std::floor (x), f = x - i, u = f * f * (3 - 2 * f);
        const auto ii = (int32_t) (int64_t) i;
        const double a = hash01 ((uint32_t) ii * 747796405u + 12345u), b = hash01 ((uint32_t) (ii + 1) * 747796405u + 12345u);
        return (a + (b - a) * u) * 2 - 1;
    }
    void process (float* L, float* R, int n, const float* k, double hz, double derive, double duree)
    {
        if (v == 0) v = hz;
        const double a = 1 - std::exp (-1 / (0.4 * sr)), ag = std::exp (-1 / (std::min (0.003, 0.15 / v) * sr));
        for (int i = 0; i < n; ++i)
        {
            v = std::exp (std::log (v) + a * (std::log (hz) - std::log (v)));
            const double dd = std::pow (2.0, derive * bruit ((double) t / sr * 0.6));
            ph += v * dd / sr; if (ph >= 1) ph -= std::floor (ph);
            const double target = ph < duree ? 1 : 0;
            g = target + (g - target) * ag;
            // 100 % d'effet des qu'on entre dans la zone (dosage 17 %) : les trous sont des vrais silences
            const double gain = 1 - smooth01 (k[i] * 6) * (1 - g);
            L[i] = (float) (L[i] * gain); R[i] = (float) (R[i] * gain);
            ++t;
        }
    }
    double ouverture() const { return g; }

private:
    double sr = 48000, ph = 0, v = 0, g = 1;
    int64_t t = 0;
};

/** Crush : le coeur de CCB Crush (CrushProcessor.cpp). k va de 16 bits / frequence de l'hote vers la zone. */
class Crush
{
public:
    static constexpr bool memoire = false;
    void prepare (double rate) { sr = rate; reset(); }
    void reset() { for (auto& c : ch) { for (auto& f : c.aa) f.reset(); for (auto& f : c.rec) f.reset(); c.phase = 1; c.held = 0; } }
    static double quantize (double x, double bits)
    {
        if (std::abs (x) < 1e-7) return 0;
        const double H = 0.5 * std::pow (2.0, clamp (bits, 1, 24)), kmax = std::max (0.0, std::floor (H - 0.5));
        const double q = clamp (std::floor (x * H), -kmax - 1, kmax);
        return (q + 0.5) / H;
    }
    void process (float* L, float* R, int n, const float* k, double bitsZone, double rateZone)
    {
        const double fs = sr, alias = 0.5, aliasCube = alias * alias * alias, nyq = 0.46 * fs;
        const double k1 = 1 / 0.5412, k2 = 1 / 1.3066;
        for (int i = 0; i < n; ++i)
        {
            const double w = k[i];
            const double bits = 16 + (bitsZone - 16) * w;
            const double rate = std::exp (std::log (fs) + (std::log (std::min (rateZone, fs)) - std::log (fs)) * w);
            const double rateFade = clamp ((fs - rate) / (0.1 * fs), 0, 1);
            const double fc = std::min (nyq, 0.45 * rate * std::pow (2.0, 3 * alias));
            const double gc = std::tan (PI * fc / fs), wAA = (1 - aliasCube) * rateFade, inc = std::min (1.0, rate / fs);
            const double wet = std::min (1.0, w * 4);
            for (int c = 0; c < 2; ++c)
            {
                auto& s = ch[c];
                float* io = c == 0 ? L : R;
                const double x = io[i];
                const double aa = s.aa[1].tick (s.aa[0].tick (x, gc, k1), gc, k2);
                const double xa = x + wAA * (aa - x);
                s.phase += inc;
                if (s.phase >= 1) { s.phase -= 1; s.held = quantize (xa, bits); }
                const double rec = s.rec[1].tick (s.rec[0].tick (s.held, gc, k1), gc, k2);
                const double y = s.held + wAA * (rec - s.held);
                io[i] = (float) (x + (y - x) * wet);
            }
        }
    }

private:
    struct Canal { Svf aa[2], rec[2]; double phase = 1, held = 0; };
    double sr = 48000;
    Canal ch[2];
};

/** Gate : port de IDGems Gate (trance gate, motifs euclidiens), profondeur = k. */
class Gate
{
public:
    static constexpr bool memoire = false;
    void prepare (double rate) { sr = rate; reset(); }
    void reset() { g = 1; }
    static bool stepOn (int pattern, int64_t step)
    {
        auto eu = [] (int64_t i, int64_t kk, int64_t nn) { return ((((i % nn) + nn) % nn) * kk) % nn < kk; };
        switch (pattern)
        {
            case 0: return true;
            case 1: return eu (step, 3, 8);
            case 2: return eu (step, 5, 8);
            case 3: return eu (step, 7, 16);
            default: return hash01 ((uint32_t) ((((step % 16) + 16) % 16) * 2654435761u + 77u)) > 0.4;
        }
    }
    void process (float* L, float* R, int n, double beatPos, double spb, const float* k, double divBeats, int motif, double duree)
    {
        const double tau = (0.5 + 0.15 * 40) * 0.001 * sr, a = std::exp (-1 / tau);
        for (int i = 0; i < n; ++i)
        {
            const double pos = (beatPos + i / spb) / divBeats;
            const int64_t step = floorI (pos);
            const double frac = pos - (double) step;
            const double target = (stepOn (motif, step) && frac < duree) ? 1 : 0;
            g = target + (g - target) * a;
            const double gain = 1 - k[i] * (1 - g);
            L[i] = (float) (L[i] * gain); R[i] = (float) (R[i] * gain);
        }
    }

private:
    double sr = 48000, g = 1;
};


//==============================================================================
/** Le plugin entier : la chaine, la carte, le lissage, la compensation de volume, le limiteur. Aucune latence.
    Le travail se fait par sous-blocs de 32 echantillons cales sur le temps absolu : le resultat ne depend pas
    de la taille des blocs de l'hote. Tout est reserve dans prepare() pour 16 quartiers. */
class Moteur
{
public:
    static constexpr int SUB = 32;

    void prepare (double rate)
    {
        sr = rate;
        for (auto& p : postes)
        {
            p.filtre.prepare (sr); p.disto.prepare (sr); p.filtreDisto.prepare (sr); p.delai.prepare (sr);
            p.crush.prepare (sr); p.gate.prepare (sr); p.gate3.prepare (sr);
        }
        for (auto& s : stretchs) s.prepare (sr);
        for (auto& s : stutters) s.prepare (sr);
        reset();
    }

    void reset()
    {
        if (attente) { cfg = suivante; attente = false; }
        appliquer (true);
        ppq = 0; pos = 0;
        xs = px; ys = py; fs = pfondu;
        kPrev.fill (0); kTarget.fill (0);
        mixS = pmix; outS = dbToGain (psortie); cfgG = 1;
        msSec = 0; msFx = 0; compDb = 0; compCible = 0;
        for (int z = 0; z < maxQuartiers; ++z) reg[(size_t) z] = reglages (cfg.zone[(size_t) z], 0, 0);
    }

    void setPoint (double x, double y) { px = x; py = y; }
    void setMix (double m) { pmix = m; }
    void setSortie (double db) { psortie = db; }
    void setFondu (double f) { pfondu = clamp (f, 0, 1); }
    void setTempo (double b) { bpm = clamp (b, 20, 999); }
    /** Position de l'hote en noires (debut du bloc) : recale la phase des effets rythmiques. */
    void setPpq (double p) { ppq = p; }
    /** Nouvelle configuration des quartiers. En cours de jeu, l'effet s'efface (20 ms), change, puis revient :
        pas de clic. Une configuration invalide est ignoree. */
    void setConfig (const Config& c)
    {
        if (! c.valide()) return;
        if (c == (attente ? suivante : cfg)) return;
        if (c == cfg) { attente = false; return; }
        suivante = c;
        attente = true;
    }

    void process (const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        int off = 0;
        while (off < n)
        {
            if (pos == 0) nouveauSousBloc();
            const int m = std::min (n - off, SUB - pos);
            chunk (inL + off, inR + off, outL + off, outR + off, m);
            off += m;
            pos = (pos + m) % SUB;
        }
    }

    const Config& config() const { return cfg; }
    float dosage (int q) const { return kPrev[(size_t) q]; }
    double ouverture (int q) const { return postes[(size_t) q].gate3.ouverture(); }
    double positionNoires() const { return ppq; }

    /** Limiteur de securite : rien de non fini, plafond doux a 0 dBFS (n'agit qu'au-dessus de -0,7 dBFS). */
    static float securite (double x)
    {
        if (! std::isfinite (x)) return 0.0f;
        const double ax = std::abs (x);
        if (ax <= 0.92) return (float) x;
        return (float) ((x < 0 ? -1 : 1) * (0.92 + 0.08 * std::tanh ((ax - 0.92) / 0.08)));
    }

    bool compense = true; // compensation de volume (coupee seulement pour mesurer les clics)

private:
    /** Un quartier : ses effets sans grosse memoire, et l'indice de son Stretch ou Stutter dans la reserve. */
    struct Poste
    {
        Filtre filtre;
        Saturation disto;
        FiltreDisto filtreDisto;
        Delai delai;
        Crush crush;
        Gate gate;
        GateLibre gate3;
        int memoire = -1;
    };

    /** Prend cfg en compte : reserve, ordre de la chaine, effets remis a neuf. Hors remise a zero complete, un
        Stretch ou un Stutter de la reserve n'est vide que s'il change de quartier ou d'effet (vider coute cher). */
    void appliquer (bool tout)
    {
        int nStretch = 0, nStutter = 0;
        std::array<int, maxMemoire> sStretch, sStutter;
        sStretch.fill (-1); sStutter.fill (-1);
        for (int q = 0; q < maxQuartiers; ++q)
        {
            auto& p = postes[(size_t) q];
            p.filtre.reset(); p.disto.reset(); p.filtreDisto.reset(); p.delai.reset(); p.crush.reset();
            p.gate.reset(); p.gate3.reset();
            p.memoire = -1;
            if (q >= cfg.n) continue;
            const auto t = zones()[(size_t) cfg.zone[(size_t) q]].type;
            const int sert = q * nZones + cfg.zone[(size_t) q];
            if (t == Type::stretch) { p.memoire = nStretch; sStretch[(size_t) nStretch++] = sert; }
            if (t == Type::stutter) { p.memoire = nStutter; sStutter[(size_t) nStutter++] = sert; }
        }
        for (int i = 0; i < maxMemoire; ++i)
        {
            auto& st = stretchs[(size_t) i];
            auto& su = stutters[(size_t) i];
            if (tout) { st.reset(); su.reset(); continue; }
            if (sStretch[(size_t) i] != serviStretch[(size_t) i]) st.relancer();
            if (sStutter[(size_t) i] != serviStutter[(size_t) i]) su.relancer();
        }
        serviStretch = sStretch;
        serviStutter = sStutter;
        // la chaine suit la famille de l'effet (repetitions, couleur, decoupe), pas sa place sur le pad
        for (int q = 0; q < maxQuartiers; ++q) chaine[(size_t) q] = q;
        std::stable_sort (chaine.begin(), chaine.begin() + cfg.n,
                          [this] (int a, int b) { return rangChaine (cfg.zone[(size_t) a]) < rangChaine (cfg.zone[(size_t) b]); });
    }

    void nouveauSousBloc()
    {
        // changement de configuration : on attend que l'effet soit efface (fondu de 4 ms vers le son d'origine)
        if (attente && cfgG < 1.0e-3)
        {
            cfg = suivante;
            attente = false;
            appliquer (false);
            kPrev.fill (0);
        }
        const double a = 1 - std::exp (-(double) SUB / (0.030 * sr));
        xs += (px - xs) * a; ys += (py - ys) * a; fs += (pfondu - fs) * a;
        std::array<float, maxQuartiers> u {};
        kTarget.fill (0);
        const double b = carte (xs, ys, cfg.n, fs, kTarget, &u);
        kTot = 0; kGate = 0;
        for (int q = 0; q < maxQuartiers; ++q)
        {
            if (q < cfg.n) reg[(size_t) q] = reglages (cfg.zone[(size_t) q], u[(size_t) q], b);
            const float k0 = kPrev[(size_t) q], k1 = kTarget[(size_t) q];
            for (int i = 0; i < SUB; ++i) kRamp[(size_t) q][(size_t) i] = k0 + (k1 - k0) * (float) (i + 1) / (float) SUB;
            kPrev[(size_t) q] = k1;
            if (q >= cfg.n) continue;
            kTot += k1;
            const auto t = zones()[(size_t) cfg.zone[(size_t) q]].type;
            if (t == Type::gate || t == Type::gatelibre) kGate += k1;
        }
        // compensation de volume : cible calculee une fois par sous-bloc
        double cible = 0;
        if (kTot > 1e-4 && msSec > 2e-7 && msFx > 1e-9)
        {
            const double part = 1 - 0.5 * kGate / kTot; // gates compensees a moitie : le trou doit s'entendre
            cible = clamp (10 * std::log10 (msSec / msFx), -12, 12) * part * std::min (1.0, kTot);
        }
        else if (msSec <= 2e-7)
            cible = compDb; // silence : on garde le gain
        if (! compense) cible = 0;
        compCible = cible;
        compCoef = 1 - std::exp (-1 / ((cible < compDb ? 0.05 : 0.25) * sr));
        msCoef = 1 - std::exp (-1 / (0.4 * sr));
        mixCoef = 1 - std::exp (-1 / (0.020 * sr));
    }

    void chunk (const float* inL, const float* inR, float* outL, float* outR, int m)
    {
        const double spb = sr * 60 / bpm;
        float* L = bl.data();
        float* R = br.data();
        for (int i = 0; i < m; ++i) { L[i] = dl[(size_t) i] = inL[i]; R[i] = dr[(size_t) i] = inR[i]; }
        const double beat = ppq;
        for (int i = 0; i < maxMemoire; ++i)
        {
            if (serviStretch[(size_t) i] < 0) stretchs[(size_t) i].ecrire (L, R, m);
            if (serviStutter[(size_t) i] < 0) stutters[(size_t) i].ecrire (L, R, m);
        }
        for (int j = 0; j < cfg.n; ++j)
        {
            const int q = chaine[(size_t) j];
            auto& p = postes[(size_t) q];
            const float* k = kRamp[(size_t) q].data() + pos;
            const auto& s = reg[(size_t) q];
            const bool muet = k[0] == 0.0f && k[m - 1] == 0.0f;
            switch (zones()[(size_t) cfg.zone[(size_t) q]].type)
            {
                case Type::stutter: stutters[(size_t) p.memoire].process (L, R, m, beat, spb, k, s.tranche, 1, s.hauteur, s.jeu, s.chute); break;
                case Type::stretch: stretchs[(size_t) p.memoire].process (L, R, m, beat, spb, k, s.rate, s.grain); break;
                case Type::delai: p.delai.process (L, R, m, k, s.temps, s.feedback); break;
                // sans memoire : rien a faire hors de son quartier
                case Type::gate: if (! muet) p.gate.process (L, R, m, beat, spb, k, s.division, s.motif, s.duree); break;
                case Type::gatelibre: if (! muet) p.gate3.process (L, R, m, k, s.hz, s.derive, s.duree); break;
                case Type::filtre: if (! muet) p.filtre.process (L, R, m, k, s.forme, s.ferme, s.reso); break;
                case Type::disto: if (! muet) p.disto.process (L, R, m, k, s.drive, s.caractere); break;
                case Type::filtredisto: if (! muet) p.filtreDisto.process (L, R, m, k, s.coupure, s.drive, s.reso); break;
                case Type::crush: if (! muet) p.crush.process (L, R, m, k, s.bits, s.rateCrush); break;
            }
        }
        const double gSortie = dbToGain (psortie);
        const double cfgCible = attente ? 0.0 : 1.0, cfgCoef = 1 - std::exp (-1 / (0.004 * sr));
        for (int i = 0; i < m; ++i)
        {
            const double dL = dl[(size_t) i], dR = dr[(size_t) i];
            // volume : la zone ressort au niveau du son d'origine (moyennes lentes, ~0,4 s)
            msSec += (dL * dL + dR * dR - msSec) * msCoef;
            msFx += ((double) L[i] * L[i] + (double) R[i] * R[i] - msFx) * msCoef;
            compDb += (compCible - compDb) * compCoef;
            const double c = dbToGain (compDb);
            mixS += (pmix - mixS) * mixCoef;
            cfgG += (cfgCible - cfgG) * cfgCoef;
            outS += (gSortie - outS) * mixCoef;
            const double wl = L[i] * c, wr = R[i] * c;
            const double w = mixS * cfgG;
            outL[i] = securite ((dL + (wl - dL) * w) * outS);
            outR[i] = securite ((dR + (wr - dR) * w) * outS);
        }
        ppq += m / spb;
    }

    double sr = 48000, bpm = 120, ppq = 0;
    double px = 0.5, py = 0.5, pmix = 1, psortie = 0, pfondu = 0.5;
    double xs = 0.5, ys = 0.5, fs = 0.5, mixS = 1, outS = 1, cfgG = 1;
    double msSec = 0, msFx = 0, compDb = 0, compCible = 0, compCoef = 0, msCoef = 0, mixCoef = 0, kTot = 0, kGate = 0;
    int pos = 0;
    Config cfg = Config::usine(), suivante = Config::usine();
    bool attente = false;
    std::array<int, maxQuartiers> chaine {};
    std::array<int, maxMemoire> serviStretch {}, serviStutter {}; // quartier * nZones + effet servi par chaque reserve
    std::array<float, maxQuartiers> kPrev {}, kTarget {};
    std::array<std::array<float, SUB>, maxQuartiers> kRamp {};
    std::array<Reglages, maxQuartiers> reg {};
    std::array<float, SUB> bl {}, br {}, dl {}, dr {};

    std::array<Poste, maxQuartiers> postes;
    std::array<Stretch, maxMemoire> stretchs;
    std::array<Stutter, maxMemoire> stutters;
};
} // namespace derive
