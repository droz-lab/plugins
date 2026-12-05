#include "compost/ternaire.h"

#include <algorithm>
#include <cmath>

// Ternaire et swing (etape AG ; regle rythme-ternaire). Voir compost/ternaire.h.
namespace compost
{
namespace
{
constexpr double epsilon = 1.0e-6;
}

bool surGrilleDoubles (double noires)
{
    const double q = noires * 4.0;
    return std::abs (q - std::round (q)) < 4.0 * epsilon;
}

double placerTernaire (double noires, double swing)
{
    const double s = std::clamp (swing, 0.0, 1.0);
    if (s <= 0.0 || ! std::isfinite (noires))
        return noires;
    const double temps = std::floor (noires + epsilon);
    double f = noires - temps;
    if (f < 0.0)
        f = 0.0;
    const double p = 0.5 + s / 6.0; // la seconde croche : 1/2 (droit) a 2/3 (ternaire)
    const double g = f <= 0.5 ? f * 2.0 * p : p + (f - 0.5) * 2.0 * (1.0 - p);
    return temps + g;
}

void ternariser (std::vector<NoteRythmee>& notes, double swing)
{
    if (! (swing > 0.0))
        return;
    for (auto& n : notes)
    {
        if (! surGrilleDoubles (n.debut))
            continue;
        const double d = placerTernaire (n.debut, swing);
        double f = placerTernaire (n.fin, swing);
        if (f <= d + epsilon)
            f = d + std::max (epsilon, (n.fin - n.debut) * 0.5);
        n.debut = d;
        n.fin = f;
    }
    // Pas de tri ici : l'ordre suit celui des notes (placerTernaire ne fait que retarder), et une ligne garde ses raisons
    // au meme rang. Qui a besoin de l'ordre des attaques trie lui-meme (l'export trie ses evenements).
}
}
