#include "KitUsine.h"

#include <droz/filtres.h>
#include <droz/rng.h>

#include <cmath>
#include <cstring>

namespace pf
{
namespace
{
constexpr double deuxPi = 6.283185307179586;

const SonUsine sons[nbSonsUsine] = {
    { "usine_kick", "Kick usine", Tag::kick },
    { "usine_snare", "Snare usine", Tag::snare },
    { "usine_tom_haut", "Tom haut usine", Tag::tom },
    { "usine_tom_bas", "Tom bas usine", Tag::tom },
    { "usine_hat", "Hat usine", Tag::hat },
    { "usine_cymbale", "Cymbale usine", Tag::cymbale },
    { "usine_rim", "Rim usine", Tag::perc },
};

/** Sinus dont la frequence glisse de f0 a f1 (temps `glisse` en s), enveloppe exponentielle. */
void tonal (std::vector<float>& out, double sr, double f0, double f1, double glisse, double decay, float gain)
{
    double phase = 0.0;
    for (size_t i = 0; i < out.size(); ++i)
    {
        const double t = static_cast<double> (i) / sr;
        const double f = f1 + (f0 - f1) * std::exp (-t / glisse);
        phase += deuxPi * f / sr;
        out[i] += gain * static_cast<float> (std::sin (phase) * std::exp (-t / decay));
    }
}

void bruit (std::vector<float>& out, double sr, float hp, float lp, double decay, float gain, std::uint32_t graine)
{
    droz::Rng rng;
    rng.seed (graine);
    droz::FiltreSVF fh, fl;
    fh.regle (sr, hp, 0.7f);
    fl.regle (sr, lp, 0.7f);
    for (size_t i = 0; i < out.size(); ++i)
    {
        const double t = static_cast<double> (i) / sr;
        const float v = fl.passeBas (0, fh.passeHaut (0, rng.bi()));
        out[i] += gain * v * static_cast<float> (std::exp (-t / decay));
    }
}

void normaliser (std::vector<float>& v, float crete)
{
    float m = 0.0f;
    for (float x : v)
        m = std::max (m, std::abs (x));
    if (m > 0.0f)
        for (auto& x : v)
            x *= crete / m;
    // Fondu de fin de 5 ms : pas de clic quand le son s'arrete.
    const size_t f = std::min (v.size(), static_cast<size_t> (240));
    for (size_t i = 0; i < f; ++i)
        v[v.size() - 1 - i] *= static_cast<float> (i) / static_cast<float> (f);
}
} // namespace

const SonUsine& sonUsine (int index) noexcept
{
    return sons[(index % nbSonsUsine + nbSonsUsine) % nbSonsUsine];
}

int indexUsine (const char* id) noexcept
{
    for (int i = 0; i < nbSonsUsine; ++i)
        if (std::strcmp (sons[i].id, id) == 0)
            return i;
    return -1;
}

std::vector<float> synthetiserUsine (int index, double sr)
{
    auto duree = [sr] (double s) { return std::vector<float> (static_cast<size_t> (s * sr), 0.0f); };
    std::vector<float> v;
    switch (index)
    {
        case 0: // grosse caisse : sinus qui chute de 150 a 48 Hz, petit clic
            v = duree (0.6);
            tonal (v, sr, 150.0, 48.0, 0.035, 0.22, 1.0f);
            bruit (v, sr, 1500.0f, 6000.0f, 0.004, 0.25f, 11u);
            break;
        case 1: // caisse claire : peau a 190 Hz + timbre (bruit 1,5 a 9 kHz)
            v = duree (0.4);
            tonal (v, sr, 240.0, 185.0, 0.02, 0.07, 0.6f);
            bruit (v, sr, 1500.0f, 9000.0f, 0.11, 0.9f, 23u);
            break;
        case 2: // tom haut
            v = duree (0.7);
            tonal (v, sr, 260.0, 190.0, 0.05, 0.22, 1.0f);
            bruit (v, sr, 600.0f, 3000.0f, 0.01, 0.12f, 31u);
            break;
        case 3: // tom bas
            v = duree (0.9);
            tonal (v, sr, 160.0, 105.0, 0.06, 0.3, 1.0f);
            bruit (v, sr, 400.0f, 2500.0f, 0.012, 0.12f, 37u);
            break;
        case 4: // charleston ferme : bruit tres aigu, tres court
            v = duree (0.12);
            bruit (v, sr, 7000.0f, 16000.0f, 0.03, 1.0f, 41u);
            break;
        case 5: // cymbale : carres metalliques (rapports de la 808) + bruit aigu, longue
        {
            v = duree (2.0);
            static const double f[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
            std::vector<float> metal (v.size(), 0.0f);
            for (double base : f)
            {
                double ph = 0.0;
                for (size_t i = 0; i < metal.size(); ++i)
                {
                    ph += base * 1.7 / sr;
                    metal[i] += (ph - std::floor (ph)) < 0.5 ? 0.15f : -0.15f;
                }
            }
            droz::FiltreSVF h;
            h.regle (sr, 6000.0f, 0.8f);
            for (size_t i = 0; i < v.size(); ++i)
                v[i] += h.passeHaut (0, metal[i]) * static_cast<float> (std::exp (-static_cast<double> (i) / sr / 0.6));
            bruit (v, sr, 8000.0f, 18000.0f, 0.5, 0.5f, 43u);
            break;
        }
        default: // rim : clic boise a 1,7 kHz
            v = duree (0.15);
            tonal (v, sr, 1750.0, 1650.0, 0.01, 0.025, 1.0f);
            bruit (v, sr, 2000.0f, 8000.0f, 0.006, 0.4f, 53u);
            break;
    }
    normaliser (v, index == 4 ? 0.6f : 0.89f);
    return v;
}
} // namespace pf
