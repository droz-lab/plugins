// Porte rythmique (trance gate) avec motifs euclidiens. Migre depuis IDGems (Effects/Gate.h).
// Etat en double : le gain atteint bien 1 (en float il se fige, voir droz/dsp.h Smoother).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "rng.h"

namespace droz
{
/** Valeur pseudo-aleatoire fixe d'un pas, dans [0, 1), pour le motif 4 de `pasActif`. Meme recette qu'IDGems.
    Periode de 16 pas, identique des deux cotes de zero (pre-roll, decompte du DAW). */
inline float hashDuPas (std::int64_t pas) noexcept
{
    const auto m = static_cast<std::uint32_t> (((pas % 16) + 16) % 16);
    return hash01 (m * 2654435761u + 77u);
}

/** Motif actif a ce pas ? 0 = toujours, 1..3 = euclidien 3/8, 5/8, 7/16, 4 = pseudo-aleatoire fixe
    (`hashPas` = `hashDuPas (pas)`, actif au-dessus de 0,4). */
inline bool pasActif (int motif, std::int64_t pas, float hashPas) noexcept
{
    // Le pas est ramene dans [0, n) : en C++ `i % n` est negatif quand `i` l'est, et le motif restait ouvert.
    auto euclide = [] (std::int64_t i, int k, int n) { const auto m = ((i % n) + n) % n; return (m * k) % n < k; };
    switch (motif)
    {
        case 0:  return true;
        case 1:  return euclide (pas, 3, 8);
        case 2:  return euclide (pas, 5, 8);
        case 3:  return euclide (pas, 7, 16);
        default: return hashPas > 0.4f;
    }
}

/** Lissage de la porte : un pole en double, vers la cible 0 ou 1.
    Meme un-pole que `droz::Smoother` (dsp.h) et `UnPole` (filtres.h) : celui-ci est garde a part parce qu'il
    rend directement le gain avec la profondeur. Ne pas en ajouter un quatrieme. */
class EtatPorte
{
public:
    /** `ms` = temps de lissage (environ 63 %). */
    void regle (double sampleRate, float ms) noexcept
    {
        a = std::exp (-1.0 / (std::max (0.5, static_cast<double> (ms)) * 0.001 * sampleRate));
    }

    void reset() noexcept { g = 1.0; }

    /** Avance d'un echantillon vers `cible` (0 ou 1) et renvoie le gain resultant. */
    float suivant (float cible, float profondeur) noexcept
    {
        g = cible + (g - cible) * a;
        return 1.0f - profondeur * static_cast<float> (1.0 - g);
    }

private:
    double g = 1.0, a = 0.0;
};
} // namespace droz
