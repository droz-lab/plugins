#include "compost/groove.h"

#include "compost/ternaire.h"

#include <algorithm>
#include <array>
#include <cmath>

// Grooves et grille rythmique commune (etape AH). Voir compost/groove.h.
namespace compost
{
namespace
{
constexpr double epsilon = 1.0e-6;

// Swing MPC (Linn) : sur chaque croche, la seconde double croche passe de la moitie a "part" de la croche (0,5 noire).
GabaritGroove swingMpc (double part)
{
    GabaritGroove g;
    for (int p = 0; p < 16; ++p)
    {
        g.decalage[p] = (p % 2 == 1) ? 0.5 * part - 0.25 : 0.0;
        g.force[p] = 1.0;
    }
    return g;
}

// Les temps 2 et 4 decales (en noires). SUPPOSE : 0,03 noire en arriere (15 ms a 120 BPM), 0,02 en avant.
GabaritGroove decalerBackbeat (double noires)
{
    GabaritGroove g;
    for (int p = 0; p < 16; ++p)
        g.force[p] = 1.0;
    g.decalage[4] = g.decalage[12] = noires;
    return g;
}

// Hierarchie metrique d'une mesure de 4 temps : le 1, le 3, les temps 2 et 4, les contretemps de croche, les doubles.
// Facteurs SUPPOSE (moyenne proche de 0,9 : la piste ne gagne pas en force).
GabaritGroove accentsMetriques()
{
    GabaritGroove g;
    for (int p = 0; p < 16; ++p)
        g.force[p] = p == 0 ? 1.10 : p == 8 ? 1.05 : p % 4 == 0 ? 1.0 : p % 2 == 0 ? 0.9 : 0.8;
    return g;
}

const std::array<GabaritGroove, nbGrooves>& gabarits()
{
    static const std::array<GabaritGroove, nbGrooves> g = [] {
        std::array<GabaritGroove, nbGrooves> a {};
        for (auto& x : a)
            for (auto& f : x.force)
                f = 1.0;
        a[1] = swingMpc (0.54);
        a[2] = swingMpc (0.58);
        a[3] = swingMpc (0.62);
        a[4] = swingMpc (2.0 / 3.0); // "66 % = triolet parfait" (Linn)
        a[5] = swingMpc (0.71);
        a[6] = decalerBackbeat (0.03);
        a[7] = decalerBackbeat (-0.02);
        a[8] = accentsMetriques();
        return a;
    }();
    return g;
}

const char* const noms[nbGrooves] = { "aucun", "mpc-54", "mpc-58", "mpc-62", "mpc-66", "mpc-71", "en-arriere", "en-avant", "accents" };

bool proche (double a, double b)
{
    return std::abs (a - b) < 1.0e-4;
}

bool dans (const std::vector<double>& liste, double x)
{
    const auto it = std::lower_bound (liste.begin(), liste.end(), x - 1.0e-4);
    return it != liste.end() && proche (*it, x);
}

bool estCaisse (int note)
{
    return note == 38 || note == 40 || note == 39;
}

void trierUniques (std::vector<double>& v)
{
    std::sort (v.begin(), v.end());
    v.erase (std::unique (v.begin(), v.end(), proche), v.end());
}
} // namespace

const GabaritGroove& gabarit (Groove g)
{
    return gabarits()[static_cast<size_t> (std::clamp (static_cast<int> (g), 0, nbGrooves - 1))];
}

bool grooveDeMesure (Groove g)
{
    return g == Groove::enArriere || g == Groove::enAvant || g == Groove::accents;
}

Groove grooveSelonMesure (Groove g, double temps)
{
    return grooveDeMesure (g) && std::abs (temps - 4.0) > 1.0e-6 ? Groove::aucun : g;
}

const char* nomGroove (Groove g)
{
    return noms[std::clamp (static_cast<int> (g), 0, nbGrooves - 1)];
}

bool lireGroove (const std::string& texte, Groove& g)
{
    for (int i = 0; i < nbGrooves; ++i)
        if (texte == noms[i])
        {
            g = static_cast<Groove> (i);
            return true;
        }
    return false;
}

const char* nomAccentsMelodie (AccentsMelodie a)
{
    switch (a)
    {
        case AccentsMelodie::libre: return "libre";
        case AccentsMelodie::batterie: return "batterie";
        case AccentsMelodie::accords: return "accords";
    }
    return "";
}

int pasDuGroove (double noires, double tolerance)
{
    if (! std::isfinite (noires) || ! surGrilleDoubles (noires, tolerance))
        return -1;
    const long q = std::lround (noires * 4.0);
    return static_cast<int> (((q % 16) + 16) % 16);
}

double placerGroove (double noires, Groove g, double tolerance)
{
    const int p = g == Groove::aucun ? -1 : pasDuGroove (noires, tolerance);
    return p < 0 ? noires : noires + gabarit (g).decalage[p];
}

double forceGroove (double noires, Groove g, double tolerance)
{
    const int p = g == Groove::aucun ? -1 : pasDuGroove (noires, tolerance);
    return p < 0 ? 1.0 : gabarit (g).force[p];
}

void grooverForces (std::vector<NoteRythmee>& notes, Groove g)
{
    if (g == Groove::aucun)
        return;
    for (auto& n : notes)
        n.force = std::clamp (static_cast<int> (std::lround (n.force * forceGroove (n.debut, g))), 1, 127);
}

void grooverDates (std::vector<NoteRythmee>& notes, Groove g)
{
    if (g == Groove::aucun)
        return;
    for (auto& n : notes)
    {
        if (pasDuGroove (n.debut) < 0)
        {
            // Attaque hors grille (triolets, ternaire) : elle ne bouge pas, mais une fin sur la grille suit l'attaque
            // suivante (jamais de chevauchement avec elle).
            if (pasDuGroove (n.fin) >= 0)
                n.fin = std::max (n.debut + epsilon, placerGroove (n.fin, g));
            continue;
        }
        const double d = placerGroove (n.debut, g);
        double f = placerGroove (n.fin, g);
        if (f <= d + epsilon)
            f = d + std::max (epsilon, (n.fin - n.debut) * 0.5);
        n.debut = std::max (0.0, d);
        n.fin = f;
    }
}

std::vector<double> accentsBatterie (const LigneRole& b)
{
    std::vector<double> v;
    for (const auto& n : b.notes)
        if ((n.hauteur == 35 || n.hauteur == 36 || n.hauteur == 37 || estCaisse (n.hauteur)) && n.force > forceFantome)
            v.push_back (n.debut);
    trierUniques (v);
    return v;
}

std::vector<double> caisseClaire (const LigneRole& b)
{
    std::vector<double> v;
    for (const auto& n : b.notes)
        if (estCaisse (n.hauteur) && n.force > forceFantome)
            v.push_back (n.debut);
    trierUniques (v);
    return v;
}

bool backbeat (const LigneRole& b)
{
    const auto c = caisseClaire (b);
    return dans (c, 1.0) && dans (c, 3.0);
}

MotifCompile motifDesAccents (const LigneRole& b, double noiresMesure)
{
    MotifCompile m;
    if (! (noiresMesure > 0.0))
        return m;
    const auto tous = accentsBatterie (b);
    const auto caisse = caisseClaire (b);
    std::vector<double> dates;
    for (double d : tous)
        if (d < noiresMesure - epsilon)
            dates.push_back (d);
    m.noires = noiresMesure;
    for (size_t i = 0; i < dates.size(); ++i)
    {
        const double fin = i + 1 < dates.size() ? dates[i + 1] : noiresMesure;
        Frappe f;
        f.debut = dates[i] / noiresMesure;
        f.fin = fin / noiresMesure;
        f.voix = voixToutes;
        f.force = proche (dates[i], 0.0) || dans (caisse, dates[i]) ? forceAccent : forceAttaque;
        m.frappes.push_back (f);
    }
    return m;
}

std::vector<double> attaquesAccords (const MotifCompile& m, int cases, double noiresCase)
{
    std::vector<double> v;
    if (cases <= 0 || ! (noiresCase > 0.0))
        return v;
    for (int k = 0; k < cases; ++k)
    {
        const double debut = k * noiresCase;
        if (m.frappes.empty() || ! (m.noires > 1.0e-3))
        {
            // Plaque, ou motif qui dure l'accord : ses frappes sur la case.
            if (m.frappes.empty())
                v.push_back (debut);
            for (const auto& f : m.frappes)
                v.push_back (debut + f.debut * noiresCase);
            continue;
        }
        for (double tour = 0.0; tour < noiresCase - epsilon; tour += m.noires)
            for (const auto& f : m.frappes)
            {
                const double d = tour + f.debut * m.noires;
                if (d < noiresCase - epsilon)
                    v.push_back (debut + d);
            }
    }
    trierUniques (v);
    return v;
}

int calerMelodie (LigneRole& l, const std::vector<double>& grilleLue, const std::vector<double>& eviteesLues, double noiresCase,
                  double noiresPhrase)
{
    if (l.notes.empty() || ! (noiresCase > 0.0))
        return 0;
    auto grille = grilleLue;
    auto evitees = eviteesLues;
    trierUniques (grille);
    trierUniques (evitees);
    auto& n = l.notes;
    // L'ordre des attaques (la ligne de la melodie est triee ; on garde le rang des raisons).
    std::vector<size_t> ordre (n.size());
    for (size_t i = 0; i < n.size(); ++i)
        ordre[i] = i;
    std::stable_sort (ordre.begin(), ordre.end(), [&n] (size_t a, size_t b) { return n[a].debut < n[b].debut; });
    constexpr double fenetre = 0.25 + 1.0e-6; // une double croche
    constexpr double ecart = 0.125;           // jamais plus pres d'une autre attaque qu'une triple croche
    int deplacees = 0;
    for (size_t r = 0; r < ordre.size(); ++r)
    {
        auto& x = n[ordre[r]];
        const double t = x.debut;
        const double precedente = r > 0 ? n[ordre[r - 1]].debut : -1.0e9;
        const double suivante = r + 1 < ordre.size() ? n[ordre[r + 1]].debut : 1.0e9;
        const double caseDebut = std::floor (t / noiresCase + epsilon) * noiresCase;
        const double caseFin = caseDebut + noiresCase;
        // Derniere note d'une phrase : les couches se rejoignent (Biamonte p. 193), elle peut doubler la caisse claire.
        const bool finDePhrase = noiresPhrase > 0.0
                                 && (r + 1 == ordre.size()
                                     || std::floor (suivante / noiresPhrase + epsilon) > std::floor (t / noiresPhrase + epsilon));
        const auto permise = [&] (double d) {
            return d >= caseDebut - epsilon && d < caseFin - epsilon && d > precedente + ecart - epsilon
                   && d < suivante - ecart + epsilon && (finDePhrase || ! dans (evitees, d));
        };
        const bool doubleCaisse = ! finDePhrase && dans (evitees, t);
        if (dans (grille, t) && ! doubleCaisse)
            continue;
        double cible = t;
        double meilleur = 1.0e9;
        const auto it = std::lower_bound (grille.begin(), grille.end(), t - fenetre);
        for (auto g = it; g != grille.end() && *g <= t + fenetre; ++g)
            if (permise (*g) && std::abs (*g - t) < meilleur - epsilon) // a egalite, la plus tot
            {
                meilleur = std::abs (*g - t);
                cible = *g;
            }
        if (doubleCaisse && meilleur > 1.0e8)
            for (double d : { t - 0.5, t + 0.5 }) // le contretemps de croche voisin, avant d'abord
                if (permise (d))
                {
                    cible = d;
                    break;
                }
        if (proche (cible, t))
            continue;
        // La note qui precede suit : legato ou glide (fin a l'attaque, ou au-dela) gardent leur rapport.
        if (r > 0)
        {
            auto& p = n[ordre[r - 1]];
            if (p.fin >= t - 1.0e-4)
                p.fin = std::max (p.debut + epsilon, p.fin + (cible - t));
            else if (p.fin > cible)
                p.fin = std::max (p.debut + epsilon, cible); // un silence plus court que le recul : elle s'arrete a temps
        }
        x.debut = cible;
        if (x.fin <= cible + epsilon)
            x.fin = std::min (cible + 0.25, std::max (suivante, cible + epsilon));
        ++deplacees;
    }
    return deplacees;
}
}
