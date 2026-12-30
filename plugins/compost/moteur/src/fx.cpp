// Voix FX / Transitions (etape CF, suite a l'etape DB ; compost/fx.h).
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
                if (r.descente) // etape DB
                {
                    ++res.descentes;
                    frappe (l, debut, debut + std::min (mes, longueur), noteDescente, 110, "fx-descente : descente de 808 a l'entree d'une partie plus forte");
                }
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
        double debutMontee = fin; // etape DB : le balayage s'arrete ou la montee commence
        if (aApres)
        {
            const auto p = passageFx (e, eApres);
            if (p == PassageFx::montee)
            {
                ++res.montees;
                const double fenetre = sec.partie == "montee" ? longueur : std::min (montee * mes, longueur);
                const double w0 = fin - fenetre;
                debutMontee = w0;
                // Etape DB (regle fx-coupure) : la derniere mesure, s'il en reste au moins une avant elle.
                if (r.coupure && longueur > mes + 1.0e-9)
                {
                    res.coupures.push_back ({ fin - mes, fin });
                    frappe (l, fin - mes, fin, noteCoupure, 100, "fx-coupure : tout se tait sauf la batterie, une mesure avant la partie plus forte");
                }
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

        // Etape DB (regle fx-echo) : le dernier temps fort de la derniere mesure, tenu jusqu'a la fin de la partie.
        if (r.echo)
        {
            const double t = fin - std::min (mes, longueur) + (longueur >= mes - 1.0e-9 ? tempsEchoFx (mes) : 0.0);
            ++res.echos;
            frappe (l, t, fin, noteEcho, 100, "fx-echo : echo sur le dernier temps fort de la partie");
        }
        // Etape DB (regle fx-balayage) : par tranches de 8 mesures entieres depuis le debut de la partie, tant que la
        // tranche finit avant la montee. La courbe monte 4 mesures et redescend 4 ; pas d'impact.
        if (r.balayage && longueur >= mesuresMinBalayageFx * mes - 1.0e-9)
        {
            const double tranche = mesuresBalayageFx * mes;
            for (int k = 0; k < 64; ++k)
            {
                const double b0 = debut + k * tranche, b1 = b0 + tranche;
                if (b1 > debutMontee + 1.0e-9)
                    break;
                ++res.balayages;
                frappe (l, b0, b1, noteBalayage, 90, "fx-balayage : balayage de 8 mesures, la courbe fait un aller-retour");
                res.rampes.push_back ({ b0, b0 + 0.5 * tranche, 0.0, 1.0 });
                res.rampes.push_back ({ b0 + 0.5 * tranche, b1, 1.0, 0.0 });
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

double tempsEchoFx (double mesure) noexcept
{
    return mesure >= 4.0 - 1.0e-9 ? std::floor (mesure / 2.0 + 1.0e-9) : 0.0;
}

void couperLigne (LigneRole& l, const std::vector<CoupureFx>& coupures)
{
    if (coupures.empty() || l.notes.empty())
        return;
    const bool raisons = l.raisons.size() == l.notes.size();
    size_t garde = 0;
    for (size_t i = 0; i < l.notes.size(); ++i)
    {
        auto n = l.notes[i];
        bool tombe = false;
        for (const auto& c : coupures)
        {
            if (! (c.fin > c.debut))
                continue;
            if (n.debut >= c.debut - 1.0e-9 && n.debut < c.fin - 1.0e-9)
                tombe = true;
            else if (n.debut < c.debut && n.fin > c.debut)
                n.fin = c.debut;
        }
        if (tombe || ! (n.fin > n.debut + 1.0e-9))
            continue;
        l.notes[garde] = n;
        if (raisons && garde != i)
            l.raisons[garde] = std::move (l.raisons[i]);
        ++garde;
    }
    l.notes.resize (garde);
    if (raisons)
        l.raisons.resize (garde);
}

const char* nomFrappeFx (int hauteur) noexcept
{
    switch (hauteur)
    {
        case noteEcho: return "Echo";
        case noteCoupure: return "Coupure";
        case noteDescente: return "Descente";
        case noteBalayage: return "Balayage";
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
