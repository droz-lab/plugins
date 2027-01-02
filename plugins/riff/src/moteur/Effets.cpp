#include "Effets.h"

#include <algorithm>
#include <cmath>

namespace riff
{
namespace
{
constexpr double pi = juce::MathConstants<double>::pi;

/** Tirage de -1 a 1, le meme partout. */
struct Bruit
{
    int64_t s;
    double operator()() noexcept { s = (s * 16807) % 2147483647; return (double) s / 1073741823.5 - 1; }
};
struct Mode { double f, a, g; };

/** grand : 0 la petite version, 1 la grande. Plus grand = plus grave et plus long. */
std::array<std::vector<float>, 2> calculer (int type, double grand, double sr)
{
    static const std::vector<Mode> modes[] = {
        { { 95, 14, 1 }, { 180, 20, 0.5 }, { 420, 30, -0.45 }, { 1150, 60, 0.7 }, { 2300, 95, 0.95 }, { 3300, 140, 0.55 } },
        { { 520, 45, 0.7 }, { 1300, 90, 1 }, { 2700, 170, 0.9 } },
        { { 212, 7, 0.6 }, { 347, 8, 0.6 }, { 583, 9, 0.7 }, { 911, 10, 0.7 }, { 1490, 14, 0.6 }, { 2377, 18, 0.5 }, { 3727, 26, 0.4 } },
        { { 130, 9, 0.9 }, { 390, 12, 0.7 }, { 650, 16, 0.6 }, { 910, 22, 0.45 }, { 1170, 30, 0.35 } },
    };
    static constexpr double durees[] = { 0.028, 0.012, 0.11, 0.07 };
    const double hauteur = std::exp2 (0.45 - 0.95 * grand), longueur = std::exp2 (1.5 * grand - 0.8);
    const int n = (int) std::lround (durees[type] * longueur * sr);
    const bool court = type < 2;
    std::array<std::vector<float>, 2> o;
    double energie = 0;
    for (int c = 0; c < 2; ++c)
    {
        auto& h = o[(size_t) c];
        h.resize ((size_t) n);
        Bruit b { c != 0 ? 991 : 313 };
        for (int i = 0; i < n; ++i)
        {
            const double t = i / sr;
            double y = 0;
            // Le grave est commun aux deux cotes, le reste s'ecarte un peu.
            for (const auto& [f0, a, g] : modes[type])
            {
                const double f = f0 * hauteur, e = f < 300 ? 0 : (c != 0 ? 1 : -1) * (court ? 0.012 : 0.02);
                y += g * std::exp (-a * pi * t / longueur) * std::sin (2 * pi * f * (1 + e) * t + (f < 300 ? 0 : c * 0.7)) * f0 / 900;
            }
            if (type != 3)
                y += b() * 0.35 * std::exp (-t * (type == 2 ? 45 : 420) / longueur) + (i == 0 ? 1 : 0);
            h[(size_t) i] = (float) (y * std::min (1.0, (n - i) / (n * 0.2)));
            energie += h[(size_t) i] * h[(size_t) i];
        }
    }
    const float g = (float) (1 / std::sqrt (std::max (1.0e-12, energie / 2)));
    for (auto& h : o)
        for (auto& x : h)
            x *= g;
    return o;
}

void mettre (float& a, float b, float k) noexcept { a += k * (b - a); if (std::abs (b - a) < 1.0e-5f) a = b; }
float pic (const float* x, int n) noexcept
{
    const auto r = juce::FloatVectorOperations::findMinAndMax (x, n);
    return juce::jmax (-r.getStart(), r.getEnd());
}
bool concerne (Sur s, int son) noexcept { return s == Sur::deux || (int) s == son; }
} // namespace

std::vector<float> dessinerReponse (int type, float taille, int points)
{
    type = juce::jlimit (0, nbCorps - 1, type);
    constexpr double sr = 16000;
    const auto a = calculer (type, 0, sr)[0], b = calculer (type, 1, sr)[0];
    std::vector<float> y ((size_t) points);
    const double vue = 0.05 * sr / points;
    for (int i = 0; i < points; ++i)
    {
        const auto lire = [i, vue] (const std::vector<float>& h) { const auto q = (size_t) (i * vue); return q < h.size() ? h[q] : 0.0f; };
        y[(size_t) i] = lire (a) * (1 - taille) + lire (b) * taille;
    }
    return y;
}

//======================================================================================================================
void Reponses::preparer (double sr)
{
    bloc = sr < 60000 ? 64 : sr < 120000 ? 128 : 256;
    bins = bloc + 1;
    juce::dsp::FFT fft (juce::roundToInt (std::log2 (bloc * 2)));
    std::vector<float> travail ((size_t) (bloc * 4));
    std::array<std::array<std::vector<float>, 2>, (size_t) nbCorps * 2> h;
    parts = 1;
    for (size_t t = 0; t < h.size(); ++t)
    {
        h[t] = calculer ((int) t / 2, (double) (t % 2), sr);
        parts = juce::jmax (parts, ((int) h[t][0].size() - 1) / bloc);
    }
    for (size_t t = 0; t < h.size(); ++t)
        for (size_t c = 0; c < 2; ++c)
        {
            const auto& x = h[t][c];
            const int n = (int) x.size();
            auto& o = r[t];
            o.tete[c].assign ((size_t) bloc, 0.0f);
            std::copy_n (x.begin(), juce::jmin (n, bloc), o.tete[c].begin());
            o.re[c].assign ((size_t) (parts * bins), 0.0f);
            o.im[c].assign ((size_t) (parts * bins), 0.0f);
            for (int k = 0; k < parts && (k + 1) * bloc < n; ++k)
            {
                std::fill (travail.begin(), travail.end(), 0.0f);
                const int d = (k + 1) * bloc;
                std::copy_n (x.begin() + d, juce::jmin (bloc, n - d), travail.begin());
                fft.performRealOnlyForwardTransform (travail.data(), true);
                for (int b = 0; b < bins; ++b)
                {
                    o.re[c][(size_t) (k * bins + b)] = travail[(size_t) (2 * b)];
                    o.im[c][(size_t) (k * bins + b)] = travail[(size_t) (2 * b + 1)];
                }
            }
        }
}

void Convolution::preparer (const Reponses& reponses, double sr)
{
    r = &reponses;
    const auto bloc = (size_t) r->bloc, bins = (size_t) r->bins, parts = (size_t) r->parts;
    fft = std::make_unique<juce::dsp::FFT> (juce::roundToInt (std::log2 (r->bloc * 2)));
    travail.assign (bloc * 4, 0.0f);
    for (size_t c = 0; c < 2; ++c)
    {
        entree[c].assign (bloc * 2, 0.0f);
        sortie[c].assign (bloc, 0.0f);
        direct[c].assign (bloc, 0.0f);
        histRe[c].assign (parts * bins, 0.0f);
        histIm[c].assign (parts * bins, 0.0f);
    }
    poids.assign (parts + 1, 1.0f);
    sommeRe.assign (bins, 0.0f);
    sommeIm.assign (bins, 0.0f);
    pasPorte = (float) (1 / (0.008 * sr));
    duree = (float) (r->bloc / sr);
    actif = voulu;
    vider();
}

void Convolution::vider() noexcept
{
    for (size_t c = 0; c < 2; ++c)
        for (auto* v : { &entree[c], &sortie[c], &histRe[c], &histIm[c] })
            std::fill (v->begin(), v->end(), 0.0f);
    pos = tete = 0;
    porte = 0;
    taille = -1;
}

/** Entre la petite et la grande reponse : un melange, a puissance egale. Une fois par bloc. */
void Convolution::melanger() noexcept
{
    if (taille < 0)
    {
        taille = viseTaille;
        decay = viseDecay;
    }
    else
    {
        if (std::abs (viseTaille - taille) < 1.0e-4f && std::abs (viseDecay - decay) < 1.0e-4f)
            return;
        taille += 0.15f * (viseTaille - taille);
        decay += 0.15f * (viseDecay - decay);
    }
    // Un declin de plus, par-dessus celui de l'objet
    // de 12 ms (0) a 600 ms (1, ou il ne retire plus rien), en secondes pour -60 dB ; chute : par morceau
    const auto vitesse = [] (float d) { return 6.9f / (0.012f * std::pow (50.0f, d)); };
    const float chute = decay > 0.999f ? 0.0f : (vitesse (decay) - vitesse (1)) * duree;
    for (size_t k = 0; k < poids.size(); ++k)
        poids[k] = std::exp (-chute * (float) k);
    const float n = 1 / std::sqrt (taille * taille + (1 - taille) * (1 - taille));
    for (size_t c = 0; c < 2; ++c)
    {
        juce::FloatVectorOperations::copyWithMultiply (direct[c].data(), r->r[(size_t) actif * 2].tete[c].data(), (1 - taille) * n, r->bloc);
        juce::FloatVectorOperations::addWithMultiply (direct[c].data(), r->r[(size_t) actif * 2 + 1].tete[c].data(), taille * n, r->bloc);
        if (chute > 0)
        {
            const float pas = std::exp (-chute / (float) r->bloc);
            float g = 1;
            for (auto& x : direct[c])
            {
                x *= g;
                g *= pas;
            }
        }
    }
}

/** Un bloc d'entree est plein : son spectre entre dans l'historique, et on prepare la suite de la sortie. */
void Convolution::bloquer() noexcept
{
    const int bloc = r->bloc, bins = r->bins, parts = r->parts;
    melanger();
    tete = (tete + parts - 1) % parts;
    const auto &p = r->r[(size_t) actif * 2], &g = r->r[(size_t) actif * 2 + 1];
    const float n = 1 / std::sqrt (taille * taille + (1 - taille) * (1 - taille)), kp = (1 - taille) * n, kg = taille * n;
    for (size_t c = 0; c < 2; ++c)
    {
        auto& e = entree[c];
        std::copy (e.begin(), e.end(), travail.begin());
        std::fill (travail.begin() + bloc * 2, travail.end(), 0.0f);
        fft->performRealOnlyForwardTransform (travail.data(), true);
        float* hr = histRe[c].data() + tete * bins;
        float* hi = histIm[c].data() + tete * bins;
        for (int b = 0; b < bins; ++b)
        {
            hr[b] = travail[(size_t) (2 * b)];
            hi[b] = travail[(size_t) (2 * b + 1)];
        }
        std::copy (e.begin() + bloc, e.end(), e.begin());
        std::fill (sommeRe.begin(), sommeRe.end(), 0.0f);
        std::fill (sommeIm.begin(), sommeIm.end(), 0.0f);
        for (int k = 0; k < parts; ++k)
        {
            const int q = ((tete + k) % parts) * bins, z = k * bins;
            const float *xr = histRe[c].data() + q, *xi = histIm[c].data() + q;
            const float *pr = p.re[c].data() + z, *pi2 = p.im[c].data() + z, *gr = g.re[c].data() + z, *gi = g.im[c].data() + z;
            float *sr = sommeRe.data(), *si = sommeIm.data();
            const float q2 = poids[(size_t) k + 1];
            if (q2 < 1.0e-4f)
                break;
            const float kpq = kp * q2, kgq = kg * q2;
            for (int b = 0; b < bins; ++b)
            {
                const float yr = pr[b] * kpq + gr[b] * kgq, yi = pi2[b] * kpq + gi[b] * kgq;
                sr[b] += xr[b] * yr - xi[b] * yi;
                si[b] += xr[b] * yi + xi[b] * yr;
            }
        }
        for (int b = 0; b < bins; ++b)
        {
            travail[(size_t) (2 * b)] = sommeRe[(size_t) b];
            travail[(size_t) (2 * b + 1)] = sommeIm[(size_t) b];
        }
        for (int b = 1; b < bloc; ++b) // l'autre moitie : le conjugue
        {
            travail[(size_t) (2 * (2 * bloc - b))] = sommeRe[(size_t) b];
            travail[(size_t) (2 * (2 * bloc - b) + 1)] = -sommeIm[(size_t) b];
        }
        fft->performRealOnlyInverseTransform (travail.data());
        std::copy_n (travail.begin() + bloc, bloc, sortie[c].begin());
    }
}

void Convolution::traiter (float* L, float* R, int n) noexcept
{
    const int bloc = r->bloc;
    if (taille < 0)
        melanger();
    float* io[2] = { L, R };
    for (int i = 0; i < n; ++i)
    {
        if (actif != voulu)
        {
            porte -= pasPorte;
            if (porte <= 0)
            {
                actif = voulu;
                vider();
                melanger();
            }
        }
        else
            porte = juce::jmin (1.0f, porte + pasPorte);
        for (size_t c = 0; c < 2; ++c)
        {
            entree[c][(size_t) (bloc + pos)] = io[c][i];
            const float* h = direct[c].data();
            const float* e = entree[c].data() + bloc + pos;
            float y = 0;
            for (int k = 0; k < bloc; ++k)
                y += h[k] * e[-k];
            io[c][i] = (y + sortie[c][(size_t) pos]) * porte;
        }
        if (++pos == bloc)
        {
            pos = 0;
            bloquer();
        }
    }
}

//======================================================================================================================
void Largeur::preparer (double frequence)
{
    sr = frequence;
    for (auto& x : b)
        x.assign ((size_t) (0.06 * sr) + 8, 0.0f);
    vider();
}
void Largeur::vider() noexcept
{
    for (auto& x : b)
        std::fill (x.begin(), x.end(), 0.0f);
    lp = {};
    i = 0;
    phase = 0;
    porte = 0;
}
void Largeur::traiter (float* L, float* R, int n, int type, float largeur, float vitesse, int son, double croiseDe, double croiseA) noexcept
{
    const int N = (int) b[0].size();
    const double k = 1 - std::exp (-1 / (0.03 * sr)), kl = 1 - std::exp (-2 * pi * 220 / sr);
    const float pas = (float) (1 / (0.008 * sr));
    const auto lire = [this, N] (size_t c, double ms) {
        const double d = juce::jlimit (1.0, (double) N - 3, ms * sr / 1000);
        const int q = (int) d;
        const double f = d - q;
        return b[c][(size_t) ((i - q + N) % N)] * (1 - f) + b[c][(size_t) ((i - q - 1 + N) % N)] * f;
    };
    for (int e = 0; e < n; ++e)
    {
        if (actif != type)
        {
            porte -= pas;
            if (porte <= 0)
                actif = type;
        }
        else
            porte = juce::jmin (1.0f, porte + pas);
        l += k * (largeur - l);
        v += k * (vitesse - v);
        phase += (0.08 * std::pow (60.0, v)) / sr; // 0,08 a 5 Hz
        if (phase >= 64)
            phase -= 64;
        lp[0] += kl * (L[e] - lp[0]);
        lp[1] += kl * (R[e] - lp[1]);
        const double hl = L[e] - lp[0], hr = R[e] - lp[1];
        b[0][(size_t) i] = (float) hl;
        b[1][(size_t) i] = (float) hr;
        const auto onde = [this] (double d) { return std::sin (2 * pi * (phase + d)); };
        double a = 0, c = 0;
        switch (actif)
        {
            case 0: // Double : deux doublures, une par cote, qui flottent a peine
                a = lire (0, 11.3 + 1.7 * onde (0)) + 0.5 * lire (1, 23.1 + 2.3 * onde (0.37));
                c = lire (1, 14.9 + 2.1 * onde (0.61)) + 0.5 * lire (0, 27.7 + 1.9 * onde (0.18));
                a *= 0.95 * l;
                c *= 0.95 * l;
                break;
            case 1: // Chorus
                a = lire (0, 6.5 + (0.6 + 3.2 * l) * onde (0)) + lire (1, 9.1 + (0.6 + 3.2 * l) * onde (0.33));
                c = lire (1, 7.1 + (0.6 + 3.2 * l) * onde (0.5)) + lire (0, 9.9 + (0.6 + 3.2 * l) * onde (0.83));
                a *= 0.35 + 0.5 * l;
                c *= 0.35 + 0.5 * l;
                break;
            case 2: // Haas : la droite arrive apres
                a = 0.0;
                c = lire (1, 1 + 22 * l + 0.4 * onde (0)) - hr;
                break;
            default: // Cross : les deux sons passent d'un cote a l'autre, en sens inverse
            {
                const double x = 0.94 * l * (croiseDe + (croiseA - croiseDe) * (e + 1) / n) * (son == 0 ? -1 : 1);
                a = hl * (std::sqrt (1 - x) - 1);
                c = hr * (std::sqrt (1 + x) - 1);
                break;
            }
        }
        i = (i + 1) % N;
        const double norme = actif >= 2 ? 1 : 1 / std::sqrt (1 + 0.8 * l * l);
        L[e] = (float) (lp[0] + (hl + a * porte) * (1 + (norme - 1) * porte));
        R[e] = (float) (lp[1] + (hr + c * porte) * (1 + (norme - 1) * porte));
    }
}

//======================================================================================================================
void Effets::preparer (double frequence, int bloc)
{
    sr = frequence;
    bloc = juce::jmax (16, bloc);
    reponses.preparer (sr);
    for (auto& x : m)
    {
        x.conv.preparer (reponses, sr);
        x.large.preparer (sr);
        for (auto& q : x.attente)
            q.assign ((size_t) (0.13 * sr) + 8, 0.0f);
        x.tape.setZeroLatency (true);
        x.tape.prepare (sr, bloc);
        x.crush.prepare (sr, bloc);
    }
    delay.prepare (sr, bloc);
    reverb.prepare (sr, bloc);
    ott.prepare (sr, bloc);
    for (auto& x : t)
        x.assign ((size_t) bloc, 0.0f);
    for (auto& x : p)
        x.assign ((size_t) bloc, 0.0f);
    for (auto& x : gApart)
        x.assign ((size_t) bloc, 0.0f);
    vider();
    frais = true;
}

void Effets::vider() noexcept
{
    for (auto& x : m)
    {
        x.conv.vider();
        x.convEntre = x.convSort = 0;
        x.convGain = 1;
        x.large.vider();
        x.tape.reset();
        x.crush.reset();
        x.dConv = x.dLarge = x.dTape = x.dCrush = 0;
        x.tl = x.tr = 0;
        x.coupe = {};
        x.avance = 0;
        x.ia = 0;
        x.largeur = 1;
        for (auto& q : x.attente)
            std::fill (q.begin(), q.end(), 0.0f);
        x.porte = 1;
        x.calme = 1 << 30;
    }
    delay.reset();
    reverb.reset();
    ott.reset();
    sD = sR = {};
    neuf = true;
    calmeD = calmeR = 1 << 30;
    bandes = {};
    gBandes = { 1, 1, 1 };
    phaseCroise = 0.25;
    croise = croiseAvant = 1;
    dLim = env = dOtt = 0;
    gLim = gRendu = red = dose = 1;
}

/** Un effet a la fois sur des copies, dose sans clic ; a zero, il ne tourne pas. */
void Effets::matiere (Matiere& x, int son, float* L, float* R, int n, const ReglagesEffets& r) noexcept
{
    const float k = (float) (1 - std::exp (-1 / (0.012 * sr)));
    auto *a = t[0].data(), *b = t[1].data();
    const auto copier = [&] { std::copy_n (L, n, a); std::copy_n (R, n, b); };
    const auto meler = [&] (float& d, float vise, bool egal) { // egal : a puissance egale (sons qui ne se ressemblent pas)
        for (int i = 0; i < n; ++i)
        {
            mettre (d, vise, k);
            const float sec = egal ? std::sqrt (1 - d) : 1 - d, h = egal ? std::sqrt (d) : d;
            L[i] = L[i] * sec + a[i] * h;
            R[i] = R[i] * sec + b[i] * h;
        }
    };
    if (x.ordre != r.ordre && x.porte <= 0)
        x.ordre = r.ordre;
    for (int e : ordres[juce::jlimit (0, 5, x.ordre)])
    {
        if (e == 0)
        {
            const float vise = r.conv && concerne (r.convSur, son) ? r.convMix : 0.0f;
            if (vise <= 0 && x.dConv <= 0)
                continue;
            if (x.dConv <= 0)
            {
                x.conv.vider();
                x.convEntre = x.convSort = 0;
                x.convGain = 1;
                x.coupe = {};
                x.avance = r.convAvance;
                for (auto& q : x.attente)
                    std::fill (q.begin(), q.end(), 0.0f);
            }
            copier();
            {
                const int N = (int) x.attente[0].size();
                float* io[2] = { a, b };
                const double kp = 1 - std::exp (-1 / (0.06 * sr)); // tourner le Pre-delay glisse, comme une bande
                for (int i = 0; i < n; ++i)
                {
                    x.avance += kp * (r.convAvance - x.avance);
                    const double d = juce::jlimit (0.0, N - 3.0, x.avance * sr / 1000);
                    const int q = (int) d;
                    const double f = d - q;
                    for (size_t c = 0; c < 2; ++c)
                    {
                        auto& w = x.attente[c];
                        w[(size_t) x.ia] = io[c][i];
                        io[c][i] = (float) (w[(size_t) ((x.ia - q + N) % N)] * (1 - f) + w[(size_t) ((x.ia - q - 1 + N) % N)] * f);
                    }
                    x.ia = (x.ia + 1) % N;
                }
            }
            x.conv.regler (juce::jlimit (0, nbCorps - 1, r.convType), r.convTaille, r.convDecay);
            x.conv.traiter (a, b, n);
            static constexpr float niveaux[] = { 0.72f, 0.72f, 0.95f, 0.5f };
            const double kt = 1 - std::exp (-2 * pi * 900 / sr);
            const float haut = 2 * r.convTon, bas = 2 - haut, g = niveaux[juce::jlimit (0, 3, r.convType)];
            for (int i = 0; i < n; ++i) // Tone : une balance autour de 900 Hz
            {
                x.tl += kt * (a[i] - x.tl);
                x.tr += kt * (b[i] - x.tr);
                a[i] = g * (float) (x.tl * bas + (a[i] - x.tl) * haut);
                b[i] = g * (float) (x.tr * bas + (b[i] - x.tr) * haut);
            }
            if (r.convBas > 21 || std::abs (x.largeur - 1) > 0.001 || std::abs (r.convLargeur - 1) > 0.001f || std::abs (x.coupe[0]) > 0)
            {
                const double kl = 1 - std::exp (-1 / (0.02 * sr));
                const double kb = 1 - std::exp (-2 * pi * (r.convBas > 21 ? r.convBas : 1.0f) / sr);
                for (int i = 0; i < n; ++i)
                {
                    double y[2] = { a[i], b[i] };
                    for (size_t c = 0; c < 2; ++c) // Low cut, deux fois
                        for (size_t q = 0; q < 2; ++q)
                        {
                            auto& z = x.coupe[c * 2 + q];
                            z += kb * (y[c] - z);
                            y[c] -= z;
                        }
                    const double mi = 0.5 * (y[0] + y[1]), co = 0.5 * (y[0] - y[1]) * (x.largeur += kl * (r.convLargeur - x.largeur));
                    a[i] = (float) (mi + co);
                    b[i] = (float) (mi - co);
                }
            }
            // l'objet resonne plus ou moins selon la note : le son traite revient lentement au volume du son d'entree
            double en = 0, so = 0;
            for (int i = 0; i < n; ++i)
            {
                en += L[i] * L[i] + R[i] * R[i];
                so += a[i] * a[i] + b[i] * b[i];
            }
            const double ke = 1 - std::exp (-n / (0.3 * sr));
            x.convEntre += ke * (en / n - x.convEntre);
            x.convSort += ke * (so / n - x.convSort);
            const float but = (float) std::clamp (std::sqrt ((x.convEntre + 1.0e-7) / (x.convSort + 1.0e-7)), 0.4, 1.25);
            const float pas = (but - x.convGain) * (float) ke * 4 / (float) n;
            for (int i = 0; i < n; ++i)
            {
                x.convGain += pas;
                a[i] *= x.convGain;
                b[i] *= x.convGain;
            }
            meler (x.dConv, vise, true);
        }
        else if (e == 1)
        {
            const float vise = r.large && concerne (r.largeSur, son) ? r.largeMix : 0.0f;
            if (vise <= 0 && x.dLarge <= 0)
                continue;
            if (x.dLarge <= 0)
                x.large.vider();
            copier();
            x.large.traiter (a, b, n, r.largeType, r.largeur, r.vitesse, son, croiseAvant, croise);
            meler (x.dLarge, vise, false);
        }
        else
        {
            const float vise = r.lofi && concerne (r.lofiSur, son) ? r.lofiMix : 0.0f;
            const float vt = r.lofiType == 0 ? vise : 0, vc = r.lofiType == 0 ? 0 : vise;
            float* io[2] = { a, b };
            if (vt > 0 || x.dTape > 0)
            {
                if (x.dTape <= 0)
                    x.tape.reset();
                copier();
                ccb::TapeProcessor::Settings s;
                s.drive = r.usure;
                s.wow = r.pleure;
                s.flutter = r.pleure * 0.7f;
                s.stereoDrift = 0.25f + 0.5f * r.pleure;
                s.tone = -0.15f - 0.35f * r.usure;
                x.tape.setSettings (s);
                juce::AudioBuffer<float> z (io, 2, n);
                x.tape.process (z);
                meler (x.dTape, vt, false);
            }
            if (vc > 0 || x.dCrush > 0)
            {
                if (x.dCrush <= 0)
                    x.crush.reset();
                copier();
                ccb::CrushProcessor::Settings s;
                s.bits = 14 - 10.5f * r.usure;
                s.rateHz = 26000 * std::exp2 (-3.6f * r.usure);
                s.wander = s.jitter = r.pleure * 0.6f;
                s.alias = 0.35f;
                s.mode = ccb::CrushProcessor::Mode::sampler;
                x.crush.setSettings (s);
                juce::AudioBuffer<float> z (io, 2, n);
                x.crush.process (z);
                meler (x.dCrush, vc, false);
            }
        }
    }
    const float pas = (float) (1 / (0.006 * sr));
    if (x.ordre != r.ordre || x.porte < 1)
        for (int i = 0; i < n; ++i)
        {
            x.porte = juce::jlimit (0.0f, 1.0f, x.porte + (x.ordre != r.ordre ? -pas : pas));
            L[i] *= x.porte;
            R[i] *= x.porte;
        }
}

/** Clean : on pousse, ca tient sous -1 dB. OTT : les trois bandes du CCB remontent tout, puis la meme tenue. */
void Effets::limiter (float* L, float* R, int n, const ReglagesEffets& r) noexcept
{
    red = 1;
    const float vise = r.limiter ? 1.0f : 0.0f;
    if (vise <= 0 && dLim <= 0)
        return;
    const float k = (float) (1 - std::exp (-1 / (0.015 * sr)));
    auto *a = t[0].data(), *b = t[1].data();
    std::copy_n (L, n, a);
    std::copy_n (R, n, b);
    const float vo = r.ott && r.limiter ? 1.0f : 0.0f;
    if (vo > 0 || dOtt > 0)
    {
        if (dOtt <= 0)
            ott.reset();
        ccb::MultibandProcessor::Settings s;
        s.on = true;
        s.amount = 0.15f + 0.75f * r.pousse;
        s.style = r.ottStyle;
        s.time = r.ottTemps;
        s.inputDb = r.ottEntree;
        ott.setSettings (s);
        auto *c = t[2].data(), *d = t[3].data();
        std::copy_n (a, n, c);
        std::copy_n (b, n, d);
        float* io2[2] = { c, d };
        juce::AudioBuffer<float> z (io2, 2, n);
        ott.process (z);
        std::array<float, 3> gb;
        bool plat = true;
        for (size_t q = 0; q < 3; ++q)
        {
            gb[q] = juce::Decibels::decibelsToGain (r.ottBandes[q]);
            plat = plat && std::abs (gb[q] - 1) < 1.0e-3f && std::abs (gBandes[q] - 1) < 1.0e-3f;
        }
        if (! plat)
        {
            const double k1 = 1 - std::exp (-2 * pi * 120 / sr), k2 = 1 - std::exp (-2 * pi * 2500 / sr);
            for (int i = 0; i < n; ++i)
            {
                for (size_t q = 0; q < 3; ++q)
                    mettre (gBandes[q], gb[q], k);
                for (size_t q = 0; q < 2; ++q)
                {
                    float& y = q == 0 ? c[i] : d[i];
                    double &g = bandes[2 * q], &h = bandes[2 * q + 1];
                    g += k1 * (y - g);
                    h += k2 * (y - h);
                    y = (float) (g * gBandes[0] + (h - g) * gBandes[1] + (y - h) * gBandes[2]);
                }
            }
        }
        for (int i = 0; i < n; ++i)
        {
            mettre (dOtt, vo, k);
            a[i] += dOtt * (c[i] - a[i]);
            b[i] += dOtt * (d[i] - b[i]);
        }
    }
    const float kA = (float) (1 - std::exp (-1 / (0.0008 * sr))), kR = (float) (1 - std::exp (-1 / (0.09 * sr)));
    const float entree = juce::Decibels::decibelsToGain (r.ott ? 3 * r.pousse : 18 * r.pousse), sortie = juce::Decibels::decibelsToGain (r.rendu);
    for (int i = 0; i < n; ++i)
    {
        mettre (gLim, entree, k);
        mettre (gRendu, sortie, k);
        mettre (dLim, vise * r.limiterMix, k);
        const float x = a[i] * gLim, y = b[i] * gLim, h = juce::jmax (std::abs (x), std::abs (y));
        env += (h > env ? kA : kR) * (h - env);
        constexpr float seuil = 0.45f;
        const float g = env > seuil ? std::pow (seuil / env, 0.88f) : 1.0f;
        red = juce::jmin (red, g);
        const auto tenir = [] (float s) { const float q = std::abs (s); return q < 0.6f ? s : std::copysign (0.6f + 0.3f * std::tanh ((q - 0.6f) / 0.3f), s); };
        // pousser ne monte pas le volume d'autant : la moitie du gain est reprise
        const float rep = gRendu / std::sqrt (gLim);
        L[i] += dLim * (tenir (x * g) * rep - L[i]);
        R[i] += dLim * (tenir (y * g) * rep - R[i]);
    }
}

void Effets::traiter (float* const a[2], float* const b[2], float* L, float* R, int n, const ReglagesEffets& r, double bpm) noexcept
{
    jassert (n <= (int) t[0].size());
    auto *secL = t[6].data(), *secR = t[7].data();
    const float k = (float) (1 - std::exp (-1 / (0.02 * sr)));
    const float voulue = r.bypass ? 0 : r.dosage, seul = r.delta && ! r.bypass ? 1.0f : 0.0f;
    if (std::exchange (frais, false))
    {
        dose = voulue;
        dDelta = seul;
        for (size_t q = 0; q < 2; ++q)
            dApart[q] = apart[q] ? 1.0f : 0.0f;
    }
    auto *gA = gApart[0].data(), *gB = gApart[1].data();
    for (int i = 0; i < n; ++i)
    {
        mettre (dApart[0], apart[0] ? 1.0f : 0.0f, k);
        mettre (dApart[1], apart[1] ? 1.0f : 0.0f, k);
        gA[i] = dApart[0];
        gB[i] = dApart[1];
        secL[i] = (1 - gA[i]) * a[0][i] + (1 - gB[i]) * b[0][i];
        secR[i] = (1 - gA[i]) * a[1][i] + (1 - gB[i]) * b[1][i];
        for (size_t c = 0; c < 2; ++c) // sec, pour l'instant
        {
            p[c][(size_t) i] = gA[i] * a[c][i];
            p[2 + c][(size_t) i] = gB[i] * b[c][i];
        }
    }
    if (r.bypass && dose < 1.0e-4f && dDelta < 1.0e-4f)
    {
        if (! std::exchange (dort, true))
            vider();
        dose = dDelta = 0;
        red = 1;
        juce::FloatVectorOperations::copy (L, secL, n);
        juce::FloatVectorOperations::copy (R, secR, n);
        return;
    }
    dort = false;
    if (r.large && r.largeType == 3) // une seule horloge : les deux sons se croisent toujours au milieu
    {
        croiseAvant = croise;
        const bool fixe = r.vitesse < 0.01f;
        if (! fixe)
        {
            phaseCroise += 0.03 * std::pow (130.0, r.vitesse) * n / sr; // 0,03 a 4 Hz
            phaseCroise -= std::floor (phaseCroise);
        }
        const double but = fixe ? 1.0 : std::sin (2 * pi * phaseCroise);
        croise += (1 - std::exp (-n / (0.03 * sr))) * (but - croise);
    }
    float* const* sons[2] = { a, b };
    std::array<bool, 2> vivant {};
    for (int q = 0; q < 2; ++q)
    {
        auto& x = m[(size_t) q];
        const bool entre = juce::jmax (pic (sons[q][0], n), pic (sons[q][1], n)) > 1.0e-5f;
        x.calme = entre ? 0 : juce::jmin (1 << 30, x.calme + n);
        vivant[(size_t) q] = x.calme < (int) (0.5 * sr);
        if (vivant[(size_t) q])
            matiere (x, q, sons[q][0], sons[q][1], n, r);
    }
    // Les envois
    auto *dl = t[2].data(), *dr = t[3].data(), *rl = t[4].data(), *rr = t[5].data();
    std::array<float, 2> vd {}, vr {};
    for (size_t q = 0; q < 2; ++q)
    {
        vd[q] = lanceD ? 0.9f : r.delay ? r.delaySend[q] : 0;
        vr[q] = lanceR ? 1.0f : r.reverb ? r.reverbSend[q] : 0;
    }
    if (std::exchange (neuf, false)) // premier bloc apres une remise a zero : pas de glisse
    {
        sD = vd;
        sR = vr;
    }
    for (int i = 0; i < n; ++i)
    {
        for (size_t q = 0; q < 2; ++q)
        {
            mettre (sD[q], vd[q], k);
            mettre (sR[q], vr[q], k);
        }
        dl[i] = a[0][i] * sD[0] + b[0][i] * sD[1];
        dr[i] = a[1][i] * sD[0] + b[1][i] * sD[1];
        rl[i] = a[0][i] * sR[0] + b[0][i] * sR[1];
        rr[i] = a[1][i] * sR[0] + b[1][i] * sR[1];
        L[i] = (1 - gA[i]) * a[0][i] + (1 - gB[i]) * b[0][i];
        R[i] = (1 - gA[i]) * a[1][i] + (1 - gB[i]) * b[1][i];
    }
    const auto espace = [&] (auto& effet, int& calme, float* x, float* y, double queue) {
        calme = juce::jmax (pic (x, n), pic (y, n)) > 1.0e-5f ? 0 : juce::jmin (1 << 30, calme + n);
        if (calme > (int) (queue * sr))
        {
            if (calme < (1 << 29))
            {
                effet.reset();
                calme = 1 << 30;
            }
            return;
        }
        float* io[2] = { x, y };
        juce::AudioBuffer<float> z (io, 2, n);
        effet.process (z);
        const float p = juce::jmax (pic (x, n), pic (y, n));
        if (! std::isfinite (p))
        {
            effet.reset();
            return;
        }
        if (p > 2.0e-5f) // tant que la queue s'entend, elle vit
            calme = 0;
        juce::FloatVectorOperations::add (L, x, n);
        juce::FloatVectorOperations::add (R, y, n);
    };
    {
        ccb::DelayProcessor::Settings s;
        s.sync = true;
        s.division = juce::jlimit (0, ccb::DelayProcessor::numDivisions - 1, r.delayTemps);
        s.feedback = r.feedback;
        s.tone = r.delayTon;
        s.age = r.delayAge;
        s.mode = (ccb::DelayProcessor::Mode) juce::jlimit (0, 2, r.delayMode);
        s.duck = lanceD ? 0 : r.delayDuck;
        s.mix = 1;
        s.width = 1;
        delay.setSettings (s);
        delay.setTempo (bpm);
        espace (delay, calmeD, dl, dr, 4.2);
    }
    {
        ccb::ReverbProcessor::Settings s;
        s.decay = r.duree;
        s.size = r.taille;
        s.predelayMs = r.avance;
        s.dampingHz = r.amorti;
        s.focusLowHz = r.basse;
        s.focusHighHz = r.aigu;
        s.diffusion = r.diffusion;
        s.bassMult = r.grave;
        s.erLevelDb = r.premieres;
        s.modRate = r.nageVite;
        s.width = r.revLargeur;
        s.modDepth = r.nage;
        s.duckAmount = lanceR ? 0 : r.revDuck;
        s.duckReleaseMs = r.duckFin;
        s.character = r.vintage ? ccb::ReverbProcessor::Character::vintage : ccb::ReverbProcessor::Character::modern;
        s.mix = 1;
        reverb.setSettings (s);
        reverb.setTempo (bpm);
        espace (reverb, calmeR, rl, rr, 1.2);
    }
    limiter (L, R, n, r);
    if (voulue < 1 || dose < 1 || seul > 0 || dDelta > 0)
    {
        for (int i = 0; i < n; ++i)
        {
            mettre (dose, voulue, k);
            mettre (dDelta, seul, k);
            for (size_t q = 0; q < 2; ++q)
                for (size_t c = 0; c < 2; ++c)
                {
                    float& sec = p[2 * q + c][(size_t) i];
                    sec = (1 - dDelta) * sec + dose * (gApart[q][(size_t) i] * (q == 0 ? a : b)[c][i] - sec);
                }
            L[i] = (1 - dDelta) * secL[i] + dose * (L[i] - secL[i]);
            R[i] = (1 - dDelta) * secR[i] + dose * (R[i] - secR[i]);
        }
    }
    else
        for (size_t q = 0; q < 2; ++q)
            for (size_t c = 0; c < 2; ++c)
                juce::FloatVectorOperations::multiply (p[2 * q + c].data(), (q == 0 ? a : b)[c], gApart[q].data(), n);
}
} // namespace riff
