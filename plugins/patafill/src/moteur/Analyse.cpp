#include "Analyse.h"

#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <cmath>
#include <numeric>

namespace pf
{
namespace
{
/** Energie par trame : totale, des aigus (difference premiere) et des graves (passe-bas ~150 Hz).
    Trames de `hop` echantillons. */
void energies (const float* x, int n, int hop, double sr, std::vector<float>& e, std::vector<float>& eh, std::vector<float>& eb)
{
    const int trames = std::max (0, n / hop);
    e.assign (static_cast<size_t> (trames), 0.0f);
    eh.assign (static_cast<size_t> (trames), 0.0f);
    eb.assign (static_cast<size_t> (trames), 0.0f);
    const float a = static_cast<float> (1.0 - std::exp (-6.283185307179586 * 150.0 / sr));
    float prec = 0.0f, bas1 = 0.0f, bas2 = 0.0f;
    for (int t = 0; t < trames; ++t)
    {
        double s = 0.0, sh = 0.0, sb = 0.0;
        for (int i = t * hop; i < (t + 1) * hop; ++i)
        {
            s += static_cast<double> (x[i]) * x[i];
            const float d = x[i] - prec;
            sh += static_cast<double> (d) * d;
            prec = x[i];
            bas1 += a * (x[i] - bas1);
            bas2 += a * (bas1 - bas2);
            sb += static_cast<double> (bas2) * bas2;
        }
        e[static_cast<size_t> (t)] = static_cast<float> (s / hop);
        eh[static_cast<size_t> (t)] = static_cast<float> (sh / hop);
        eb[static_cast<size_t> (t)] = static_cast<float> (sb / hop);
    }
}
} // namespace

std::vector<int> detecterTransitoires (const float* x, int n, double sr, float sensibilite)
{
    std::vector<int> coupes { 0 };
    if (x == nullptr || n < 64 || sr <= 0.0)
        return coupes;

    const int hop = std::max (32, static_cast<int> (sr * 0.004)); // trames de 4 ms
    std::vector<float> e, eh, eb;
    energies (x, n, hop, sr, e, eh, eb);
    const int trames = static_cast<int> (e.size());
    if (trames < 3)
        return coupes;

    float crete = 0.0f;
    for (int i = 0; i < n; ++i)
        crete = std::max (crete, std::abs (x[i]));
    if (crete <= 1.0e-6f)
        return coupes;

    // Fonction de detection : montee du niveau (log) sur 12 ms, par rapport au plus bas des trois trames d'avant,
    // dans trois bandes (tout, aigus, graves). On garde la bande qui monte le plus : une caisse sous une cymbale
    // monte surtout en plein spectre, une grosse caisse sous une cymbale monte dans les graves.
    std::vector<float> odf (static_cast<size_t> (trames), 0.0f);
    const float plancher = crete * crete * 1.0e-6f;
    auto montee = [&] (const std::vector<float>& v, int t)
    {
        float bas = v[static_cast<size_t> (t - 1)];
        for (int j = std::max (0, t - 3); j < t; ++j)
            bas = std::min (bas, v[static_cast<size_t> (j)]);
        return std::log ((v[static_cast<size_t> (t)] + plancher) / (bas + plancher));
    };
    for (int t = 1; t < trames; ++t)
        odf[static_cast<size_t> (t)] = std::max (0.0f, std::max ({ montee (e, t), montee (eh, t), 0.8f * montee (eb, t) }));

    // Seuil adaptatif : mediane locale + marge. Sensibilite haute = marge basse. La mediane ne se laisse pas
    // tirer vers le haut par les autres coups d'une boucle dense, contrairement a la moyenne.
    const float s = std::clamp (sensibilite, 0.0f, 1.0f);
    const float marge = 0.5f + 2.5f * (1.0f - s);
    const int fen = std::max (4, static_cast<int> (0.15 * sr / hop));
    const int ecartMin = std::max (1, static_cast<int> (0.045 * sr / hop)); // 45 ms entre deux coupes
    int derniere = -ecartMin;
    std::vector<float> voisins;
    voisins.reserve (static_cast<size_t> (2 * fen + 1));
    for (int t = 1; t + 1 < trames; ++t)
    {
        const auto i = static_cast<size_t> (t);
        if (odf[i] < odf[i - 1] || odf[i] < odf[i + 1])
            continue;
        voisins.clear();
        for (int j = std::max (0, t - fen); j < std::min (trames, t + fen); ++j)
            voisins.push_back (odf[static_cast<size_t> (j)]);
        std::nth_element (voisins.begin(), voisins.begin() + static_cast<std::ptrdiff_t> (voisins.size() / 2), voisins.end());
        const double moy = voisins[voisins.size() / 2];
        // Les coups trop faibles par rapport au son entier ne comptent pas (bruit de fond, queue de reverb).
        // Niveau du coup : le plus fort des 4 trames qui suivent (la trame de detection est encore en pleine montee).
        float eMax = e[i];
        for (int j = t; j < std::min (trames, t + 4); ++j)
            eMax = std::max (eMax, e[static_cast<size_t> (j)]);
        const float niveau = std::sqrt (eMax) / crete;
        if (odf[i] > static_cast<float> (moy) + marge && niveau > 0.01f + 0.06f * (1.0f - s) && t - derniere >= ecartMin)
        {
            // Debut du coup : on recule jusqu'au calme qui precede l'attaque (au plus 10 ms).
            // Crete locale de l'attaque, puis on remonte jusqu'au calme qui la precede. Le calme se mesure par rapport
            // a la crete et au niveau d'avant (la queue d'un coup precedent ne doit pas faire reculer la coupe).
            int pic = std::max (0, (t - 2) * hop);
            float local = 0.0f;
            for (int j = std::max (0, (t - 2) * hop); j < std::min (n, (t + 2) * hop); ++j)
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
    // - bruit tres aigu : charleston (plus de categorie cymbale) ;
    // - bruit aigu : charleston si tres court ou tres long, sinon caisse claire ;
    // - bruit medium : caisse claire ; tonal grave ou medium, assez long : tom ; le reste : percussion.
    const bool bruit = c.platitude > 0.05f;
    const bool fondBasse = c.fondamentale > 0.0f && c.fondamentale < 75.0f;
    // Misc (vague 5) : ce qui ne sonne pas comme une batterie. Un son tonal et tenu (note, nappe, accord) ou une
    // note tonale aigue qui dure : un tom ne tient pas une seconde, une percussion tonale aigue est breve.
    const bool tonal = c.platitude < 0.02f;
    if (tonal && ! fondBasse && c.decay > 0.9f)
        return Tag::misc;
    if (tonal && c.fondamentale > 300.0f && c.decay > 0.6f && c.duree > 0.6f && c.centroide < 5000.0f)
        return Tag::misc;
    // Grosse caisse : graves dominants. Une grosse caisse enregistree garde souvent un clic (ou une charleston
    // jouee en meme temps) qui monte le centroide : des graves tres dominants suffisent alors.
    if (fondBasse && (c.graves > 0.35f || c.centroide < 300.0f) && (c.centroide < 900.0f || c.graves > 0.85f))
        return Tag::kick;
    if (c.centroide > 8000.0f)
        return Tag::hat;
    if (bruit && c.centroide > 5000.0f)
        return c.decay < 0.15f || c.decay > 0.6f ? Tag::hat : Tag::snare;
    if (bruit && c.centroide > 900.0f)
        return c.decay < 0.06f ? Tag::perc : Tag::snare;
    // Caisse claire acoustique : un corps entre 120 et 300 Hz sous un claquement brillant, un peu de timbre.
    if (c.centroide > 2500.0f && c.platitude > 0.012f && c.fondamentale >= 120.0f && c.fondamentale <= 300.0f)
        return Tag::snare;
    // Caisse claire courte ou tres traitee : brillante, peu de graves, et son timbre (du bruit) remonte le
    // centroide a la fin du coup, la ou une percussion tonale s'assombrit.
    if (c.centroide > 2150.0f && c.chute > 1.05f && c.platitude > 0.004f && c.graves < 0.32f)
        return Tag::snare;
    // Tom : tonal, grave ou medium. Une tranche courte coupe sa queue : des graves dominants suffisent alors.
    if (! bruit && c.centroide < 1500.0f && (c.decay > 0.12f || c.graves > 0.6f))
        return Tag::tom;
    if (bruit && c.decay > 0.12f)
        return Tag::snare;
    return Tag::perc;
}

Empreinte empreinte (const float* x, int n, double sr)
{
    Empreinte e;
    e.duree = static_cast<float> (n / sr);
    const int h = std::max (1, static_cast<int> (0.005 * sr));
    for (int k = 0; k < 40; ++k)
    {
        double s = 0.0;
        for (int i = k * h; i < std::min (n, (k + 1) * h); ++i)
            s += static_cast<double> (x[i]) * x[i];
        e.enveloppe[k] = 10.0f * std::log10 (static_cast<float> (s / h) + 1.0e-10f);
    }
    // Spectre de l'attaque (premieres 2048 valeurs, fenetre de Hann), Goertzel sur des frequences espacees en log.
    const int m = std::min (n, 2048);
    for (int b = 0; b < 24; ++b)
    {
        const double f = 40.0 * std::pow (400.0, b / 23.0);
        if (f >= sr * 0.5)
        {
            e.spectre[b] = -100.0f;
            continue;
        }
        const double w = 2.0 * 3.141592653589793 * f / sr, co = 2.0 * std::cos (w);
        double s1 = 0.0, s2 = 0.0;
        for (int i = 0; i < m; ++i)
        {
            const double fen = 0.5 - 0.5 * std::cos (2.0 * 3.141592653589793 * i / std::max (1, m - 1));
            const double s0 = x[i] * fen + co * s1 - s2;
            s2 = s1;
            s1 = s0;
        }
        const double p = s1 * s1 + s2 * s2 - co * s1 * s2;
        e.spectre[b] = 10.0f * std::log10 (static_cast<float> (p) + 1.0e-10f);
    }
    return e;
}

namespace
{
float correlation (const float* a, const float* b, int n) noexcept
{
    double ma = 0.0, mb = 0.0;
    for (int i = 0; i < n; ++i)
    {
        ma += a[i];
        mb += b[i];
    }
    ma /= n;
    mb /= n;
    double sab = 0.0, saa = 0.0, sbb = 0.0;
    for (int i = 0; i < n; ++i)
    {
        sab += (a[i] - ma) * (b[i] - mb);
        saa += (a[i] - ma) * (a[i] - ma);
        sbb += (b[i] - mb) * (b[i] - mb);
    }
    if (saa < 1.0e-9 || sbb < 1.0e-9)
        return saa < 1.0e-9 && sbb < 1.0e-9 ? 1.0f : 0.0f;
    return static_cast<float> (sab / std::sqrt (saa * sbb));
}
} // namespace

float ressemblance (const Empreinte& a, const Empreinte& b) noexcept
{
    const float d = std::min (a.duree, b.duree) / std::max (1.0e-4f, std::max (a.duree, b.duree));
    if (d < 0.8f)
        return 0.0f;
    // Niveau global compris : deux coups identiques a des forces tres differentes restent deux sons.
    float ea = -200.0f, eb = -200.0f;
    for (int k = 0; k < 40; ++k)
    {
        ea = std::max (ea, a.enveloppe[k]);
        eb = std::max (eb, b.enveloppe[k]);
    }
    if (std::abs (ea - eb) > 6.0f)
        return 0.0f;
    return std::max (0.0f, std::min (correlation (a.enveloppe, b.enveloppe, 40), correlation (a.spectre, b.spectre, 24)));
}
} // namespace pf
