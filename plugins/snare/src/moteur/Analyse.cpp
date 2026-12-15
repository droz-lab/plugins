#include "Analyse.h"

namespace snare
{
int detecterTransitoire (const float* x, int n, double sr) noexcept
{
    if (n <= 0)
        return 0;
    float crete = 0.0f;
    for (int i = 0; i < n; ++i)
        crete = std::max (crete, std::abs (x[i]));
    if (crete <= 1.0e-6f)
        return 0;
    int i = 0;
    while (i < n && std::abs (x[i]) < 0.1f * crete)
        ++i;
    // recule tant que le signal n'est pas redevenu calme
    const int limite = std::max (0, i - static_cast<int> (0.005 * sr));
    int j = i;
    while (j > limite && std::abs (x[j - 1]) > 0.01f * crete)
        --j;
    return std::max (0, j);
}

void analyserEchantillon (Echantillon& e)
{
    const int n = e.taille();
    std::vector<float> mono (static_cast<size_t> (n));
    for (int i = 0; i < n; ++i)
        mono[static_cast<size_t> (i)] = e.stereo() ? 0.5f * (e.g[static_cast<size_t> (i)] + e.d[static_cast<size_t> (i)]) : e.g[static_cast<size_t> (i)];
    e.transitoire = detecterTransitoire (mono.data(), n, e.sr);
    const int fin = std::min (n, e.transitoire + static_cast<int> (0.15 * e.sr));
    double s = 0.0;
    for (int i = e.transitoire; i < fin; ++i)
        s += static_cast<double> (mono[static_cast<size_t> (i)]) * mono[static_cast<size_t> (i)];
    const int len = std::max (1, fin - e.transitoire);
    e.niveauDb = gainVersDb (static_cast<float> (std::sqrt (s / len)));
}

namespace
{
/** Rendu mono d'un layer seul, passe-bas a frequence fc (deux poles simples). */
std::vector<float> rendreGrave (const Params& p, const Modele& m, double sr, int k, int n, float fc)
{
    std::vector<float> L (static_cast<size_t> (n)), R (L.size());
    OptionsRendu o;
    o.seulLayer = k;
    Moteur::rendreCoup (p, m, sr, n, L.data(), R.data(), o);
    const float a = std::exp (-6.2831853f * fc / static_cast<float> (sr));
    float z1 = 0.0f, z2 = 0.0f;
    for (size_t i = 0; i < L.size(); ++i)
    {
        const float x = 0.5f * (L[i] + R[i]);
        z1 = x + (z1 - x) * a;
        z2 = z1 + (z2 - z1) * a;
        L[i] = z2;
    }
    return L;
}

bool sonne (const Params& p, const Modele& m, int k)
{
    const auto& l = p.l[k];
    return l.on && ! l.mute && (k == idxSynth || m.l[k].ech != nullptr);
}
} // namespace

int referenceGrave (const Params& p, const Modele& m, double sr)
{
    const int n = static_cast<int> (0.3 * sr);
    int best = -1;
    double eBest = 0.0;
    for (int k = 0; k < nbLayers; ++k)
    {
        if (! sonne (p, m, k))
            continue;
        const auto x = rendreGrave (p, m, sr, k, n, 200.0f);
        double e = 0.0;
        for (float v : x)
            e += static_cast<double> (v) * v;
        if (e > eBest)
        {
            eBest = e;
            best = k;
        }
    }
    return best;
}

std::vector<ResultatAlignement> alignerPhases (const Params& p, Modele& m, double sr, int seul, int reference, float maxMs, float seuilDb)
{
    std::vector<ResultatAlignement> res;
    if (reference < 0 || ! sonne (p, m, reference))
        reference = referenceGrave (p, m, sr);
    if (reference < 0)
        return res;

    const int n = static_cast<int> (0.3 * sr);
    const int maxLag = std::max (1, static_cast<int> (maxMs * 0.001 * sr));
    const auto ref = rendreGrave (p, m, sr, reference, n, 1000.0f);
    double eRef = 0.0;
    for (float v : ref)
        eRef += static_cast<double> (v) * v;

    for (int k = 0; k < nbLayers; ++k)
    {
        if (k == reference || ! sonne (p, m, k) || (seul >= 0 && k != seul))
            continue;
        ResultatAlignement r;
        r.layer = k;
        const auto x = rendreGrave (p, m, sr, k, n, 1000.0f);
        double eX = 0.0;
        for (float v : x)
            eX += static_cast<double> (v) * v;
        if (eX < 1.0e-12)
        {
            res.push_back (r);
            continue;
        }
        auto correlation = [&] (int lag) {
            double c = 0.0;
            for (int i = std::max (0, lag); i < n && i - lag < n; ++i)
                c += static_cast<double> (ref[static_cast<size_t> (i)]) * x[static_cast<size_t> (i - lag)];
            return c;
        };
        const double c0 = correlation (0);
        double cBest = c0;
        int lagBest = 0;
        for (int lag = -maxLag; lag <= maxLag; ++lag)
        {
            const double c = correlation (lag);
            if (std::abs (c) > std::abs (cBest))
            {
                cBest = c;
                lagBest = lag;
            }
        }
        const double avant = eRef + eX + 2.0 * c0;
        const double apres = eRef + eX + 2.0 * std::abs (cBest);
        r.gainDb = static_cast<float> (10.0 * std::log10 (std::max (apres, 1.0e-12) / std::max (avant, 1.0e-12)));
        r.decalageMs = static_cast<float> (lagBest * 1000.0 / sr);
        r.inverse = cBest < 0.0;
        if (r.gainDb >= seuilDb && (lagBest != 0 || r.inverse))
        {
            r.applique = true;
            m.l[k].alignMs += r.decalageMs;
            if (r.inverse)
                m.l[k].alignInverse = ! m.l[k].alignInverse;
        }
        res.push_back (r);
    }
    return res;
}
} // namespace snare
