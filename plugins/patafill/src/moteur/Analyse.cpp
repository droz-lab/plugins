#include "Analyse.h"

#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <cmath>
#include <numeric>

namespace pf
{
namespace
{
/** Energie par trame et energie des aigus (difference premiere), trames de `hop` echantillons. */
void energies (const float* x, int n, int hop, std::vector<float>& e, std::vector<float>& eh)
{
    const int trames = std::max (0, n / hop);
    e.assign (static_cast<size_t> (trames), 0.0f);
    eh.assign (static_cast<size_t> (trames), 0.0f);
    float prec = 0.0f;
    for (int t = 0; t < trames; ++t)
    {
        double s = 0.0, sh = 0.0;
        for (int i = t * hop; i < (t + 1) * hop; ++i)
        {
            s += static_cast<double> (x[i]) * x[i];
            const float d = x[i] - prec;
            sh += static_cast<double> (d) * d;
            prec = x[i];
        }
        e[static_cast<size_t> (t)] = static_cast<float> (s / hop);
        eh[static_cast<size_t> (t)] = static_cast<float> (sh / hop);
    }
}
} // namespace

std::vector<int> detecterTransitoires (const float* x, int n, double sr, float sensibilite)
{
    std::vector<int> coupes { 0 };
    if (x == nullptr || n < 64 || sr <= 0.0)
        return coupes;

    const int hop = std::max (32, static_cast<int> (sr * 0.004)); // trames de 4 ms
    std::vector<float> e, eh;
    energies (x, n, hop, e, eh);
    const int trames = static_cast<int> (e.size());
    if (trames < 3)
        return coupes;

    float crete = 0.0f;
    for (int i = 0; i < n; ++i)
        crete = std::max (crete, std::abs (x[i]));
    if (crete <= 1.0e-6f)
        return coupes;

    // Fonction de detection : montee du niveau (log), plus forte ponderation des aigus (les attaques).
    std::vector<float> odf (static_cast<size_t> (trames), 0.0f);
    const float plancher = crete * crete * 1.0e-6f;
    for (int t = 1; t < trames; ++t)
    {
        const auto i = static_cast<size_t> (t);
        const float a = std::log ((e[i] + plancher) / (e[i - 1] + plancher));
        const float b = std::log ((eh[i] + plancher) / (eh[i - 1] + plancher));
        odf[i] = std::max (0.0f, 0.5f * a + 0.5f * b);
    }

    // Seuil adaptatif : moyenne locale + marge. Sensibilite haute = marge basse.
    const float s = std::clamp (sensibilite, 0.0f, 1.0f);
    const float marge = 0.35f + 2.4f * (1.0f - s);
    const int fen = std::max (4, static_cast<int> (0.15 * sr / hop));
    const int ecartMin = std::max (1, static_cast<int> (0.045 * sr / hop)); // 45 ms entre deux coupes
    int derniere = -ecartMin;
    for (int t = 1; t + 1 < trames; ++t)
    {
        const auto i = static_cast<size_t> (t);
        if (odf[i] < odf[i - 1] || odf[i] < odf[i + 1])
            continue;
        double moy = 0.0;
        int k = 0;
        for (int j = std::max (0, t - fen); j < std::min (trames, t + fen); ++j, ++k)
            moy += odf[static_cast<size_t> (j)];
        moy /= std::max (1, k);
        // Les coups trop faibles par rapport au son entier ne comptent pas (bruit de fond, queue de reverb).
        const float niveau = std::sqrt (e[i]) / crete;
        if (odf[i] > static_cast<float> (moy) + marge && niveau > 0.02f + 0.08f * (1.0f - s) && t - derniere >= ecartMin)
        {
            // Debut du coup : on recule jusqu'au calme qui precede l'attaque (au plus 10 ms).
            // Crete locale de l'attaque, puis on remonte jusqu'au calme qui la precede. Le calme se mesure par rapport
            // a la crete et au niveau d'avant (la queue d'un coup precedent ne doit pas faire reculer la coupe).
            int pic = t * hop;
            float local = 0.0f;
            for (int j = t * hop; j < std::min (n, (t + 2) * hop); ++j)
                if (std::abs (x[j]) > local) { local = std::abs (x[j]); pic = j; }
            double avant = 0.0;
            int na = 0;
            for (int j = std::max (0, pic - static_cast<int> (0.016 * sr)); j < std::max (0, pic - static_cast<int> (0.008 * sr)); ++j, ++na)
                avant += static_cast<double> (x[j]) * x[j];
            const float rmsAvant = na > 0 ? static_cast<float> (std::sqrt (avant / na)) : 0.0f;
            const float seuil = std::max (0.1f * local, 2.5f * rmsAvant);
            const int limite = std::max (0, pic - static_cast<int> (0.01 * sr));
            int debut = pic;
            int calmes = 0;
            for (int j = pic; j > limite; --j)
            {
                calmes = std::abs (x[j]) < seuil ? calmes + 1 : 0;
                debut = j;
                if (calmes >= 16) // 16 echantillons calmes d'affilee : on est avant le coup
                {
                    debut = j + 8;
                    break;
                }
            }
            if (debut > static_cast<int> (0.02 * sr) && debut - coupes.back() > static_cast<int> (0.04 * sr))
                coupes.push_back (debut);
            derniere = t;
        }
    }
    return coupes;
}

Caracteristiques analyser (const float* x, int n, double sr)
{
    Caracteristiques c;
    if (x == nullptr || n <= 0 || sr <= 0.0)
        return c;
    c.duree = static_cast<float> (n / sr);

    // Crete et decay (-30 dB), sur une enveloppe lissee 5 ms.
    float crete = 0.0f;
    int posCrete = 0;
    for (int i = 0; i < n; ++i)
        if (std::abs (x[i]) > crete) { crete = std::abs (x[i]); posCrete = i; }
    if (crete <= 1.0e-6f)
        return c;
    {
        const float a = std::exp (-1.0f / static_cast<float> (0.005 * sr));
        float env = 0.0f;
        int fin = posCrete;
        for (int i = 0; i < n; ++i)
        {
            env = std::max (std::abs (x[i]), env * a);
            if (i > posCrete && env > crete * 0.0316f)
                fin = i;
        }
        c.decay = static_cast<float> ((fin - posCrete) / sr);
    }

    // Spectre de l'attaque (2048 points a partir du debut du son) et de la suite.
    constexpr int ordre = 11, taille = 1 << ordre;
    juce::dsp::FFT fft (ordre);
    auto spectre = [&] (int depart, std::vector<float>& mag) {
        std::vector<float> buf (2 * taille, 0.0f);
        for (int i = 0; i < taille && depart + i < n; ++i)
        {
            const float w = 0.5f - 0.5f * std::cos (2.0f * juce::MathConstants<float>::pi * static_cast<float> (i) / (taille - 1));
            buf[static_cast<size_t> (i)] = x[depart + i] * w;
        }
        fft.performFrequencyOnlyForwardTransform (buf.data());
        mag.assign (buf.begin(), buf.begin() + taille / 2);
    };
    auto centroide = [&] (const std::vector<float>& mag) {
        double s = 0.0, sw = 0.0;
        for (size_t k = 1; k < mag.size(); ++k)
        {
            const double f = static_cast<double> (k) * sr / taille;
            s += mag[k] * f;
            sw += mag[k];
        }
        return sw > 0.0 ? static_cast<float> (s / sw) : 0.0f;
    };

    const int debut = std::max (0, posCrete - static_cast<int> (0.002 * sr));
    std::vector<float> mag, mag2;
    spectre (debut, mag);
    c.centroide = centroide (mag);
    {
        double tout = 0.0, bas = 0.0, logs = 0.0;
        int k0 = 0;
        for (size_t k = 1; k < mag.size(); ++k)
        {
            const double p = static_cast<double> (mag[k]) * mag[k];
            tout += p;
            if (static_cast<double> (k) * sr / taille < 150.0)
                bas += p;
            if (static_cast<double> (k) * sr / taille > 60.0 && static_cast<double> (k) * sr / taille < 16000.0)
            {
                logs += std::log (p + 1.0e-12);
                ++k0;
            }
        }
        c.graves = tout > 0.0 ? static_cast<float> (bas / tout) : 0.0f;
        // Platitude spectrale : moyenne geometrique / moyenne arithmetique (bande utile).
        double arith = 0.0;
        for (size_t k = 1; k < mag.size(); ++k)
        {
            const double f = static_cast<double> (k) * sr / taille;
            if (f > 60.0 && f < 16000.0)
                arith += static_cast<double> (mag[k]) * mag[k];
        }
        if (k0 > 0 && arith > 0.0)
            c.platitude = static_cast<float> (std::exp (logs / k0) / (arith / k0));
    }
    const int suite = debut + static_cast<int> (0.04 * sr);
    if (suite + taille / 2 < n)
    {
        spectre (suite, mag2);
        const float c2 = centroide (mag2);
        c.chute = c.centroide > 0.0f ? c2 / c.centroide : 1.0f;
    }
    else
        c.chute = 1.0f;

    // Fondamentale : pic du spectre sur 170 ms apres l'attaque (pas de 6 Hz a 48 kHz). Separe grosse caisse et tom grave.
    {
        constexpr int ordreF = 13, tailleF = 1 << ordreF;
        juce::dsp::FFT fftF (ordreF);
        std::vector<float> buf (2 * tailleF, 0.0f);
        const int dep = std::min (n - 1, posCrete + static_cast<int> (0.015 * sr));
        for (int i = 0; i < tailleF && dep + i < n; ++i)
            buf[static_cast<size_t> (i)] = x[dep + i] * (0.5f - 0.5f * std::cos (2.0f * juce::MathConstants<float>::pi * static_cast<float> (i) / (tailleF - 1)));
        fftF.performFrequencyOnlyForwardTransform (buf.data());
        size_t kMax = 1;
        for (size_t k = 2; k < tailleF / 2; ++k)
            if (static_cast<double> (k) * sr / tailleF < 2000.0 && buf[k] > buf[kMax])
                kMax = k;
        c.fondamentale = static_cast<float> (static_cast<double> (kMax) * sr / tailleF);
    }

    c.transitoires = static_cast<int> (detecterTransitoires (x, n, sr, 0.5f).size());
    return c;
}

bool estBoucle (const Caracteristiques& c) noexcept
{
    return (c.duree > 1.2f && c.transitoires >= 3) || (c.duree > 0.6f && c.transitoires >= 5);
}

Tag classer (const Caracteristiques& c) noexcept
{
    // Regles simples, dans l'ordre :
    // - graves dominants et fondamentale sous 75 Hz : grosse caisse ;
    // - bruit tres aigu : charleston (court) ou cymbale (long) ;
    // - bruit aigu : charleston si tres court, cymbale si tres long, sinon caisse claire ;
    // - bruit medium : caisse claire ; tonal grave ou medium, assez long : tom ; le reste : percussion.
    const bool bruit = c.platitude > 0.05f;
    const bool fondBasse = c.fondamentale > 0.0f && c.fondamentale < 75.0f;
    if (fondBasse && (c.graves > 0.35f || c.centroide < 300.0f) && c.centroide < 900.0f)
        return Tag::kick;
    if (c.centroide > 8000.0f)
        return c.decay > 0.4f ? Tag::cymbale : Tag::hat;
    if (bruit && c.centroide > 5000.0f)
        return c.decay < 0.15f ? Tag::hat : (c.decay > 0.6f ? Tag::cymbale : Tag::snare);
    if (bruit && c.centroide > 900.0f)
        return c.decay < 0.06f ? Tag::perc : Tag::snare;
    if (! bruit && c.centroide < 1500.0f && c.decay > 0.12f)
        return Tag::tom;
    if (bruit && c.decay > 0.12f)
        return Tag::snare;
    return Tag::perc;
}
} // namespace pf
