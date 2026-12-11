#pragma once
// Mutation autour d'une grille dessinee (around du prototype) : des gestes de batteur appliques a TA grille,
// sans repartir du style. Kick du 1 et backbeat proteges. Deterministe pour une graine donnee.
#include "Generateur.h"
#include <functional>
#include <vector>

namespace dds::autour
{
struct Alea
{
    uint32_t st;
    double operator()() noexcept
    {
        // mulberry32 (meme suite que le prototype)
        st += 0x6D2B79F5u;
        uint32_t t = st;
        t = (t ^ (t >> 15)) * (1u | t);
        t ^= t + (t ^ (t >> 7)) * (61u | t);
        return static_cast<double> (t ^ (t >> 14)) / 4294967296.0;
    }
    template <typename V> int pk (const V& a) { return a[(size_t) static_cast<int> ((*this)() * (double) a.size())]; }
};

/** m : force (0..1, comme la dose), dI : intensite visee moins l'intensite actuelle, rolls : la famille aime les rolls. */
inline void muterAutour (Motif& G, int N, double m, int dI, uint32_t sd, const Kit& kit, const bool* verrou, bool rolls)
{
    Alea R { sd };
    const int q = ternaire (N) ? 3 : 4;
    const auto at = [&] (int v, int s) -> Pas& { return G.pistes[v].pas[s]; };
    const auto on = [&] (int v, int s) { return s >= 0 && s < N && G.pistes[v].pas[s].on; };
    const auto ok = [&] (int v) { return v >= 0 && v < nbPistes && ! verrou[v]; };
    const auto isClap = [&] (int v) { return kit.son[v] != nullptr && std::strcmp (kit.son[v], "clap") == 0; };
    const auto strong = [&] (int v, int s) { return on (v, s) && ((v == 0 && s == 0) || ((v == 2 || isClap (v)) && at (v, s).vel >= 85)); };
    const auto hits = [&] (int v) { std::vector<int> r; for (int s = 0; s < N; ++s) if (on (v, s)) r.push_back (s); return r; };
    const auto empt = [&] (int v) { std::vector<int> r; for (int s = 0; s < N; ++s) if (! on (v, s)) r.push_back (s); return r; };
    const auto mk = [] (double vel, int roll = 1) {
        Pas x; x.on = true; x.vel = static_cast<uint8_t> (std::clamp ((int) std::lround (vel), 1, 127)); x.prob = 100; x.ecart = 6; x.roll = static_cast<uint8_t> (roll);
        return x;
    };
    const auto vide = [&] (int v, int s) { at (v, s) = Pas {}; };
    std::vector<int> bbPos;
    for (int s = 0; s < N; ++s)
        for (int v : { 2, 8, 9, 10, 11 })
            if (on (v, s) && at (v, s).vel >= 85) { bbPos.push_back (s); break; }
    const auto estBb = [&] (int s) { return std::find (bbPos.begin(), bbPos.end(), s) != bbPos.end(); };
    std::vector<int> percs;
    for (int v : { 8, 9, 10, 11 })
        if (ok (v) && ! isClap (v) && ! (kit.son[v] != nullptr && std::strcmp (kit.son[v], "crash") == 0))
            percs.push_back (v);
    int hV = 0;
    for (int s = 0; s < N; ++s)
        if (on (4, s)) hV = std::max (hV, (int) at (4, s).vel);
    if (hV == 0) hV = 90;
    const int k0 = (int) hits (0).size();
    const auto MW = [&] (int s) { return poidsMetrique (s, N); };

    struct Geste { double w; int dir; std::function<bool()> f; };
    std::vector<Geste> ops;
    // kick anticipe
    ops.push_back ({ 1.2, 0, [&] {
        if (! ok (0)) return false;
        std::vector<int> c;
        for (int s : hits (0)) if (s > 0 && ! on (0, s - 1) && (s < 2 || ! on (0, s - 2)) && MW (s - 1) > MW (s)) c.push_back (s);
        if (c.empty()) return false;
        const int s = R.pk (c); at (0, s - 1) = at (0, s); vide (0, s); return true; } });
    // kick ajoute
    ops.push_back ({ 1.0, 1, [&] {
        if (! ok (0) || (int) hits (0).size() >= k0 + 2) return false;
        std::vector<int> c;
        for (int s : empt (0)) if (MW (s) >= 2 && ! estBb (s) && ! on (0, s - 1) && ! on (0, (s + 1) % N)) c.push_back (s);
        if (c.empty()) return false;
        at (0, R.pk (c)) = mk (78 + 20 * R()); return true; } });
    // kick retire (jamais le 1)
    ops.push_back ({ 1.0, -1, [&] {
        if (! ok (0)) return false;
        std::vector<int> c; for (int s : hits (0)) if (s > 0) c.push_back (s);
        if (c.empty()) return false;
        vide (0, R.pk (c)); return true; } });
    // ghost de caisse autour du backbeat
    ops.push_back ({ 0.9, 1, [&] {
        if (! ok (3)) return false;
        std::vector<int> c;
        for (int b : bbPos) for (int s : { b - 1, b + 1, b + 3 }) if (s > 0 && s < N && ! on (3, s) && ! on (2, s)) c.push_back (s);
        if (c.empty()) return false;
        at (3, R.pk (c)) = mk (30 + 20 * R()); return true; } });
    // roll de hat
    ops.push_back ({ rolls ? 1.6 : 0.3, 1, [&] {
        if (! ok (4)) return false;
        std::vector<int> c; for (int s : hits (4)) if (at (4, s).roll <= 1 && MW (s) >= 2) c.push_back (s);
        if (c.empty()) return false;
        const int s = R.pk (c);
        static const std::vector<int> rr { 2, 3, 3, 4 };
        at (4, s).roll = static_cast<uint8_t> (rolls ? R.pk (rr) : 2);
        at (4, s).vel = static_cast<uint8_t> (std::max (1, (int) std::lround (at (4, s).vel * 0.85)));
        return true; } });
    // un temps de hats plus dense ou plus clair
    ops.push_back ({ 1.0, 0, [&] {
        if (! ok (4)) return false;
        const int b = static_cast<int> (R() * (N / q)) * q;
        bool full = true;
        for (int k = 0; k < q; ++k) full = full && on (4, b + k);
        for (int k = 0; k < q && b + k < N; ++k)
        {
            if (full) { if (k % 2) vide (4, b + k); }
            else if (! on (4, b + k) && k % 2) at (4, b + k) = mk (hV * 0.55);
        }
        return true; } });
    // accents de hats tous les 3, 4 ou 6
    ops.push_back ({ 0.8, 0, [&] {
        if (! ok (4)) return false;
        static const std::vector<int> pp { 3, 3, 4, 6 };
        const int per = R.pk (pp), o = static_cast<int> (R() * per);
        bool any = false;
        for (int s = 0; s < N; ++s)
            if (on (4, s)) { at (4, s).vel = static_cast<uint8_t> (std::clamp ((int) std::lround (hV * ((s + o) % per == 0 ? 1.0 : 0.62)), 1, 127)); any = true; }
        return any; } });
    // deuxieme hat en contretemps sur deux temps
    ops.push_back ({ 1.2, 1, [&] {
        if (! ok (5)) return false;
        const int b0 = static_cast<int> (R() * (N / q)) * q;
        bool any = false;
        for (int s : empt (5))
            if (s % 2 && ! on (4, s) && s >= b0 && s < b0 + 2 * q) { at (5, s) = mk (hV * 0.5); any = true; }
        return any; } });
    // open hat : en retirer un ou en poser un sur un contretemps
    ops.push_back ({ 0.8, 0, [&] {
        if (! ok (6)) return false;
        const auto ex = hits (6);
        if (! ex.empty() && R() < 0.5) { vide (6, R.pk (ex)); return true; }
        std::vector<int> c; for (int s = 0; s < N; ++s) if (s % q == q / 2 && ! on (6, s)) c.push_back (s);
        if (c.empty()) return false;
        const int s = R.pk (c); at (6, s) = mk (85); if (on (4, s)) vide (4, s); return true; } });
    // percussion decalee
    ops.push_back ({ 0.8, 0, [&] {
        std::vector<int> c; for (int v : percs) if (! hits (v).empty()) c.push_back (v);
        if (c.empty()) return false;
        const int v = R.pk (c);
        static const std::vector<int> dd { 1, -1, 2, -2 };
        const int d = R.pk (dd);
        Pas a[maxPas]; for (int s = 0; s < N; ++s) a[s] = at (v, s);
        for (int s = 0; s < N; ++s) at (v, s) = a[((s - d) % N + N) % N];
        return true; } });
    // percussion ajoutee
    ops.push_back ({ 0.8, 1, [&] {
        std::vector<int> c; for (int v : percs) if (! hits (v).empty()) c.push_back (v);
        if (c.empty()) return false;
        const int v = R.pk (c);
        std::vector<int> e; for (int s : empt (v)) if (MW (s) >= 2) e.push_back (s);
        if (e.empty()) return false;
        at (v, R.pk (e)) = mk ((kit.vel[v] > 0 ? kit.vel[v] : 90) * (0.6 + 0.3 * R())); return true; } });
    // un temps de silence (sauf les coups forts)
    ops.push_back ({ 0.45, -1, [&] {
        const int b = static_cast<int> (R() * (N / q)) * q;
        if (b == 0) return false;
        bool any = false;
        std::vector<int> vs { 4, 5, 6, 7 }; vs.insert (vs.end(), percs.begin(), percs.end());
        for (int v : vs)
            if (ok (v) && (v != 4 || hits (4).size() >= 8))
                for (int s = b; s < b + q && s < N; ++s)
                    if (on (v, s) && ! strong (v, s)) { vide (v, s); any = true; }
        return any; } });

    const int n = std::max (1, (int) std::lround (1 + m * 9));
    int done = 0;
    for (int k = 0; k < n * 4 && done < n; ++k)
    {
        double W[16], T = 0;
        for (size_t j = 0; j < ops.size(); ++j)
        {
            const int dir = ops[j].dir;
            W[j] = ops[j].w * (dir > 0 ? std::max (0.15, 1 + dI * 0.6) : dir < 0 ? std::max (0.15, 1 - dI * 0.6) : 1.0);
            T += W[j];
        }
        double r = R() * T;
        size_t j = 0;
        while (j + 1 < ops.size() && r > W[j]) { r -= W[j]; ++j; }
        if (ops[j].f())
            ++done;
    }
}
} // namespace dds::autour
