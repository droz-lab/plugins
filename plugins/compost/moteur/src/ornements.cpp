#include "compost/ornements.h"

#include "compost/hasard.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace compost
{
namespace
{
constexpr double eps = 1.0e-6;

int classe (int h) { return ((h % 12) + 12) % 12; }

bool dansGamme (const std::vector<int>& gamme, int h)
{
    return std::find (gamme.begin(), gamme.end(), classe (h)) != gamme.end();
}

double tirage (const ReglagesOrnements& r, int accord, std::uint32_t pas)
{
    Cle c;
    c.graine = r.graine;
    c.role = roleHarmonie;
    c.mesure = static_cast<std::uint32_t> (accord);
    c.pas = pas;
    c.usage = Usage::accordOrnement;
    return tirer (c).unite();
}

struct Travail
{
    NoteRythmee note;
    bool retiree = false;
};
}

const char* nomOrnement (TypeOrnement t)
{
    switch (t)
    {
        case TypeOrnement::appoggiature: return "appoggiature";
        case TypeOrnement::ajoutee: return "ajoutee";
        case TypeOrnement::anticipation: return "anticipation";
        case TypeOrnement::melange: return "melange";
    }
    return "appoggiature";
}

bool typeOrnementDe (const std::string& nom, TypeOrnement& t)
{
    for (int k = 0; k < nbTypesOrnement; ++k)
        if (nom == nomOrnement (static_cast<TypeOrnement> (k)))
        {
            t = static_cast<TypeOrnement> (k);
            return true;
        }
    return false;
}

int fondamentaleTriade (const std::vector<int>& hauteurs, int& qualite)
{
    std::set<int> cl;
    for (int h : hauteurs)
        cl.insert (classe (h));
    qualite = -1;
    if (cl.size() != 3)
        return -1;
    const auto a = [&] (int x) { return cl.count (classe (x)) > 0; };
    for (int r : cl)
    {
        if (a (r + 4) && a (r + 7))
            qualite = 0;
        else if (a (r + 3) && a (r + 7))
            qualite = 1;
        else if (a (r + 3) && a (r + 6))
            qualite = 2;
        if (qualite >= 0)
            return r;
    }
    return -1;
}

AccordsOrnes orner (const std::vector<NoteRythmee>& notes, const std::vector<AccordRythme>& accords, const std::vector<int>& gamme,
                    const ReglagesOrnements& r)
{
    AccordsOrnes res;
    res.notes = notes;
    res.dessusChange.assign (accords.size(), false);
    int voixMax = 0;
    for (const auto& a : accords)
        voixMax = std::max (voixMax, static_cast<int> (a.hauteurs.size()));
    res.voixAjoutee = voixMax;
    const double q = std::clamp (std::isfinite (r.quantite) ? r.quantite : 0.0, 0.0, 1.0);
    if (! (q > 0.0) || accords.empty() || gamme.empty())
        return res;

    std::vector<Travail> w;
    w.reserve (notes.size() + accords.size() * 4);
    for (const auto& n : notes)
        w.push_back ({ n, false });

    const auto dans = [&] (const AccordRythme& a, double d) { return d >= a.debut - eps && d < a.debut + a.duree - eps; };
    // Les notes (indices dans w) de la voix du haut de l'accord a, triees par debut.
    const auto dessus = [&] (size_t ia)
    {
        std::vector<size_t> ix;
        const auto& a = accords[ia];
        const int tv = static_cast<int> (a.hauteurs.size()) - 1;
        for (size_t i = 0; i < w.size(); ++i)
            if (! w[i].retiree && w[i].note.voix == tv && dans (a, w[i].note.debut))
                ix.push_back (i);
        std::stable_sort (ix.begin(), ix.end(), [&] (size_t x, size_t y) { return w[x].note.debut < w[y].note.debut; });
        return ix;
    };
    const auto contient = [] (const std::vector<int>& h, int x) { return std::find (h.begin(), h.end(), x) != h.end(); };

    const double avance = std::clamp (r.avance, 0.125, 2.0);
    // D'abord le type de chaque accord (-1 : aucun). Une appoggiature sur un accord et l'anticipation de l'accord suivant
    // touchent la meme voix : celle dont le tirage est le plus petit reste, pour que plus de quantite garde les ornements
    // d'avant.
    std::vector<int> types (accords.size(), -1);
    std::vector<double> tirages (accords.size(), 1.0);
    for (size_t ia = 0; ia < accords.size(); ++ia)
    {
        tirages[ia] = tirage (r, static_cast<int> (ia), 0);
        if (accords[ia].hauteurs.empty() || ! (accords[ia].duree > eps) || ! (tirages[ia] < q))
            continue;
        TypeOrnement type = r.type;
        if (type == TypeOrnement::melange)
            type = static_cast<TypeOrnement> (std::min (2, static_cast<int> (tirage (r, static_cast<int> (ia), 1) * 3.0)));
        types[ia] = static_cast<int> (type);
    }
    for (size_t ia = 1; ia < accords.size(); ++ia)
        if (types[ia] == static_cast<int> (TypeOrnement::anticipation) && types[ia - 1] == static_cast<int> (TypeOrnement::appoggiature))
            (tirages[ia] < tirages[ia - 1] ? types[ia - 1] : types[ia]) = -1;

    for (size_t ia = 0; ia < accords.size(); ++ia)
    {
        const auto& a = accords[ia];
        if (types[ia] < 0)
            continue;
        const TypeOrnement type = static_cast<TypeOrnement> (types[ia]);
        const int tv = static_cast<int> (a.hauteurs.size()) - 1;

        if (type == TypeOrnement::appoggiature)
        {
            const auto tops = dessus (ia);
            if (tops.empty())
                continue;
            auto& n0 = w[tops[0]].note;
            const int h = n0.hauteur;
            int ap = -1;
            for (int d = 1; d <= 2 && ap < 0; ++d)
                if (dansGamme (gamme, h + d))
                    ap = h + d;
            if (ap < 0 || ap > 127 || contient (a.hauteurs, ap))
                continue;
            const double longueur = n0.fin - n0.debut;
            Ornement o { static_cast<int> (ia), type, ap, h, n0.debut, n0.fin };
            if (longueur >= 0.5 - eps)
            {
                const double d = std::min (1.0, longueur / 2.0);
                NoteRythmee resolution { n0.debut + d, n0.fin, tv, h, std::max (1, static_cast<int> (std::lround (n0.force * 0.8))) };
                n0.fin = n0.debut + d;
                n0.hauteur = ap;
                o.fin = n0.fin;
                w.push_back ({ resolution, false });
            }
            else
            {
                if (tops.size() < 2)
                    continue; // pas de resolution dans l'accord
                n0.hauteur = ap;
            }
            res.ornements.push_back (o);
            res.dessusChange[ia] = true;
        }
        else if (type == TypeOrnement::ajoutee)
        {
            int qualite = -1;
            const int racine = fondamentaleTriade (a.hauteurs, qualite);
            if (racine < 0 || qualite > 1)
                continue;
            const int neuvieme = classe (racine + 2), sixte = classe (racine + 9);
            const bool preferNeuvieme = tirage (r, static_cast<int> (ia), 2) < 2.0 / 3.0;
            int ajout = -1;
            for (int c : preferNeuvieme ? std::vector<int> { neuvieme, sixte } : std::vector<int> { sixte, neuvieme })
                if (ajout < 0 && dansGamme (gamme, c))
                    ajout = c;
            if (ajout < 0)
                continue;
            const int basse = a.hauteurs.front(), haut = *std::max_element (a.hauteurs.begin(), a.hauteurs.end());
            int bas = haut;
            for (size_t v = 1; v < a.hauteurs.size(); ++v)
                bas = std::min (bas, a.hauteurs[v]);
            // Entre les voix du haut d'abord, le plus loin des notes de l'accord ; a moins d'un ton d'une d'elles, entre la
            // basse et les voix du haut si c'est plus loin, mais pas sous le sol 3 (une seconde plus grave est boueuse :
            // limite grave des intervalles, SUPPOSE).
            int mieux = -1, ecartMieux = -1;
            for (int passe = 0; passe < 2 && ecartMieux < 2; ++passe)
                for (int p = passe == 0 ? bas + 1 : std::max (basse + 1, 55); p < (passe == 0 ? haut : bas); ++p)
                {
                    if (classe (p) != ajout || contient (a.hauteurs, p))
                        continue;
                    int ecart = 128;
                    for (int x : a.hauteurs)
                        ecart = std::min (ecart, std::abs (p - x));
                    if (ecart > ecartMieux || (ecart == ecartMieux && passe == 0))
                    {
                        mieux = p;
                        ecartMieux = ecart;
                    }
                }
            if (mieux < 0)
                continue;
            const auto tops = dessus (ia);
            if (tops.empty())
                continue;
            for (size_t i : tops)
            {
                const auto& t = w[i].note;
                w.push_back ({ { t.debut, t.fin, res.voixAjoutee, mieux, std::max (1, static_cast<int> (std::lround (t.force * 0.85))) }, false });
            }
            res.ornements.push_back ({ static_cast<int> (ia), type, mieux, haut, w[tops.front()].note.debut, w[tops.back()].note.fin });
        }
        else // anticipation : la note du haut de cet accord, une croche avant lui, dans l'accord d'avant
        {
            if (ia == 0)
                continue;
            const auto& p = accords[ia - 1];
            if (std::abs (p.debut + p.duree - a.debut) > eps || p.duree < 2.0 * avance - eps || p.hauteurs.empty() || res.dessusChange[ia - 1])
                continue;
            const auto tops = dessus (ia);
            if (tops.empty() || std::abs (w[tops[0]].note.debut - a.debut) > eps)
                continue;
            const int h = w[tops[0]].note.hauteur;
            if (contient (p.hauteurs, h))
                continue; // deja la : rien a anticiper
            const double ta = a.debut - avance;
            for (size_t i : dessus (ia - 1))
            {
                auto& n = w[i].note;
                if (n.debut >= ta - eps)
                    w[i].retiree = true;
                else if (n.fin > ta)
                    n.fin = ta;
            }
            // Une note ajoutee de l'accord d'avant sur la meme hauteur s'arrete aussi (une hauteur, une note a la fois).
            for (auto& x : w)
                if (! x.retiree && x.note.voix == res.voixAjoutee && x.note.hauteur == h && x.note.fin > ta + eps && x.note.debut < a.debut - eps)
                {
                    if (x.note.debut >= ta - eps)
                        x.retiree = true;
                    else
                        x.note.fin = ta;
                }
            const int tvp = static_cast<int> (p.hauteurs.size()) - 1;
            w.push_back ({ { ta, a.debut, tvp, h, w[tops[0]].note.force }, false });
            res.ornements.push_back ({ static_cast<int> (ia), type, h, h, ta, a.debut });
            res.dessusChange[ia - 1] = true;
        }
    }

    res.notes.clear();
    for (const auto& t : w)
        if (! t.retiree && t.note.fin > t.note.debut + eps)
            res.notes.push_back (t.note);
    std::stable_sort (res.notes.begin(), res.notes.end(), [] (const NoteRythmee& x, const NoteRythmee& y)
                      { return x.debut < y.debut - eps || (x.debut <= y.debut + eps && x.voix < y.voix); });
    return res;
}
}
