#include "compost/bend.h"

#include <cmath>

namespace compost
{
int valeurBend (double demiTons, int etendue) noexcept
{
    if (etendue < 1 || ! std::isfinite (demiTons))
        return centreBend;
    const double v = static_cast<double> (centreBend) + demiTons / static_cast<double> (etendue) * static_cast<double> (centreBend);
    return static_cast<int> (std::clamp (std::lround (v), 0L, static_cast<long> (maxBend)));
}

namespace
{
// La date ramenee dans le cycle, et le tour.
double dansLeCycle (const ContexteBend& c, double date, double& tour) noexcept
{
    tour = 0.0;
    if (! (c.cycle > 1.0e-9) || ! std::isfinite (date))
        return date;
    tour = std::floor (date / c.cycle + 1.0e-12);
    double local = date - tour * c.cycle;
    if (local < 0.0)
        local = 0.0;
    if (local >= c.cycle)
    {
        local -= c.cycle;
        tour += 1.0;
    }
    return local;
}

// La derniere glissade qui commence a "local" ou avant (-1 : aucune).
int derniereAvant (const ContexteBend& c, double local) noexcept
{
    int lo = 0, hi = c.nb; // premiere glissade qui commence apres local
    while (lo < hi)
    {
        const int m = (lo + hi) / 2;
        if (c.glissades[m].debut <= local + 1.0e-9)
            lo = m + 1;
        else
            hi = m;
    }
    return lo - 1;
}

double ecartAuPoint (const Glissade& g, int k) noexcept
{
    const double t = static_cast<double> (k) * pasBend;
    if (t >= g.duree - 1.0e-12)
        return 0.0;
    return g.ecart * (1.0 - t / g.duree);
}
}

int valeurBendA (const ContexteBend& c, double date) noexcept
{
    if (c.glissades == nullptr || c.nb <= 0)
        return centreBend;
    double tour = 0.0;
    const double local = dansLeCycle (c, date, tour);
    const int i = derniereAvant (c, local);
    if (i < 0)
        return centreBend;
    const auto& g = c.glissades[i];
    if (local >= g.debut + g.duree - 1.0e-9)
        return centreBend;
    const int k = static_cast<int> (std::floor ((local - g.debut) / pasBend + 1.0e-9));
    // L'ecart borne a l'etendue du moment avant la rampe (un plugin garde l'ecart entier : l'etendue changee en route vaut
    // tout de suite, et la glissade descend en ligne droite depuis l'etendue, comme a l'export).
    auto b = g;
    const double e = static_cast<double> (std::max (1, c.etendue));
    b.ecart = std::clamp (g.ecart, -e, e);
    return valeurBend (ecartAuPoint (b, std::max (0, k)), c.etendue);
}

bool prochaineDateBend (const ContexteBend& c, double date, double& prochaine) noexcept
{
    if (c.glissades == nullptr || c.nb <= 0 || ! std::isfinite (date))
        return false;
    double tour = 0.0;
    const double local = dansLeCycle (c, date, tour);
    const double base = c.cycle > 1.0e-9 ? tour * c.cycle : 0.0;
    // La premiere glissade dont la fin n'est pas passee.
    int lo = 0, hi = c.nb;
    while (lo < hi)
    {
        const int m = (lo + hi) / 2;
        if (c.glissades[m].debut + c.glissades[m].duree < local - 1.0e-9)
            lo = m + 1;
        else
            hi = m;
    }
    if (lo < c.nb)
    {
        const auto& g = c.glissades[lo];
        double p = g.debut;
        if (local > g.debut + 1.0e-9)
        {
            const double k = std::ceil ((local - g.debut) / pasBend - 1.0e-9);
            p = std::min (g.debut + k * pasBend, g.debut + g.duree);
        }
        prochaine = base + p;
        return true;
    }
    if (! (c.cycle > 1.0e-9))
        return false;
    prochaine = base + c.cycle + c.glissades[0].debut;
    return true;
}

std::vector<MessageBend> messagesBend (const ContexteBend& c)
{
    std::vector<MessageBend> m;
    if (c.glissades == nullptr || c.nb <= 0)
        return m;
    int avant = centreBend;
    for (int i = 0; i < c.nb; ++i)
    {
        const auto& g = c.glissades[i];
        auto b = g;
        const double e = static_cast<double> (std::max (1, c.etendue));
        b.ecart = std::clamp (g.ecart, -e, e);
        for (int k = 0; static_cast<double> (k) * pasBend < g.duree - 1.0e-12; ++k)
        {
            const int v = valeurBend (ecartAuPoint (b, k), c.etendue);
            if (v != avant)
                m.push_back ({ g.debut + static_cast<double> (k) * pasBend, v });
            avant = v;
        }
        if (avant != centreBend)
            m.push_back ({ g.debut + g.duree, centreBend });
        avant = centreBend;
    }
    return m;
}

std::vector<Glissade> glissadesDeLigne (const std::vector<NoteRythmee>& notes, const ReglagesBend& r)
{
    std::vector<Glissade> g (notes.size());
    const int n = calculerGlissades (static_cast<int> (notes.size()),
                                     [&notes] (int i, double& d, double& f, int& h) {
                                         const auto& x = notes[static_cast<size_t> (i)];
                                         d = x.debut;
                                         f = x.fin;
                                         h = x.hauteur;
                                     },
                                     r, g.data(), static_cast<int> (g.size()));
    g.resize (static_cast<size_t> (std::max (0, n)));
    return g;
}

void octetsRpnEtendue (int canal, int etendue, unsigned char (&o)[18]) noexcept
{
    const auto cc = static_cast<unsigned char> (0xB0 | (std::clamp (canal, 0, 15)));
    const unsigned char valeurs[6][2] = { { 101, 0 }, { 100, 0 }, { 6, static_cast<unsigned char> (std::clamp (etendue, 0, 127)) },
                                          { 38, 0 }, { 101, 127 }, { 100, 127 } };
    for (int i = 0; i < 6; ++i)
    {
        o[3 * i] = cc;
        o[3 * i + 1] = valeurs[i][0];
        o[3 * i + 2] = valeurs[i][1];
    }
}
}
