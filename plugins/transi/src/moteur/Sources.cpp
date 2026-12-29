#include "Sources.h"

namespace transi
{
namespace
{
constexpr float pif = juce::MathConstants<float>::pi;

/** Sinus et fenetre de Hann en table. Construits au premier prepare, hors du fil audio. */
struct Tables
{
    static constexpr int N = 4096;
    float sinus[N + 1], hann[N + 1];
    Tables()
    {
        for (int i = 0; i <= N; ++i)
        {
            sinus[i] = (float) std::sin (2.0 * juce::MathConstants<double>::pi * i / N);
            hann[i] = (float) (0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / N));
        }
    }
    /** x dans [0, 1]. */
    static float lire (const float* t, float x) noexcept
    {
        const float p = x * (float) N;
        const int i = juce::jlimit (0, N - 1, (int) p);
        return t[i] + (t[i + 1] - t[i]) * (p - (float) i);
    }
};
const Tables& tables() { static const Tables t; return t; }
}

// ---------------------------------------------------------------- onde
void Onde::prepare (double sampleRate) noexcept
{
    sr = sampleRate;
    coefPos = coefGain = 1.0f - std::exp (-1.0f / (0.004f * (float) sr));
    (void) tables();
}

void Onde::reset (Rng& rng) noexcept
{
    for (int u = 0; u < maxVoix; ++u)
    {
        ph[(size_t) u] = rng.uni();
        gL[(size_t) u] = gR[(size_t) u] = 0.0f;
    }
    additif = false;
    premier = true;
    niv = 0.0f;
}

void Onde::rendre (const Wavetable& wt, const Reglages& q, float* l, float* r, int n) noexcept
{
    const float cible = std::pow (q.niveau, 1.5f) * 0.55f;
    if (premier)
    {
        pos = q.position;
        niv = cible;
    }
    if (cible < 1.0e-5f && niv < 1.0e-5f)
    {
        niv = cible;
        return;
    }
    const float pasNiv = (cible - niv) / (float) n;
    const int U = juce::jlimit (1, maxVoix, q.voix);
    std::array<float, maxVoix> inc {}, tL {}, tR {};
    const float det = std::pow (q.desaccord, 1.5f); // un demi-ton au plus, courbe douce
    float somme = 0.0f, incMax = 0.0f;
    for (int u = 0; u < U; ++u)
    {
        const auto z = (size_t) u;
        const float x = U == 1 ? 0.0f : 2.0f * (float) u / (float) (U - 1) - 1.0f;
        inc[z] = juce::jlimit (0.0f, 0.49f, (float) (440.0 * std::exp2 ((q.note + x * det - 69.0f) / 12.0f) / sr));
        incMax = juce::jmax (incMax, inc[z]);
        const bool centre = U == 1 || std::abs (x) <= 1.0f / (float) (U - 1) + 1.0e-4f;
        const float g = centre ? 1.0f : q.blend, a = (juce::jlimit (-1.0f, 1.0f, x * q.spread) + 1.0f) * pif * 0.25f;
        somme += g * g;
        tL[z] = g * std::cos (a);
        tR[z] = g * std::sin (a);
    }
    const float norme = juce::MathConstants<float>::sqrt2 / std::sqrt (juce::jmax (1.0e-6f, somme));
    int voix = U; // les voix retirees s'eteignent en fondu
    for (int u = 0; u < maxVoix; ++u)
    {
        const auto z = (size_t) u;
        tL[z] *= norme;
        tR[z] *= norme;
        if (u >= U)
        {
            if (std::abs (gL[z]) + std::abs (gR[z]) > 1.0e-5f)
                voix = u + 1;
            else
                gL[z] = gR[z] = 0.0f;
        }
        if (premier)
        {
            gL[z] = tL[z];
            gR[z] = tR[z];
        }
    }
    premier = false;

    const int nf = wt.getNumFrames();
    const bool veut = std::abs (q.stretch) > 0.002f || q.shiftHz > 0.2f;
    if (veut && ! additif)
        for (int u = 0; u < maxVoix; ++u) // chaque partiel reprend la phase qu'il avait dans la table
            for (int k = 1; k <= maxPartiels; ++k)
            {
                const float v = ph[(size_t) u] * (float) k;
                pph[u][k - 1] = v - std::floor (v);
            }
    else if (! veut && additif)
        for (int u = 0; u < maxVoix; ++u)
            ph[(size_t) u] = pph[u][0];
    additif = veut;

    if (additif)
    {
        const auto* sinus = tables().sinus;
        const int np = juce::jlimit (12, maxPartiels, 256 / U);
        const float expo = 1.0f + q.stretch * 0.5f, fp = juce::jlimit (0.0f, 1.0f, q.position) * (float) (nf - 1);
        const int f0 = (int) fp, f1 = juce::jmin (f0 + 1, nf - 1), proche = fp - (float) f0 < 0.5f ? f0 : f1;
        const float x = fp - (float) f0, shift = q.shiftHz / (float) sr;
        pos = q.position;
        float amp[maxPartiels], ratio[maxPartiels], dec[maxPartiels], ajout[maxPartiels];
        for (int k = 1; k <= np; ++k)
        {
            ratio[k - 1] = std::pow ((float) k, expo);
            ajout[k - 1] = shift * (k % 2 == 0 ? 1.0f : 0.6f); // un partiel sur deux monte moins : les pistes se croisent
            amp[k - 1] = wt.partialAmp (f0, k) + (wt.partialAmp (f1, k) - wt.partialAmp (f0, k)) * x;
            dec[k - 1] = wt.partialPhase (proche, k);
        }
        for (int u = 0; u < voix; ++u)
        {
            const auto z = (size_t) u;
            const float iu = u < U ? inc[z] : inc[0];
            const float gl0 = gL[z], gr0 = gR[z], dl = (tL[z] - gl0) / (float) n, dr = (tR[z] - gr0) / (float) n;
            for (int k = 0; k < np; ++k)
            {
                const float i1 = iu * ratio[k] + ajout[k];
                float p = pph[u][k];
                // un partiel s'efface avant la limite, sans coupure
                const float bord = juce::jlimit (0.0f, 1.0f, (0.47f - i1) * 20.0f), a = amp[k] * bord;
                if (std::abs (a) > 1.0e-5f)
                {
                    const float d = dec[k] + 1.0f;
                    for (int i = 0; i < n; ++i)
                    {
                        p += i1;
                        if (p >= 1.0f)
                            p -= 1.0f;
                        float w = p + d;
                        w -= (float) (int) w;
                        const float s = a * (niv + pasNiv * (float) i) * Tables::lire (sinus, w);
                        l[i] += s * (gl0 + dl * (float) i);
                        r[i] += s * (gr0 + dr * (float) i);
                    }
                }
                else
                {
                    p += i1 * (float) n;
                    p -= std::floor (p);
                }
                pph[u][k] = p;
            }
            gL[z] = tL[z];
            gR[z] = tR[z];
        }
        niv = cible;
        return;
    }

    const int mip = Wavetable::mipFor (incMax);
    for (int i = 0; i < n; ++i)
    {
        pos += (q.position - pos) * coefPos;
        const float fp = juce::jlimit (0.0f, 1.0f, pos) * (float) (nf - 1);
        const int f0 = (int) fp, f1 = juce::jmin (f0 + 1, nf - 1);
        const float fx = fp - (float) f0;
        const float *ta = wt.table (f0, mip), *tb = wt.table (f1, mip);
        float L = 0, R = 0;
        for (int u = 0; u < voix; ++u)
        {
            const auto z = (size_t) u;
            gL[z] += (tL[z] - gL[z]) * coefGain;
            gR[z] += (tR[z] - gR[z]) * coefGain;
            float p = ph[z] + (u < U ? inc[z] : inc[0]);
            if (p >= 1.0f)
                p -= 1.0f;
            ph[z] = p;
            const float w = p * (float) Wavetable::Size;
            const int j = juce::jmin (Wavetable::Size - 1, (int) w);
            const float fr = w - (float) j, a = ta[j] + (ta[j + 1] - ta[j]) * fr, v = a + (tb[j] + (tb[j + 1] - tb[j]) * fr - a) * fx;
            L += v * gL[z];
            R += v * gR[z];
        }
        const float g = niv + pasNiv * (float) i;
        l[i] += L * g;
        r[i] += R * g;
    }
    niv = cible;
}

// ---------------------------------------------------------------- sample
Vue::Vue (const Son& s, double depart, bool sensInverse) noexcept
    : l (s.audio.getReadPointer (0)), r (s.audio.getReadPointer (1)), mono (s.mono.data()), N (s.longueur()),
      base (juce::jlimit (0, juce::jmax (0, N - 64), (int) (depart * N))), sr (s.sr), envers (sensInverse)
{
    N -= base;
    if (! envers) // a l'envers, la part lue commence a la fin du fichier : le debut des donnees reste le meme
    {
        l += base;
        r += base;
        mono += base;
    }
}

void LecteurSample::reset() noexcept
{
    x = 0;
    horloge = sorti = 0;
    g[0] = g[1] = {};
    cote = 0;
    termine = false;
}

/** La boucle : un tour dure le sample moins le raccord, dont les 10 ms de fin fondent dans le debut du tour suivant. */
struct Tour
{
    explicit Tour (const Vue& s) noexcept : N (s.N), raccord (juce::jmin (0.01 * s.sr, N * 0.25)), P (N - raccord) {}
    double replier (double c) const noexcept { return c < P ? c : c - std::floor (c / P) * P; }
    /** c : chemin parcouru dans le sens de lecture, qui continue de monter d'un tour a l'autre. */
    float lire (const float* d, double c, bool envers) const noexcept
    {
        const int n = (int) N;
        auto en = [=, this] (double y) { return hermite (d, n, envers ? N - 1.0 - y : y); };
        if (c < P)
            return en (c);
        const double y = replier (c);
        if (y >= raccord)
            return en (y);
        const float t = (float) (y / raccord);
        return en (y) * t + en (P + y) * (1.0f - t);
    }
    double N, raccord, P;
};

/** Chemin lu dans le sample, ramene a moins de deux tours : au-dela du premier, il reste marque comme un tour suivant. */
double LecteurSample::avance (const Vue& s, bool boucle) const noexcept
{
    const Tour t (s);
    return boucle ? t.replier (x) : x;
}

/** Un grain de lecture nait autour de `centre`, decale d'au plus 6 ms pour prolonger au mieux celui qui sonne deja. */
void LecteurSample::naitre (const Vue& s, double centre, double inc, bool boucle) noexcept
{
    const Tour tour (s);
    naitreSelon (s.sr, centre, inc, [&] (double y)
    {
        if (boucle)
            y = s.envers ? s.N - 1.0 - tour.replier (s.N - 1.0 - y) : tour.replier (y);
        const int i = (int) std::floor (y);
        return i >= 0 && i < s.N ? s.mono[i] : 0.0f;
    });
}

/** at (y) : le son a la place y du fichier, deja replie si la lecture boucle. */
template <typename At> void LecteurSample::naitreSelon (double freq, double centre, double inc, At&& at) noexcept
{
    const auto& avant = g[1 - cote];
    double debut = centre;
    if (avant.age >= 0)
    {
        constexpr int points = 96;
        const double pas = juce::jmax (1.0, freq * 0.012 / points), pasLu = inc >= 0 ? pas : -pas;
        const int marge = (int) (freq * 0.006), saut = juce::jmax (1, marge / 48);
        float ref[points], energie = 1.0e-9f;
        for (int i = 0; i < points; ++i)
        {
            ref[i] = at (avant.pos + pasLu * i);
            energie += ref[i] * ref[i];
        }
        auto note = [&] (double y)
        {
            float c = 0, e = 1.0e-9f;
            for (int i = 0; i < points; ++i)
            {
                const float v = at (y + pasLu * i);
                c += v * ref[i];
                e += v * v;
            }
            return c / std::sqrt (e * energie);
        };
        float mieux = note (centre) + 0.02f; // a egalite, on reste a la place exacte
        int choix = 0;
        for (int k = -marge; k <= marge; k += saut)
            if (const float c = note (centre + k); c > mieux)
            {
                mieux = c;
                choix = k;
            }
        const int milieu = choix;
        if (choix != 0)
            for (int k = milieu - saut + 1; k < milieu + saut; ++k)
                if (const float c = note (centre + k); c > mieux)
                {
                    mieux = c;
                    choix = k;
                }
        debut = centre + choix;
    }
    g[cote] = { debut, inc, 0 };
}

void LecteurSample::rendre (const Vue& s, double vitesse, float pitch, bool boucle, bool tape, double reste, float* l, float* r, int n) noexcept
{
    const int N = s.N;
    const bool envers = s.envers;
    if (termine || N < 4)
        return;
    const auto *dl = s.l, *dr = s.r;
    const double ratio = s.sr / sr, pas = vitesse * ratio;
    constexpr double bord = 220.0;
    const double invBord = 1.0 / bord;
    const Tour tour (s);

    if (tape)
    {
        for (int i = 0; i < n; ++i, ++sorti)
        {
            const double finSon = boucle ? 1.0e9 : (N - x) / juce::jmax (1.0e-6, pas);
            const double f = juce::jlimit (0.0, 1.0, juce::jmin (sorti * invBord, juce::jmin (finSon, reste - i) * invBord));
            const double y = envers ? N - 1.0 - x : x;
            const float a = boucle ? tour.lire (dl, x, envers) : hermite (dl, N, y), b = boucle ? tour.lire (dr, x, envers) : hermite (dr, N, y);
            l[i] += a * (float) f;
            r[i] += b * (float) f;
            x += pas;
            if ((! boucle && x >= N) || reste - i <= 0)
            {
                termine = true;
                return;
            }
        }
        return;
    }

    const int H = juce::jmax (64, (int) (sr * 0.035)), W = 2 * H;
    const double inc = std::exp2 (pitch / 12.0) * ratio * (envers ? -1.0 : 1.0);
    const auto* hann = tables().hann;
    for (int i = 0; i < n; ++i, ++sorti)
    {
        if (horloge == 0)
        {
            const double c = boucle && x >= tour.P ? tour.P + tour.replier (x) : x, ici = envers ? N - 1.0 - c : c;
            if (sorti == 0) // au depart, un grain deja au sommet de sa fenetre : l'attaque du sample reste entiere
                g[1 - cote] = { ici, inc, H };
            naitre (s, ici, inc, boucle);
            cote = 1 - cote;
            horloge = H;
        }
        --horloge;
        const double finSon = boucle ? 1.0e9 : (N - x) / juce::jmax (1.0e-6, pas);
        const float f = (float) juce::jlimit (0.0, 1.0, juce::jmin (sorti * invBord * 4.0, juce::jmin (finSon, reste - i) * invBord));
        float a = 0, b = 0;
        for (auto& q : g)
            if (q.age >= 0)
            {
                const float w = Tables::lire (hann, (float) q.age / (float) W);
                const double chemin = envers ? N - 1.0 - q.pos : q.pos;
                a += (boucle ? tour.lire (dl, chemin, envers) : hermite (dl, N, q.pos)) * w;
                b += (boucle ? tour.lire (dr, chemin, envers) : hermite (dr, N, q.pos)) * w;
                q.pos += inc;
                if (++q.age >= W)
                    q.age = -1;
            }
        l[i] += a * f;
        r[i] += b * f;
        x += pas;
        if ((! boucle && x >= N) || reste - i <= 0)
        {
            termine = true;
            return;
        }
    }
}

// ---------------------------------------------------------------- lane audio
/** Lit un bloc audio, tours compris. Le raccord fond avec ce qui suit le morceau dans le fichier, sinon avec ce qui le precede.
    Fichier entier : rien autour, les deux bouts glissent l'un vers l'autre sur 4 ms ; une boucle deja parfaite reste intacte. */
struct Boucleur
{
    Boucleur (const Vue& vue, const Bloc& bloc) noexcept
        : v (vue), b (bloc), fondu (juce::jmin (0.004, b.tour * 0.25)), dernier (b.depart + b.tour)
    {
        const double total = v.N / v.sr;
        mode = ! b.boucle ? 0 : total - dernier >= fondu ? 1 : b.depart >= fondu ? 2 : 3;
        if (mode != 3)
            return;
        dernier = juce::jmin (dernier, total - 1.0 / v.sr);
        for (int k = 0; k < 2; ++k)
        {
            const float un = brut (k, 0), fin = brut (k, b.tour);
            auDebut[k] = (fin - un) * 0.5f;
            aLaFin[k] = -auDebut[k];
        }
    }
    double place (double c) const noexcept // chemin depuis le debut du morceau -> place dans le fichier
    {
        const double q = (mode == 3 ? juce::jmin (b.depart + c, dernier) : b.depart + c) * v.sr;
        return v.envers ? v.N - 1.0 - q : q;
    }
    double chemin (double place) const noexcept { return (v.envers ? v.N - 1.0 - place : place) / v.sr - b.depart; }
    double replier (double c, bool avant) const noexcept { return b.boucle && (c >= b.tour || (avant && c < 0)) ? c - std::floor (c / b.tour) * b.tour : c; }
    float brut (int k, double c) const noexcept
    {
        const float* d = k == 0 ? v.l : v.r;
        const double y = place (c);
        if (mode == 3 && (y < 1.0 || y > v.N - 3.0)) // au ras du fichier : le dernier echantillon tient, au lieu du silence d'apres
        {
            const double z = juce::jlimit (0.0, v.N - 1.0, y);
            float bout[4];
            const int i = (int) z;
            for (int j = 0; j < 4; ++j)
                bout[j] = d[juce::jlimit (0, v.N - 1, i - 1 + j)];
            return hermite (bout, 4, 1.0 + z - i);
        }
        return hermite (d, v.N, y);
    }
    /** c deja replie. avant, apres : un autre tour touche ce bout-la. */
    float lire (int k, double c, bool avant, bool apres) const noexcept
    {
        const float y = brut (k, c);
        const double reste = b.tour - c;
        if (mode == 1 && avant && c >= 0 && c < fondu)
        {
            const float t = (float) (c / fondu);
            return y * t + brut (k, c + b.tour) * (1.0f - t);
        }
        if (mode == 2 && apres && reste < fondu)
        {
            const float t = (float) (reste / fondu);
            return y * t + brut (k, c - b.tour) * (1.0f - t);
        }
        if (mode == 3)
        {
            auto pente = [this] (double q) { const float w = (float) juce::jlimit (0.0, 1.0, 1.0 - q / fondu); return w * w * (3.0f - 2.0f * w); };
            if (avant && c >= 0 && c < fondu)
                return y + auDebut[k] * pente (c);
            if (apres && reste < fondu)
                return y + aLaFin[k] * pente (reste);
        }
        return y;
    }
    const Vue& v;
    const Bloc& b;
    double fondu, dernier;
    int mode = 0;
    float auDebut[2] {}, aLaFin[2] {};
};

void LecteurBloc::Tete::partir (double de) noexcept
{
    reset();
    e = de;
    melange = 0;
    cible = 1;
    active = true;
}

void LecteurBloc::Tete::rendre (const Vue& v, const Bloc& b, float pitch, float* l, float* r, int n) noexcept
{
    const auto* hann = tables().hann;
    const int H = juce::jmax (64, (int) (sr * 0.035)), W = 2 * H;
    const double ratio = v.sr / sr, inc = std::exp2 (pitch / 12.0) * ratio * (v.envers ? -1.0 : 1.0);
    const bool transpose = std::abs (pitch) > 1.0e-3f;
    const float pasGain = (float) (1.0 / (0.005 * sr));
    const Boucleur q0 (v, b);
    auto en = [&v] (double secondes) { const double q = secondes * v.sr; return v.envers ? v.N - 1.0 - q : q; };
    if (melange <= 0.0f && transpose) // les grains partent d'ici
    {
        horloge = sorti = 0;
        g[0] = g[1] = {};
    }
    for (int i = 0; i < n; ++i)
    {
        gain += juce::jlimit (-pasGain, pasGain, cible - gain);
        melange += juce::jlimit (-pasGain, pasGain, (transpose ? 1.0f : 0.0f) - melange);
        if (e >= b.longueur || (cible <= 0.0f && gain <= 0.0f))
        {
            active = false;
            return;
        }
        if (e >= 0.0)
        {
            float a = 0, c = 0;
            if (melange < 1.0f)
            {
                const double ou = b.lu (e) - b.depart;
                const bool avant = b.phase + e >= b.tour, apres = b.longueur - e > b.tour - ou;
                a = q0.lire (0, ou, avant, apres) * (1.0f - melange);
                c = q0.lire (1, ou, avant, apres) * (1.0f - melange);
            }
            if (transpose || melange > 0.0f)
            {
                const bool avant = b.phase + e + W / sr >= b.tour; // un grain peut deja deborder sur le tour d'avant
                if (horloge == 0)
                {
                    // un grain est a sa place exacte au sommet de sa fenetre : transposer ne decale rien
                    if (sorti++ == 0)
                        g[1 - cote] = { en (b.lu (e)), inc, H };
                    naitreSelon (v.sr, en (b.lu (e + H / sr)) - H * inc, inc, [&] (double y)
                    {
                        const int k = (int) std::floor (b.boucle ? q0.place (q0.replier (q0.chemin (y), avant)) : y);
                        return k >= 0 && k < v.N ? v.mono[k] : 0.0f;
                    });
                    cote = 1 - cote;
                    horloge = H;
                }
                --horloge;
                for (auto& q : g)
                    if (q.age >= 0)
                    {
                        const float w = Tables::lire (hann, (float) q.age / (float) W) * melange;
                        const double ou = q0.replier (q0.chemin (q.pos), avant);
                        a += q0.lire (0, ou, avant, true) * w;
                        c += q0.lire (1, ou, avant, true) * w;
                        q.pos += inc;
                        if (++q.age >= W)
                            q.age = -1;
                    }
            }
            const float f = b.gain (e) * gain;
            l[i] += a * f;
            r[i] += c * f;
        }
        e += 1.0 / sr;
    }
}

void LecteurBloc::prepare (double sampleRate) noexcept
{
    for (auto& t : tetes)
        t.prepare (sampleRate);
    reset();
}

void LecteurBloc::reset() noexcept
{
    for (auto& t : tetes)
    {
        t.reset();
        t.active = false;
        t.gain = t.cible = 0;
    }
    fini = false;
    lue = -1;
}

void LecteurBloc::rendre (const Son& s, const Bloc& b, bool envers, double e, float pitch, float* l, float* r, int n) noexcept
{
    constexpr double ecart = 0.03; // au-dela, le bloc a ete deplace ; en deca, c'est le tempo qui bouge et la lecture reste droite
    const Vue v (s, 0.0, envers);
    lue = -1;
    if (v.N < 4)
        return;
    auto& t = tetes[ici];
    const double duree = n / t.frequence();
    if (fini && e < b.longueur - ecart)
        fini = false;
    if (! t.active)
    {
        if (! fini && e + duree > 0 && e < b.longueur)
        {
            t.partir (e);
            t.gain = e < 0.0005 ? 1.0f : 0.0f; // pris en route : 5 ms de fondu
        }
    }
    else if (std::abs (t.e - e) > ecart && ! tetes[1 - ici].active)
    {
        t.cible = 0;
        ici = 1 - ici;
        if (e + duree > 0 && e < b.longueur)
        {
            tetes[ici].partir (e);
            tetes[ici].gain = 0;
        }
    }
    for (auto& q : tetes)
        if (q.active)
        {
            q.rendre (v, b, pitch, l, r, n);
            if (! q.active && &q == &tetes[ici])
                fini = true;
        }
    if (const auto& q = tetes[ici]; q.active && q.e >= 0)
    {
        const float x = (float) juce::jlimit (0.0, 1.0, b.lu (q.e) / s.secondes());
        lue = envers ? 1.0f - x : x;
    }
}

void DecaleurHz::reset() noexcept
{
    for (auto& c : etages)
        for (auto& q : c)
            q = {};
    retard[0] = retard[1] = dose = avant = 0;
    phase = 0;
}

void DecaleurHz::traiter (float* l, float* r, int n, float hz, bool actif) noexcept
{
    if (! actif && dose <= 0.0f)
        return;
    // Paire de passe-tout en quadrature (O. Niemitalo), de 20 Hz a presque la moitie de la frequence
    static constexpr float ca[] { 0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f },
                           cb[] { 0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f };
    auto passe = [] (PasseTout& q, float c, float x)
    {
        const float y = c * c * (x + q.y2) - q.x2;
        q.x2 = q.x1;
        q.x1 = x;
        q.y2 = q.y1;
        q.y1 = y;
        return y;
    };
    if (dose <= 0.0f)
        avant = hz;
    const float pas = (float) (1.0 / (0.005 * sr)), dh = (hz - avant) / (float) n;
    float* sorties[2] { l, r };
    for (int i = 0; i < n; ++i)
    {
        avant += dh;
        phase += avant / sr;
        phase -= std::floor (phase);
        dose = juce::jlimit (0.0f, 1.0f, dose + (actif ? pas : -pas));
        const float a = juce::MathConstants<float>::twoPi * (float) phase, co = std::cos (a), si = std::sin (a);
        for (int k = 0; k < 2; ++k)
        {
            const float x = sorties[k][i];
            float p = x, q = x;
            for (int j = 0; j < 4; ++j)
            {
                p = passe (etages[k][j], ca[j], p);
                q = passe (etages[k][4 + j], cb[j], q);
            }
            const float y = std::exchange (retard[k], p) * co + q * si;
            sorties[k][i] = x + (y - x) * dose;
        }
    }
    avant = hz;
    if (dose <= 0.0f)
        reset();
}

// ---------------------------------------------------------------- granulaire
void Grains::reset (uint32_t graine) noexcept
{
    rng.seed (graine);
    attente = 0;
    for (auto& q : grains)
        q.actif = false;
    (void) tables();
}

void Grains::rendre (const Son& s, const Reglages& q, bool naissances, float* l, float* r, int n, std::vector<Naissance>* releve, double temps) noexcept
{
    const int N = s.longueur();
    if (N < 4)
        return;
    if (naissances)
        while (attente < n)
        {
            const float ecart = 0.6f + 0.8f * rng.uni(), place = rng.uni() - 0.5f, sens = rng.uni(), cotePan = rng.bi();
            for (auto& g : grains)
                if (! g.actif)
                {
                    const double duree = juce::jmax (64.0, q.tailleMs * 0.001 * sr);
                    const float amp = 0.9f / std::sqrt (juce::jmax (1.0f, q.densite * q.tailleMs * 0.001f));
                    const float pan = cotePan * q.largeur, a = (pan + 1.0f) * pif * 0.25f;
                    const double x0 = juce::jlimit (0.0, 1.0, (double) (q.position + place * q.spray));
                    g.pos = x0 * (N - 2);
                    g.inc = std::exp2 (q.pitch / 12.0) * s.sr / sr * (sens < q.envers ? -1.0 : 1.0);
                    g.duree = (int) duree;
                    g.dw = 1.0f / (float) g.duree;
                    g.gl = amp * std::cos (a) * juce::MathConstants<float>::sqrt2;
                    g.gr = amp * std::sin (a) * juce::MathConstants<float>::sqrt2;
                    g.age = 0;
                    g.attente = juce::jmax (0, (int) attente);
                    g.actif = true;
                    if (releve != nullptr)
                        releve->push_back ({ (float) (temps + attente / sr), (float) (duree / sr), (float) x0, (float) (g.inc * sr / N), pan });
                    break;
                }
            attente += juce::jmax (1.0, sr / juce::jmax (0.1, (double) q.densite) * ecart);
        }
    attente = juce::jmax (0.0, attente - n);

    const auto *dl = s.audio.getReadPointer (0), *dr = s.audio.getReadPointer (1);
    const auto* hann = tables().hann;
    for (auto& g : grains)
    {
        if (! g.actif)
            continue;
        int i = juce::jmin (n, g.attente);
        g.attente -= i;
        for (; i < n; ++i)
        {
            if (g.age >= g.duree || g.pos < 0 || g.pos > N - 1)
            {
                g.actif = false;
                break;
            }
            float w = Tables::lire (hann, (float) g.age * g.dw);
            const double bout = juce::jmin (g.pos, N - 1 - g.pos); // pres d'un bout du sample : fondu, pas de coupure
            if (bout < 128.0)
                w *= (float) bout / 128.0f;
            l[i] += hermite (dl, N, g.pos) * w * g.gl;
            r[i] += hermite (dr, N, g.pos) * w * g.gr;
            g.pos += g.inc;
            ++g.age;
        }
    }
}
} // namespace transi
