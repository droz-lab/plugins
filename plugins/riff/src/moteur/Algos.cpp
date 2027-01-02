#include "Algos.h"

namespace riff::algos
{
namespace
{
using P = std::initializer_list<int>;

int mod (int x, int n) noexcept { return ((x % n) + n) % n; }
int hauteurValide (int m) noexcept { return std::clamp (m, 0, 127); }

Note note (int p, int m) noexcept
{
    Note n;
    n.p = (uint8_t) p;
    n.m[0] = (int8_t) hauteurValide (m);
    return n;
}
void poser (Note& n, const Liste<int, maxVoix>& m) noexcept
{
    n.nbm = (uint8_t) std::clamp (m.n, 1, maxVoix);
    for (int i = 0; i < std::min (m.n, maxVoix); ++i)
        n.m[(size_t) i] = (int8_t) hauteurValide (m[i]);
}
void uneHauteur (Note& n, int m) noexcept
{
    n.nbm = 1;
    n.m[0] = (int8_t) hauteurValide (m);
}
template <typename L>
bool contient (const L& l, int x) noexcept { return std::find (l.begin(), l.end(), x) != l.end(); }
void croissant (Rangs& l) noexcept { trier (l, [] (int a, int b) { return a < b; }); }
Rangs liste (P p) noexcept
{
    Rangs r;
    for (int x : p)
        r.push (x);
    return r;
}
Rangs deListes (Hasard& r, std::initializer_list<P> l) noexcept { return liste (*(l.begin() + r.rang ((int) l.size()))); }

/** Choisit le noyau : les pas obligatoires, puis les notes les plus fortes, jusqu'a k. */
void noyau (Voie& v, P obl, Hasard& r, int k) noexcept
{
    struct C { int i; double s; };
    Liste<C, maxNotes> c;
    int m = 0;
    for (int i = 0; i < v.notes.n; ++i)
    {
        auto& n = v.notes[i];
        n.n = std::find (obl.begin(), obl.end(), (int) n.p) != obl.end() ? 1 : 0;
        m += n.n;
    }
    for (int i = 0; i < v.notes.n; ++i)
        if (const auto& n = v.notes[i]; ! n.n)
            c.push ({ i, n.a * 2 + (n.p % 4 == 0 ? 1 : 0) + (n.k == Genre::accord ? 3 : 0) + r() * 0.8 });
    trier (c, [] (const C& x, const C& y) { return x.s > y.s; });
    for (const auto& x : c)
    {
        if (m >= k)
            break;
        v.notes[x.i].n = 1;
        ++m;
    }
}

//----------------------------------------------------------------------------------------------------------------------
// Accords
enum Degre { i_ = 0, iv_, v_, III_, VI_, VII_ };
constexpr int qualite[6][6] = { { 0, 3, 7, 10, 14, 17 }, { 0, 3, 7, 10, 14, 17 }, { 0, 3, 7, 10, 17, 12 },
                                { 0, 4, 7, 11, 14, 18 }, { 0, 4, 7, 11, 14, 18 }, { 0, 5, 7, 10, 14, 21 } };
constexpr int fondamentale[6] = { 0, 5, 7, 3, 8, 10 };

Liste<int, maxVoix> voicing (int deg, int ton, int rich, const Liste<int, maxVoix>* avant) noexcept
{
    Liste<int, maxVoix> pcs, best;
    double bs = 1e9;
    for (int i = rich >= 3 ? 1 : 0; i < 2 + rich; ++i)
        pcs.push (mod (ton + fondamentale[deg] + qualite[deg][i], 12));
    for (int bas = 50; bas < 63; ++bas)
        for (int rot = 0; rot < pcs.n; ++rot)
        {
            Liste<int, maxVoix> out;
            int m = bas;
            for (int i = 0; i < pcs.n; ++i)
            {
                while (m % 12 != pcs[(i + rot) % pcs.n])
                    ++m;
                out.push (m++);
            }
            const int h = out[out.n - 1];
            if (h > 79 || h < 62)
                continue;
            double s = std::abs (h - 71) * 0.25 + std::abs (out[0] - 55) * 0.2;
            for (int i = 1; i < out.n; ++i)
                if (out[i] - out[i - 1] < 2)
                    s += i == out.n - 1 ? 6 : 1.5;
            if (avant != nullptr && avant->n > 0)
            {
                int q = 0;
                for (int x : out)
                {
                    int d = 1000;
                    for (int y : *avant)
                        d = std::min (d, std::abs (x - y));
                    q += d;
                }
                s += q * 0.35;
                if (h == (*avant)[avant->n - 1])
                    s += 4;
            }
            if (s < bs)
            {
                bs = s;
                best = out;
            }
        }
    return best;
}

/** Une liaison n'existe que si elle a une raison. On regarde chaque trou entre deux accords, on note les raisons d'y mettre
    quelque chose et celles de se taire, puis on garde les meilleures. dose 1 : une seule ; 2 : la moitie des trous ; 3 : toutes. */
Liste<Note, 24> liaisons (const Liste<Note, maxNotes>& ac, int N, Hasard& r, int ton, int dose, Liste<Dit, 8>& dit) noexcept
{
    struct Idee
    {
        double score = -9;
        Raison quoi = Raison::aucune;
        Liste<std::pair<int, int>, 3> notes;
    };
    Liste<Note, 24> out;
    dit.n = 0;
    const int T = std::min (ac.n, 8);
    std::array<Idee, 8> plan;
    for (int i = 0; i < T; ++i)
    {
        const auto &x = ac[i], &s = ac[(i + 1) % T];
        int esp = mod (s.p - x.p, N);
        if (esp == 0)
            esp = N;
        const int vide = esp - x.l, h0 = x.haut(), h1 = s.haut(), d = h1 - h0;
        const bool meme = x.memes (s), fin = i == T - 1;
        int commun = 0;
        for (int q = 0; q < x.nbm; ++q)
            for (int z = 0; z < s.nbm; ++z)
                if (x.m[(size_t) q] == s.m[(size_t) z])
                {
                    ++commun;
                    break;
                }
        Dit di;
        di.h0 = (int8_t) h0;
        di.h1 = (int8_t) h1;
        auto& pl = plan[(size_t) i];
        if (vide < 2)
        {
            di.tu = Raison::tropProches;
            dit.push (di);
            continue;
        }
        Liste<Idee, 5> c;
        const auto proposer = [&c] (double score, Raison quoi) -> Idee& {
            Idee q;
            q.score = score;
            q.quoi = quoi;
            c.push (q);
            return c[c.n - 1];
        };
        if (std::abs (d) >= 3 && vide >= 3)
        {
            const int sens = d > 0 ? 1 : -1;
            Liste<int, 64> L;
            for (int m = marche (h0, sens, ton); (h1 - m) * sens > 0; m = marche (m, sens, ton))
                L.push (m);
            const int ng = std::min (L.n, std::min (3, vide - 1));
            if (ng > 0)
            {
                auto& q = proposer (0.95 + 0.1 * std::abs (d) + (fin ? 0.35 : 0), Raison::passage);
                for (int k = 0; k < ng; ++k)
                    q.notes.push ({ s.p - ng + k, L[L.n - ng + k] });
            }
        }
        if (s.a && ! meme)
            proposer (1.15 + (s.p % 8 == 0 ? 0.5 : 0), Raison::approche).notes.push ({ s.p - 1, h1 - 1 });
        if (s.p % 4 == 0 && ! meme && d != 0 && vide >= 3)
            proposer (1.35, Raison::anticipation).notes.push ({ s.p - 2, h1 });
        if (d == 0 && vide >= 4)
        {
            const int m = marche (h0, r() < 0.6 ? 1 : -1, ton);
            proposer (1.2 + (meme ? 0.5 : 0), Raison::broderie).notes.push ({ x.p + esp / 2, m });
        }
        if (vide >= 7)
        {
            const int q = x.p + x.l + (vide >= 12 ? r.de ({ 3, 5, 6, 7, 9 }) : r.de ({ 2, 3 }));
            proposer (1.1 + (vide >= 24 ? 0.3 : 0), Raison::reponseGrave).notes.push ({ q, x.bas() - 12 });
        }
        if (c.n == 0)
        {
            pl.score = -5;
            di.tu = commun > 1 || std::abs (d) <= 2 ? Raison::voixProches : Raison::silence;
            dit.push (di);
            continue;
        }
        for (auto& k : c)
            k.score += (r() - 0.5) * 0.7;
        trier (c, [] (const Idee& a, const Idee& b) { return a.score > b.score; });
        pl = c[0];
        pl.score = pl.score - (commun >= 3 ? 0.5 : 0) - (i == 0 ? 0.6 : 0);
        di.quoi = pl.quoi;
        di.nb = (uint8_t) pl.notes.n;
        dit.push (di);
    }
    const int max = dose == 1 ? 1 : dose == 2 ? std::max (1, T / 2) : T;
    const double seuil = dose == 1 ? 1.75 : dose == 2 ? 1.5 : 0;
    std::array<bool, 8> pris {};
    int nbPris = 0;
    Liste<int, 8> ordre;
    for (int i = 0; i < T; ++i)
        if (plan[(size_t) i].notes.n > 0 && plan[(size_t) i].score >= seuil)
            ordre.push (i);
    trier (ordre, [&plan] (int a, int b) { return plan[(size_t) a].score > plan[(size_t) b].score; });
    for (int i : ordre)
    {
        if (nbPris >= max || (dose < 3 && (pris[(size_t) ((i + 1) % T)] || pris[(size_t) ((i - 1 + T) % T)])))
            continue;
        pris[(size_t) i] = true;
        ++nbPris;
    }
    Rangs occ;
    for (int i = 0; i < ac.n; ++i)
        occ.push (ac[i].p);
    for (int i = 0; i < T; ++i)
    {
        const auto& p = plan[(size_t) i];
        if (! pris[(size_t) i])
        {
            if (p.notes.n > 0)
                dit[i].tu = p.score < seuil ? Raison::tropFaible : Raison::dejaUne;
            continue;
        }
        for (const auto& [q0, m] : p.notes)
        {
            const int q = mod (q0, N);
            if (contient (occ, q))
                continue;
            occ.push (q);
            auto n = note (q, m);
            n.k = Genre::liaison;
            out.push (n);
        }
    }
    return out;
}

Liste<Note, maxNotes> accordsDe (const Voie& v) noexcept
{
    Liste<Note, maxNotes> l;
    for (const auto& n : v.notes)
        if (n.k == Genre::accord)
            l.push (n);
    return l;
}

/** Placer peu d'accords, sans regularite : on tire beaucoup de placements et on garde le moins previsible. */
Rangs espacer (Hasard& r, int T, int N) noexcept
{
    Rangs best;
    double bs = -1e9;
    for (int t = 0; t < 60; ++t)
    {
        Rangs p;
        p.push (r() < 0.55 ? 0 : r.de ({ 2, 3, 6, 7, 10 }));
        while (p.n < T)
        {
            const int q = r.rang (N - 3);
            if (std::all_of (p.begin(), p.end(), [q, N] (int x) { const int d = std::abs (x - q); return std::min (d, N - d) >= 3; }))
                p.push (q);
        }
        croissant (p);
        Rangs e;
        for (int i = 0; i < T; ++i)
        {
            const int x = mod (p[(i + 1) % T] - p[i], N);
            e.push (x == 0 ? N : x);
        }
        const int mx = *std::max_element (e.begin(), e.end()), mn = *std::min_element (e.begin(), e.end());
        double s = std::min (3.0, (double) mx / mn) * 0.8;
        if ((double) mx / mn < 1.5)
            s -= 3;
        for (int i = 0; i < T; ++i)
        {
            if (e[i] % 8 == 0)
                s -= 1;
            if (std::find (e.begin(), e.begin() + i, e[i]) != e.begin() + i)
                s -= 2;
        }
        const int hors = (int) std::count_if (p.begin(), p.end(), [] (int x) { return x % 4 != 0; });
        s += hors != 0 ? 0.9 : -1;
        if (hors == T)
            s -= 0.7;
        if (p[0] > 10)
            s -= 1;
        if (mn <= 7)
            s += 0.4;
        s += r() * 1.6;
        if (s > bs)
        {
            bs = s;
            best = p;
        }
    }
    return best;
}

//----------------------------------------------------------------------------------------------------------------------
// Les neuf moteurs

Riff imbrique (Hasard& r, int ton, const Consigne& o) noexcept
{
    Riff x;
    x.nb = 2;
    auto& A = x.v[0];
    A.len = o.lenA > 0 ? o.lenA : r.de ({ 12, 12, 14, 10, 6 });
    const int k = A.len < 8 ? 3 : r.de ({ 4, 5, 5 });
    Rangs ps, c;
    ps.push (0);
    for (int i = 1; i < A.len; ++i)
        c.push (i);
    r.meler (c);
    for (int p : c)
    {
        if (ps.n >= k)
            break;
        bool ok = true;
        for (int q : ps)
        {
            const int d = std::abs (q - p);
            if (! (std::min (d, A.len - d) > 1 || r() < 0.08))
            {
                ok = false;
                break;
            }
        }
        if (ok)
            ps.push (p);
    }
    croissant (ps);
    const int sig = ps[std::max (0, ps.n - 1 - (r() < 0.4 ? 1 : 0))];
    for (int i = 0; i < ps.n; ++i)
    {
        const int p = ps[i];
        const int h = p == sig ? r.de ({ 7, 10, 12 }) : r.de ({ 0, 0, 0, 3 });
        auto n = note (p, ton + h);
        n.a = p == 0 || p == sig;
        n.n = p == 0 || p == sig || i % 2 == 0;
        n.l = r() < 0.2 ? 2 : 1;
        A.notes.push (n);
    }
    int lenB = o.lenB;
    if (lenB <= 0)
    {
        Rangs l;
        for (int q : { 16, 16, 10, 14, 9, 7 })
            if (q != A.len)
                l.push (q);
        lenB = l[r.rang (l.n)];
    }
    x.v[1] = imbriquer (A, lenB, r, ton, o.imb);
    return x;
}

/** Tonique tres presente, une note signature, des glisses qui menent vers un accent. */
Riff acid (Hasard& r, int ton) noexcept
{
    Riff x;
    auto& L = x.v[0].notes;
    const int sig = r.de ({ 4, 5, 10, 11, 13 });
    const double don = r.de ({ 0.55, 0.65, 0.72 });
    int prec = 0;
    for (int p = 0; p < 16; ++p)
    {
        const bool fort = p == 0 || p == sig;
        if (! fort && r() > don * (p % 4 == 0 ? 1.15 : p % 2 != 0 ? 0.95 : 0.85))
            continue;
        int d = 0;
        if (p != 0)
        {
            static constexpr int deg[] = { 0, 3, 5, 7, 10, 12, -2 };
            static constexpr double w[] = { 6, 1.6, 0.7, 1.3, 1.3, 3, 0.6 };
            d = fort ? r.de ({ 3, 6, 10, 13 }) : deg[r.poids (w, 7)];
        }
        if (d == prec && d != 0 && r() < 0.6)
            d = 0;
        prec = d;
        auto n = note (p, ton + d);
        n.a = fort || r() < 0.16;
        L.push (n);
    }
    for (int i = 0; i + 1 < L.n; ++i)
        if (const auto& s = L[i + 1]; s.p == L[i].p + 1 && (s.a ? r() < 0.55 : r() < 0.22) && s.bas() != L[i].bas())
            L[i].g = 1;
    noyau (x.v[0], { 0, sig }, r, 5);
    return x;
}

Riff accords (Hasard& r, int ton, const Consigne& o) noexcept
{
    Riff x;
    auto& v = x.v[0];
    const int N = v.len = o.air == 3 ? 128 : 64, T = o.air == 2 ? 2 : 3;
    const auto G = espacer (r, T, N);
    const auto S = deListes (r, { { i_, VI_, iv_ }, { i_, III_, iv_ }, { iv_, i_, VI_ }, { i_, VII_, VI_ }, { VI_, iv_, i_ }, { i_, v_, VI_ } });
    Liste<int, maxVoix> av;
    for (int i = 0; i < T; ++i)
    {
        av = voicing (S[i % 3], ton, o.rich, i > 0 ? &av : nullptr);
        const int p = G[i], esp = mod (G[(i + 1) % T] - p, N);
        const int l = r() < 0.45 && esp > 8 ? r.de ({ 4, 6, 8, 10 }) : r.de ({ 1, 1, 2, 3 });
        auto n = note (p, 0);
        poser (n, av);
        n.k = Genre::accord;
        n.n = 1;
        n.l = (uint8_t) std::max (1, std::min (l, std::min (esp - 1, N - p)));
        n.a = r() < 0.45;
        v.notes.push (n);
    }
    if (o.lien > 0)
    {
        const auto li = liaisons (accordsDe (v), N, r, ton, o.lien, x.dit);
        for (const auto& n : li)
            v.notes.push (n);
    }
    else
    {
        Dit d;
        d.tu = Raison::pasDemandee;
        x.dit.push (d);
    }
    return x;
}

Riff melodie (Hasard& r, int ton) noexcept
{
    Riff x;
    auto& v = x.v[0];
    v.len = 32;
    const auto E = deListes (r, { { 0, 3, 6, 8, 11, 14 }, { 0, 3, 6, 10, 12 }, { 0, 2, 5, 8, 10, 13 }, { 0, 3, 5, 8, 11, 13 } });
    static constexpr int H[] = { 0, 3, 5, 7, 10, 12, 15, 17, 19 };
    int i = r.de ({ 2, 3, 4 });
    for (int b = 0; b < 2; ++b)
        for (int j = 0; j < E.n; ++j)
        {
            if (b == 1 && j == E.n - 1 && r() < 0.5)
                continue;
            i = std::clamp (i + (j < E.n / 2.0 ? 1 : -1) * r.de ({ 1, 1, 2, 0, -1 }), 0, 8);
            auto n = note (b * 16 + E[j], ton + 12 + H[i]);
            n.a = E[j] == 0;
            n.l = 2;
            v.notes.push (n);
        }
    auto& s = v.notes[3 + r.rang (v.notes.n - 3)];
    if (s.bas() + 12 <= ton + 34)
        uneHauteur (s, s.bas() + 12);
    s.a = 1;
    noyau (v, { 0, (int) s.p }, r, 5);
    return x;
}

Riff lourd (Hasard& r, int ton) noexcept
{
    Riff x;
    auto& v = x.v[0];
    v.len = 32;
    const auto G = deListes (r, { { 0, 3, 6, 14 }, { 0, 2, 10, 16, 22 }, { 0, 6, 7, 20, 23 }, { 0, 3, 16, 19, 26 } });
    for (int i = 0; i < G.n; ++i)
    {
        const int h = i == 0 ? 0 : r.de ({ 0, 3, 6, 12, -2, 0 });
        auto n = note (G[i], ton + h);
        n.l = (uint8_t) r.de ({ 2, 3, 4 });
        n.a = i == 0 || r() < 0.3;
        v.notes.push (n);
    }
    for (int i = 0; i + 1 < v.notes.n; ++i)
    {
        auto& n = v.notes[i];
        const auto& s = v.notes[i + 1];
        n.l = (uint8_t) std::min ((int) n.l, s.p - n.p);
        if (s.p == n.p + n.l && r() < 0.6)
            n.g = 1;
    }
    noyau (v, { 0 }, r, 3);
    return x;
}

Riff poly (Hasard& r, int ton, const Consigne& o) noexcept
{
    Riff x;
    x.nb = 2;
    auto& A = x.v[0];
    Rangs mel = liste ({ 0, 3, 7, 10, 12, 5 });
    r.meler (mel);
    const int k = r.de ({ 5, 7 });
    for (int i = 0; i < k; ++i)
    {
        auto n = note (i * 16 / k, ton + 12 + mel[i % 4]);
        n.a = i % 3 == 0;
        A.notes.push (n);
    }
    noyau (A, { 0 }, r, 4);
    x.v[1] = imbriquer (A, o.lenB > 0 ? o.lenB : 12, r, ton + 12, 0.7, 3);
    return x;
}

/** Une cellule tetue qui ne bouge pas, et une basse lente qui change de couleur dessous. */
Riff ostinato (Hasard& r, int ton) noexcept
{
    Riff x;
    x.nb = 2;
    auto &A = x.v[0], &B = x.v[1];
    A.len = r.de ({ 6, 8, 8, 8, 10, 12 });
    const int K = A.len < 8 ? 3 : r.de ({ 4, 4, 5 });
    const auto F = deListes (r, { { 0, 7, 12, 7, 15 }, { 0, 3, 7, 12, 10 }, { 12, 7, 3, 0, 7 }, { 0, 12, 10, 7, 3 }, { 7, 12, 7, 15, 14 }, { 0, 7, 3, 12, 7 } });
    Rangs c;
    for (int i = 1; i < A.len; ++i)
        c.push (i);
    r.meler (c);
    struct C { int p; double s; };
    Liste<C, maxPas> cs;
    for (int p : c)
        cs.push ({ p, p % 2 + (r() - 0.5) * 2.4 });
    trier (cs, [] (const C& a, const C& b) { return a.s < b.s; });
    Rangs ps;
    ps.push (0);
    for (int i = 0; i < K - 1; ++i)
        ps.push (cs[i].p);
    croissant (ps);
    for (int i = 0; i < ps.n; ++i)
    {
        const int p = ps[i];
        auto n = note (p, ton + 12 + F[i]);
        n.n = 1;
        n.a = i == 0 || (p % 4 != 0 && r() < 0.25);
        const int l = r.de ({ 1, 1, 2 });
        n.l = (uint8_t) std::min (l, (i + 1 < ps.n ? ps[i + 1] : A.len) - p);
        A.notes.push (n);
    }
    B.len = 64;
    const auto D = deListes (r, { { 0, -4, 3 }, { 0, -2, -4 }, { 0, 3, -2 }, { 0, -4, -2, 3 }, { 0, 5, -4 } });
    const auto Q = D.n > 3 ? deListes (r, { { 0, 16, 34, 48 }, { 0, 22, 32, 54 } }) : deListes (r, { { 0, 24, 48 }, { 0, 32, 54 }, { 0, 38, 48 }, { 0, 20, 44 } });
    for (int i = 0; i < D.n; ++i)
    {
        auto n = note (Q[i], ton - 12 + (D[i] < -3 ? D[i] + 12 : D[i]));
        n.n = 1;
        n.k = Genre::pedale;
        n.a = i == 0;
        const int l = r.de ({ 8, 12, 16 });
        n.l = (uint8_t) std::min (l, (i + 1 < Q.n ? Q[i + 1] : 64) - Q[i] - 1);
        B.notes.push (n);
    }
    return x;
}

/** Une note grave etouffee sert d'ancre, des quintes accentuees la coupent. Trois fois la meme cellule, puis une reponse. */
Riff rock (Hasard& r, int ton) noexcept
{
    Riff x;
    auto& v = x.v[0];
    v.len = 32;
    const auto C = deListes (r, { { 0, 2, 3, 6 }, { 0, 3, 6 }, { 0, 2, 4, 7 }, { 0, 1, 3, 6 }, { 0, 4, 6, 7 }, { 0, 2, 5, 6 } });
    int q[2] = { 1, 2 };
    if (C.n > 3)
    {
        q[0] = r.de ({ 1, 2 });
        q[1] = 3;
    }
    const int h0 = r.de ({ 3, 5, 7, 10 }), h1 = r.de ({ 3, 5, 10, 12 });
    for (int b = 0; b < 3; ++b)
        for (int i = 0; i < C.n; ++i)
        {
            const int s = (i + 1 < C.n ? C[i + 1] : 8) - C[i], pas = b * 8 + C[i];
            if (i != q[0] && i != q[1])
            {
                auto n = note (pas, ton);
                n.n = b == 0 && i == 0;
                v.notes.push (n);
                continue;
            }
            const int h = i == q[0] ? h0 : h1;
            Liste<int, maxVoix> m;
            m.push (ton + h);
            m.push (ton + h + 7);
            auto n = note (pas, 0);
            poser (n, m);
            n.a = 1;
            n.l = (uint8_t) std::min (s, 2 + (r() < 0.5 ? 1 : 0));
            n.n = b == 0;
            v.notes.push (n);
        }
    const auto f = deListes (r, { { 0, 2, 3, 4 }, { 0, 3, 4, 6 }, { 2, 3, 4, 6 }, { 0, 2, 4 } });
    const auto g = deListes (r, { { 10, 7, 6, 5 }, { 3, 5, 6, 7 }, { 12, 10, 7, 5 }, { 7, 6, 5, 3 } });
    for (int i = 0; i < f.n; ++i)
    {
        auto n = note (24 + f[i], ton + g[i]);
        const bool der = i == f.n - 1;
        n.a = n.n = der;
        n.g = ! der && f[i + 1] == f[i] + 1 && r() < 0.4;
        n.l = der ? 2 : 1;
        v.notes.push (n);
    }
    return x;
}

/** Une guitare tenor pose une question sur une mesure et y repond sur l'autre, une guitare rythmique joue dans ses trous. */
Riff afro (Hasard& r, int ton) noexcept
{
    Riff x;
    x.nb = 2;
    auto &A = x.v[0], &B = x.v[1];
    A.len = 32;
    const auto Q = deListes (r, { { 2, 3, 6, 10, 12 }, { 0, 3, 6, 7, 11 }, { 3, 6, 8, 11, 14 }, { 0, 2, 5, 8, 11 } });
    const auto R = deListes (r, { { 2, 6, 7 }, { 0, 3, 6, 10 }, { 3, 4, 10 }, { 6, 8, 11 } });
    static constexpr int H[] = { 0, 3, 5, 7, 9, 10, 12 };
    int i = r.de ({ 2, 3, 4 });
    for (int j = 0; j < Q.n; ++j)
    {
        auto n = note (Q[j], ton + 12 + H[i]);
        n.a = j == 0;
        n.n = j == 0 || j == 2 || j == Q.n - 1;
        A.notes.push (n);
        i = std::clamp (i + r.de ({ -2, -1, -1, 1, 1, 2 }), 0, 6);
    }
    for (int j = 0; j < R.n; ++j)
    {
        i = std::clamp (i + (i > 2 ? -1 : r.de ({ 0, 1 })), 0, 6);
        const bool der = j == R.n - 1;
        auto n = note (16 + R[j], ton + 12 + (der ? 0 : H[i]));
        n.a = n.n = der;
        A.notes.push (n);
    }
    const int k = r.de ({ 4, 5 });
    B = imbriquer (A, 16, r, ton + 7, 0.85, k);
    for (auto& n : B.notes)
    {
        int m = n.bas();
        while (m > ton + 29)
            m -= 12;
        if (! dansGamme (m, ton))
            m = marche (m, 1, ton);
        Liste<int, maxVoix> d;
        d.push (m);
        d.push (marche (m, 2, ton));
        poser (n, d);
        n.l = 1;
    }
    return x;
}

//----------------------------------------------------------------------------------------------------------------------
// Transformations

/** Part des passages ou le pas p de v tombe en meme temps qu'une note de l'autre sequence. */
double choc (int p, const Voie& v, const Voie* au) noexcept
{
    if (au == nullptr || au->len < 1)
        return 0;
    std::array<bool, maxPas + 1> la {};
    for (const auto& n : au->notes)
        la[n.p] = true;
    int c = 0, t = 0;
    for (int i = p, n = ppcm (v.len, au->len); i < n; i += v.len, ++t)
        if (la[(size_t) (i % au->len)])
            ++c;
    return t > 0 ? (double) c / t : 0;
}

Fait ajoute (Voie& v, Hasard& r, int ton, bool versLaFin, const Voie* au) noexcept
{
    if (v.notes.n == 0)
    {
        auto n = note (0, ton);
        n.c = 1;
        v.notes.push (n);
        return Fait::noteAjoutee;
    }
    std::array<bool, maxPas + 1> pris {};
    for (const auto& n : v.notes)
        pris[n.p] = true;
    Rangs libre;
    for (int p = 0; p < v.len; ++p)
        if (! pris[(size_t) p])
            libre.push (p);
    if (libre.n == 0 || v.notes.n >= maxNotes)
        return Fait::rien;
    const auto ac = accordsDe (v);
    if (ac.n > 1)
    {
        Liste<Dit, 8> sans;
        Liste<Note, 24> L;
        for (const auto& n : liaisons (ac, v.len, r, ton, 3, sans))
            if (! pris[n.p])
                L.push (n);
        if (L.n > 0)
        {
            auto n = L[r.rang (L.n)];
            n.c = 1;
            v.notes.push (n);
            v.ranger();
            return Fait::liaisonAjoutee;
        }
    }
    std::array<double, maxPas> w {};
    for (int i = 0; i < libre.n; ++i)
    {
        const int p = libre[i];
        w[(size_t) i] = ((pris[(size_t) ((p + 1) % v.len)] ? 3 : 1) + (pris[(size_t) ((p - 1 + v.len) % v.len)] ? 1 : 0)
                         + (versLaFin && p > v.len * 0.7 ? 2 : 0))
                      * std::exp (-5 * choc (p, v, au));
    }
    const int p = libre[r.poids (w.data(), libre.n)];
    const Note *s = nullptr, *a = nullptr;
    for (const auto& n : v.notes)
    {
        if (n.p > p && s == nullptr)
            s = &n;
        if (n.p < p)
            a = &n;
    }
    if (s == nullptr)
        s = &v.notes[0];
    if (a == nullptr)
        a = &v.notes[v.notes.n - 1];
    const int ds = s->haut(), da = a->haut();
    const double wm[] = { s->p == (p + 1) % v.len ? 3 : 0.6, 1.4, 1.6 };
    const int quoi = r.poids (wm, 3);
    const int sens = ds < da ? -1 : 1;
    const int h = quoi == 0 ? marche (ds, da < ds ? -1 : 1, ton)
                : quoi == 1 ? da
                            : marche (da, sens * std::max (1, (int) std::floor (std::abs (ds - da) / 4.0 + 0.5)), ton);
    auto n = note (p, h);
    n.c = 1;
    n.k = s->k != Genre::note ? Genre::liaison : Genre::note;
    if (s->p == p + 1 && quoi == 0 && s->k == Genre::note)
        n.g = 1;
    v.notes.push (n);
    v.ranger();
    return Fait::noteAjoutee;
}

bool retire (Voie& v, Hasard& r, bool memeNoyau) noexcept
{
    Rangs L;
    for (int i = 0; i < v.notes.n; ++i)
        if (memeNoyau || ! v.notes[i].n)
            L.push (i);
    if (L.n == 0 || v.notes.n < 2)
        return false;
    v.notes.retirer (L[r.rang (L.n)]);
    return true;
}

const Voie* autre (const Riff& r, int i) noexcept { return r.nb > 1 ? &r.v[(size_t) (1 - i)] : nullptr; }
uint8_t borne (int k) noexcept { return (uint8_t) std::clamp (k, 0, 255); }
} // namespace

//======================================================================================================================
int pgcd (int a, int b) noexcept { return b == 0 ? a : pgcd (b, a % b); }
int ppcm (int a, int b) noexcept { return a * b / std::max (1, pgcd (a, b)); }

bool dansGamme (int m, int ton) noexcept
{
    static constexpr bool g[12] = { true, false, true, true, false, true, false, true, true, false, true, false };
    return g[mod (m - ton, 12)];
}

int marche (int m, int d, int ton) noexcept
{
    const int s = d > 0 ? 1 : -1;
    for (int k = std::abs (d); k > 0;)
    {
        m += s;
        if (dansGamme (m, ton))
            --k;
    }
    return m;
}

Rencontres rencontres (const Voie& A, const Voie& B) noexcept
{
    std::array<int, maxPas + 1> a, b;
    a.fill (-1);
    b.fill (-1);
    for (const auto& n : A.notes)
        a[n.p] = n.bas();
    for (const auto& n : B.notes)
        b[n.p] = n.bas();
    Rencontres r;
    r.cycle = ppcm (A.len, B.len);
    int suite = 0;
    for (int i = 0; i < r.cycle; ++i)
    {
        const int x = a[(size_t) (i % A.len)], y = b[(size_t) (i % B.len)];
        if (x >= 0 && y >= 0)
        {
            ++r.ensemble;
            const int d = std::abs (x - y) % 12;
            if (d == 1 || d == 2 || d == 6 || d == 11)
                ++r.dures;
        }
        else if (y >= 0)
            ++r.seule;
        if (x >= 0 || y >= 0)
            suite = 0;
        else
            r.trou = std::max (r.trou, ++suite);
    }
    return r;
}

Voie imbriquer (const Voie& A, int len, Hasard& r, int ton, double imb, int k) noexcept
{
    len = std::clamp (len, 2, maxPas);
    if (k <= 0)
        k = r.de ({ 3, 4, 4, 5 });
    k = std::min (k, len);
    Rangs hautes = liste ({ 12, 15, 17, 19, 22, 24, 27 });
    r.meler (hautes);
    hautes.n = 3 + (r() < 0.4 ? 1 : 0);
    Voie best;
    double bs = 1e9;
    for (int t = 0; t < 260; ++t)
    {
        Rangs ps;
        for (int i = 0; i < len; ++i)
            ps.push (i);
        r.meler (ps);
        ps.n = k;
        croissant (ps);
        int serre = 0;
        Voie B;
        B.len = len;
        for (int i = 0; i < k; ++i)
        {
            const int d = mod (ps[(i + 1) % k] - ps[i], len);
            if (d != 0 && d < 2)
                ++serre;
        }
        for (int i = 0; i < k; ++i)
        {
            auto n = note (ps[i], ton + hautes[(i * 2 + t % 3) % hautes.n]);
            n.l = r() < 0.25 ? 2 : 1;
            B.notes.push (n);
        }
        const auto c = rencontres (A, B);
        const double tot = std::max (1, c.ensemble + c.seule);
        const double s = std::abs (c.seule / tot - imb) * 10 + c.dures / tot * 8 + serre * 1.2 + std::max (0, c.trou - 3) * 0.35 + r() * 0.5;
        if (s < bs)
        {
            bs = s;
            best = B;
        }
    }
    int i0 = 0;
    for (int i = 0; i < best.notes.n; ++i)
        if (best.notes[i].bas() > best.notes[i0].bas())
            i0 = i;
    best.notes[i0].a = 1;
    for (int i = 0; i < best.notes.n; ++i)
        best.notes[i].n = i % 2 == 0 || i == i0;
    return best;
}

int base (Famille f) noexcept { return f == Famille::acid || f == Famille::lourd ? 33 : 45; }

Riff creer (Famille f, uint32_t graine, const Consigne& o) noexcept
{
    Hasard r (graine);
    const int ton = base (f);
    Riff x;
    switch (f)
    {
        case Famille::imbrique: x = imbrique (r, ton, o); break;
        case Famille::acid: x = acid (r, ton); break;
        case Famille::accords: x = accords (r, ton, o); break;
        case Famille::melodie: x = melodie (r, ton); break;
        case Famille::lourd: x = lourd (r, ton); break;
        case Famille::poly: x = poly (r, ton, o); break;
        case Famille::ostinato: x = ostinato (r, ton); break;
        case Famille::rock: x = rock (r, ton); break;
        case Famille::afro:
        case Famille::nb: x = afro (r, ton); break;
    }
    x.fam = f == Famille::nb ? Famille::afro : f;
    for (auto& v : x.v)
        v.ranger();
    return x;
}

void propre (Riff& r) noexcept
{
    for (auto& v : r.v)
        for (auto& n : v.notes)
            n.c = 0;
}

Compte etape (Riff& riff0, uint32_t graine, bool premiereSeule) noexcept
{
    Hasard r (graine);
    const int ton = base (riff0.fam);
    for (int t = 0; t < 40; ++t)
    {
        Riff x = riff0;
        propre (x);
        const int i = x.nb < 2 ? r.rang (1) : premiereSeule || x.v[1].lente() ? 0 : r.rang (2);
        auto& v = x.v[(size_t) i];
        Rangs lib;
        for (int q = 0; q < v.notes.n; ++q)
            if (! v.notes[q].n)
                lib.push (q);
        // Peu d'accords : la place est au silence, on ajoute rarement.
        const double w[] = { v.notes.n > v.len * 0.62 || (v.a (Genre::accord) && lib.n > 2) ? 0.4 : 2.2, lib.n > 1 ? 1.3 : 0.2, 2.2, 1.2, 1, 1 };
        const int op = r.poids (w, 6);
        Fait f = Fait::rien;
        if (op == 0)
            f = ajoute (v, r, ton, false, autre (x, i));
        else if (op == 1)
            f = retire (v, r, false) ? Fait::noteRetiree : Fait::rien;
        else if (lib.n > 0)
        {
            auto& n = v.notes[lib[r.rang (lib.n)]];
            if (op == 2)
            {
                const int d = r.de ({ -2, -1, 1, 2 });
                if (n.k == Genre::accord)
                    continue;
                for (int q = 0; q < n.nbm; ++q)
                    n.m[(size_t) q] = (int8_t) hauteurValide (marche (n.m[(size_t) q], d, ton));
                n.c = 1;
                f = Fait::hauteur;
            }
            else if (op == 4 && n.k != Genre::accord)
            {
                const int h = n.bas() > ton + 13 ? -12 : 12;
                for (int q = 0; q < n.nbm; ++q)
                    n.m[(size_t) q] = (int8_t) hauteurValide (n.m[(size_t) q] + h);
                n.c = 1;
                f = Fait::octave;
            }
            else if (op == 3)
            {
                const int q = n.p + r.de ({ -1, 1 });
                if (q < 0 || q >= v.len || v.indice (q) >= 0)
                    continue;
                n.p = (uint8_t) q;
                n.c = 1;
                v.ranger();
                f = Fait::decalee;
            }
            else if (op == 5)
            {
                if (v.indice (n.p + n.l) < 0 || n.g)
                    continue;
                n.g = 1;
                n.c = 1;
                f = Fait::glisse;
            }
        }
        if (f != Fait::rien)
        {
            riff0 = x;
            return { f, 1, (uint8_t) (x.nb > 1 ? i + 1 : 0) };
        }
    }
    propre (riff0);
    return {};
}

Compte evoluer (Riff& x, uint32_t graine, const Permis& p, bool premiereSeule) noexcept
{
    Hasard r (graine ^ 0x5bd1e995u);
    const int ton = base (x.fam);
    Compte tout;
    Riff y = x;
    propre (y);
    for (int fois = 0; fois < p.combien; ++fois)
    {
        Compte fait;
        Riff z = y;
        for (int essai = 0; essai < 30 && fait.fait == Fait::rien; ++essai)
        {
            const bool presse = essai < 15; // le caractere d'abord, puis tout ce qui est permis
            const double w[] = { p.ornements ? 3.0 : 0, p.hauteurs && ! (p.caractere != 0 && presse) ? 2.0 : 0, p.accents && ! (p.caractere == 2 && presse) ? 1.4 : 0,
                                 p.noyau ? 0.7 : 0, p.longueurs && x.nb > 1 && ! premiereSeule && ! x.v[1].lente() ? 0.6 : 0 };
            double somme = 0;
            for (double q : w)
                somme += q;
            if (somme <= 0)
                return tout;
            const int quoi = r.poids (w, 5);
            const int s = x.nb < 2 || premiereSeule || x.v[1].lente() ? 0 : r.rang (2);
            const auto seq = (uint8_t) (x.nb > 1 ? s + 1 : 0);
            if (quoi <= 1)
            {
                Riff essaye = y;
                const auto c = etape (essaye, r.a + (uint32_t) essai * 7919u, premiereSeule);
                r();
                const bool plus = c.fait == Fait::noteAjoutee || c.fait == Fait::liaisonAjoutee, moins = c.fait == Fait::noteRetiree;
                const bool bouge = c.fait == Fait::hauteur || c.fait == Fait::octave;
                const bool ok = quoi == 0 ? (plus || moins || c.fait == Fait::decalee) && ! (presse && ((p.caractere == 1 && ! plus) || (p.caractere == 2 && ! moins))) : bouge;
                if (ok)
                {
                    z = essaye;
                    fait = c;
                }
            }
            else if (quoi == 2) // un accent qui va ou qui vient, ou un glisse
            {
                auto& v = z.v[(size_t) s];
                if (v.notes.n == 0)
                    continue;
                auto& n = v.notes[r.rang (v.notes.n)];
                if (n.k == Genre::pedale)
                    continue;
                if (r() < 0.35 && ! n.g && v.indice (n.p + n.l) >= 0)
                {
                    n.g = 1;
                    fait = { Fait::glisse, 1, seq };
                }
                else
                {
                    n.a = ! n.a;
                    fait = { Fait::accent, 1, seq };
                }
                n.c = 1;
            }
            else if (quoi == 3) // une note du noyau fait un pas dans la gamme
            {
                auto& v = z.v[(size_t) s];
                if (v.notes.n == 0)
                    continue;
                auto& n = v.notes[r.rang (v.notes.n)];
                if (! n.n || n.k == Genre::accord)
                    continue;
                const int d = r.de ({ -2, -1, 1, 2 });
                for (int q = 0; q < n.nbm; ++q)
                    n.m[(size_t) q] = (int8_t) hauteurValide (marche (n.m[(size_t) q], d, ton));
                n.c = 1;
                fait = { Fait::noyauBouge, 1, seq };
            }
            else // la boucle 2 gagne un pas, ou perd un pas vide
            {
                auto& v = z.v[1];
                const int d = v.len <= 5 ? 1 : v.len >= 30 ? -1 : r.de ({ -1, 1 });
                if (d < 0 && v.indice (v.len - 1) >= 0)
                    continue;
                v.len += d;
                fait = { Fait::longueur, (uint8_t) v.len, 2 };
            }
        }
        if (fait.fait == Fait::rien)
            break;
        // ce qui avait deja change dans cette etape reste marque
        for (size_t s = 0; s < 2; ++s)
            for (const auto& n : y.v[s].notes)
                if (n.c)
                    if (const int q = z.v[s].indice (n.p); q >= 0)
                        z.v[s].notes[q].c = 1;
        y = z;
        fait.autres = (uint8_t) (tout.fait == Fait::rien ? 0 : tout.autres + 1);
        tout = fait;
    }
    x = y;
    return tout;
}

Compte developper (Riff& x, uint32_t graine) noexcept
{
    Hasard r (graine);
    propre (x);
    int k = 0;
    for (int i = 0; i < x.nb; ++i)
    {
        auto& v = x.v[(size_t) i];
        if (v.lente())
            continue;
        const int n = v.a (Genre::accord) ? 2 : std::max (2, (int) std::floor ((v.len - v.notes.n) * (x.nb > 1 ? 0.22 : 0.38) + 0.5));
        for (int j = 0; j < n; ++j)
            if (ajoute (v, r, base (x.fam), true, autre (x, i)) != Fait::rien)
                ++k;
    }
    return { Fait::developpe, borne (k), 0 };
}

Compte contraster (Riff& x, uint32_t graine) noexcept
{
    Hasard r (graine);
    const int ton = base (x.fam);
    propre (x);
    for (int i = 0; i < x.nb; ++i)
    {
        auto& v = x.v[(size_t) i];
        if (v.notes.n == 0)
            continue;
        if (v.a (Genre::accord))
        {
            Liste<int, maxVoix> av;
            Liste<Note, maxNotes> garde;
            for (auto& n : v.notes)
            {
                if (n.k == Genre::accord)
                {
                    const int deg = r.de ({ (int) iv_, (int) VI_, (int) III_, (int) v_, (int) VII_ });
                    av = voicing (deg, ton, std::clamp (n.nbm - 1, 1, 4), &av);
                    poser (n, av);
                    n.c = 1;
                }
                if (n.k != Genre::liaison)
                    garde.push (n);
            }
            v.notes = garde;
            for (auto n : liaisons (accordsDe (v), v.len, r, ton, 2, x.dit))
                if (v.indice (n.p) < 0)
                {
                    n.c = 1;
                    v.notes.push (n);
                }
            v.ranger();
            continue;
        }
        int g = 127, haut = 0;
        for (const auto& n : v.notes)
        {
            g = std::min (g, n.bas());
            haut = std::max (haut, n.bas());
        }
        const int d = r.de ({ -2, 2, 3 });
        for (auto& n : v.notes)
        {
            n.c = 1;
            if (n.k == Genre::pedale || n.nbm > 1)
            {
                for (int q = 0; q < n.nbm; ++q)
                    n.m[(size_t) q] = (int8_t) hauteurValide (marche (n.m[(size_t) q], std::clamp (d, -1, 1), ton));
                continue;
            }
            int m = g + haut - n.bas();
            if (! dansGamme (m, ton))
                ++m;
            uneHauteur (n, marche (m, d, ton));
        }
    }
    return { Fait::contraste, 0, 0 };
}

Compte depouiller (Riff& x, uint32_t graine) noexcept
{
    Hasard r (graine);
    propre (x);
    int k = 0;
    for (int i = 0; i < x.nb; ++i)
    {
        auto& v = x.v[(size_t) i];
        const auto libres = [&v] { return (int) std::count_if (v.notes.begin(), v.notes.end(), [] (const Note& n) { return ! n.n; }); };
        const int lib = libres(), n = lib > 0 ? std::max (1, (lib + 1) / 2) : 1;
        for (int j = 0; j < n; ++j)
            if (retire (v, r, libres() == 0))
                ++k;
    }
    return { Fait::depouille, borne (k), 0 };
}

Compte seulNoyau (Riff& x) noexcept
{
    propre (x);
    for (int i = 0; i < x.nb; ++i)
    {
        auto& v = x.v[(size_t) i];
        for (int q = v.notes.n - 1; q >= 0; --q)
            if (! v.notes[q].n)
                v.notes.retirer (q);
    }
    x.dit.n = 0;
    return { Fait::seulNoyau, 0, 0 };
}

Compte ornements (Riff& x, uint32_t graine, int q) noexcept
{
    Hasard r (graine);
    const Riff avant = x;
    const int ton = base (x.fam);
    q = std::clamp (q, 0, 3);
    seulNoyau (x);
    int k = 0;
    for (int i = 0; i < x.nb; ++i)
    {
        auto& v = x.v[(size_t) i];
        if (v.a (Genre::accord))
        {
            if (q > 0)
                for (auto n : liaisons (accordsDe (v), v.len, r, ton, q, x.dit))
                    if (v.indice (n.p) < 0)
                    {
                        n.c = 1;
                        v.notes.push (n);
                        ++k;
                    }
            v.ranger();
            continue;
        }
        if (avant.v[(size_t) i].lente())
        {
            v = avant.v[(size_t) i];
            for (auto& n : v.notes)
                n.c = 0;
            continue;
        }
        static constexpr double part[] = { 0, 0.15, 0.32, 0.6 };
        const int n = (int) std::floor ((v.len - v.notes.n) * part[q] + 0.5);
        for (int j = 0; j < n; ++j)
            if (ajoute (v, r, ton, false, autre (x, i)) != Fait::rien)
                ++k;
        for (int j = 0; j < v.notes.n; ++j)
        {
            auto& o = v.notes[j];
            if (o.n)
                continue;
            if (r() < 0.15)
                o.a = 1;
            const bool suit = j + 1 < v.notes.n && v.notes[j + 1].p == o.p + 1 && v.notes[j + 1].bas() != o.bas();
            o.g = suit && r() < (x.fam == Famille::acid ? 0.4 : 0.12);
        }
    }
    return { Fait::ornements, borne (k), 0 };
}

Compte noyauNeuf (Riff& x, uint32_t graine, const Consigne& o) noexcept
{
    Hasard r (graine);
    const int ton = base (x.fam);
    propre (x);
    const Riff N = creer (x.fam, graine, o);
    for (int i = 0; i < x.nb; ++i)
    {
        auto& v = x.v[(size_t) i];
        const Voie src = i == 0                                                                    ? N.v[0]
                       : N.nb > 1 && (v.lente() || (x.fam == Famille::afro && v.len == 16)) ? N.v[1]
                                                                                                   : imbriquer (x.v[0], v.len, r, ton, o.imb);
        Liste<Note, maxNotes> C, anc;
        for (auto n : src.notes)
            if (n.n && n.p < v.len)
            {
                n.c = 1;
                n.g = 0;
                C.push (n);
            }
        if (C.n == 0)
        {
            auto n = note (0, ton);
            n.n = n.c = 1;
            C.push (n);
        }
        for (const auto& n : v.notes)
            if (n.n)
                anc.push (n);
        const auto suivant = [] (const Liste<Note, maxNotes>& L, int p) -> const Note& {
            for (int q = 0; q < L.n; ++q)
                if (L[q].p >= p)
                    return L[q];
            return L[0];
        };
        // Les ornements restent a leur place et se recalent sur la note du noyau qu'ils servaient.
        Voie w;
        w.len = v.len;
        w.notes = C;
        for (auto n : v.notes)
        {
            if (n.n || std::any_of (C.begin(), C.end(), [&n] (const Note& q) { return q.p == n.p; }))
                continue;
            if (anc.n > 0)
            {
                const int cible = suivant (C, n.p).haut();
                int m = n.bas() + cible - suivant (anc, n.p).haut();
                if (! dansGamme (m, ton))
                    m += m > cible ? -1 : 1;
                uneHauteur (n, m);
                n.c = 0;
            }
            w.notes.push (n);
        }
        w.ranger();
        v = w;
    }
    x.dit.n = 0;
    return { Fait::noyauNeuf, 0, 0 };
}

Compte seconde (Riff& x, uint32_t graine, int len, double imb) noexcept
{
    Hasard r (graine);
    propre (x);
    x.nb = 2;
    x.v[1] = imbriquer (x.v[0], len, r, base (x.fam), imb);
    for (auto& n : x.v[1].notes)
        n.c = 1;
    return { Fait::seconde, borne (x.v[1].notes.n), 2 };
}

Ecart ecart (const Riff& a, const Riff& b) noexcept
{
    const auto absentes = [] (const Riff& x, const Riff& y) {
        int k = 0;
        for (int i = 0; i < x.nb; ++i)
            for (const auto& n : x.v[(size_t) i].notes)
            {
                const auto& w = y.v[(size_t) i];
                const int q = i < y.nb ? w.indice (n.p) : -1;
                if (q < 0 || ! w.notes[q].memes (n))
                    ++k;
            }
        return k;
    };
    return { absentes (b, a), absentes (a, b) };
}
} // namespace riff::algos
