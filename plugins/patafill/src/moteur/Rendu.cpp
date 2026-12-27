#include "Rendu.h"

#include "Lecteur.h"

#include <memory>

namespace pf
{
juce::AudioBuffer<float> rendreFill (const Fill& fill, const DonneesPool& pool, const ReglagesMaster& reglages, const OptionsRendu& o)
{
    juce::ScopedNoDenormals pasDeDenormaux;
    constexpr int bloc = 512;
    auto lecteur = std::make_unique<Lecteur>();
    auto master = std::make_unique<Master>();
    lecteur->prepare (o.sr);
    master->prepare (o.sr, bloc);
    const int latence = master->latence();

    lecteur->definirPitchKit (o.pitchKit);
    lecteur->definirMono (o.mono);
    lecteur->lancer (fill, pool, o.bpm, 1.0f, o.swing, 0);
    const auto longueur = static_cast<int> (lecteur->dureeFill());
    const int maxQueue = static_cast<int> (10.0 * o.sr);
    const int total = longueur + (o.queue ? maxQueue : 0) + latence;

    juce::AudioBuffer<float> tout (2, total + bloc);
    tout.clear();
    int pos = 0, calme = 0, fin = longueur + latence;
    const int calmeMin = static_cast<int> (0.25 * o.sr);
    while (pos < total)
    {
        const int n = std::min (bloc, total - pos);
        float* g = tout.getWritePointer (0, pos);
        float* d = tout.getWritePointer (1, pos);
        lecteur->process (g, d, n, pool);
        master->process (g, d, n, reglages);
        pos += n;
        if (o.queue && pos >= longueur + latence)
        {
            // Queue gardee jusqu'au silence (-90 dBFS pendant 250 ms) ou 10 s.
            float crete = 0.0f;
            for (int i = 0; i < n; ++i)
                crete = std::max ({ crete, std::abs (g[i]), std::abs (d[i]) });
            calme = crete < 3.0e-5f && ! lecteur->joue() ? calme + n : 0;
            fin = pos;
            if (calme >= calmeMin)
                break;
        }
    }

    // On retire la latence du limiteur : le premier coup tombe sur le premier echantillon.
    const int utile = std::max (1, std::min (fin, pos) - latence);
    juce::AudioBuffer<float> out (2, utile);
    for (int c = 0; c < 2; ++c)
        out.copyFrom (c, 0, tout, c, latence, utile);
    if (! o.queue)
    {
        // Coupe pile a la fin du fill, avec un fondu de 3 ms pour ne pas claquer.
        const int f = std::min (utile, static_cast<int> (0.003 * o.sr));
        for (int c = 0; c < 2; ++c)
            out.applyGainRamp (c, utile - f, f, 1.0f, 0.0f);
    }
    return out;
}
} // namespace pf
