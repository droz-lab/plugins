#include "Hasard.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace transi
{
float Alea::operator()() noexcept
{
    s += 0x6D2B79F5u;
    juce::uint32 t = (s ^ (s >> 15)) * (1u | s);
    t = (t + (t ^ (t >> 7)) * (61u | t)) ^ t;
    return (float) ((t ^ (t >> 14)) >> 8) / 16777216.0f;
}

/** Verrouille, ou vitesse et dose d'un LFO qui bouge un pitch verrouille : la hauteur changerait quand meme. */
static bool lfoTenu (const Lane& l, int j) noexcept { const int c = l.lfo[(size_t) j].cible; return toucheAuPitch (c) && l.verrous[(size_t) c]; }
static bool tenu (const Lane& l, int id) noexcept
{
    return l.verrous[(size_t) id] || ((id == l1_spd || id == l1_amt) && lfoTenu (l, 0)) || ((id == l2_spd || id == l2_amt) && lfoTenu (l, 1));
}

static float borne (float x) noexcept { return juce::jlimit (0.0f, 1.0f, x); }

/** Garde : le nombre de points, leur ordre, le sens de chaque segment, les extremites et le centre en p, et (garde = true)
    la hauteur du point le plus haut. */
static Courbe varierCourbe (const Courbe& pts, float a, Alea& R, bool garde)
{
    if (pts.empty())
        return pts;
    const float g0 = std::exp ((R() - .5f) * 1.4f * a), g1 = std::exp ((R() - .5f) * 1.4f * a);
    Courbe q;
    for (const auto& o : pts)
        q.push_back ({ juce::exactlyEqual (o.p, 0.0f) ? 0.0f : o.p < 0.0f ? -std::pow (-o.p, g0) : std::pow (o.p, g1), o.y, juce::jlimit (-1.0f, 1.0f, o.t + (R() - .5f) * 1.3f * a) });
    int k = 0;
    for (int i = 0; i < (int) pts.size(); ++i)
        if (garde ? pts[(size_t) i].y > pts[(size_t) k].y : std::abs (pts[(size_t) i].p) < std::abs (pts[(size_t) k].p))
            k = i;
    if (! garde)
        q[(size_t) k].y = juce::jlimit (.02f, .98f, q[(size_t) k].y + (R() - .5f) * .5f * a);
    auto pas = [&] (int i, int j) // de j (deja pose) vers i
    {
        const float d = pts[(size_t) i].y - pts[(size_t) j].y;
        if (std::abs (d) < 1.0e-6f)
        {
            q[(size_t) i].y = q[(size_t) j].y;
            return;
        }
        const bool silence = garde && pts[(size_t) i].y <= .001f; // un silence reste un silence
        const float place = std::abs ((d > 0 ? 1.0f : 0.0f) - q[(size_t) j].y);
        const float tire = std::abs (d) * std::exp ((R() - .5f) * 1.8f * a);
        const float m = silence ? place : juce::jmin (tire, place * .97f);
        q[(size_t) i].y = borne (q[(size_t) j].y + (d > 0 ? m : -m));
    };
    for (int i = k - 1; i >= 0; --i)
        pas (i, i + 1);
    for (int i = k + 1; i < (int) pts.size(); ++i)
        pas (i, i - 1);
    return q;
}

static void varierLien (Lien& l, float k, Alea& R)
{
    const float sens = l.b - l.a, x = borne (l.a + (R() - .5f) * .5f * k), y = borne (l.b + (R() - .5f) * .5f * k);
    if ((y - x) * sens > 0.0f && std::abs (y - x) > .04f)
    {
        l.a = x;
        l.b = y;
    }
}

/** Courbes maitresses verrouillees, ou qui pilotent une lane un reglage verrouille ou l'entree du master (ils changeraient quand meme). */
static std::array<bool, Etat::maxMaitresses> tenues (const Etat& e)
{
    std::array<bool, Etat::maxMaitresses> o {};
    for (size_t i = 0; i < e.maitresses.size() && i < o.size(); ++i)
        o[i] = e.maitresses[i].verrou;
    e.chaque ([&o] (const Lane& l)
    {
        for (int i = 0; i < nbIds; ++i)
            if (const auto& k = l.liens[(size_t) i]; k.actif() && k.m < Etat::maxMaitresses && (l.verrou || tenu (l, i) || i == m_in))
                o[(size_t) k.m] = true;
    });
    return o;
}

static void varierMaitresses (Etat& s, float a, Alea& R)
{
    const auto fixe = tenues (s);
    for (size_t i = 0; i < s.maitresses.size(); ++i)
    {
        const auto c = varierCourbe (s.maitresses[i].pts, a, R, true);
        if (! fixe[i])
            s.maitresses[i].pts = c;
    }
}

static int autreIndex (int n, int i, Alea& R) noexcept
{
    if (n < 2)
        return i;
    const int j = R.entier (n - 1);
    return j >= i ? j + 1 : j;
}

/** Apres un tirage, la resonance (30 %, plus haut elle siffle) et le spray (20 %) restent sous leur maximum au hasard. */
static void plafonner (Lane& l, bool potards, int id)
{
    const auto z = (size_t) id;
    const auto& siens = reglagesDe (l.type);
    if (l.verrous[z] || std::find (siens.begin(), siens.end(), id) == siens.end() || ! sert (l, id))
        return;
    const float maxi = norme (id, reglage (id).r1);
    if (potards)
        l.v[z] = juce::jmin (l.v[z], maxi);
    for (auto* c : { &l.courbes[z], &l.tirees[z] })
        for (auto& q : *c)
            q.y = juce::jmin (q.y, maxi);
    l.liens[z].a = juce::jmin (l.liens[z].a, l.liens[z].actif() ? maxi : 1.0f);
    l.liens[z].b = juce::jmin (l.liens[z].b, l.liens[z].actif() ? maxi : 1.0f);
}
static void plafonner (Lane& l, bool potards)
{
    plafonner (l, potards, f_res);
    plafonner (l, potards, gr_spray);
}

// ---------------------------------------------------------------- au-dela de 100 %
/** w : 0 a 100 % de dose, 1 a 150 %. sommet : la courbe garde son point le plus haut et ses silences (volume, sortie). */
static Courbe folle (const Etat& e, const Courbe& c, float w, Alea& R, bool sommet)
{
    if (c.empty())
        return c;
    constexpr float muet = 0.001f;
    auto oui = [&] (float chance) { return R() < chance * w; };
    size_t haut = 0;
    float lo = 1, hi = 0;
    for (size_t i = 0; i < c.size(); ++i)
    {
        haut = c[i].y > c[haut].y ? i : haut;
        lo = juce::jmin (lo, c[i].y);
        hi = juce::jmax (hi, c[i].y);
    }
    const Point cime = c[haut];
    // hors du sommet, une courbe presque plate a droit a de l'air
    const float bas = sommet ? 0.0f : juce::jmax (0.0f, lo - .35f * w), plafond = sommet ? cime.y * .985f : juce::jmin (1.0f, hi + .35f * w);
    auto quelque = [&] { return bas + (plafond - bas) * R(); };
    auto silence = [&] (float p) { return sommet && lire (c, p) <= muet && lire (c, juce::jmin (1.0f, p + .004f)) <= muet; };
    // l'action se serre autour de la ligne centrale : la moitie des places a moins d'un huitieme du cote, quelques-unes loin
    auto place = [&] { const float x = R() * 2.0f - 1.0f; return .98f * x * std::abs (x) * std::abs (x); };
    Courbe q = c;
    auto ranger = [&q] { std::stable_sort (q.begin(), q.end(), [] (const Point& a, const Point& b) { return a.p < b.p; }); };

    if (oui (w * .45f)) // une forme toute neuve
    {
        q = { { -1, sommet ? c.front().y : quelque(), 0 } };
        for (int n = 2 + R.entier (6); n > 0; --n)
            if (const float p = place(); ! silence (p))
                q.push_back ({ p, quelque(), 0 });
        q.push_back ({ 1, sommet ? c.back().y : quelque(), 0 });
        if (sommet)
            for (const auto& o : c)
                if (o.y <= muet || o == cime || juce::exactlyEqual (o.p, cime.p))
                    q.push_back (o);
        ranger();
    }
    else if (! sommet && oui (.45f)) // la tendance s'inverse
        for (auto& o : q)
            o.y = lo + hi - o.y;
    for (auto& o : q)
    {
        const bool fixe = std::abs (o.p) > .999f || (sommet && (o.y <= muet || juce::exactlyEqual (o.p, cime.p)));
        if (! fixe)
        {
            o.p = juce::jlimit (-.99f, .99f, (o.p + (R() - .5f) * .6f * w) * (1.0f - .5f * w * R()));
            if (sommet || oui (.7f))
                o.y = juce::jlimit (bas, plafond, o.y + (R() - .5f) * .9f * w);
        }
        o.t = juce::jlimit (-1.0f, 1.0f, o.t + (R() - .5f) * 2.0f * w);
    }
    ranger();
    for (int n = juce::roundToInt (w * (1.0f + 5.0f * R())); n > 0; --n) // des points en plus
        if (const float p = place(); ! silence (p))
        {
            const float y = lire (q, p);
            q.push_back ({ p, juce::jlimit (bas, plafond, y + (R() - .5f) * (.4f + w)), (R() - .5f) * 1.6f * w });
            ranger();
        }
    for (int n = oui (.6f) ? 1 + R.entier (2) : 0; n > 0; --n) // des coupures nettes
        if (const float p = place(); ! silence (p))
        {
            const float y = lire (q, p);
            q.push_back ({ p, y, 0 });
            q.push_back ({ p, juce::jlimit (bas, plafond, y > (bas + plafond) / 2 ? y - .5f * w - .2f : y + .5f * w + .2f), 0 });
            ranger();
        }
    if (oui (.5f)) // des saccades, sur la grille
    {
        static constexpr double pas[] { .0625, .125, .25 };
        const double temps = pas[R.entier (3)] / e.mesures;
        const int coups = 3 + R.entier (6);
        const double u0 = juce::jmax (0.0, std::floor (uDe (e.centre, place()) / temps) * temps - coups * temps * .5);
        const auto avant = q;
        const float creux = .15f + .5f * R();
        for (int i = 0; i < coups; ++i)
        {
            const float a = pDe (e.centre, u0 + i * temps), m = pDe (e.centre, u0 + (i + .5) * temps), z = pDe (e.centre, juce::jmin (1.0, u0 + (i + 1) * temps));
            if (z >= .999f || z <= a || silence (a) || (sommet && a <= cime.p && z >= cime.p))
                continue;
            std::erase_if (q, [a, z] (const Point& o) { return o.p >= a && o.p <= z; });
            const float ya = lire (avant, a), yz = lire (avant, z);
            for (const Point& o : { Point { a, ya, 0 }, Point { m, ya, 0 }, Point { m, ya * creux, 0 }, Point { z, ya * creux, 0 }, Point { z, yz, 0 } })
                q.push_back (o);
            ranger();
        }
    }
    if (sommet) // rien au-dessus du sommet d'origine, et lui reste a sa place
    {
        for (auto& o : q)
            if (! (o == cime))
                o.y = juce::jmin (o.y, juce::exactlyEqual (o.p, cime.p) ? cime.y : plafond);
        if (std::none_of (q.begin(), q.end(), [&cime] (const Point& o) { return juce::exactlyEqual (o.p, cime.p) && juce::exactlyEqual (o.y, cime.y); }))
        {
            std::erase_if (q, [&cime] (const Point& o) { return std::abs (o.p - cime.p) < .01f; });
            for (const auto& o : c)
                if (juce::exactlyEqual (o.p, cime.p))
                    q.push_back (o);
            ranger();
        }
    }
    return q;
}

/** Ce qui s'ajoute au tirage a 100 %. */
static void sauvage (Etat& s, float w, juce::uint32 graine, int uid, bool potards)
{
    w = juce::jlimit (0.0f, 1.0f, w);
    if (w <= 0.0f)
        return;
    Alea R (graine * 2654435761u + 17u);
    if (uid < 0)
    {
        const auto fixe = tenues (s);
        for (size_t m = 0; m < s.maitresses.size(); ++m)
        {
            bool niveau = false; // elle pilote un volume : lui garde son sommet
            s.chaque ([&] (const Lane& l) { for (int i : { (int) vol, (int) out }) niveau = niveau || l.liens[(size_t) i].m == (int) m; });
            const auto c = folle (s, s.maitresses[m].pts, w, R, niveau);
            if (! fixe[m])
                s.maitresses[m].pts = c;
        }
    }
    s.chaque ([&] (Lane& l)
    {
        if (l.verrou || (uid >= 0 && uid != l.uid))
            return;
        const float k = l.type == Type::master ? w * .5f : w;
        for (int i : reglagesDe (l.type))
        {
            const auto z = (size_t) i;
            if (tenu (l, i) || i == m_in || ! sert (l, i))
                continue;
            if (l.liens[z].actif())
            {
                if (R() < .35f * k && i != vol && i != out)
                    std::swap (l.liens[z].a, l.liens[z].b);
            }
            else if (! l.courbes[z].empty())
            {
                const bool tiree = l.tirees[z] == l.courbes[z];
                l.courbes[z] = folle (s, l.courbes[z], k, R, i == vol || i == out);
                if (tiree)
                    l.tirees[z] = l.courbes[z];
            }
            else if (const auto& q = reglage (i); potards && q.auHasard() && i != vol && i != pitch && i != pan && i != au_hz && R() < .6f * k)
                l.v[z] = norme (i, q.r0) + R() * (norme (i, q.r1) - norme (i, q.r0));
        }
        plafonner (l, potards);
    });
}

Etat varier (const Etat& e, float a, juce::uint32 graine, int uid)
{
    auto s = e;
    if (a <= 0.0f)
        return s;
    if (a > 1.0f)
    {
        s = varier (e, 1.0f, graine, uid);
        sauvage (s, (a - 1.0f) / (doseMax - 1.0f), graine, uid, true);
        return s;
    }
    Alea R (graine);
    auto proba = [&] (float de, float max) { return R() < borne ((a - de) / (1.0f - de)) * max; };
    if (uid < 0)
        varierMaitresses (s, a, R);
    s.chaque ([&] (Lane& l)
    {
        if (l.verrou || (uid >= 0 && uid != l.uid))
            return;
        const bool M = l.type == Type::master;
        const float k = M ? a * .5f : a;
        for (int i : reglagesDe (l.type))
        {
            const auto& q = reglage (i);
            const auto z = (size_t) i;
            if (! q.auHasard() || tenu (l, i) || ! sert (l, i))
                continue;
            if (l.liens[z].actif())
                varierLien (l.liens[z], k, R);
            else if (! l.courbes[z].empty())
                l.courbes[z] = varierCourbe (l.courbes[z], k, R, i == vol);
            else if (i == pitch || i == pan || i == au_hz)
                l.v[z] = borne (l.v[z] + (R() - .5f) * .3f * k);
            else
            {
                const float r0 = norme (i, q.r0), c = r0 + R() * (norme (i, q.r1) - r0);
                l.v[z] += (c - l.v[z]) * k * (.4f + .6f * R());
            }
        }
        auto tirer = [&] (int c, bool possible, float de, float max)
        {
            if (possible && ! l.verrousChoix[(size_t) c] && proba (de, max))
                l.ch[(size_t) c] = autreIndex (nomsChoix (c).size(), l.ch[(size_t) c], R);
        };
        if (l.type == Type::synth)
            tirer (chTable, sert (l, wt_lvl), .3f, .7f);
        if (l.type == Type::noise) // son propre bruit reste
            tirer (chNoise, l.perso.isEmpty() && sert (l, nz_lvl), .3f, .7f);
        for (int j = 0; j < 2; ++j)
            if (l.lfo[(size_t) j].on && ! lfoTenu (l, j) && ! l.verrousChoix[(size_t) (vForme1 + j)] && proba (.3f, .7f))
                l.lfo[(size_t) j].forme = autreIndex (nomsFormes().size(), l.lfo[(size_t) j].forme, R);
        tirer (chCrush, l.fx[fxCrush], .4f, .6f);
        tirer (chDisto, l.fx[fxDisto], .4f, .6f);
        tirer (chDelai, l.fx[fxDelai], .4f, .6f);
        tirer (chReverb, l.fx[fxReverb], .4f, .6f);
        if (! M && proba (.7f, .8f))
            for (int i = (int) l.ordre.size() - 1; i > 0; --i)
                std::swap (l.ordre[(size_t) i], l.ordre[(size_t) R.entier (i + 1)]);
        plafonner (l, true);
    });
    return s;
}

// ---------------------------------------------------------------- automations
/** Role d'un reglage dans une transition : m monte jusqu'au centre puis redescend, c creuse au centre, t traverse du debut a la
    fin, r se resserre jusqu'au centre. poids : chance d'etre choisi. */
struct Role
{
    char genre = 0;
    float poids = 0;
};
static Role roleDe (int id) noexcept
{
    switch (id)
    {
        case f_lp: return { 'm', 5 };
        case pitch: return { 'm', 4 };
        case au_hz: return { 'm', 2 };
        case pan: return { 't', 3 };
        case wt_pos: return { 'm', 3 };
        case nz_tone: case d_drv: case l1_spd: return { 'm', 2 };
        case gr_pos: return { 't', 4 };
        case gr_dens: return { 'm', 3 };
        case gr_size: case c_rate: return { 'c', 2 };
        case f_hp: return { 'c', 1.5f };
        case f_res: case m_amt: case dl_fb: case l2_spd: case e_high: return { 'm', 1.5f };
        case dl_time: return { 'r', 2 };
        case dl_mix: return { 'c', 1 };
        case r_mix: return { 'c', 2.5f };
        case r_size: return { 't', .7f };
        case wt_det: case wt_str: case wt_shift: case gr_spray: case gr_wide: case c_mix: case d_mix: case l1_amt: case l2_amt: case e_low: return { 'm', 1 };
        default: return {};
    }
}

Etat varierAutomations (const Etat& e, float a, juce::uint32 graine, int uid)
{
    auto s = e;
    if (a <= 0.0f)
        return s;
    if (a > 1.0f)
    {
        s = varierAutomations (e, 1.0f, graine, uid);
        sauvage (s, (a - 1.0f) / (doseMax - 1.0f), graine, uid, false);
        return s;
    }
    Alea R (graine);
    const float amp = .3f + .7f * a;
    auto tens = [&R] { return (R() - .5f) * .9f; };
    if (uid < 0)
        varierMaitresses (s, a, R);
    s.chaque ([&] (Lane& l)
    {
        const bool M = l.type == Type::master;
        if (l.verrou || (uid >= 0 && uid != l.uid))
            return;
        for (int i = 0; i < nbIds; ++i)
        {
            const auto z = (size_t) i;
            if (tenu (l, i) || i == m_in) // l'entree du master est toujours gardee
                continue;
            if (! l.tirees[z].empty() && l.tirees[z] == l.courbes[z]) // nee du tirage d'avant, pas retouchee : remplacee
                l.courbes[z].clear();
            l.tirees[z].clear();
            if (l.liens[z].actif())
                varierLien (l.liens[z], a, R);
            else if (! l.courbes[z].empty())
                l.courbes[z] = varierCourbe (l.courbes[z], a, R, i == vol || i == out);
        }
        auto pose = [&l] (int i, Courbe c)
        {
            for (auto& q : c)
                q.y = borne (q.y);
            l.courbes[(size_t) i] = c;
            l.tirees[(size_t) i] = c;
        };
        if (! M && ! l.verrous[vol] && ! l.automatise (vol))
            pose (vol, { { -1, 0, tens() }, { 0, l.v[vol] > 0 ? l.v[vol] : norme (vol, 0), tens() }, { 1, 0, 0 } });
        const auto& cv = l.courbes[vol];
        bool coupe = false; // coupure nette du volume sur la ligne centrale
        for (size_t i = 1; i < cv.size(); ++i)
            coupe = coupe || (juce::exactlyEqual (cv[i].p, 0.0f) && juce::exactlyEqual (cv[i - 1].p, 0.0f) && cv[i].y < cv[i - 1].y - .2f);

        std::vector<int> libres;
        for (int i : reglagesDe (l.type))
            if (roleDe (i).poids > 0 && automatisable (i) && ! tenu (l, i) && ! l.automatise (i) && sert (l, i))
                libres.push_back (i);
        for (int n = juce::jmin ((int) libres.size(), 1 + juce::roundToInt (a * (M ? 1.0f : 3.0f))); n > 0; --n)
        {
            float total = 0;
            for (int i : libres)
                total += roleDe (i).poids;
            float x = R() * total;
            int id = libres.front();
            for (int j : libres)
                if ((x -= roleDe (j).poids) <= 0.0f)
                {
                    id = j;
                    break;
                }
            libres.erase (std::find (libres.begin(), libres.end(), id));
            const auto& q = reglage (id);
            const char genre = roleDe (id).genre;
            const float r0 = norme (id, q.r0), r1 = norme (id, q.r1), v = l.v[(size_t) id], w = (r1 - r0) * amp;
            auto k = [&R] { return .55f + .45f * R(); };
            if (genre == 't')
            {
                const float u = juce::jmax (v, r0), d = w * k(), lo = juce::jlimit (r0, juce::jmax (r0, r1 - d), u - d / 2);
                const bool inverse = id == pan && R() < .5f;
                pose (id, inverse ? Courbe { { -1, lo + d, tens() }, { 1, lo, 0 } } : Courbe { { -1, lo, tens() }, { 1, lo + d, 0 } });
                continue;
            }
            // le potard donne la valeur a la ligne centrale ; trop pres du bord pour laisser de la place, il donne l'autre bout
            const bool haut = genre == 'm';
            float c = v;
            if (haut)
            {
                c = juce::jmin (c, r1);
                if (c - r0 < w * .4f)
                    c = juce::jmin (1.0f, c + w * k());
            }
            else
            {
                c = juce::jmax (c, r0);
                if (r1 - c < w * .4f)
                    c = juce::jmax (0.0f, c - w * k());
            }
            auto bout = [&] { return haut ? juce::jmax (juce::jmin (r0, c), c - w * k()) : juce::jmin (juce::jmax (r1, c), c + w * k()); };
            const float d = bout(), f = bout();
            if (genre == 'r')
                pose (id, { { -1, d, tens() }, { 0, c, 0 }, { 1, c, 0 } });
            else if (coupe)
                pose (id, { { -1, d, tens() }, { 0, c, 0 }, { 0, d, 0 }, { 1, d, 0 } });
            else
                pose (id, { { -1, d, tens() }, { 0, c, tens() }, { 1, f, 0 } });
        }
        plafonner (l, false);
    });
    return s;
}

// ---------------------------------------------------------------- lier au hasard
int nbLiensAuHasard (float dose) noexcept { return juce::jlimit (1, 15, juce::roundToInt (dose * 10.0f)); }

/** Les niveaux et le Passage restent a la main ; une courbe deja dessinee aussi. */
static bool liable (const Lane& l, int i) { return ! l.verrou && ! tenu (l, i) && roleDe (i).poids > 0 && automatisable (i) && ! l.automatise (i) && sert (l, i); }

int nbLibres (const Etat& e, int m)
{
    int n = 0;
    if (m >= 0 && m < (int) e.maitresses.size())
        e.chaque ([&n] (const Lane& l) { for (int i : reglagesDe (l.type)) n += liable (l, i) ? 1 : 0; });
    return n;
}

Etat lierAuHasard (const Etat& e, int m, float a, juce::uint32 graine)
{
    auto s = e;
    if (m < 0 || m >= (int) s.maitresses.size() || nbLibres (e, m) == 0)
        return s;
    Alea R (graine);
    struct Place { int uid, id; };
    std::vector<Place> libres;
    s.chaque ([&] (Lane& l)
    {
        if (l.verrou)
            return;
        for (int i : reglagesDe (l.type))
        {
            const auto z = (size_t) i;
            if (tenu (l, i))
                continue;
            if (l.liens[z].m == m && l.liens[z].hasard) // ceux du tirage d'avant
                l.liens[z] = {};
            if (liable (l, i))
                libres.push_back ({ l.uid, i });
        }
    });
    const float amp = .3f + .7f * juce::jmin (1.0f, a);
    std::map<int, int> parLane;
    for (int n = juce::jmin ((int) libres.size(), nbLiensAuHasard (a)); n > 0; --n)
    {
        // une lane deja servie laisse la place aux autres
        auto poids = [&] (const Place& p) { return (.6f + roleDe (p.id).poids * .25f) / (float) (1 + parLane[p.uid]); };
        float total = 0;
        for (const auto& p : libres)
            total += poids (p);
        float x = R() * total;
        size_t k = 0;
        while (k + 1 < libres.size() && (x -= poids (libres[k])) > 0.0f)
            ++k;
        const auto [uid, id] = libres[k];
        libres.erase (libres.begin() + (std::ptrdiff_t) k);
        ++parLane[uid];
        auto& l = *s.lane (uid);
        const float r0 = norme (id, reglage (id).r0), r1 = norme (id, reglage (id).r1), w = (r1 - r0) * amp * (.6f + .4f * R());
        const float lo = juce::jlimit (r0, juce::jmax (r0, r1 - w), l.v[(size_t) id] - w * R()); // la valeur du potard reste dans la course, quand elle le peut
        const char genre = roleDe (id).genre;
        const bool monte = genre == 'm' ? R() < .85f : genre == 't' ? R() < .5f : R() < .2f;
        l.liens[(size_t) id] = { m, monte ? lo : lo + w, monte ? lo + w : lo, true };
    }
    return s;
}

// ---------------------------------------------------------------- sources
struct InfoModule
{
    Type type;
    std::vector<int> ids;
    int choix; // vSample : il lit un sample
    int niveau;
};
static const InfoModule& infoModule (Module m)
{
    static const InfoModule infos[] = {
        { Type::synth, { wt_pos, wt_str, wt_shift }, chTable, wt_lvl },
        { Type::synth, { wt_det, wt_bld, wt_spr }, chUni, wt_lvl },
        { Type::noise, { nz_tone }, chNoise, nz_lvl },
        { Type::grain, { gr_pos, gr_size, gr_dens, gr_spray, gr_rev, gr_wide }, vSample, -1 },
    };
    return infos[(int) m];
}
bool moduleDe (Type t, Module m) noexcept { return infoModule (m).type == t; }
bool moduleSonne (const Lane& l, Module m) noexcept { return infoModule (m).niveau < 0 || sert (l, infoModule (m).niveau); }

int cleAGarder (const Lane& l, const juce::String& son, const Cles& cle) { return l.accord.tire.isNotEmpty() && l.accord.tire == son ? l.accord.cle : cle (son); }
/** Pitchs verrouilles : seulement des sons de la meme tonalite, ou qui n'en ont pas. */
static juce::StringArray accordes (const Etat& e, const Lane& l, const juce::StringArray& sons, const Cles& cle)
{
    if (! e.verrouPitch || cle == nullptr || l.type != Type::grain)
        return sons;
    // un bruit tire a la place d'un son accorde ne fait pas oublier la tonalite de depart
    const int k = cleAGarder (l, l.smp.id, cle);
    juce::StringArray o;
    for (const auto& s : sons)
        if (vaAvec (k, cle (s)))
            o.add (s);
    return o;
}

static void changerSon (Lane& l, Module m, const juce::StringArray& sons, Alea& R)
{
    const int c = infoModule (m).choix;
    if (l.verrousChoix[(size_t) c] || (c == chNoise && l.perso.isNotEmpty()))
        return;
    if (c == vSample)
    {
        juce::StringArray autres (sons);
        autres.removeString (l.smp.id);
        if (! autres.isEmpty())
            l.smp.id = autres[R.entier (autres.size())];
    }
    else if (c == chUni)
    {
        static constexpr int voix[] = { 1, 2, 3, 4, 5, 7, 9, 12, 16 };
        std::vector<int> autres;
        for (int n : voix)
            if (n != l.ch[chUni])
                autres.push_back (n);
        l.ch[chUni] = autres[(size_t) R.entier ((int) autres.size())];
    }
    else
        l.ch[(size_t) c] = autreIndex (nomsChoix (c).size(), l.ch[(size_t) c], R);
}
static void tirerSon (const Etat& e, Lane& l, Module m, const juce::StringArray& sons, const Cles& cle, Alea& R)
{
    const bool garde = e.verrouPitch && cle != nullptr && l.type == Type::grain;
    const int k = garde ? cleAGarder (l, l.smp.id, cle) : -1;
    changerSon (l, m, accordes (e, l, sons, cle), R);
    if (garde)
        l.accord = { l.smp.id, k };
}

Etat varierSources (const Etat& e, juce::uint32 graine, const juce::StringArray& sons, int uid, const Cles& cle)
{
    auto s = e;
    Alea R (graine);
    for (auto& l : s.lanes)
        if (! l.verrou && (uid < 0 || uid == l.uid))
            for (auto m : { Module::onde, Module::noise, Module::grain })
                if (moduleDe (l.type, m) && moduleSonne (l, m))
                    tirerSon (s, l, m, sons, cle, R);
    return s;
}

Etat varierModule (const Etat& e, int uid, Module m, float a, juce::uint32 graine, const juce::StringArray& sons, const Cles& cle)
{
    auto s = e;
    a = juce::jmin (1.0f, a);
    Alea R (graine);
    auto* l = s.lane (uid);
    if (l == nullptr || l->verrou || ! moduleDe (l->type, m))
        return s;
    tirerSon (s, *l, m, sons, cle, R);
    for (int i : infoModule (m).ids)
    {
        const float r0 = norme (i, reglage (i).r0), c = r0 + R() * (norme (i, reglage (i).r1) - r0), k = .6f + .4f * R();
        if (! l->verrous[(size_t) i] && ! l->automatise (i))
            l->v[(size_t) i] += (c - l->v[(size_t) i]) * a * k;
    }
    return s;
}
} // namespace transi
