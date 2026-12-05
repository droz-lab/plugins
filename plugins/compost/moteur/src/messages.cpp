// Messages MIDI de controle : courbes par role et ducking sur la grosse caisse (etape AK ; compost/messages.h).
#include "compost/messages.h"

#include <algorithm>
#include <cmath>

namespace compost
{
namespace
{
constexpr double pi = 3.14159265358979323846;

// La date ramenee dans [0, cycle).
double dansLeCycle (const ContexteMessages& c, double date) noexcept
{
    if (! (c.cycle > 1.0e-9) || ! std::isfinite (date))
        return 0.0;
    double x = std::fmod (date, c.cycle);
    if (x < 0.0)
        x += c.cycle;
    return x >= c.cycle ? 0.0 : x;
}

double tensionDe (const ContexteMessages& c, int k) noexcept
{
    if (c.tension == nullptr || c.cases <= 0)
        return 0.5;
    k = ((k % c.cases) + c.cases) % c.cases;
    const double t = c.tension[k];
    return std::isfinite (t) ? std::clamp (t, 0.0, 1.0) : 0.5;
}

// Demi-cosinus de 0 a 1 quand x va de 0 a 1 : depart et arrivee sans angle.
double doux (double x) noexcept
{
    return 0.5 - 0.5 * std::cos (pi * std::clamp (x, 0.0, 1.0));
}
} // namespace

const char* nomCourbe (Courbe c)
{
    switch (c)
    {
        case Courbe::tension: return "tension";
        case Courbe::arche: return "arche";
        case Courbe::montee: return "montee";
        case Courbe::vague: return "vague";
        case Courbe::aucune: break;
    }
    return "aucune";
}

bool lireCourbe (const std::string& t, Courbe& c)
{
    for (int i = 0; i < nbCourbes; ++i)
        if (t == nomCourbe (static_cast<Courbe> (i)))
        {
            c = static_cast<Courbe> (i);
            return true;
        }
    return false;
}

bool numeroPermis (int numero)
{
    // 0 (choix de banque), 32 a 63 (octets de poids faible des controleurs 0 a 31) et 120 a 127 (messages de mode du
    // canal : tout couper, mono, poly...) ne sont pas des courbes.
    return numero >= 1 && numero <= 119 && ! (numero >= 32 && numero <= 63);
}

double niveauCourbe (Courbe courbe, const ContexteMessages& c, double date) noexcept
{
    const double x = dansLeCycle (c, date);
    switch (courbe)
    {
        case Courbe::tension:
        {
            if (! (c.noiresParCase > 1.0e-9) || c.cases <= 0)
                return 0.5;
            const double position = x / c.noiresParCase;
            const int k = std::clamp (static_cast<int> (std::floor (position + 1.0e-9)), 0, c.cases - 1);
            const double f = std::clamp (position - k, 0.0, 1.0);
            // Rampe d'une case a la suivante (la derniere rejoint la premiere : le cycle boucle).
            return tensionDe (c, k) + (tensionDe (c, k + 1) - tensionDe (c, k)) * f;
        }
        case Courbe::arche:
        {
            const int parPhrase = c.casesParPhrase > 0 ? c.casesParPhrase : std::max (1, c.cases);
            const double phrase = parPhrase * c.noiresParCase;
            if (! (phrase > 1.0e-9))
                return 0.0;
            double p = std::fmod (x, phrase) / phrase;
            p = std::clamp (p, 0.0, 1.0);
            constexpr double sommet = 2.0 / 3.0; // sommet aux deux tiers, comme l'arche de la melodie (etape AC)
            return p <= sommet ? doux (p / sommet) : doux ((1.0 - p) / (1.0 - sommet));
        }
        case Courbe::montee:
            return c.cycle > 1.0e-9 ? std::clamp (x / c.cycle, 0.0, 1.0) : 0.0;
        case Courbe::vague:
        {
            if (! (c.mesure > 1.0e-9))
                return 0.0;
            const double q = std::fmod (x, c.mesure) / c.mesure;
            return 0.5 - 0.5 * std::cos (2.0 * pi * q);
        }
        case Courbe::aucune: break;
    }
    return 1.0;
}

double gainDucking (const ContexteMessages& c, double date, double profondeur) noexcept
{
    profondeur = std::isfinite (profondeur) ? std::clamp (profondeur, 0.0, 1.0) : 0.0;
    if (profondeur <= 0.0 || c.kicks == nullptr || c.nbKicks <= 0 || ! (c.cycle > 1.0e-9))
        return 1.0;
    const double x = dansLeCycle (c, date);
    // Le dernier kick a la date ou avant (sinon le dernier du tour d'avant) et le suivant (sinon le premier du tour
    // suivant). Recherche dichotomique : les kicks sont croissants.
    const double* debut = c.kicks;
    const double* fin = c.kicks + c.nbKicks;
    const double* suivant = std::upper_bound (debut, fin, x + 1.0e-9);
    double dernier = 0.0, prochain = 0.0;
    if (suivant == debut)
        dernier = *(fin - 1) - c.cycle;
    else
        dernier = *(suivant - 1);
    prochain = suivant == fin ? *debut + c.cycle : *suivant;
    // Etape AL : une date de la grille qui tombe sur le kick a l'arrondi pres (grille d'un 28e ou 48e de noire en 7/8,
    // 6/8) compte comme le kick.
    const double t = x - dernier > -1.0e-9 ? std::max (0.0, x - dernier) : x - dernier;
    const double l = std::min (retourDucking, std::max (prochain - dernier, pasMessages));
    if (t < 0.0 || t >= l)
        return 1.0;
    const double g = (1.0 - t / l) * (1.0 - t / l);
    return 1.0 - profondeur * g;
}

int valeurMessage (const ReglagesMessages& r, const ContexteMessages& c, double date) noexcept
{
    const double v = 127.0 * niveauCourbe (r.courbe, c, date) * gainDucking (c, date, r.ducking);
    return std::clamp (static_cast<int> (std::lround (std::isfinite (v) ? v : 127.0)), 0, 127);
}

double prochaineDateMessage (const ContexteMessages& c, double date, bool kicks) noexcept
{
    const double pas = c.pas > 0.0 ? c.pas : pasMessages;
    double prochaine = std::ceil (date / pas - 1.0e-6) * pas;
    if (kicks && c.kicks != nullptr && c.nbKicks > 0 && c.cycle > 1.0e-9)
    {
        const double tour = std::floor (date / c.cycle);
        const double x = date - tour * c.cycle;
        const double* fin = c.kicks + c.nbKicks;
        const double* k = std::lower_bound (c.kicks, fin, x - 1.0e-9);
        const double d = k != fin ? tour * c.cycle + *k : (tour + 1.0) * c.cycle + c.kicks[0];
        prochaine = std::min (prochaine, d);
    }
    return prochaine;
}

std::vector<MessageCC> messagesDuCycle (const ReglagesMessages& r, const ContexteMessages& c)
{
    std::vector<MessageCC> m;
    if (! r.actif() || ! (c.cycle > 1.0e-9))
        return m;
    const bool kicks = r.ducking > 0.0;
    for (double d = 0.0; d < c.cycle - 1.0e-9; d = prochaineDateMessage (c, d + 1.0e-6, kicks))
    {
        const int v = valeurMessage (r, c, d);
        if (m.empty() || m.back().valeur != v)
            m.push_back ({ d, v });
    }
    return m;
}

std::vector<double> datesDesKicks (const LigneRole& batterie, double cycle)
{
    std::vector<double> k;
    for (const auto& n : batterie.notes)
        if ((n.hauteur == 35 || n.hauteur == 36) && std::isfinite (n.debut))
        {
            double d = n.debut;
            if (cycle > 1.0e-9)
            {
                d = std::fmod (d, cycle);
                if (d < 0.0)
                    d += cycle;
                if (d >= cycle)
                    d = 0.0;
            }
            k.push_back (d);
        }
    std::sort (k.begin(), k.end());
    std::vector<double> u;
    for (const double d : k)
        if (u.empty() || d - u.back() >= pasMessages - 1.0e-9)
            u.push_back (d);
    return u;
}
} // namespace compost
