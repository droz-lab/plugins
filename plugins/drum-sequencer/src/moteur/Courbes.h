// Courbes CC (0.8) : portage de newCC / genCC / ccVal / pCurve du prototype (prototype-grille.html).
// Generees avec le groove selon la famille du style, conscientes de la forme, des fills, des silences et des accents,
// ou dessinees au crayon. Sortie : des CC, et des notes transposees pour le pitch.
#pragma once

#include "Generateur.h"

namespace dds
{
namespace courbes
{
enum Param : uint8_t { pitch, filtre, decay, volume, pan, effet, ccLibre, nbParams };
enum Forme : uint8_t { rampe, lfo, pas, accents, souffle, dessin, nbFormes };
enum Groupe : uint8_t { gKs, gKicks, gSnares, gHats, gPercus, gTout, nbGroupes };
constexpr uint8_t ciblePiste = 16; // cible = 16 + v

struct DefParam
{
    int cc, lo, hi;
    Forme formes[4];
    int nbFormes;
};
// CPAR du prototype
inline constexpr DefParam CPAR[nbParams] = {
    { 0, 40, 88, { pas, lfo, rampe }, 3 },              // Pitch (pas de CC : notes transposees)
    { 74, 50, 127, { rampe, lfo, souffle, pas }, 4 },   // Filtre
    { 72, 30, 110, { accents, pas, lfo }, 3 },          // Decay
    { 7, 70, 127, { accents, lfo, pas }, 3 },           // Volume
    { 10, 34, 94, { lfo, pas }, 2 },                    // Pan
    { 91, 0, 100, { souffle, rampe }, 2 },              // Effet (envoi)
    { 20, 20, 110, { lfo, rampe, pas }, 3 },            // CC libre
};
inline constexpr const char* NOMS_PARAM[nbParams] = { "Pitch", "Filtre", "Decay", "Volume", "Panoramique", "Effet (envoi)", "CC libre" };
inline constexpr const char* NOMS_FORME[nbFormes] = { "Rampe sur le cycle", "LFO", "Pas par temps", "Suit les accents", "Souffle (fills, silences)", "Dessin (crayon)" };
inline constexpr const char* NOMS_GROUPE[nbGroupes] = { "Kick + snare", "Kicks (kick + ghost)", "Snares (snare + ghost)", "Hats", "Percussions", "Tout le kit" };

/** La courbe parle-t-elle a cette piste ? (tgLanes du prototype) */
inline bool vise (const Courbe& c, const Kit& kit, int v) noexcept
{
    if (c.cible >= ciblePiste)
        return v == c.cible - ciblePiste;
    switch (c.cible)
    {
        case gKs: return v <= 3;
        case gKicks: return v <= 1;
        case gSnares: return v == 2 || v == 3;
        case gHats: return v >= 4 && v <= 7;
        case gPercus: return v >= 8 && ! (kit.son[v] != nullptr && std::strcmp (kit.son[v], "crash") == 0);
        default: return true;
    }
}

/** newCC du prototype. */
inline Courbe nouvelle (uint8_t par, uint8_t cible, int64_t sd, int forme = -1) noexcept
{
    const auto& P = CPAR[par < nbParams ? par : ccLibre];
    const auto r = [sd] (int k) { return hash (sd, k, 991); };
    Courbe c;
    c.par = par;
    c.cible = cible;
    c.cc = static_cast<uint8_t> (P.cc);
    c.forme = static_cast<uint8_t> (forme >= 0 ? forme : P.formes[entier (r (1) * P.nbFormes)]);
    c.lo = static_cast<uint8_t> (std::floor (P.lo + (P.hi - P.lo) * 0.12 * r (2) + 0.5));
    c.hi = static_cast<uint8_t> (std::floor (P.hi - (P.hi - P.lo) * 0.12 * r (3) + 0.5));
    static constexpr int RNG[] = { 2, 5, 7, 12 };
    c.rng = static_cast<uint8_t> (par == pitch ? RNG[entier (r (8) * 4)] : 12);
    static constexpr double PER[] = { 0.75, 1.0, 2.0, 0.5 };
    c.per = PER[entier (r (4) * 4)];
    c.k = 0.7 + 1.6 * r (5);
    c.ph = r (6) * 6.28;
    c.sd = 1 + entier (r (7) * 9999);
    c.on = 1;
    return c;
}

// CCP du prototype : presets par famille (a qui la courbe parle, quoi, avec quelles formes)
struct Preset
{
    uint8_t cible, par;
    Forme formes[2];
    int nbFormes;
};
struct PresetsFamille
{
    const char* famille;
    Preset p[2];
};
inline constexpr PresetsFamille CCP[] = {
    { "Downtempo", { { gHats, decay, { souffle }, 1 }, { gPercus, filtre, { lfo }, 1 } } },
    { "Trap / Drill", { { gHats, pitch, { pas }, 1 }, { gHats, decay, { accents }, 1 } } },
    { "Bass music", { { gSnares, effet, { souffle }, 1 }, { gHats, pitch, { pas, lfo }, 2 } } },
    { "Hip-hop", { { gHats, decay, { accents }, 1 }, { gSnares, effet, { souffle }, 1 } } },
    { "House / Garage", { { gHats, decay, { lfo }, 1 }, { gPercus, filtre, { rampe, lfo }, 2 } } },
    { "Techno", { { gHats, filtre, { rampe, lfo }, 2 }, { gPercus, effet, { souffle }, 1 } } },
    { "Trance / Psy", { { gTout, filtre, { rampe }, 1 }, { gHats, decay, { lfo }, 1 } } },
    { "Afro / Amapiano", { { gPercus, filtre, { lfo }, 1 }, { gHats, decay, { accents }, 1 } } },
    { "Rock / M\xc3\xa9tal", { { gTout, effet, { souffle }, 1 }, { gHats, decay, { accents }, 1 } } },
    { "Funk / Soul", { { gHats, decay, { accents }, 1 }, { gSnares, effet, { souffle }, 1 } } },
    { "", { { gHats, decay, { accents }, 1 }, { gPercus, pan, { lfo }, 1 } } },
};

/** genCC du prototype : les courbes du style. */
inline int generer (const donnees::Style& st, int64_t seed, Courbe* out) noexcept
{
    const PresetsFamille* F = &CCP[sizeof (CCP) / sizeof (CCP[0]) - 1];
    for (const auto& f : CCP)
        if (f.famille[0] != 0 && std::strcmp (f.famille, st.famille) == 0)
            F = &f;
    for (int k = 0; k < 2; ++k)
    {
        const auto& p = F->p[k];
        out[k] = nouvelle (p.par, p.cible, seed + k * 31, p.formes[entier (hash (seed, k, 997) * p.nbFormes)]);
    }
    return 2;
}

/** styleDefaults du prototype : les courbes verrouillees restent, les autres viennent du style (au moins 4 places). */
inline void pourLeStyle (Courbes& cs, const donnees::Style& st, int64_t seed) noexcept
{
    Courbes n;
    for (int i = 0; i < cs.nb; ++i)
        if (cs.c[i].verrou)
            n.c[n.nb++] = cs.c[i];
    const int gardees = n.nb;
    Courbe g[2];
    const int ng = generer (st, seed, g);
    for (int k = 0; k < ng && n.nb < std::max (4, gardees) && n.nb < Courbes::max; ++k)
    {
        bool deja = false;
        for (int i = 0; i < gardees; ++i)
            deja = deja || (n.c[i].par == g[k].par && n.c[i].cible == g[k].cible);
        if (! deja)
            n.c[n.nb++] = g[k];
    }
    n.pretes = 1;
    cs = n;
}

/** Etat relu (fichier, memoire) : valeurs bornees, jamais de lecture hors tableau. */
inline void assainir (Courbes& cs) noexcept
{
    cs.nb = cs.nb < 0 ? 0 : (cs.nb > Courbes::max ? Courbes::max : cs.nb);
    for (auto& c : cs.c)
    {
        c.par = c.par < nbParams ? c.par : ccLibre;
        c.forme = c.forme < nbFormes ? c.forme : rampe;
        c.cible = (c.cible < nbGroupes || (c.cible >= ciblePiste && c.cible < ciblePiste + maxPistes)) ? c.cible : gTout;
        c.cc &= 127;
        c.lo = c.lo > 127 ? 127 : c.lo;
        c.hi = c.hi > 127 ? 127 : c.hi;
        c.rng = (c.rng < 1 || c.rng > 24) ? 12 : c.rng;
        c.nbPts = c.nbPts > 4 * maxPas ? 4 * maxPas : c.nbPts;
        for (auto& p : c.pts)
            p = std::isfinite (p) ? (p < 0.0f ? 0.0f : (p > 1.0f ? 1.0f : p)) : 0.5f;
        if (! std::isfinite (c.per) || c.per <= 0.0)
            c.per = 1.0;
        if (! std::isfinite (c.k) || c.k <= 0.0)
            c.k = 1.0;
        if (! std::isfinite (c.ph))
            c.ph = 0.0;
    }
}

/** ccVal du prototype : valeur 0..127 de la courbe au pas s de la mesure bar. */
inline int valeur (const Courbe& c, const Reglages& r, const Kit& kit, const Calques& cq, const Motif& a, const Motif& b, int bar, int s,
                   bool fillsOn) noexcept
{
    const int N = (r.pas >= 2 && r.pas <= maxPas) ? r.pas : 16, bt = pasParTemps (N), bc = ((bar % 4) + 4) % 4;
    const int FL = cq.longueurFill == 16 ? N : (cq.longueurFill == 8 ? N / 2 : bt);
    const bool fz = fillsOn && fillA (cq, bar) && s >= N - FL;
    const auto arrondi = [] (double x) { return static_cast<int> (std::floor (x + 0.5)); };
    double v;
    if (c.forme == dessin && c.nbPts > 0)
    {
        const int i = std::min<int> (c.nbPts - 1, entier ((bc * N + s) / double (4 * N) * c.nbPts));
        return arrondi (127.0 * borne (static_cast<double> (c.pts[i]), 0.0, 1.0));
    }
    // 0.12 (courbesVivantes) : les gestes et les variations font vivre la courbe sans la remplacer.
    //   Variation (mesure « Var ») : la courbe joue une variante (LFO decale et deux fois plus vif, pas retires, rampe retournee).
    //   Symetrie : haute = la 2e moitie de la mesure reprend la 1re ; basse = la phase derive de mesure en mesure.
    const double vivA = borne (r.courbesVivantes, 0.0, 2.0);
    const bool viv = vivA > 0.0;
    const bool varie = viv && vivA >= 0.25 && cq.variation[bc];
    const double S = borne (r.symetrie, 0.0, 1.0);
    const double derive = viv && S < 0.35 ? bc * 1.3 * (0.35 - S) / 0.35 : 0.0;
    if (c.forme == rampe)
    {
        v = std::pow ((bc * N + s) / double (4 * N - 1), c.k);
        if (varie)
            v = 1 - v;
        if (fz)
            v = std::max (v, 0.6 + 0.4 * (s - (N - FL)) / double (FL));
    }
    else if (c.forme == lfo)
        v = 0.5 + 0.5 * std::sin (2.0 * 3.141592653589793 * (bc * N + s) / (N * c.per * (varie ? 0.5 : 1.0)) + c.ph + derive + (varie ? 1.5707963 : 0.0));
    else if (c.forme == pas)
    {
        // Complexite haute : deux pas par temps au lieu d'un
        const bool fin = viv && r.complexite > 0.7 && bt % 2 == 0;
        const int bb = fin ? s / (bt / 2) + 100 : s / bt;
        v = arrondi (hash (static_cast<int64_t> (c.sd) + (varie ? 5003 : 0), partieDe (r.forme, bc) == 'B' ? 7 : 3, bb) * 4) / 4.0;
        if (fz)
            v = 1 - v;
    }
    else if (c.forme == accents)
    {
        v = 0;
        int T[4], nt = 0;
        for (int ln = 0; ln < nbPistes && nt < 4; ++ln)
            if (vise (c, kit, ln))
                T[nt++] = ln;
        for (int k = 0; k < 4; ++k)
        {
            const int q = s - k;
            if (q < 0)
                break;
            for (int i = 0; i < nt; ++i)
            {
                const auto cs = caseJouee (r, kit, cq, a, b, bar, q, T[i], true, fillsOn);
                if (cs.x.on)
                    v = std::max (v, cs.x.vel / 127.0 * std::pow (0.6, k));
            }
        }
    }
    else
    {
        v = fz ? 0.35 + 0.65 * (s - (N - FL)) / double (FL) : 0.1;
        const auto cs = caseJouee (r, kit, cq, a, b, bar, s, 4, true, fillsOn);
        if (cs.origine != Origine::base && ! cs.x.on)
            v = 1; // le charley coupe par un calque : la courbe souffle
        if (varie)
            v = std::max (v, 0.45);
    }
    if (viv && c.forme != accents)
    {
        // Complexite = detail (petits mouvements pas a pas), Densite = combien de pas bougent,
        // Symetrie haute = le detail se repete a chaque demi-mesure ; Energie = amplitude autour du centre
        const double C = borne (r.complexite, 0.0, 1.0), Dn = borne (r.densite, 0.0, 1.0);
        const int sd = S >= 0.7 ? s % std::max (1, N / 2) : s;
        const int bd = S >= 0.5 ? bc % 2 : bc;
        const int64_t g = static_cast<int64_t> (c.sd) * 31 + (varie ? 17 : 0);
        if (C > 0.25 && c.par != pitch && hash (g, bd, sd, 1301) < 0.25 + 0.75 * Dn)
            v += (hash (g, bd, sd, 1302) - 0.5) * 0.7 * (C - 0.25) / 0.75 * vivA;
        v = 0.5 + (borne (v, 0.0, 1.0) - 0.5) * (1.0 + (0.35 + 1.3 * borne (r.energie, 0.0, 1.0) - 1.0) * std::min (1.0, vivA));
    }
    return arrondi (borne (c.lo + (c.hi - c.lo) * borne (v, 0.0, 1.0), 0.0, 127.0));
}

/** pCurve du prototype : demi-tons ajoutes a la piste v par les courbes de pitch. */
inline int pitchDe (const Courbes& cs, const Reglages& r, const Kit& kit, const Calques& cq, const Motif& a, const Motif& b, int bar, int s, int v,
                    bool fillsOn) noexcept
{
    int p = 0;
    for (int i = 0; i < cs.nb; ++i)
    {
        const auto& c = cs.c[i];
        if (c.on && c.par == pitch && vise (c, kit, v))
            p += static_cast<int> (std::floor ((valeur (c, r, kit, cq, a, b, bar, s, fillsOn) - 64) / 64.0 * (c.rng ? c.rng : 12) + 0.5));
    }
    return p;
}

/** ccSample du prototype : la courbe echantillonnee sur le cycle (pour passer en dessin). */
inline void echantillonner (Courbe& c, const Reglages& r, const Kit& kit, const Calques& cq, const Motif& a, const Motif& b) noexcept
{
    const int N = (r.pas >= 2 && r.pas <= maxPas) ? r.pas : 16;
    float pts[4 * maxPas];
    for (int k = 0; k < 4 * N; ++k)
        pts[k] = static_cast<float> (valeur (c, r, kit, cq, a, b, 4 + k / N, k % N, true) / 127.0);
    for (int k = 0; k < 4 * N; ++k)
        c.pts[k] = pts[k];
    c.nbPts = static_cast<uint8_t> (4 * N);
}
} // namespace courbes
} // namespace dds
