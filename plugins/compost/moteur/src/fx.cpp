// Voix FX / Transitions (etape CF ; compost/fx.h).
#include "compost/fx.h"

#include "compost/recette.h"
#include "compost/tension.h"

#include <algorithm>
#include <cmath>
#include <tuple>

namespace compost
{
PassageFx passageFx (double energieDepuis, double energieVers) noexcept
{
    const double ecart = energieVers - energieDepuis;
    if (ecart >= seuilPassageFx - 1.0e-9)
        return PassageFx::montee;
    if (ecart <= -seuilPassageFx + 1.0e-9)
        return PassageFx::retombee;
    return PassageFx::egal;
}

double energieFx (const std::string& partie, double energie)
{
    return profilSelon (partie, energie).energie;
}

namespace
{
void frappe (LigneRole& l, double debut, double fin, int hauteur, int force, const char* raison)
{
    if (! (fin > debut + 1.0e-9))
        return;
    NoteRythmee n;
    n.debut = debut;
    n.fin = fin;
    n.hauteur = hauteur;
    n.force = std::clamp (force, 1, 127);
    l.notes.push_back (n);
    l.raisons.push_back (raison);
}

// Regle fx-montee : le roulement double de vitesse a chaque quart de la fenetre (noires, croches, doubles, triples),
// la force monte de 50 a 115. Huit mesures au plus (les dernieres d'une montee plus longue).
void roulement (LigneRole& l, double debut, double fin, double mesure)
{
    debut = std::max (debut, fin - 8.0 * mesure);
    const double longueur = fin - debut;
    if (! (longueur > 1.0e-6))
        return;
    const double quart = longueur / 4.0;
    for (int k = 0; k < 4; ++k)
    {
        const double pas = 1.0 / static_cast<double> (1 << k);
        const double q0 = debut + k * quart, q1 = debut + (k + 1) * quart;
        for (int i = 0;; ++i)
        {
            const double t = q0 + i * pas;
            if (t >= q1 - 1.0e-9)
                break;
            const double x = (t - debut) / longueur;
            frappe (l, t, std::min (t + pas * 0.5, fin), noteRoulement, static_cast<int> (std::lround (50.0 + 65.0 * x)),
                    "fx-montee : roulement");
        }
    }
}
} // namespace

ResultatFx composerFx (const ContexteFx& c, const ReglagesFx& r)
{
    ResultatFx res;
    auto& l = res.ligne;
    if (! (c.mesure > 1.0e-9) || ! std::isfinite (c.mesure))
    {
        l.erreur = "fx : mesure nulle";
        return res;
    }
    const int montee = std::clamp (r.montee, 1, 8);
    const double mes = c.mesure;
    const int n = static_cast<int> (c.sections.size());
    for (int s = 0; s < n; ++s)
    {
        const auto& sec = c.sections[static_cast<size_t> (s)];
        const double debut = sec.debut, fin = sec.fin, longueur = fin - debut;
        if (! (longueur > 1.0e-9))
            continue;
        const double e = energieFx (sec.partie, sec.energie);
        const bool aAvant = s > 0 || ! c.precedente.empty();
        const bool aApres = s + 1 < n || ! c.suivante.empty();
        const double eAvant = s > 0 ? energieFx (c.sections[static_cast<size_t> (s - 1)].partie, c.sections[static_cast<size_t> (s - 1)].energie)
                                    : (aAvant ? energieFx (c.precedente, c.energiePrecedente) : e);
        const double eApres = s + 1 < n ? energieFx (c.sections[static_cast<size_t> (s + 1)].partie, c.sections[static_cast<size_t> (s + 1)].energie)
                                        : (aApres ? energieFx (c.suivante, c.energieSuivante) : e);

        // Entree de la partie (regles fx-impact, fx-retombee).
        if (aAvant)
        {
            const auto p = passageFx (eAvant, e);
            if (p == PassageFx::montee)
            {
                ++res.impacts;
                frappe (l, debut, debut + std::min (mes, longueur), noteImpact, r.jeu == JeuFx::discret ? 110 : 120, "fx-impact : entree d'une partie plus forte");
                if (r.jeu == JeuFx::plein)
                    frappe (l, debut, debut + std::min (4.0 * mes, longueur), noteBruitDescendant, 100, "fx-impact : crash de bruit qui s'eteint");
            }
            else if (p == PassageFx::retombee && r.jeu != JeuFx::discret)
            {
                ++res.retombees;
                const double f = debut + std::min (2.0 * mes, longueur);
                frappe (l, debut, f, noteBruitDescendant, 96, "fx-retombee : bruit descendant a l'entree d'une partie plus faible");
                res.rampes.push_back ({ debut, f, 0.5, 0.0 }); // de mi-course : la partie d'avant a fini a 0
            }
        }

        // Sortie de la partie (regles fx-montee, fx-egal).
        if (aApres)
        {
            const auto p = passageFx (e, eApres);
            if (p == PassageFx::montee)
            {
                ++res.montees;
                const double fenetre = sec.partie == "montee" ? longueur : std::min (montee * mes, longueur);
                const double w0 = fin - fenetre;
                frappe (l, fin - std::min (mes, fenetre), fin, noteInverse, 100, "fx-montee : coup inverse qui finit sur la partie suivante");
                if (r.jeu != JeuFx::discret)
                {
                    frappe (l, w0, fin, noteBruitMontant, 96, "fx-montee : bruit montant");
                    res.rampes.push_back ({ w0, fin, 0.0, 1.0 });
                }
                if (r.jeu == JeuFx::plein)
                {
                    frappe (l, w0, fin, noteMontee, 100, "fx-montee : montee tenue");
                    roulement (l, w0, fin, mes);
                }
            }
            else if (p == PassageFx::egal)
            {
                ++res.egaux;
                const double f0 = fin - std::min (mes, longueur);
                if (r.jeu != JeuFx::discret)
                    frappe (l, f0, fin, noteInverse, 72, "fx-egal : coup inverse discret entre parties egales");
                if (r.jeu == JeuFx::plein)
                {
                    frappe (l, f0, fin, noteBruitMontant, 80, "fx-egal : bruit montant d'une mesure");
                    res.rampes.push_back ({ f0, fin, 0.0, 0.5 });
                }
            }
        }
    }
    // Tri par date puis hauteur, raisons comprises.
    std::vector<size_t> ordre (l.notes.size());
    for (size_t i = 0; i < ordre.size(); ++i)
        ordre[i] = i;
    std::stable_sort (ordre.begin(), ordre.end(), [&] (size_t a, size_t b) {
        return std::tie (l.notes[a].debut, l.notes[a].hauteur) < std::tie (l.notes[b].debut, l.notes[b].hauteur);
    });
    LigneRole triee;
    for (size_t i : ordre)
    {
        triee.notes.push_back (l.notes[i]);
        triee.raisons.push_back (l.raisons[i]);
    }
    l.notes = std::move (triee.notes);
    l.raisons = std::move (triee.raisons);
    std::stable_sort (res.rampes.begin(), res.rampes.end(), [] (const RampeFx& a, const RampeFx& b) { return a.debut < b.debut; });
    return res;
}

ResultatFx composerFx (const Composition& c, const ReglagesFx& r)
{
    const auto& rec = c.recette;
    ContexteFx cx;
    cx.mesure = static_cast<double> (rec.temps);
    const double parCase = static_cast<double> (rec.temps) / std::max (1, rec.accordsParMesure);
    double debut = 0.0;
    for (const auto& sec : rec.sections)
    {
        SectionFx s;
        s.debut = debut;
        s.fin = debut + sec.mesures * rec.accordsParMesure * parCase;
        s.partie = sec.partie;
        s.energie = sec.energie;
        cx.sections.push_back (s);
        debut = s.fin;
    }
    if (rec.boucle && ! cx.sections.empty())
    {
        cx.precedente = cx.sections.back().partie;
        cx.energiePrecedente = cx.sections.back().energie;
        cx.suivante = cx.sections.front().partie;
        cx.energieSuivante = cx.sections.front().energie;
    }
    return composerFx (cx, r);
}

double niveauFx (const RampeFx* rampes, int nb, double date) noexcept
{
    double v = 0.0;
    for (int i = 0; i < nb; ++i)
    {
        const auto& x = rampes[i];
        if (! (date >= x.debut && date < x.fin) || ! (x.fin > x.debut))
            continue;
        const double t = std::clamp ((date - x.debut) / (x.fin - x.debut), 0.0, 1.0);
        const double f = x.a >= x.de ? t * t : 1.0 - (1.0 - t) * (1.0 - t);
        v = std::max (v, std::clamp (x.de + (x.a - x.de) * f, 0.0, 1.0));
    }
    return v;
}

std::vector<MessageCC> messagesFx (const std::vector<RampeFx>& rampes, double duree, double pas)
{
    std::vector<MessageCC> m;
    if (! (pas > 1.0e-9))
        pas = pasMessages;
    if (! (duree > 0.0))
        return m;
    int avant = -1;
    for (long long i = 0;; ++i)
    {
        const double t = static_cast<double> (i) * pas;
        if (t >= duree - 1.0e-9)
            break;
        const int v = static_cast<int> (std::lround (127.0 * niveauFx (rampes.data(), static_cast<int> (rampes.size()), t)));
        if (v != avant)
            m.push_back ({ t, v });
        avant = v;
    }
    return m;
}

const char* nomFrappeFx (int hauteur) noexcept
{
    switch (hauteur)
    {
        case noteImpact: return "Impact";
        case noteInverse: return "Coup inverse";
        case noteRoulement: return "Roulement";
        case noteMontee: return "Montee";
        case noteBruitMontant: return "Bruit montant";
        case noteBruitDescendant: return "Bruit descendant";
        default: return nullptr;
    }
}
}
