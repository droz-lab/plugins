#include "Synthe.h"

#include <algorithm>
#include <cmath>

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
inline double hz (double m) noexcept { return 440 * std::exp2 ((m - 69) / 12); }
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

Son son (Source src, Filtre f, Saturation s, float cut, float res, float env, float dec, float drive, float comp, float chaud, float larg, float tenue, float gain) noexcept
{
    Son x;
    x.source = src;
    x.filtre = f;
    x.sat = s;
    x.cut = cut;
    x.res = res;
    x.env = env;
    x.dec = dec;
    x.drive = drive;
    x.comp = comp;
    x.make = comp * 0.55f;
    x.chaud = chaud;
    x.larg = larg;
    x.tenue = tenue;
    x.gain = gain;
    return x;
}
SonNomme ana (const char* nom, float onde, float sub, Son x) noexcept { x.onde = onde; x.sub = sub; return { nom, x }; }
SonNomme fm (const char* nom, float ratio, float indice, Son x) noexcept { x.ratio = ratio; x.indice = indice; return { nom, x }; }
SonNomme pince (const char* nom, float etouffe, Son x) noexcept { x.etouffe = etouffe; return { nom, x }; }
} // namespace

const std::array<SonNomme, nbSons>& sons() noexcept
{
    using S = Source;
    using F = Filtre;
    using T = Saturation;
    static const std::array<SonNomme, nbSons> l { {
        ana ("Acid velours", 0.15f, 0.35f, son (S::analogique, F::echelle, T::lampe, 4.4f, 0.74f, 2.3f, 0.22f, 0.42f, 0.45f, 0.55f, 0.35f, 0.8f, 0.353f)),
        ana ("Acid braise", 0.35f, 0.3f, son (S::analogique, F::diode, T::bande, 4.3f, 0.74f, 2.7f, 0.18f, 0.62f, 0.6f, 0.5f, 0.4f, 0.8f, 0.193f)),
        ana ("Acid caoutchouc", 1.0f, 0.25f, son (S::analogique, F::doubleBande, T::lampe, 4.3f, 0.74f, 2.3f, 0.13f, 0.5f, 0.55f, 0.45f, 0.4f, 0.6f, 0.191f)),
        ana ("Acid hurlant", 0.0f, 0.3f, son (S::analogique, F::cri, T::transistor, 4.5f, 0.82f, 2.6f, 0.2f, 0.75f, 0.7f, 0.45f, 0.45f, 0.8f, 0.223f)),
        ana ("Acid large", 0.2f, 0.6f, son (S::analogique, F::diode, T::repli, 4.7f, 0.7f, 2.6f, 0.24f, 0.55f, 0.75f, 0.35f, 0.8f, 1.0f, 0.29f)),
        ana ("Saturé", 0.5f, 0.5f, son (S::analogique, F::doubleBande, T::repli, 4.9f, 0.5f, 1.8f, 0.3f, 0.7f, 0.75f, 0.6f, 0.6f, 1.0f, 0.25f)),
        fm ("FM ronde", 2.0f, 1.6f, son (S::fm, F::echelle, T::lampe, 6.6f, 0.15f, 0.8f, 0.12f, 0.2f, 0.2f, 0.45f, 0.5f, 0.16f, 0.201f)),
        fm ("FM métal", 3.51f, 2.1f, son (S::fm, F::doubleBande, T::bande, 6.4f, 0.25f, 1.0f, 0.09f, 0.25f, 0.3f, 0.3f, 0.6f, 0.13f, 0.156f)),
        fm ("Stab électrique", 1.0f, 1.5f, son (S::fm, F::echelle, T::lampe, 6.2f, 0.12f, 0.9f, 0.3f, 0.38f, 0.4f, 0.6f, 0.6f, 0.42f, 0.33f)),
        pince ("Stab soie", 0.0f, son (S::scies, F::echelle, T::bande, 4.8f, 0.3f, 1.9f, 0.16f, 0.3f, 0.4f, 0.6f, 0.7f, 0.24f, 0.297f)),
        pince ("Corde pincée", 0.0f, son (S::corde, F::echelle, T::bande, 6.5f, 0.12f, 1.0f, 0.15f, 0.2f, 0.25f, 0.4f, 0.5f, 0.9f, 0.345f)),
        pince ("Guitare étouffée", 0.3f, son (S::corde, F::echelle, T::lampe, 6.3f, 0.2f, 0.9f, 0.1f, 0.38f, 0.5f, 0.5f, 0.45f, 0.2f, 0.3f)),
        pince ("Guitare saturée", 0.85f, son (S::corde, F::echelle, T::transistor, 6.9f, 0.12f, 0.5f, 0.2f, 0.85f, 0.7f, 0.6f, 0.7f, 1.1f, 0.135f)),
        pince ("Bois", 0.0f, son (S::lame, F::echelle, T::lampe, 6.8f, 0.1f, 0.6f, 0.1f, 0.18f, 0.2f, 0.4f, 0.5f, 0.22f, 0.205f)),
    } };
    return l;
}

//======================================================================================================================
void Voix::preparer (double frequence, uint32_t graine)
{
    sr = frequence > 0 ? frequence : 48000;
    os = sr < 60000 ? 4 : sr < 120000 ? 2 : 1;
    fs = sr * os;
    etatAlea = graine * 2654435761u + 1;
    // Passe-bas de la descente en frequence, coupe a 0,45 fois la frequence de sortie.
    nFir = 12 * os;
    double somme = 0;
    for (int i = 0; i < nFir; ++i)
    {
        const double x = i - (nFir - 1) / 2.0, c = 0.9 / os, u = 2 * pi * i / (nFir - 1);
        const double w = 0.42 - 0.5 * std::cos (u) + 0.08 * std::cos (2 * u);
        fir[(size_t) i] = os == 1 ? (i == 0 ? 1.0 : 0.0) : w * std::sin (pi * x * c) / (pi * x);
        somme += fir[(size_t) i];
    }
    for (auto& h : fir)
        h /= somme;
    tailleCorde = (int) (sr / 24) + 8;
    cordes.assign ((size_t) (tailleCorde * maxCorps), 0.0f);
    dl.assign (4096, 0.0f);
    static constexpr int longueurs[] = { 1117, 1361, 1723, 2011 };
    for (size_t k = 0; k < 4; ++k)
        peignes[k].b.assign ((size_t) std::lround (longueurs[k] * sr / 48000), 0.0f);
    p = cible;
    vider();
}

void Voix::vider() noexcept
{
    for (auto& c : corps)
        c.actif = false;
    phase = {};
    freq.fill (110);
    but.fill (110);
    s = {};
    z = {};
    amp = eF = fbh = em = de = dc = dcx = lo = hi = lo2 = co = 0;
    porte = 0;
    zi = di = silence = 0;
    std::fill (dl.begin(), dl.end(), 0.0f);
    for (auto& c : peignes)
    {
        std::fill (c.b.begin(), c.b.end(), 0.0f);
        c.i = 0;
        c.l = 0;
    }
    cutL = p.cut + ouverture;
    resL = p.res;
    drL = p.drive;
    declic = 1;
    repos = true;
    red = 1;
}

float Voix::alea() noexcept
{
    etatAlea = etatAlea * 1664525u + 1013904223u;
    return (float) (etatAlea >> 8) / 16777216.0f;
}

void Voix::adopterDiscrets() noexcept
{
    if (p.source != cible.source)
    {
        for (auto& c : corps)
            c.actif = false;
        amp = 0;
        porte = 0;
    }
    p.source = cible.source;
    p.filtre = cible.filtre;
    p.sat = cible.sat;
    s = {};
    fbh = em = de = 0;
}

void Voix::jouer (const int* m, int nb, bool accent, bool glisse, float duree, bool lie) noexcept
{
    if (repos)
    {
        p = cible;
        cutL = p.cut + ouverture;
        repos = false;
    }
    else if (p.source != cible.source) // la note qui arrive porte deja le nouveau son
        adopterDiscrets();
    silence = 0;
    acc = accent;
    if (p.source == Source::analogique)
    {
        nbAna = std::clamp (nb, 1, 5);
        lie = lie && amp > 0.01;
        for (int i = 0; i < nbAna; ++i)
        {
            but[(size_t) i] = hz (m[i]);
            if (! lie)
                freq[(size_t) i] = but[(size_t) i];
        }
        porte = (long long) (duree * fs * (glisse ? 1.02 : std::min (1.0, 0.45 + 0.5 * p.tenue)));
        eF = lie ? std::max (eF, accent ? 0.75 : 0.35) : 1;
        return;
    }
    eF = 1;
    for (int i = 0; i < nb; ++i)
        lancer ((float) hz (m[i]), accent, nb, duree);
}

void Voix::lancer (float f, bool accent, int nb, float duree) noexcept
{
    // Une place libre, sinon la plus ancienne.
    size_t k = 0;
    for (size_t i = 0; i < corps.size(); ++i)
    {
        if (! corps[i].actif)
        {
            k = i;
            break;
        }
        if (corps[i].t > corps[k].t)
            k = i;
    }
    auto& o = corps[k];
    o = {};
    o.actif = true;
    o.f = f;
    o.a = accent ? 0.9f : 0.55f;
    o.g = 1 / std::sqrt ((float) std::max (1, nb));
    o.p1 = alea();
    o.p2 = alea();
    o.d = std::max (0.01f, p.tenue * std::min (4.0f, 0.75f + 0.3f * duree / 0.12f) * (accent ? 1.0f : 1 - p.etouffe));
    if (p.source != Source::corde)
        return;
    const double N = std::min (sr / f - 0.5, (double) tailleCorde - 3);
    o.n = std::max (2, (int) N);
    o.q = (float) std::max (0.0, N - o.n);
    o.taille = o.n + 2;
    float* b = cordes.data() + k * (size_t) tailleCorde;
    float l = 0, moy = 0;
    for (int i = 0; i < o.n; ++i)
    {
        l += (accent ? 0.7f : 0.25f) * (alea() * 2 - 1 - l);
        b[i] = l * 2.4f;
        moy += b[i];
    }
    for (int i = 0; i < o.n; ++i)
        b[i] -= moy / (float) o.n;
    b[o.n] = b[o.n + 1] = 0;
}

float Voix::poly() noexcept
{
    double y = 0;
    const bool frappe = p.source == Source::corde || p.source == Source::lame;
    const float kFin = (float) std::exp (-1 / ((frappe ? 0.09 : 0.035) * sr));
    for (size_t k = 0; k < corps.size(); ++k)
    {
        auto& o = corps[k];
        if (! o.actif)
            continue;
        if (o.lache)
            o.fin *= kFin;
        const double t = o.t / sr, at = std::min (1.0, t / 0.002), e = std::exp (-t / o.d) * o.fin;
        double x = 0;
        ++o.t;
        const auto tourner = [this] (double& ph, double f) {
            ph += f / sr;
            ph -= std::floor (ph);
        };
        switch (p.source)
        {
            case Source::fm:
                tourner (o.p1, o.f);
                tourner (o.p3, o.f * p.ratio);
                x = std::sin (deuxPi * o.p1 + p.indice * (0.5 + 0.9 * o.a) * std::exp (-t / (o.d * 0.45)) * std::sin (deuxPi * o.p3));
                break;
            case Source::scies:
                tourner (o.p1, o.f * 1.0035);
                tourner (o.p2, o.f * 0.9965);
                x = 0.55 * (scie (o.p1, o.f * 1.0035 / sr) + scie (o.p2, o.f * 0.9965 / sr));
                break;
            case Source::lame:
                o.p1 = std::fmod (o.p1 + o.f / sr, 100.0); // 3,93 et 9,6 fois : entiers tous les 100 tours
                x = std::sin (deuxPi * o.p1) + 0.32 * std::exp (-t / (o.d * 0.3)) * std::sin (deuxPi * o.p1 * 3.93);
                if (o.f * 9.6 < 0.45 * sr)
                    x += 0.12 * std::exp (-t / 0.02) * std::sin (deuxPi * o.p1 * 9.6);
                if (t < 0.02)
                    x += (alea() - 0.5) * 0.35 * std::exp (-t / 0.004);
                break;
            case Source::corde:
            {
                float* b = cordes.data() + k * (size_t) tailleCorde;
                const int N = o.taille, j = (o.i - o.n + N) % N;
                const float v = b[j] * (1 - o.q) + b[(j - 1 + N) % N] * o.q;
                o.l += 0.62f * (v - o.l);
                const float sortie = o.t <= o.n ? b[o.i] : 0.9972f * o.l;
                b[o.i] = sortie;
                o.i = (o.i + 1) % N;
                x = sortie * 1.5;
                break;
            }
            case Source::analogique:
            case Source::nb: break;
        }
        y += x * e * at * o.a * o.g;
        if (e < 0.0008)
            o.actif = false;
    }
    return (float) y;
}

double Voix::filtrer (double x, double g, double r) noexcept
{
    switch (p.filtre)
    {
        case Filtre::echelle:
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
            fbh += 0.0045 * 192000 / fs * (s[3] - fbh);
            const double u = th (x * (1.1 + k * 0.1) - k * (s[3] - fbh * 0.7));
            s[0] += h * (u - s[0] + s[1] * 0.5);
            s[1] += h * 0.5 * (s[0] - 2 * s[1] + s[2]);
            s[2] += h * 0.5 * (s[1] - 2 * s[2] + s[3]);
            s[3] += h * 0.5 * (s[2] - 2 * s[3]);
            return (s[3] * 2.6 + s[2] * 0.35) * 1.3;
        }
        case Filtre::cri:
        {
            const double k = 2.05 * r;
            s[0] += g * (x * 0.95 - s[0]);
            s[1] += g * (s[0] - s[1] + th (1.6 * k * (s[1] - s[2])) * 0.62);
            s[2] += g * (s[1] - s[2]);
            return s[1] * 0.85 + (s[1] - s[2]) * r * 0.9;
        }
        case Filtre::doubleBande:
        case Filtre::nb: break;
    }
    const double q = 1.6 - 1.52 * r;
    const auto etage = [this, q] (size_t i, double e, double c) {
        const double h = 1 / (1 + c * (c + q)), v3 = e - s[i + 1], v1 = h * (s[i] + c * v3), v2 = s[i + 1] + c * v1;
        s[i] = th ((2 * v1 - s[i]) * 0.45) / 0.45;
        s[i + 1] = 2 * v2 - s[i + 1];
        return v2;
    };
    const double a = etage (0, x, g), b = etage (2, a, std::min (0.9, g * 2.1));
    return b * 0.8 + a * 0.35;
}

double Voix::saturer (double x, double d, double v) noexcept
{
    switch (p.sat)
    {
        case Saturation::lampe:
        {
            const double b = 0.32 * d, y = x * v + b;
            return (y > 0 ? th (y) : std::max (-1.2, y / (1 + 0.55 * std::abs (y)))) - th (b);
        }
        case Saturation::bande:
        {
            const double k = std::min (1.0, 192000 / fs);
            em += std::min (0.5, 0.09 * 192000 / fs) * (x - em);
            const double y = th (v * (x * 0.62 + 0.38 * em)) + 0.16 * th (v * 2.2 * em) * d;
            de += (1 - std::pow (1 - (0.32 - 0.12 * d), 192000 / fs * k)) * (y - de);
            return de;
        }
        case Saturation::transistor:
        {
            const double y = x * v * 1.15, a = std::abs (y);
            return y / std::cbrt (1 + a * a * a);
        }
        case Saturation::repli:
        case Saturation::nb: break;
    }
    const double y = x * (0.6 + v * 0.42);
    return 0.72 * std::sin (3.15 * th (y * 0.55)) + 0.28 * th (y);
}

void Voix::rendre (float* L, float* R, int n) noexcept
{
    if (repos)
        return;
    const double kS = 1 - std::exp (-1 / (0.012 * sr)), kG = 1 - std::exp (-1 / (0.028 * fs));
    const double kOuvre = 1 - std::pow (1 - 0.004, 192000 / fs), kFerme = 1 - std::pow (1 - 0.0011, 192000 / fs);
    const double rA = 1 - std::exp (-1 / (0.006 * sr));
    const float pasDeclic = (float) (1 / (0.004 * sr));
    const bool ana = p.source == Source::analogique;
    float redBloc = 1;
    for (int i = 0; i < n; ++i)
    {
        // Lissages : tout ce qui se tourne pendant que ca joue
        const auto vers = [kS] (float& a, float b) { a += (float) kS * (b - a); };
        vers (p.onde, cible.onde);
        vers (p.sub, cible.sub);
        vers (p.indice, cible.indice);
        vers (p.env, cible.env);
        vers (p.chaud, cible.chaud);
        vers (p.comp, cible.comp);
        vers (p.make, cible.make);
        vers (p.larg, cible.larg);
        vers (p.gain, cible.gain);
        cutL += kS * (cible.cut + ouverture - cutL);
        resL += kS * (cible.res - resL);
        drL += kS * (cible.drive - drL);
        const bool change = p.source != cible.source || p.filtre != cible.filtre || p.sat != cible.sat;
        if (change)
        {
            declic = std::max (0.0f, declic - pasDeclic);
            if (declic <= 0)
            {
                adopterDiscrets();
                if (ana != (p.source == Source::analogique))
                {
                    rendre (L + i, R + i, n - i);
                    return;
                }
            }
        }
        else
            declic = std::min (1.0f, declic + pasDeclic);

        const double src = ana ? 0 : poly(), r = std::min (1.0, resL + 0.08 * acc), v = 1 + drL * drL * 13;
        const double kE = std::exp (-1 / (std::max (0.01f, cible.dec) * (acc ? 0.7 : 1) * sr));
        eF *= kE;
        const double c = 20 * std::exp2 (std::clamp (cutL + p.env * (0.8 + 0.45 * acc) * eF, 0.0, 9.4));
        const double w = pi * std::min (c, fs * 0.14) / fs, g = p.filtre == Filtre::doubleBande ? std::tan (w) : 1 - std::exp (-2 * w);
        for (int k = 0; k < os; ++k)
        {
            double x = src;
            if (ana)
            {
                double y = 0;
                for (size_t q = 0; q < (size_t) nbAna; ++q)
                {
                    freq[q] += kG * (but[q] - freq[q]);
                    const double d = freq[q] / fs;
                    double& ph = phase[q];
                    ph += d;
                    if (ph >= 1)
                        ph -= 1;
                    const double s1 = scie (ph, d);
                    double q2 = ph + 0.5;
                    if (q2 >= 1)
                        q2 -= 1;
                    y += s1 * (1 - p.onde) * 0.8 + (s1 - scie (q2, d)) * p.onde * 0.62;
                    if (q == 0)
                        y += p.sub * std::sin (deuxPi * ph);
                }
                const bool ouvert = porte > 0;
                if (ouvert)
                    --porte;
                amp += ((ouvert ? 1.0 : 0.0) - amp) * (ouvert ? kOuvre : kFerme);
                x = y / std::sqrt ((double) nbAna) * 0.62 * (0.72 + 0.34 * acc);
            }
            double y = filtrer (x, g, r);
            if (! std::isfinite (y))
            {
                s = {};
                fbh = em = de = 0;
                y = 0;
            }
            if (ana)
                y *= amp;
            z[(size_t) zi] = saturer (y, drL, v);
            zi = (zi + 1) % nFir;
        }
        double y = 0;
        if (os == 1)
            y = z[(size_t) ((zi + nFir - 1) % nFir)];
        else
        {
            int j = zi;
            for (int k = 0; k < nFir; ++k)
            {
                y += fir[(size_t) k] * z[(size_t) j];
                if (++j == nFir)
                    j = 0;
            }
        }
        // Courant continu, chaleur : grave plein, aigus arrondis
        dc = y - dcx + (1 - 72 / sr) * dc;
        dcx = y;
        y = dc;
        lo += deuxPi * 170 / sr * (y - lo);
        y += lo * 0.9 * p.chaud;
        hi += (1 - std::exp (-deuxPi * (13000 - 9500 * p.chaud) / sr)) * (y - hi);
        y = hi;
        // Compression : seuil et taux montent ensemble, la reprise regle le pompage, le make-up se regle a part
        const double a = std::abs (y);
        const double rR = 1 / ((0.03 + 0.45 * cible.pomp * cible.pomp + 0.09 * cible.pomp) * sr);
        co += (a > co ? rA : rR) * (a - co);
        const double seuil = 0.42 - 0.3 * p.comp;
        const double gc = co > seuil && p.comp > 0.001f ? std::pow (seuil / co, 0.25 + 0.6 * p.comp) : 1;
        redBloc = std::min (redBloc, (float) gc);
        y = th (y * gc * std::pow (10.0, 1.2 * p.make) * p.gain * 1.15) / 1.15 * declic;
        // Largeur : au-dessus de 280 Hz seulement, le grave reste au centre
        lo2 += deuxPi * 280 / sr * (y - lo2);
        const double h = y - lo2;
        dl[(size_t) di] = (float) h;
        temps += 1 / sr;
        if (temps > 1000)
            temps -= 1000;
        const auto lire = [this] (double ms) {
            const double q = di - ms * sr / 1000;
            const double i0 = std::floor (q), f = q - i0;
            const int e = (int) i0 + 8192;
            return dl[(size_t) (e % 4096)] * (1 - f) + dl[(size_t) ((e + 1) % 4096)] * f;
        };
        const double c1 = lire (8.3 + 2.1 * std::sin (temps * 0.3 * deuxPi)), c2 = lire (12.1 + 2.6 * std::sin (temps * 0.22 * deuxPi + 2));
        double sL = 0, sR = 0;
        for (size_t q = 0; q < 4; ++q)
        {
            auto& pe = peignes[q];
            const float o = pe.b[(size_t) pe.i];
            pe.l += 0.35f * (o - pe.l);
            pe.b[(size_t) pe.i] = (float) h * 0.35f + pe.l * 0.58f;
            if (++pe.i == (int) pe.b.size())
                pe.i = 0;
            (q % 2 != 0 ? sR : sL) += o;
        }
        di = (di + 1) % 4096;
        const double S = (c1 - c2) * p.larg * 0.75;
        const double gL = y + S + sL * p.larg * 0.13, gR = y - S + sR * p.larg * 0.13;
        L[i] += (float) gL;
        R[i] += (float) gR;
        silence = std::abs (gL) + std::abs (gR) > 1.0e-5 ? 0 : silence + 1;
    }
    p.ratio = cible.ratio;
    p.tenue = cible.tenue;
    p.etouffe = cible.etouffe;
    p.dec = cible.dec;
    p.pomp = cible.pomp;
    red = redBloc;
    if (silence > (int) (0.4 * sr) && porte <= 0 && std::none_of (corps.begin(), corps.end(), [] (const Corps& c) { return c.actif; }))
        vider();
}
} // namespace riff
