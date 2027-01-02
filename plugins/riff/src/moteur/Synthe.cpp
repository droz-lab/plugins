#include "Synthe.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <memory>

namespace riff
{
namespace
{
constexpr double pi = 3.14159265358979323846, deuxPi = 2 * pi;

/** tanh rapide, juste a mieux que 0,1 % sur la plage utile. */
inline double th (double x) noexcept
{
    x = std::clamp (x, -4.9, 4.9);
    const double y = x * x;
    return x * (135135 + y * (17325 + y * (378 + y))) / (135135 + y * (62370 + y * (3150 + 28 * y)));
}
/** sin (2 pi x), x en tours. */
inline double sinus (double x) noexcept
{
    x -= std::floor (x + 0.5);
    if (x > 0.25)
        x = 0.5 - x;
    else if (x < -0.25)
        x = -0.5 - x;
    const double z = x * x;
    return x * (6.28318530718 + z * (-41.3417022404 + z * (81.6052492761 + z * (-76.7058597531 + z * 42.0586939449))));
}
inline double enHz (double m) noexcept { return 440 * std::exp2 ((m - 69) / 12); }
/** Correction d'une marche de dent de scie (PolyBLEP) : q phase, d avance par echantillon. */
inline double coin (double q, double d) noexcept
{
    if (q < d)
    {
        const double u = q / d;
        return u + u - u * u - 1;
    }
    if (q > 1 - d)
    {
        const double u = (q - 1) / d;
        return u * u + u + u + 1;
    }
    return 0;
}
inline double scie (double q, double d) noexcept { return 2 * q - 1 - coin (q, d); }
inline double tour (double x) noexcept { return x >= 1 ? x - 1 : x; }

//======================================================================================================================
// Tables d'ondes, calculees une fois : 3 tables x 8 dessins x 9 richesses.
constexpr int nbTables = 3, nbDessins = 8, nbRichesses = 9, tailleTable = 2048, maxHarmo = 512;
struct Tables
{
    std::vector<float> d;
    Tables() : d ((size_t) (nbTables * nbDessins * nbRichesses * (tailleTable + 1)))
    {
        using C = std::complex<double>;
        std::vector<C> h ((size_t) tailleTable);
        for (int t = 0; t < nbTables; ++t)
            for (int k = 0; k < nbDessins; ++k)
            {
                std::array<C, maxHarmo + 1> a {};
                double e = 0;
                for (int n = 1; n <= maxHarmo; ++n)
                {
                    a[(size_t) n] = harmonique (t, k, n);
                    e += std::norm (a[(size_t) n]);
                }
                const double g = 0.55 / std::sqrt (std::max (1.0e-9, e / 2));
                for (int r = 0; r < nbRichesses; ++r)
                {
                    std::fill (h.begin(), h.end(), C {});
                    const int H = maxHarmo >> r;
                    for (int n = 1; n <= H; ++n) // les derniers s'estompent, la coupure ne sonne pas
                        h[(size_t) n] = a[(size_t) n] * g * (n > H * 3 / 4 && H > 4 ? 1 - (n - H * 0.75) / (H * 0.3) : 1.0);
                    transformer (h);
                    float* s = ligne (t, k, r);
                    for (int i = 0; i < tailleTable; ++i)
                        s[i] = (float) h[(size_t) i].imag();
                    s[tailleTable] = s[0];
                }
            }
    }
    float* ligne (int t, int k, int r) noexcept { return d.data() + (size_t) (((t * nbDessins + k) * nbRichesses + r) * (tailleTable + 1)); }

    static std::complex<double> harmonique (int t, int k, int n)
    {
        const double x = n;
        if (t == 0) // Basic : sine, triangle, saw douce, saw, square, pulse de plus en plus fine
        {
            const double impair = n % 2;
            switch (k)
            {
                case 0: return n == 1 ? 1 : n == 2 ? 0.05 : 0;
                case 1: return impair * ((n / 2) % 2 != 0 ? -1 : 1) / (x * x);
                case 2: return std::exp (-x / 14) / x;
                case 3: return 1 / x;
                case 4: return impair / x;
                case 5: return std::sin (pi * x * 0.3) / x;
                case 6: return std::sin (pi * x * 0.17) / x;
                default: return std::sin (pi * x * 0.07) / x;
            }
        }
        if (t == 1) // Vocal : ou, o, a, e, i... ecrites pour une note grave
        {
            static constexpr double v[8][3] = { { 300, 760, 2240 }, { 420, 820, 2500 }, { 570, 950, 2450 }, { 740, 1150, 2550 },
                                                { 660, 1500, 2500 }, { 520, 1840, 2600 }, { 380, 2150, 2850 }, { 280, 2350, 3200 } };
            const double f = x * 110;
            double a = 0.05 * std::exp (-f / 900);
            static constexpr double force[] = { 1, 0.75, 0.42 }, large[] = { 95, 130, 200 };
            for (int q = 0; q < 3; ++q)
            {
                const double u = (f - v[k][q]) / large[q];
                a += force[q] / (1 + u * u);
            }
            return std::polar (a / std::pow (x, 0.35), 0.4 * x * (x > 1 ? std::sin (x) * 0.3 : 0));
        }
        // Digital : spectres troues, metalliques, en grappes
        switch (k)
        {
            case 0: return (n == 1 ? 1 : 0) + (n % 4 == 0 ? 0.8 / x : 0);
            case 1: return (n % 3 == 1 ? 1 : 0.1) / std::pow (x, 0.8);
            case 2: return std::pow (std::abs (std::cos (x * 0.55)), 3) / std::pow (x, 0.7);
            case 3: return (n == 1 || n == 2 || n == 3 || n == 5 || n == 8 || n == 13 || n == 21 || n == 34 || n == 55 || n == 89) ? std::polar (1 / std::pow (x, 0.45), x) : 0;
            case 4: return std::polar (std::exp (-std::pow ((x - 9) / 4, 2)) * 0.8 + (n == 1 ? 1 : 0), x * 1.7);
            case 5: return std::polar (std::exp (-std::pow ((x - 18) / 5, 2)) * 0.8 + std::exp (-std::pow ((x - 5) / 2, 2)) * 0.5 + (n == 1 ? 0.9 : 0), x * 2.3);
            case 6: return std::polar ((((n * 7) % 11) < 4 ? 1.0 : 0.08) / std::pow (x, 0.6), x * x * 0.05);
            default: return std::polar ((((n * 5) % 13) < 3 ? 1.0 : 0.05) / std::pow (x, 0.4) * std::exp (-x / 120), x * x * 0.11);
        }
    }
    static void transformer (std::vector<std::complex<double>>& a)
    {
        const size_t n = a.size();
        for (size_t i = 1, j = 0; i < n; ++i)
        {
            size_t b = n >> 1;
            for (; (j & b) != 0; b >>= 1)
                j ^= b;
            j ^= b;
            if (i < j)
                std::swap (a[i], a[j]);
        }
        for (size_t l = 2; l <= n; l <<= 1)
        {
            const auto w0 = std::polar (1.0, deuxPi / (double) l);
            for (size_t i = 0; i < n; i += l)
            {
                std::complex<double> w = 1;
                for (size_t k = 0; k < l / 2; ++k, w *= w0)
                {
                    const auto u = a[i + k], v = a[i + k + l / 2] * w;
                    a[i + k] = u + v;
                    a[i + k + l / 2] = u - v;
                }
            }
        }
    }
};
Tables& tables()
{
    static Tables t;
    return t;
}
struct Lecture // ou lire, prepare une fois par petit bloc
{
    const float *a, *b;
    double k;
    double operator() (double q) const noexcept
    {
        const double x = q * tailleTable;
        const int i = std::clamp ((int) x, 0, tailleTable - 1);
        const double f = x - i;
        return (a[i] + (a[i + 1] - a[i]) * f) * (1 - k) + (b[i] + (b[i + 1] - b[i]) * f) * k;
    }
};
Lecture viser (int table, float position, double hz) noexcept
{
    auto& t = tables();
    int r = 0;
    while (r < nbRichesses - 1 && (maxHarmo >> r) * hz > 19000)
        ++r;
    const double x = std::clamp (position, 0.0f, 1.0f) * (nbDessins - 1);
    const int i = std::min ((int) x, nbDessins - 2);
    table = std::clamp (table, 0, nbTables - 1);
    return { t.ligne (table, i, r), t.ligne (table, i + 1, r), x - i };
}

//======================================================================================================================
struct Voyelle { double f[3]; };
constexpr Voyelle voyelles[] = { { { 300, 760, 2240 } }, { { 500, 850, 2400 } }, { { 750, 1150, 2600 } }, { { 560, 1750, 2550 } }, { { 310, 2250, 3050 } } };

/** Ce qu'un filtre doit savoir pour seize echantillons. */
struct Coefs
{
    Filtre type;
    double r, fs, kFb;
    double vg[3] {}, vh[3] {}, vq = 0;
};

inline double filtrer (std::array<double, 6>& s, double& fbh, const Coefs& c, double x, double g) noexcept
{
    const double r = c.r;
    switch (c.type)
    {
        case Filtre::ladder:
        {
            const double k = 4.15 * r, u = th (x * (1 + k * 0.45) - k * s[3]);
            s[0] += g * (u - s[0]);
            s[1] += g * (s[0] - s[1]);
            s[2] += g * (s[1] - s[2]);
            s[3] += g * (s[2] - s[3]);
            return s[3] * 1.15;
        }
        case Filtre::diode:
        {
            const double h = std::min (0.42, g * 1.35), k = 27 * r;
            fbh += c.kFb * (s[3] - fbh);
            const double u = th (x * (1.1 + k * 0.1) - k * (s[3] - fbh * 0.7));
            s[0] += h * (u - s[0] + s[1] * 0.5);
            s[1] += h * 0.5 * (s[0] - 2 * s[1] + s[2]);
            s[2] += h * 0.5 * (s[1] - 2 * s[2] + s[3]);
            s[3] += h * 0.5 * (s[2] - 2 * s[3]);
            return (s[3] * 2.6 + s[2] * 0.35) * 1.3;
        }
        case Filtre::scream:
        {
            const double k = 2.05 * r;
            s[0] += g * (x * 0.95 - s[0]);
            s[1] += g * (s[0] - s[1] + th (1.6 * k * (s[1] - s[2])) * 0.62);
            s[2] += g * (s[1] - s[2]);
            return s[1] * 0.85 + (s[1] - s[2]) * r * 0.9;
        }
        case Filtre::vowel:
        case Filtre::nb: break;
    }
    static constexpr double force[] = { 1.0, 0.8, 0.5 };
    double y = 0;
    for (size_t q = 0; q < 3; ++q)
    {
        const double v3 = x - s[2 * q + 1], v1 = c.vh[q] * (s[2 * q] + c.vg[q] * v3), v2 = s[2 * q + 1] + c.vg[q] * v1;
        s[2 * q] = 2 * v1 - s[2 * q];
        s[2 * q + 1] = 2 * v2 - s[2 * q + 1];
        y += v1 * force[q];
        if (q == 0)
            y += v2 * 0.28; // un peu du grave, sinon la voix n'a plus de poids
    }
    return y * (0.62 - 0.3 * c.r);
}
} // namespace

float lireTable (int table, float position, double phase, double hz) noexcept { return (float) viser (table, position, hz) (phase - std::floor (phase)); }
float formeAnalog (float onde, double q) noexcept
{
    q -= std::floor (q);
    const double b = std::min (1.0f, 2 * onde), l = 0.5 - 0.42 * std::max (0.0f, 2 * onde - 1), s = 2 * q - 1;
    return (float) (s * (1 - b) * 0.8 + (s - (2 * tour (q + l) - 1)) * b * 0.62);
}

//======================================================================================================================
void Voix::preparer (double frequence, uint32_t graine)
{
    tables();
    sr = frequence > 0 ? frequence : 48000;
    etatAlea = graine * 2654435761u + 1;
    tailleCorde = (int) (sr / 24) + 8;
    cordes.assign ((size_t) (tailleCorde * maxCorps), 0.0f);
    p = cible;
    vider();
}

/** Passe-bas de la descente en frequence, coupe a 0,45 fois la frequence de sortie. Une ligne mono merite quatre fois, les accords deux. */
void Voix::reglerFir() noexcept
{
    os = sr < 60000 ? (mono() ? 4 : 2) : sr < 120000 && mono() ? 2 : 1;
    fs = sr * os;
    nFir = 12 * os;
    double total = 0;
    for (int i = 0; i < nFir; ++i)
    {
        const double x = i - (nFir - 1) / 2.0, c = 0.9 / os, u = 2 * pi * i / (nFir - 1);
        const double w = 0.42 - 0.5 * std::cos (u) + 0.08 * std::cos (2 * u);
        fir[(size_t) i] = os == 1 ? (i == 0 ? 1.0 : 0.0) : w * std::sin (pi * x * c) / (pi * x);
        total += fir[(size_t) i];
    }
    for (int i = 0; i < nFir; ++i)
        fir[(size_t) i] /= total;
    z = {};
    zi = 0;
}

void Voix::vider() noexcept
{
    for (auto& c : corps)
        c.actif = false;
    reglerFir();
    for (auto& c : caisse)
        c.y1 = c.y2 = 0;
    cx1 = cx2 = 0;
    caisseL = p.caisse;
    caisseDe = -1;
    charge = 0;
    silence = 0;
    cutL = p.cut + ouverture;
    resL = p.res;
    declic = 1;
    repos = true;
    stereo = false;
}

float Voix::alea() noexcept
{
    etatAlea = etatAlea * 1664525u + 1013904223u;
    return (float) (etatAlea >> 8) / 16777216.0f;
}

/** Ce qui ne s'entend qu'a la note suivante. */
void Voix::prendreNote() noexcept
{
    p.ratio = cible.ratio;
    p.fmDec = cible.fmDec;
    p.tenue = cible.tenue;
    p.corde = cible.corde;
    p.doigt = cible.doigt;
    p.place = cible.place;
    p.mute = cible.mute;
    p.claque = cible.claque;
    p.pupitre = cible.pupitre;
    p.matiere = cible.matiere;
    p.durete = cible.durete;
    p.anneau = cible.anneau;
    p.clair = cible.clair;
    p.tube = cible.tube;
    p.attaque = cible.attaque;
    p.attaqueF = cible.attaqueF;
    p.relache = cible.relache;
}

/** Le nouveau type de source ou de filtre prend la place, silence fait. */
void Voix::adopter() noexcept
{
    if (p.source != cible.source || p.poly != cible.poly)
        for (auto& c : corps)
            c.actif = false;
    p.source = cible.source;
    p.poly = cible.poly;
    p.filtre = cible.filtre;
    p.filtreOn = cible.filtreOn;
    for (auto& c : corps)
        c.f = {};
    reglerFir();
}

void Voix::relacher() noexcept
{
    for (auto& c : corps)
    {
        c.lache = true;
        c.porte = 0;
    }
}

void Voix::relacher (int note) noexcept
{
    for (auto& c : corps)
        if (c.actif && ! c.ligne && std::lround (c.note) == note)
        {
            c.lache = true;
            c.porte = 0;
        }
}

Voix::Corps& Voix::place() noexcept
{
    size_t k = 0;
    for (size_t i = 0; i < corps.size(); ++i)
    {
        if (! corps[i].actif)
            return corps[i];
        if (corps[i].t > corps[k].t)
            k = i;
    }
    return corps[k];
}

void Voix::jouer (const int* m, int nb, float force, bool glisse, float duree, bool lie) noexcept
{
    nb = std::clamp (nb, 1, 6);
    force = std::clamp (force, 0.05f, 1.0f);
    if (repos)
    {
        p = cible;
        vider();
        repos = false;
    }
    else if (p.source != cible.source || p.poly != cible.poly) // la note qui arrive porte deja le nouveau son
        adopter();
    prendreNote();
    silence = 0;
    const float acc = std::clamp ((force - 0.55f) / 0.3f, 0.0f, 1.0f);
    charge = acc > 0.5f ? std::min (1.6f, charge * 0.72f + 0.55f) : charge * 0.4f; // des accents de suite montent, comme sur une 303
    if (mono())
    {
        for (int i = 0; i < maxCorps; ++i)
        {
            auto& o = corps[(size_t) i];
            if (i >= nb)
            {
                o.porte = 0;
                continue;
            }
            const bool suite = lie && o.actif && o.amp > 0.01;
            const double f = enHz (m[i]);
            if (! o.actif)
            {
                o = {};
                for (auto& q : o.phase)
                    q = alea();
                o.phase[0] = 0;
            }
            o.actif = o.ligne = true;
            o.lache = false;
            o.fin = 1;
            o.but = f;
            if (! suite)
                o.hz = f;
            o.note = (float) m[i];
            o.force = force;
            o.acc = acc;
            o.gain = 1 / std::sqrt ((float) nb);
            o.porte = (long long) (duree * sr * (glisse ? 1.02 : std::min (1.0, 0.45 + 0.5 * p.tenue)));
            if (! suite)
            {
                o.aF = p.attaqueF > 0.002f ? 0 : 1;
                o.amp *= p.tient + (1 - p.tient) * o.chute; // on repart du niveau entendu, sans saut
                o.chute = 1;
            }
            o.eF = suite ? std::max (o.eF, acc > 0.5f ? 0.75 : 0.35) : 1;
            o.d = std::max (0.01f, p.tenue);
            o.t = 0;
        }
        return;
    }
    const float g = 1 / std::sqrt ((float) nb);
    for (int i = 0; i < nb; ++i)
    {
        const int joueurs = p.source == Source::string ? 1 + (int) std::lround (3 * p.pupitre) : 1;
        for (int j = 0; j < joueurs; ++j)
            lancer (enHz (m[i]), (float) m[i], force, nb, duree, j == 0 ? 0 : (int) ((0.004 + 0.018 * alea()) * sr), j == 0 ? 0 : (alea() * 2 - 1) * 9,
                    joueurs == 1 ? 0.0f : 0.7f * (2 * (float) j / (float) (joueurs - 1) - 1), g / std::sqrt ((float) joueurs));
    }
}

void Voix::lancer (double f, float note, float force, int, float duree, int retard, float cents, float pan, float gain) noexcept
{
    auto& o = place();
    const auto k = (size_t) (&o - corps.data());
    o = {};
    o.actif = true;
    o.hz = o.but = f * std::exp2 (cents / 1200);
    o.note = note;
    o.force = force;
    o.acc = std::clamp ((force - 0.55f) / 0.3f, 0.0f, 1.0f);
    o.gain = gain;
    o.gL = std::min (1.0f, 1 - pan);
    o.gR = std::min (1.0f, 1 + pan);
    o.attente = retard;
    o.eF = 1;
    o.aF = p.attaqueF > 0.002f ? 0 : 1;
    o.amp = 1;
    o.porte = (long long) (duree * sr);
    for (auto& q : o.phase)
        q = alea();
    o.p1 = p.source == Source::fm ? 0 : alea();
    o.d = std::max (0.01f, p.tenue * std::min (4.0f, 0.75f + 0.3f * duree / 0.12f));
    if (p.source == Source::string)
        pincer (o, k);
    else if (p.source == Source::mallet)
        frapper (o);
}

/** La corde : deux impulsions opposees (l'endroit ou on pince), adoucies par le doigt. L'aigu dure aussi longtemps qu'il doit. */
void Voix::pincer (Corps& o, size_t k) noexcept
{
    static constexpr float tenues[] = { 1.0f, 0.34f, 0.5f, 0.85f }, brillances[] = { 0.74f, 0.62f, 0.48f, 0.38f };
    static constexpr float pulpes[] = { 0, 0, 0.7f, 1.3f }; // un doigt plus large sur une corde plus grosse, en octaves
    const auto type = (size_t) std::clamp (p.corde, 0, 3);
    const double f = std::min (o.hz, sr * 0.2);
    o.d = std::max (0.02f, p.tenue * tenues[type] * (1 - 0.88f * p.mute) * (float) std::pow (f / 110, -0.25) * (0.8f + 0.4f * o.force));
    o.a = brillances[type] * (1 - 0.55f * p.mute);
    const double w = deuxPi * f / sr, a = o.a;
    const double module = a / std::sqrt (1 + (1 - a) * (1 - a) - 2 * (1 - a) * std::cos (w));
    o.boucle = (float) std::min (0.99995, std::exp (-1 / (o.d * f)) / module);
    const double N = std::clamp (sr / f - std::atan2 ((1 - a) * std::sin (w), 1 - (1 - a) * std::cos (w)) / w, 2.4, (double) tailleCorde - 4);
    o.n = (int) (N - 0.3);
    const double reste = N - o.n;
    o.ap = (float) ((1 - reste) / (1 + reste));
    o.taille = o.n + 2;
    float* b = cordes.data() + k * (size_t) tailleCorde;
    const int q = std::clamp ((int) ((0.45f - 0.39f * p.place) * (float) o.n), 1, o.n - 1);
    for (int i = 0; i < o.n; ++i)
        b[i] = (i == 0 ? 1.0f : 0.0f) - (i == q ? 1.0f : 0.0f) + (alea() * 2 - 1) * 0.06f * (0.4f + p.doigt);
    // Le doigt : deux passages d'un passe-bas qui boucle
    const float doux = (float) (1 - std::exp (-deuxPi * 500 * std::exp2 (4.6 * std::min (1.0f, p.doigt * 0.8f + 0.35f * o.force) - pulpes[type]) / sr));
    for (int tourne = 0; tourne < 2; ++tourne)
    {
        float l = 0;
        for (int i = 0; i < 2 * o.n; ++i)
        {
            l += doux * (b[i % o.n] - l);
            if (i >= o.n)
                b[i - o.n] = l;
        }
    }
    double e = 0, moy = 0;
    for (int i = 0; i < o.n; ++i)
        moy += b[i];
    for (int i = 0; i < o.n; ++i)
    {
        b[i] -= (float) (moy / o.n);
        e += b[i] * b[i];
    }
    const float g = (float) (0.42 / std::sqrt (std::max (1.0e-9, e / o.n)));
    for (int i = 0; i < o.n; ++i)
        b[i] *= g;
    b[o.n] = b[o.n + 1] = 0;
}

void Voix::frapper (Corps& o) noexcept
{
    struct Matiere { double f[4], a[4], d[4], duree; };
    static constexpr Matiere matieres[] = {
        { { 1, 3.93, 9.2, 16.1 }, { 1, 0.42, 0.2, 0.1 }, { 1, 0.3, 0.12, 0.06 }, 1.0 },
        { { 1, 2.76, 5.4, 8.93 }, { 1, 0.6, 0.45, 0.28 }, { 1, 0.7, 0.5, 0.35 }, 2.4 },
        { { 1, 2.32, 4.25, 6.63 }, { 1, 0.35, 0.5, 0.22 }, { 1, 0.5, 0.35, 0.2 }, 1.6 },
    };
    const auto& m = matieres[std::clamp (p.matiere, 0, 2)];
    const double T = std::max (0.015, p.tenue * m.duree * (0.3 + 1.4 * p.anneau) * std::pow (o.hz / 220, -0.3));
    o.d = (float) T;
    double e = 0;
    std::array<double, nbModes> a {};
    for (int k = 0; k < 4; ++k)
        if (o.hz * m.f[k] < 0.45 * sr)
            a[(size_t) k] = m.a[k] * std::pow (0.35 + 1.1 * p.durete * (0.55 + 0.6 * o.force), 0.9 * k) * std::pow (0.45 + 1.1 * p.clair, 0.7 * k);
    a[4] = 0.7 * p.tube; // le tube repond a la fondamentale, un souffle plus haut : ca bat doucement
    for (double x : a)
        e += x * x;
    for (size_t k = 0; k < nbModes; ++k)
    {
        const double f = (k < 4 ? m.f[k] : 1.0) * o.hz + (k == 4 ? 0.9 : 0), w = deuxPi * f / sr;
        o.co[k] = std::cos (w);
        o.si[k] = std::sin (w);
        o.de[k] = std::exp (-1 / ((k < 4 ? m.d[k] : 1.7) * T * sr));
        o.re[k] = 0; // le mode part de zero
        o.im[k] = a[k] / std::sqrt (e);
    }
}

/** Sources calculees a la frequence de sortie, puis etirees : rien n'y deborde. */
double Voix::simple (Corps& o, size_t k) noexcept
{
    const double t = (double) o.t / sr;
    if (p.source == Source::string)
    {
        float* b = cordes.data() + k * (size_t) tailleCorde;
        const int N = o.taille;
        const float x = b[(o.i - o.n + N) % N];
        const float y = o.ap * (x - o.apy) + o.apx;
        o.apx = x;
        o.apy = y;
        o.lp += o.a * (y - o.lp);
        const float sortie = o.t < o.n ? b[o.i] : o.boucle * o.lp;
        b[o.i] = sortie;
        o.i = (o.i + 1) % N;
        double v = sortie * 1.5;
        if (p.claque > 0 && t < 0.05)
            v += (alea() * 2 - 1) * p.claque * 1.1 * std::exp (-t / 0.007) * (0.4 + 0.6 * o.force);
        if (p.corde >= 2 && t < 0.06) // alto et cello : la caisse recoit aussi le coup du doigt, un toc de bois
        {
            static constexpr double tocs[2][3] = { { 245, 0.011, 0.55 }, { 128, 0.016, 0.8 } };
            const auto& q = tocs[std::min (1, p.corde - 2)];
            v += std::sin (deuxPi * q[0] * t) * std::exp (-t / q[1]) * q[2] * p.caisse * (0.35 + 0.65 * o.force);
        }
        return v;
    }
    double y = 0;
    for (size_t q = 0; q < nbModes; ++q)
    {
        const double re = (o.re[q] * o.co[q] - o.im[q] * o.si[q]) * o.de[q];
        o.im[q] = (o.re[q] * o.si[q] + o.im[q] * o.co[q]) * o.de[q];
        o.re[q] = re;
        y += o.re[q];
    }
    if (t < 0.02)
        y += (alea() - 0.5) * 0.9 * p.durete * std::exp (-t / 0.0035);
    return y;
}

void Voix::rendreCorps (Corps& o, size_t k, int n) noexcept
{
    int debut = 0;
    if (o.attente > 0)
    {
        debut = std::min (n, o.attente);
        o.attente -= debut;
        if (debut == n)
            return;
    }
    const int m = n - debut;
    const bool uni = p.source == Source::analog || p.source == Source::wavetable;
    const int nu = uni ? std::clamp (p.unisson, 1, maxUni) : 1;
    const bool deux = nu > 1;
    stereo = stereo || deux || std::abs (o.gL - o.gR) > 0;

    // Filtre : la cible a la fin du petit bloc, on y va en ligne droite
    if (o.aF < 1)
        o.aF = std::min (1.0, o.aF + m / (std::max (0.001f, p.attaqueF) * sr));
    else
        o.eF *= std::exp (-m / (std::max (0.01f, cible.dec) * (1 - 0.3f * o.acc) * sr));
    const double oct = cutL + 0.3 * (o.note - 48) / 12 + (o.force - 0.5) * 0.9 + p.env * (0.8 + 0.5 * o.acc) * o.eF * o.aF
                     + cible.accent * (o.ligne ? charge : o.acc) * (0.35 + 0.65 * o.eF * o.aF);
    const double c = 20 * std::exp2 (std::clamp (oct, 0.0, 9.6));
    Coefs cf { p.filtre, std::min (1.0, resL + 0.12 * cible.accent * o.acc), fs, std::min (0.5, 0.0045 * 192000 / fs) };
    double g1 = 1 - std::exp (-2 * pi * std::min (c, fs * 0.14) / fs);
    if (p.filtre == Filtre::vowel)
    {
        const double x = std::clamp ((oct - 2.5) / 5.5, 0.0, 1.0) * 4;
        const int i = std::min (3, (int) x);
        const double u = x - i;
        cf.vq = 0.5 - 0.44 * cf.r;
        for (size_t q = 0; q < 3; ++q)
        {
            const double f = voyelles[i].f[q] * (1 - u) + voyelles[i + 1].f[q] * u;
            cf.vg[q] = std::tan (pi * std::min (f, fs * 0.4) / fs);
            cf.vh[q] = 1 / (1 + cf.vg[q] * (cf.vg[q] + cf.vq));
        }
        g1 = 0;
    }
    if (o.g < 0)
        o.g = g1;
    const double pg = (g1 - o.g) / (m * os);

    const double kG = 1 - std::exp (-1 / (std::max (0.002f, cible.glide) * fs));
    const double kOuvre = 1 - std::exp (-1 / (std::max (0.0013, p.attaque / 3.0) * sr)), kFerme = 1 - std::exp (-1 / (std::max (0.0048, p.relache / 3.0) * sr));
    const bool seule = p.source == Source::string || p.source == Source::mallet; // elles retombent d'elles-memes
    const double tient = seule ? 0.0 : (double) p.tient;
    const bool libre = p.relache > 2.99f && tient < 0.001; // rien ne coupe la note : elle finit seule
    const double kFin = std::exp (-1 / ((libre ? (seule ? 0.09 : 0.035) : std::max (0.0048, p.relache / 3.0)) * sr));
    const double monte = 1 / (std::max (0.0015f, p.attaque) * sr);
    static constexpr double parSource[] = { 1.5, 0.75, 1.05, 0.85, 0.85 }; // a peu pres le meme volume d'une source a l'autre
    const double niveau = parSource[(size_t) p.source] * (o.ligne ? 0.55 + 0.5 * o.force : 0.25 + 0.72 * o.force) * o.gain;
    const double kDec = seule ? 1 : std::exp (-1 / (o.d * sr));

    // Unisson : un eventail de hauteurs, un eventail de places
    std::array<double, maxUni> dx {}, pl {}, pr {};
    for (int u = 0; u < nu; ++u)
    {
        const double e = nu == 1 ? 0 : 2.0 * u / (nu - 1) - 1;
        dx[(size_t) u] = std::exp2 (e * std::abs (e) * 0.55 * p.desaccord / 12 + e * 0.12 * p.desaccord / 12);
        const double pan = nu == 1 ? 0 : (u % 2 != 0 ? -1 : 1) * std::abs (e) * 0.85;
        pl[(size_t) u] = (1 - std::max (0.0, pan)) / std::sqrt ((double) nu);
        pr[(size_t) u] = (1 + std::min (0.0, pan)) / std::sqrt ((double) nu);
    }
    Lecture lecture {};
    if (p.source == Source::wavetable)
        lecture = viser (p.table, p.position + 0.1f * (o.force - 0.5f), std::max (o.hz, o.but) * (1 + 2 * p.warp));
    const double b = std::min (1.0f, 2 * p.onde), l = 0.5 - 0.42 * std::max (0.0f, 2 * p.onde - 1), coude = 0.5 - 0.42 * p.warp;
    const double clefFm = std::clamp (std::pow (220 / o.hz, 0.3), 0.4, 1.3) * (0.35 + 1.1 * o.force) * p.indice;
    const double chuteFm = std::exp (-1 / (std::max (0.01f, p.fmDec) * fs));
    double index = clefFm * std::exp (-(double) o.t / sr / std::max (0.01f, p.fmDec));

    for (int i = debut; i < n; ++i)
    {
        if (o.ligne)
        {
            const bool ouvert = o.porte > 0;
            if (ouvert)
                --o.porte;
            o.amp += ((ouvert ? 1.0 : 0.0) - o.amp) * (ouvert ? kOuvre : kFerme);
        }
        else if (o.porte > 0)
            --o.porte;
        o.chute *= kDec;
        if (o.lache || (! o.ligne && ! libre && o.porte <= 0))
            o.fin *= (float) kFin;
        const double at = o.ligne ? 1 : std::min (1.0, (double) o.t * monte), ampli = o.amp * (tient + (1 - tient) * o.chute) * o.fin * at * niveau;
        double seul = 0;
        if (seule)
            seul = simple (o, k);
        ++o.t;
        for (int q = 0; q < os; ++q)
        {
            double xl = 0, xr = 0;
            o.g += pg;
            switch (p.source)
            {
                case Source::analog:
                case Source::wavetable:
                {
                    o.hz += kG * (o.but - o.hz);
                    const double d0 = o.hz / fs;
                    for (size_t u = 0; u < (size_t) nu; ++u)
                    {
                        const double d = d0 * dx[u];
                        double& ph = o.phase[u];
                        ph += d;
                        if (ph >= 1)
                            ph -= 1;
                        double y;
                        if (p.source == Source::analog)
                        {
                            const double s1 = scie (ph, d);
                            y = s1 * (1 - b) * 0.8 + (b > 0 ? (s1 - scie (tour (ph + l), d)) * b * 0.62 : 0.0);
                        }
                        else
                            y = lecture (ph < coude ? 0.5 * ph / coude : 0.5 + 0.5 * (ph - coude) / (1 - coude));
                        xl += y * pl[u];
                        xr += y * pr[u];
                    }
                    if (p.source == Source::analog && p.sub > 0)
                    {
                        o.p2 = tour (o.p2 + d0);
                        const double s = p.sub * sinus (o.p2);
                        xl += s;
                        xr += s;
                    }
                    xl *= 0.62;
                    xr *= 0.62;
                    break;
                }
                case Source::fm:
                {
                    const double d = o.hz / fs;
                    o.p1 = tour (o.p1 + d);
                    o.p3 += d * p.ratio;
                    o.p3 -= std::floor (o.p3);
                    index *= chuteFm;
                    double mod;
                    const double r = o.fb * p.retour * 0.22;
                    if (p.fmType == 1)
                    {
                        o.p2 += d * p.ratio * 1.4142;
                        o.p2 -= std::floor (o.p2);
                        mod = 0.75 * sinus (o.p3 + r) + 0.5 * sinus (o.p2);
                    }
                    else if (p.fmType == 2)
                    {
                        o.p2 += d * p.ratio * 2.76;
                        o.p2 -= std::floor (o.p2);
                        mod = sinus (o.p3 + r + 0.16 * index * sinus (o.p2));
                    }
                    else
                        mod = sinus (o.p3 + r);
                    o.fb = 0.5 * (o.fb + mod);
                    // le feedback salit meme quand l'index est retombe
                    xl = xr = sinus (o.p1 + (index + 0.5 * p.retour) * mod / deuxPi);
                    break;
                }
                case Source::string:
                case Source::mallet:
                case Source::nb: xl = xr = o.avant + (seul - o.avant) * (q + 1) / os; break;
            }
            const size_t w = (size_t) (i * os + q);
            double yl = (p.filtreOn ? filtrer (o.f[0].s, o.f[0].fbh, cf, xl, o.g) : xl) * ampli;
            double yr = deux ? (p.filtreOn ? filtrer (o.f[1].s, o.f[1].fbh, cf, xr, o.g) : xr) * ampli : yl;
            if (! std::isfinite (yl) || ! std::isfinite (yr))
            {
                o.f = {};
                yl = yr = 0;
            }
            somme[0][w] += yl * o.gL;
            somme[1][w] += yr * o.gR;
        }
        o.avant = seul;
    }
    o.g = g1;
    const double vieux = (double) o.t / sr;
    if (o.ligne ? o.porte <= 0 && o.amp < 1.0e-4 : o.fin < 1.0e-3f || (kDec < 1 ? tient < 0.001 && o.chute < 8.0e-4 : vieux > 7.5 * o.d * (p.source == Source::mallet && p.tube > 0 ? 1.7 : 1)))
        o.actif = false;
}

void Voix::reglerCaisse (int type) noexcept
{
    struct C { double f, q, g; };
    // Guitare et violon : des modes etroits, clairs. Alto et cello ne sont pas des violons transposes : des modes larges et serres
    // dans le bas-medium, qui font le bois, et presque rien au-dessus de 2 kHz.
    static constexpr C caisses[4][12] = {
        { { 98, 14, 0.9 }, { 204, 16, 0.8 }, { 290, 14, 0.5 }, { 412, 12, 0.5 }, { 640, 10, 0.4 }, { 980, 9, 0.35 }, { 1900, 6, 0.3 }, { 3100, 5, 0.22 } },
        { { 276, 12, 0.8 }, { 462, 14, 0.9 }, { 552, 14, 0.8 }, { 860, 10, 0.5 }, { 1260, 9, 0.5 }, { 1750, 7, 0.4 }, { 2600, 4, 0.6 }, { 3900, 5, 0.3 } },
        { { 226, 9, 1.0 }, { 282, 11, 0.55 }, { 374, 12, 1.1 }, { 455, 12, 0.9 }, { 585, 8, 0.65 }, { 760, 7, 0.7 }, { 990, 6, 0.5 }, { 1260, 5, 0.36 }, { 1700, 5, 0.2 }, { 2400, 4, 0.13 }, { 3300, 4, 0.06 } },
        { { 97, 8, 1.1 }, { 141, 10, 0.6 }, { 176, 12, 1.15 }, { 205, 13, 0.9 }, { 284, 9, 0.7 }, { 362, 8, 0.6 }, { 505, 7, 0.62 }, { 690, 6, 0.5 }, { 930, 5, 0.32 }, { 1350, 5, 0.17 }, { 2100, 4, 0.08 }, { 3000, 4, 0.04 } },
    };
    for (size_t k = 0; k < caisse.size(); ++k)
    {
        const auto& x = caisses[std::clamp (type, 0, 3)][k];
        auto& r = caisse[k];
        if (x.f <= 0)
        {
            r = {};
            continue;
        }
        const double w = deuxPi * std::min (x.f, 0.4 * sr) / sr, al = std::sin (w) / (2 * x.q), a0 = 1 + al;
        r.b = x.g * al / a0 * 3.2;
        r.a1 = -2 * std::cos (w) / a0;
        r.a2 = (1 - al) / a0;
        r.pan = k < 2 || x.f < 300 ? 0 : (k % 2 != 0 ? 0.3 : -0.3); // l'aigu de la caisse s'ecarte un peu
    }
    caisseDe = type;
}

void Voix::rendre (float* L, float* R, int n) noexcept
{
    if (repos)
        return;
    const float pasDeclic = (float) (1 / (0.004 * sr));
    for (int fait = 0; fait < n;)
    {
        const int m = std::min (pas, n - fait);
        const float k = (float) (1 - std::exp (-m / (0.012 * sr)));
        const auto vers = [k] (float& a, float b) { a += k * (b - a); };
        vers (p.onde, cible.onde);
        vers (p.sub, cible.sub);
        vers (p.desaccord, cible.desaccord);
        vers (p.indice, cible.indice);
        vers (p.retour, cible.retour);
        vers (p.position, cible.position);
        vers (p.warp, cible.warp);
        vers (p.env, cible.env);
        vers (p.tient, cible.tient);
        cutL += k * (cible.cut + ouverture - cutL);
        resL += k * (cible.res - resL);
        prendreNote();

        const bool change = p.source != cible.source || p.poly != cible.poly || p.filtre != cible.filtre || p.filtreOn != cible.filtreOn;
        // Ceux-la changent le dessin de l'onde d'un coup : meme fondu
        const bool dessin = p.unisson != cible.unisson || p.fmType != cible.fmType || p.table != cible.table;
        for (auto& s : somme)
            std::fill_n (s.begin(), m * os, 0.0);
        const bool seule = ! stereo;
        for (size_t c = 0; c < corps.size(); ++c)
            if (corps[c].actif)
                rendreCorps (corps[c], c, m);
        if (seule && stereo)
            z[1] = z[0]; // le second cote reprend la ou le premier en est

        if (p.source == Source::string && caisseDe != p.corde)
            reglerCaisse (p.corde);
        float pic = 0;
        for (int i = 0; i < m; ++i)
        {
            std::array<double, 2> y {};
            for (size_t c = 0; c < (stereo ? 2u : 1u); ++c)
            {
                int a = zi;
                for (int q = 0; q < os; ++q)
                {
                    z[c][(size_t) a] = somme[c][(size_t) (i * os + q)];
                    if (++a == nFir)
                        a = 0;
                }
                if (os == 1)
                    y[c] = somme[c][(size_t) i];
                else
                    for (int q = 0; q < nFir; ++q)
                    {
                        y[c] += fir[(size_t) q] * z[c][(size_t) a];
                        if (++a == nFir)
                            a = 0;
                    }
            }
            zi = (zi + os) % nFir;
            if (! stereo)
                y[1] = y[0];
            if (p.source == Source::string)
            {
                caisseL += 0.002 * (cible.caisse - caisseL);
                const double x = 0.5 * (y[0] + y[1]), dx = x - cx2;
                cx2 = cx1;
                cx1 = x;
                double cl = 0, cr = 0;
                for (auto& r : caisse)
                {
                    const double v = r.b * dx - r.a1 * r.y1 - r.a2 * r.y2;
                    r.y2 = r.y1;
                    r.y1 = v;
                    cl += v * (1 - r.pan);
                    cr += v * (1 + r.pan);
                }
                const double sec = 1 - (p.corde >= 2 ? 0.72 : 0.55) * caisseL;
                y[0] = y[0] * sec + cl * caisseL * 1.5;
                y[1] = y[1] * sec + cr * caisseL * 1.5;
            }
            declic = std::clamp (declic + (change || dessin ? -pasDeclic : pasDeclic), 0.0f, 1.0f);
            const float gl = (float) y[0] * declic, gr = (float) y[1] * declic;
            L[fait + i] += gl;
            R[fait + i] += gr;
            pic = std::max (pic, std::abs (gl) + std::abs (gr));
        }
        if (declic <= 0)
        {
            if (change)
                adopter();
            p.unisson = cible.unisson;
            p.fmType = cible.fmType;
            p.table = cible.table;
        }
        silence = pic > 1.0e-5f ? 0 : silence + m;
        fait += m;
        if (silence > (int) (0.1 * sr) && std::none_of (corps.begin(), corps.end(), [] (const Corps& c) { return c.actif; }))
        {
            vider();
            return;
        }
    }
}
} // namespace riff
