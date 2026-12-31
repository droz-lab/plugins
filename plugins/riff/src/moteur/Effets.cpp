#include "Effets.h"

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

std::array<std::vector<float>, 2> calculer (TypeCorps type, double sr)
{
    static const std::vector<Mode> modes[] = {
        {},
        { { 95, 14, 1 }, { 180, 20, 0.5 }, { 420, 30, -0.45 }, { 1150, 60, 0.7 }, { 2300, 95, 0.95 }, { 3300, 140, 0.55 } },
        { { 520, 45, 0.7 }, { 1300, 90, 1 }, { 2700, 170, 0.9 } },
        { { 212, 7, 0.6 }, { 347, 8, 0.6 }, { 583, 9, 0.7 }, { 911, 10, 0.7 }, { 1490, 14, 0.6 }, { 2377, 18, 0.5 }, { 3727, 26, 0.4 } },
        { { 130, 9, 0.9 }, { 390, 12, 0.7 }, { 650, 16, 0.6 }, { 910, 22, 0.45 }, { 1170, 30, 0.35 } },
        {},
    };
    static constexpr double durees[] = { 0, 0.028, 0.012, 0.11, 0.07, 0.16 };
    const int n = (int) std::lround (durees[(int) type] * sr);
    const bool court = type == TypeCorps::ampli || type == TypeCorps::radio;
    std::array<std::vector<float>, 2> o;
    double energie = 0;
    for (int c = 0; c < 2; ++c)
    {
        auto& h = o[(size_t) c];
        h.resize ((size_t) n);
        Bruit b { c != 0 ? 991 : 313 };
        double lp = 0;
        for (int i = 0; i < n; ++i)
        {
            const double t = i / sr;
            double y = 0;
            // Le grave est commun aux deux cotes, le reste s'ecarte un peu.
            for (const auto& [f, a, g] : modes[(int) type])
            {
                const double e = f < 300 ? 0 : (c != 0 ? 1 : -1) * (court ? 0.012 : 0.02);
                y += g * std::exp (-a * pi * t) * std::sin (2 * pi * f * (1 + e) * t + (f < 300 ? 0 : c * 0.7)) * f / 900;
            }
            if (type == TypeCorps::cymbale)
            {
                const double x = b();
                lp += 0.55 * (x - lp);
                y = (x - lp) * std::exp (-t * 26);
            }
            else if (type != TypeCorps::tube)
                y += b() * 0.35 * std::exp (-t * (type == TypeCorps::tole ? 45 : 420)) + (i == 0 ? 1 : 0);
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

void mettre (float& a, float b, float k) noexcept { a += k * (b - a); if (std::abs (b - a) < 1.0e-6f) a = b; }
} // namespace

//======================================================================================================================
void Convolution::preparer (double sr)
{
    bloc = sr < 60000 ? 64 : sr < 120000 ? 128 : 256;
    bins = bloc + 1;
    fft = std::make_unique<juce::dsp::FFT> (juce::roundToInt (std::log2 (bloc * 2)));
    travail.assign ((size_t) (bloc * 4), 0.0f);
    maxParts = 0;
    for (int t = 1; t < (int) TypeCorps::nb; ++t)
    {
        const auto h = calculer ((TypeCorps) t, sr);
        auto& r = reponses[(size_t) t];
        const int n = (int) h[0].size();
        r.parts = juce::jmax (0, (n - 1) / bloc);
        maxParts = juce::jmax (maxParts, r.parts);
        for (size_t c = 0; c < 2; ++c)
        {
            r.tete[c].assign ((size_t) bloc, 0.0f);
            std::copy_n (h[c].begin(), juce::jmin (n, bloc), r.tete[c].begin());
            r.re[c].assign ((size_t) (r.parts * bins), 0.0f);
            r.im[c].assign ((size_t) (r.parts * bins), 0.0f);
            for (int k = 0; k < r.parts; ++k)
            {
                std::fill (travail.begin(), travail.end(), 0.0f);
                const int d = (k + 1) * bloc;
                std::copy_n (h[c].begin() + d, juce::jmin (bloc, n - d), travail.begin());
                fft->performRealOnlyForwardTransform (travail.data(), true);
                for (int b = 0; b < bins; ++b)
                {
                    r.re[c][(size_t) (k * bins + b)] = travail[(size_t) (2 * b)];
                    r.im[c][(size_t) (k * bins + b)] = travail[(size_t) (2 * b + 1)];
                }
            }
        }
    }
    for (size_t c = 0; c < 2; ++c)
    {
        entree[c].assign ((size_t) (bloc * 2), 0.0f);
        sortie[c].assign ((size_t) bloc, 0.0f);
        histRe[c].assign ((size_t) (maxParts * bins), 0.0f);
        histIm[c].assign ((size_t) (maxParts * bins), 0.0f);
    }
    sommeRe.assign ((size_t) bins, 0.0f);
    sommeIm.assign ((size_t) bins, 0.0f);
    pasPorte = (float) (1 / (0.008 * sr));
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
}

/** Un bloc d'entree est plein : son spectre entre dans l'historique, et on prepare la suite de la sortie. */
void Convolution::bloquer() noexcept
{
    const auto& r = reponses[(size_t) actif];
    tete = (tete + maxParts - 1) % maxParts;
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
        if (r.parts == 0)
        {
            std::fill (sortie[c].begin(), sortie[c].end(), 0.0f);
            continue;
        }
        std::fill (sommeRe.begin(), sommeRe.end(), 0.0f);
        std::fill (sommeIm.begin(), sommeIm.end(), 0.0f);
        for (int k = 0; k < r.parts; ++k)
        {
            const int q = ((tete + k) % maxParts) * bins;
            const float *xr = histRe[c].data() + q, *xi = histIm[c].data() + q;
            const float *yr = r.re[c].data() + k * bins, *yi = r.im[c].data() + k * bins;
            for (int b = 0; b < bins; ++b)
            {
                sommeRe[(size_t) b] += xr[b] * yr[b] - xi[b] * yi[b];
                sommeIm[(size_t) b] += xr[b] * yi[b] + xi[b] * yr[b];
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
            }
        }
        else
            porte = juce::jmin (1.0f, porte + pasPorte);
        for (size_t c = 0; c < 2; ++c)
        {
            const float x = io[c][i];
            entree[c][(size_t) (bloc + pos)] = x;
            if (actif == TypeCorps::aucun)
            {
                io[c][i] = 0;
                continue;
            }
            const float* h = reponses[(size_t) actif].tete[c].data();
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
namespace
{
struct Lieu
{
    std::array<double, 8> ms;
    double diffusion, clair, avance, nage; // nage : balancement des lignes, ms
};
constexpr Lieu lieux[] = {
    { { 11.3, 13.7, 16.1, 18.9, 21.7, 24.1, 27.3, 29.9 }, 0.55, 0.75, 4, 0.12 },
    { { 17.1, 20.3, 23.9, 26.7, 31.1, 34.7, 39.1, 43.3 }, 0.72, 1.0, 1, 0.35 },
    { { 41.3, 47.9, 53.1, 59.3, 67.7, 73.9, 81.1, 89.7 }, 0.65, 0.6, 28, 0.5 },
    { { 71.3, 83.9, 97.7, 109.1, 121.3, 133.7, 144.1, 157.9 }, 0.45, 0.3, 45, 0.25 },
};
constexpr double diffuseursMs[] = { 2.3, 3.9, 6.1, 8.7, 2.6, 3.5, 6.7, 8.1 };
constexpr double avanceMax = 0.2;
} // namespace

void Reverb::preparer (double frequence)
{
    sr = frequence;
    for (size_t k = 0; k < 8; ++k)
    {
        lignes[k].b.assign ((size_t) (0.162 * sr) + 8, 0.0f);
        diffuseurs[k].b.assign ((size_t) juce::jmax (1L, std::lround (diffuseursMs[k] * sr / 1000)), 0.0f);
    }
    for (auto& a : avance)
        a.b.assign ((size_t) (avanceMax * sr) + 8, 0.0f);
    lieu = cible.salle;
    vider();
}

void Reverb::vider() noexcept
{
    for (auto* t : { &lignes, &diffuseurs })
        for (auto& l : *t)
        {
            std::fill (l.b.begin(), l.b.end(), 0.0f);
            l.lp = 0;
            l.i = 0; // le tampon a pu raccourcir (autre frequence)
        }
    for (auto& a : avance)
    {
        std::fill (a.b.begin(), a.b.end(), 0.0f);
        a.i = 0;
    }
    hp = {};
    repos = true;
    silence = 0;
}

void Reverb::traiter (float* L, float* R, int n) noexcept
{
    if (cible.reverb <= 0 && (repos || dose < 1.0e-5))
    {
        if (! repos)
            vider();
        dose = 0;
        return;
    }
    const auto pic = [n] (const float* x) {
        const auto r = juce::FloatVectorOperations::findMinAndMax (x, n);
        return juce::jmax (-r.getStart(), r.getEnd());
    };
    const bool entre = pic (L) > 1.0e-6f || pic (R) > 1.0e-6f;
    if (repos && ! entre)
        return;
    if (repos) // elle s'allume : les reglages d'aujourd'hui, sans glisser depuis les anciens
    {
        lieu = cible.salle;
        largeur = cible.largeur;
        retard = (lieux[(int) lieu].avance + cible.avance) * sr / 1000;
        porte = 1;
        gains = {};
        repos = false;
    }
    const double k = 1 - std::exp (-1 / (0.03 * sr)), kH = 1 - std::exp (-2 * pi * juce::jlimit (20.0f, 2000.0f, cible.graves) / sr);
    const double T = juce::jlimit (0.1f, 20.0f, cible.duree);
    for (int i = 0; i < n; ++i)
    {
        if (lieu != cible.salle)
        {
            porte -= (float) (1 / (0.02 * sr));
            if (porte <= 0)
            {
                vider();
                repos = false;
                lieu = cible.salle;
                retard = (lieux[(int) lieu].avance + cible.avance) * sr / 1000;
            }
        }
        else
            porte = juce::jmin (1.0f, porte + (float) (1 / (0.02 * sr)));
        const auto& l = lieux[(int) lieu];
        dose += k * (cible.reverb - dose);
        largeur += k * (cible.largeur - largeur);
        retard += 0.1 * k * ((l.avance + cible.avance) * sr / 1000 - retard);
        phase += 2 * pi * 0.31 / sr;
        if (phase > 2 * pi)
            phase -= 2 * pi;

        double e[2];
        const float in[2] = { L[i], R[i] };
        for (size_t c = 0; c < 2; ++c)
        {
            hp[c] += kH * (in[c] - hp[c]);
            auto& a = avance[c];
            const int N = (int) a.b.size();
            a.b[(size_t) a.i] = (float) (in[c] - hp[c]);
            const double q = juce::jlimit (0.0, (double) N - 3, retard);
            const int qi = (int) q;
            const double f = q - qi;
            double x = a.b[(size_t) ((a.i - qi + N) % N)] * (1 - f) + a.b[(size_t) ((a.i - qi - 1 + N) % N)] * f;
            a.i = (a.i + 1) % N;
            for (size_t d = 0; d < 4; ++d)
            {
                auto& z = diffuseurs[c * 4 + d];
                const double v = z.b[(size_t) z.i], w = x + l.diffusion * v;
                z.b[(size_t) z.i] = (float) w;
                if (++z.i == (int) z.b.size())
                    z.i = 0;
                x = v - l.diffusion * w;
            }
            e[c] = x;
        }

        std::array<double, 8> y;
        double somme = 0, gMoyen = 0;
        const double clair = juce::jlimit (0.03, 0.98, (0.12 + 0.86 * cible.aigus) * l.clair);
        const double kL = 1 - std::pow (1 - clair, 48000 / sr);
        for (size_t q = 0; q < 8; ++q)
        {
            auto& z = lignes[q];
            const int N = (int) z.b.size();
            const double d = (l.ms[q] + l.nage * std::sin (phase + (double) q * 0.8)) * sr / 1000;
            const int di = (int) d;
            const double f = d - di;
            const double x = z.b[(size_t) ((z.i - di + N) % N)] * (1 - f) + z.b[(size_t) ((z.i - di - 1 + N) % N)] * f;
            z.lp += kL * (x - z.lp);
            gains[q] += (gains[q] <= 0 ? 1 : k) * (std::pow (10.0, -3 * l.ms[q] / 1000 / T) - gains[q]);
            gMoyen += gains[q] * 0.125;
            y[q] = z.lp * gains[q];
            somme += y[q];
        }
        // Matrice de Householder : tout se melange, rien ne grossit
        for (size_t q = 0; q < 8; ++q)
        {
            auto& z = lignes[q];
            z.b[(size_t) z.i] = (float) (y[q] - somme * 0.25 + e[q % 2]);
            z.i = (z.i + 1) % (int) z.b.size();
        }
        norme = std::sqrt (juce::jmax (0.0, 1 - gMoyen * gMoyen)) * 0.75;
        const double g = dose * 0.9 * porte * norme;
        const double oL = (y[0] - y[2] + y[4] - y[6]) * g, oR = (y[1] - y[3] + y[5] - y[7]) * g;
        const double m = (oL + oR) * 0.5, s = (oL - oR) * 0.5 * largeur;
        L[i] += (float) (m + s);
        R[i] += (float) (m - s);
    }
    // Eteinte depuis plus longtemps que son plus long trajet : plus rien a calculer
    silence = entre || pic (L) > 1.0e-6f || pic (R) > 1.0e-6f ? 0 : silence + n;
    if (silence > (int) (sr * 0.8))
        vider();
}

//======================================================================================================================
void Effets::preparer (double frequence, int bloc)
{
    sr = frequence;
    conv.preparer (sr);
    rev.preparer (sr);
    os = std::make_unique<juce::dsp::Oversampling<float>> (2u, 2u, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, false);
    os->initProcessing ((size_t) juce::jmax (16, bloc));
    tL.assign ((size_t) juce::jmax (16, bloc), 0.0f);
    tR = tL;
    vider();
}

void Effets::vider() noexcept
{
    conv.vider();
    rev.vider();
    if (os != nullptr)
        os->reset();
    doseCorps = gainCorps = melange = env = 0;
    bascule = 1;
}

void Effets::corps (float* L, float* R, int n, const ReglagesEffets& r) noexcept
{
    const float dose = r.corps == TypeCorps::aucun ? 0.0f : r.corpsDose;
    if (dose <= 0 && doseCorps <= 0)
        return;
    static constexpr float niveaux[] = { 1, 0.68f, 0.68f, 0.9f, 0.48f, 1.7f };
    if (r.corps != TypeCorps::aucun)
        conv.choisir (r.corps);
    std::copy_n (L, n, tL.begin());
    std::copy_n (R, n, tR.begin());
    conv.traiter (tL.data(), tR.data(), n);
    const float k = (float) (1 - std::exp (-1 / (0.02 * sr)));
    const float niveau = r.corps == TypeCorps::aucun ? gainCorps : niveaux[(int) r.corps];
    for (int i = 0; i < n; ++i)
    {
        mettre (doseCorps, dose, k);
        mettre (gainCorps, niveau, k);
        const float sec = std::cos (doseCorps * juce::MathConstants<float>::halfPi), humide = std::sin (doseCorps * juce::MathConstants<float>::halfPi) * gainCorps;
        L[i] = L[i] * sec + tL[(size_t) i] * humide;
        R[i] = R[i] * sec + tR[(size_t) i] * humide;
    }
    if (dose <= 0 && doseCorps <= 0)
        conv.vider();
}

void Effets::ecraser (float* L, float* R, int n, const ReglagesEffets& r) noexcept
{
    const bool actif = r.ecrase > 0.001f;
    red = 1;
    if (! actif && melange <= 0)
        return;
    const float k = (float) (1 - std::exp (-1 / (0.02 * sr)));
    std::copy_n (L, n, tL.begin());
    std::copy_n (R, n, tR.begin());
    float* io[2] = { tL.data(), tR.data() };
    for (int i = 0; i < n; ++i)
    {
        mettre (entree, 0.9f * (0.25f + 5 * r.ecrase * r.ecrase), k);
        tL[(size_t) i] *= entree;
        tR[(size_t) i] *= entree;
    }
    juce::dsp::AudioBlock<float> b (io, 2, (size_t) n);
    auto haut = os->processSamplesUp (b);
    static const float repos = std::tanh (0.12f);
    for (size_t c = 0; c < 2; ++c)
    {
        auto* x = haut.getChannelPointer (c);
        for (size_t i = 0; i < haut.getNumSamples(); ++i)
            x[i] = std::tanh (x[i] * 1.1f + 0.12f) - repos;
    }
    os->processSamplesDown (b);
    const float kA = (float) (1 - std::exp (-1 / (0.004 * sr))), kR = (float) (1 - std::exp (-1 / (0.09 * sr)));
    const float cibleSortie = std::pow (10.0f, (-15 + 18 * r.ecraseSortie) / 20);
    for (int i = 0; i < n; ++i)
    {
        mettre (prof, r.ecrase, k);
        mettre (sortie, cibleSortie, k);
        mettre (melange, actif ? 1.0f : 0.0f, k);
        const float a = juce::jmax (std::abs (tL[(size_t) i]), std::abs (tR[(size_t) i]));
        env += (a > env ? kA : kR) * (a - env);
        // Genou large, puis le niveau perdu est rendu en partie : le grain monte, le fond aussi
        const float seuil = -8 - 26 * prof, pente = 1 - 1 / (3 + 15 * prof);
        constexpr float genou = 18;
        const auto coupe = [seuil, pente] (float db) {
            const float d = db - seuil + genou * 0.5f;
            return d <= 0 ? 0.0f : d >= genou ? pente * (db - seuil) : pente * d * d / (2 * genou);
        };
        const float g = std::pow (10.0f, -coupe (20 * std::log10 (juce::jmax (1.0e-5f, env))) / 20);
        const float rendu = std::pow (10.0f, coupe (0.0f) * 0.6f / 20);
        red = juce::jmin (red, g);
        L[i] += melange * (tL[(size_t) i] * g * rendu * sortie - L[i]);
        R[i] += melange * (tR[(size_t) i] * g * rendu * sortie - R[i]);
    }
    if (! actif && melange <= 0)
    {
        os->reset();
        env = 0;
    }
}

void Effets::traiter (float* L, float* R, int n, const ReglagesEffets& r) noexcept
{
    jassert (n <= (int) tL.size());
    if (apres != r.corpsApres && bascule <= 0)
    {
        apres = r.corpsApres;
        conv.vider();
    }
    if (apres)
    {
        ecraser (L, R, n, r);
        corps (L, R, n, r);
    }
    else
    {
        corps (L, R, n, r);
        ecraser (L, R, n, r);
    }
    const float pas = (float) (1 / (0.006 * sr));
    if (apres != r.corpsApres || bascule < 1)
        for (int i = 0; i < n; ++i)
        {
            bascule = juce::jlimit (0.0f, 1.0f, bascule + (apres != r.corpsApres ? -pas : pas));
            L[i] *= bascule;
            R[i] *= bascule;
        }
    rev.regler (r);
    rev.traiter (L, R, n);
}
} // namespace riff
