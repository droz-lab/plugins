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

bool surGrilleDoubles (double noires, double tolerance)
{
    const double q = noires * 4.0;
    return std::abs (q - std::round (q)) < 4.0 * tolerance;
}

double finTernaire (double debut, double fin, double debutPlace, double swing, double tolerance)
{
    const double six = fin * 6.0;
    const bool triolet = std::abs (six - std::round (six)) < 6.0 * tolerance;
    double f = surGrilleDoubles (fin, tolerance) || ! triolet ? placerTernaire (fin, swing) : fin;
    if (f <= debutPlace + epsilon)
        f = debutPlace + std::max (epsilon, (fin - debut) * 0.5);
    return f;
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
        n.fin = finTernaire (n.debut, n.fin, d, swing);
        n.debut = d;
    }
    // Pas de tri ici : l'ordre suit celui des notes (placerTernaire ne fait que retarder), et une ligne garde ses raisons
    // au meme rang. Qui a besoin de l'ordre des attaques trie lui-meme (l'export trie ses evenements).
}
}
