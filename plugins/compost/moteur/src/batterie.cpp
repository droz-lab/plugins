#include "compost/batterie.h"

#include "compost/motifs.h"
#include "compost/recette.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>

// La batterie (paliers/PALIER-4.md 7 ; regles batterie-* de savoir/regles/batterie.json).
namespace compost
{
namespace
{
constexpr double epsilon = 1.0e-9;

int forceDe (char c)
{
    return c == 'X' ? forceAccent : (c == 'g' ? forceFantome : forceAttaque);
}

bool frappe (char c) { return c == 'X' || c == 'x' || c == 'g'; }

int rangInstrument (const std::string& nom)
{
    const auto& t = instrumentsBatterie();
    for (size_t i = 0; i < t.size(); ++i)
        if (nom == t[i].nom)
            return static_cast<int> (i);
    return -1;
}

}

const std::vector<InstrumentBatterie>& instrumentsBatterie()
{
    // Regle batterie-gm : carte des percussions General MIDI.
    static const std::vector<InstrumentBatterie> t {
        { "kick", 36 }, { "rim", 37 }, { "snare", 38 }, { "clap", 39 }, { "tom-grave", 45 }, { "tom-aigu", 50 },
        { "charley-pied", 44 }, { "charley-ferme", 42 }, { "charley-ouvert", 46 }, { "ride", 51 }, { "crash", 49 }
    };
    return t;
}

double attaquesParMesure (const PatronBatterie& p)
{
    int n = 0;
    for (const auto& l : p.lignes)
        for (char c : l.grille)
            n += frappe (c) ? 1 : 0;
    return static_cast<double> (n) / std::max (1, p.mesures);
}

std::vector<const PatronBatterie*> patronsDuStyle (const Base& base, const std::string& style)
{
    std::vector<const PatronBatterie*> v;
    for (const auto& p : base.patrons)
        if (! p.remplissage && p.style == style)
            v.push_back (&p);
    std::stable_sort (v.begin(), v.end(), [] (const PatronBatterie* a, const PatronBatterie* b) {
        return attaquesParMesure (*a) < attaquesParMesure (*b);
    });
    return v;
}

std::vector<const PatronBatterie*> patronsDuStyle (const Base& base, const std::string& style, int num, int den)
{
    auto v = patronsDuStyle (base, style);
    v.erase (std::remove_if (v.begin(), v.end(), [&] (const PatronBatterie* p) { return p->mesureNum != num || p->mesureDen != den; }),
             v.end());
    return v;
}

bool patronTernaire (const PatronBatterie& p)
{
    return (p.mesureDen == 4 && p.pas == 3 * p.mesureNum) || (p.mesureDen == 8 && p.mesureNum % 3 == 0);
}

const PatronBatterie* patronPourMesure (const Base& base, const PatronBatterie& p, int num, int den)
{
    if (p.mesureNum == num && p.mesureDen == den)
        return &p;
    // Regle batterie-mesures : dans la mesure demandee, le meme style d'abord, puis le meme debit (ternaire ou droit),
    // puis la densite par noire la plus proche ; a egalite, l'ordre de la base.
    const double densite = attaquesParMesure (p) / p.noiresMesure();
    const PatronBatterie* choisi = nullptr;
    double meilleur = 0.0;
    for (const auto& q : base.patrons)
    {
        if (q.remplissage || q.mesureNum != num || q.mesureDen != den)
            continue;
        const double score = (q.style == p.style ? 0.0 : 1000.0) + (patronTernaire (q) == patronTernaire (p) ? 0.0 : 100.0)
                             + std::abs (attaquesParMesure (q) / q.noiresMesure() - densite);
        if (choisi == nullptr || score < meilleur - epsilon)
        {
            choisi = &q;
            meilleur = score;
        }
    }
    return choisi;
}

std::string nomMesure (int num, int den)
{
    return std::to_string (num) + "/" + std::to_string (den);
}

std::vector<std::string> stylesBatterie (const Base& base)
{
    std::vector<std::string> s;
    for (const auto& p : base.patrons)
        if (! p.remplissage && std::find (s.begin(), s.end(), p.style) == s.end())
            s.push_back (p.style);
    return s;
}

BasseKick basseKickDe (const Base& base, const Roles& ro)
{
    const auto& rb = ro.reglagesBatterie;
    if (rb.basseKickDonne)
        return rb.basseKick;
    if (ro.reglagesBasse.jeuDonne)
        return BasseKick::libre; // regle batterie-basse-defaut : un jeu de basse ecrit garde la main
    const auto* p = base.patron (rb.patron);
    if (p == nullptr)
        return BasseKick::libre;
    return p->basseKick == "suit" ? BasseKick::suit : (p->basseKick == "evite" ? BasseKick::evite : BasseKick::libre);
}

LigneRole jouerBatterie (const Base& base, const Composition& c, const ReglagesBatterie& reglages)
{
    LigneRole l;
    const auto& r = c.recette;
    const auto* demande = base.patron (reglages.patron);
    if (demande == nullptr || demande->remplissage)
    {
        l.erreur = "champ \"roles.batterie.patron\" : \"" + reglages.patron + "\" : patron inconnu";
        return l;
    }
    // Etape AL (regle batterie-mesures) : la batterie joue dans la mesure de la piece ; un patron ecrit dans une autre
    // mesure laisse la place a son equivalent (meme style, meme debit, densite la plus proche).
    const int num = numerateurMesure (r), den = denominateurMesure (r);
    const auto* p = patronPourMesure (base, *demande, num, den);
    if (p == nullptr)
    {
        l.erreur = "champ \"roles.batterie\" : aucun patron de batterie en " + nomMesure (num, den)
                   + " (4/4, 3/4, 5/4, 6/8, 7/8, 12/8 ; regle batterie-mesures)";
        return l;
    }
    if (p != demande)
        l.remarques.push_back ("batterie-mesures : " + demande->id + " est en " + nomMesure (demande->mesureNum, demande->mesureDen)
                               + ", la piece en " + nomMesure (num, den) + " : joue " + p->id);
    // Dates : le patron se lit dans la vraie mesure (L noires), puis se ramene sur la grille de la composition (/ f).
    const double L = noiresParMesure (r), f = facteurMesure (r);
    const auto* fill = p->remplissageId.empty() ? nullptr : base.patron (p->remplissageId);
    if (reglages.remplissage != Remplissage::aucun && fill == nullptr)
        l.remarques.push_back ("remplissage : le patron " + p->id + " n'en a pas (aucun remplissage source pour ce patron)");

    // Mesures de la piece, et rang de chaque mesure dans sa section.
    const double npc = static_cast<double> (r.temps) / r.accordsParMesure;
    const int mesures = static_cast<int> (std::llround (static_cast<double> (c.accords.size()) * npc / r.temps));
    std::vector<int> section (static_cast<size_t> (mesures), 0);
    for (int m = 0; m < mesures; ++m)
    {
        const size_t k = static_cast<size_t> (m * r.accordsParMesure);
        section[static_cast<size_t> (m)] = k < c.sectionDe.size() ? c.sectionDe[k] : 0;
    }
    const double pas = L / p->pas; // en noires reelles

    // Une mesure porte-t-elle un remplissage (regle batterie-remplissage) ? Fin de phrase de 4 ou 8 mesures, ou de
    // section ; jamais deux de suite (une section courte ou de longueur impaire aurait sinon deux remplissages colles).
    std::vector<bool> rempl (static_cast<size_t> (mesures), false);
    for (int m = 0; fill != nullptr && reglages.remplissage != Remplissage::aucun && m < mesures; ++m)
    {
        int debutSection = m;
        while (debutSection > 0 && section[static_cast<size_t> (debutSection - 1)] == section[static_cast<size_t> (m)])
            --debutSection;
        const bool finSection = m + 1 >= mesures || section[static_cast<size_t> (m + 1)] != section[static_cast<size_t> (m)];
        const int rang = m - debutSection;
        bool oui = false;
        switch (reglages.remplissage)
        {
            case Remplissage::quatre: oui = finSection || (rang + 1) % 4 == 0; break;
            case Remplissage::huit: oui = finSection || (rang + 1) % 8 == 0; break;
            case Remplissage::section: oui = finSection; break;
            case Remplissage::aucun: break;
        }
        rempl[static_cast<size_t> (m)] = oui && ! (m > 0 && rempl[static_cast<size_t> (m - 1)]);
    }
    const auto remplie = [&] (int m) { return m >= 0 && m < mesures && rempl[static_cast<size_t> (m)]; };

    const auto& instruments = instrumentsBatterie();
    // Vitesse (etape YB) : le patron lu v fois plus vite, cale sur la mesure ; repart au debut de chaque section. Les
    // dates du patron se comptent en "noires du patron" : la mesure m de sa section en lit [m x 4v, (m + 1) x 4v).
    const double v = reglages.vitesse >= 0.25 - epsilon && reglages.vitesse <= 4.0 + epsilon ? reglages.vitesse : 1.0;
    const double longueurPatron = L * p->mesures;
    constexpr double tic = 3840.0; // une noire en tics : cle exacte des dates (doubles croches, triolets, vitesses)
    struct Frappe
    {
        char sym;
        bool deFill;
        double duree;
    };
    for (int m = 0; m < mesures; ++m)
    {
        int debutSection = m;
        while (debutSection > 0 && section[static_cast<size_t> (debutSection - 1)] == section[static_cast<size_t> (m)])
            --debutSection;
        const int rm = m - debutSection; // le patron repart au debut de chaque section
        const bool rempli = remplie (m);
        const bool apres = m > 0 && remplie (m - 1);
        const double debutFill = rempli ? (fill->debut - 1) * pas : L + 1.0; // en noires de la mesure
        // Une frappe par instrument et par date : (date en tics, rang instrument) -> frappe ; l'ordre de la table est
        // celui de la sortie (date, puis instrument).
        std::map<std::pair<long long, int>, Frappe> frappes;
        const auto cle = [&] (double t, int i) { return std::make_pair (std::llround (t * tic), i); };
        const double p0 = rm * L * v, p1 = p0 + L * v;
        for (double tour = std::floor (p0 / longueurPatron + epsilon) * longueurPatron; tour < p1 - epsilon; tour += longueurPatron)
            for (const auto& lg : p->lignes)
            {
                const int i = rangInstrument (lg.instrument);
                if (i < 0)
                    continue;
                const bool garde = ! rempli || std::find (fill->garde.begin(), fill->garde.end(), lg.instrument) != fill->garde.end();
                for (int pb = 0; pb < p->mesures; ++pb)
                    for (int st = 0; st < p->pas; ++st)
                    {
                        const char sym = lg.grille[static_cast<size_t> (pb * p->pas + st)];
                        const double u = tour + pb * L + st * pas;
                        if (! frappe (sym) || u < p0 - epsilon || u >= p1 - epsilon)
                            continue;
                        const double t = (u - p0) / v;
                        if (garde || t < debutFill - epsilon)
                            frappes[cle (t, i)] = { sym, false, pas / v };
                    }
            }
        if (rempli)
            for (const auto& lg : fill->lignes)
            {
                const int i = rangInstrument (lg.instrument);
                if (i < 0)
                    continue;
                for (int st = fill->debut - 1; st < p->pas; ++st)
                    if (frappe (lg.grille[static_cast<size_t> (st)]))
                        frappes[cle (st * pas, i)] = { lg.grille[static_cast<size_t> (st)], true, pas };
            }
        if (apres)
        {
            // Crash et kick au premier temps qui suit un remplissage.
            frappes[cle (0.0, rangInstrument ("crash"))] = { 'X', false, pas / v };
            const auto k = cle (0.0, rangInstrument ("kick"));
            if (auto it = frappes.find (k); it == frappes.end())
                frappes[k] = { 'X', false, pas / v };
            else if (it->second.sym == 'g')
                it->second.sym = 'X';
        }
        // Regle batterie-charley : charley ouvert et ferme a la meme date, seul l'ouvert sonne.
        const int ouvert = rangInstrument ("charley-ouvert"), ferme = rangInstrument ("charley-ferme");
        for (auto it = frappes.begin(); it != frappes.end();)
            if (it->first.second == ferme && frappes.count ({ it->first.first, ouvert }) > 0)
                it = frappes.erase (it);
            else
                ++it;

        for (const auto& [k, fr] : frappes)
        {
            const auto i = static_cast<size_t> (k.second);
            NoteRythmee n;
            const double t = static_cast<double> (k.first) / tic;
            n.debut = (m * L + t) / f;
            n.fin = n.debut + fr.duree / f;
            n.voix = static_cast<int> (i);
            n.hauteur = instruments[i].note;
            n.force = forceDe (fr.sym);
            l.notes.push_back (n);
            std::string raison;
            if (apres && k.first == 0 && (instruments[i].nom == std::string ("crash") || instruments[i].nom == std::string ("kick")))
                raison = "batterie-remplissage : " + std::string (instruments[i].nom) + " au premier temps apres le remplissage";
            else if (fr.deFill)
                raison = "batterie-remplissage : " + fill->id + ", " + instruments[i].nom;
            else
                raison = "batterie-lecture : " + p->id + ", " + instruments[i].nom
                         + (v != 1.0 ? (v > 1.0 ? ", lu x" + std::to_string (static_cast<int> (v)) : ", lu /" + std::to_string (static_cast<int> (std::lround (1.0 / v))))
                                     : std::string());
            l.raisons.push_back (std::move (raison));
        }
    }
    return l;
}

LigneRole basseSurKick (const Composition& c, const LigneRole& basse, const LigneRole& batterie, BasseKick relation)
{
    if (relation == BasseKick::libre || ! basse || basse.notes.empty())
        return basse;
    const auto& r = c.recette;
    const auto cibles = ciblesBasse (c, r.roles.reglagesBasse);
    if (cibles.size() != c.accords.size())
        return basse;
    const double npc = static_cast<double> (r.temps) / r.accordsParMesure;
    const double fin = npc * static_cast<double> (c.accords.size());

    // Les kicks entendus (notes fantomes exclues), dans l'ordre.
    std::vector<double> kicks;
    for (const auto& n : batterie.notes)
        if (n.hauteur == 36 && n.force > forceFantome && (kicks.empty() || n.debut > kicks.back() + epsilon))
            kicks.push_back (n.debut);
    if (kicks.empty())
    {
        LigneRole l = basse;
        l.remarques.push_back ("basse et kick : aucun kick entendu (notes fantomes seulement), la basse garde son jeu");
        return l;
    }
    // Le pas de la grille : la plus petite duree d'une frappe.
    double pas = 1.0;
    for (const auto& n : batterie.notes)
        pas = std::min (pas, n.fin - n.debut);

    // Attaques de la basse : (date, fin, raison).
    struct Attaque
    {
        double debut, fin;
        std::string raison;
    };
    std::vector<Attaque> attaques;
    if (relation == BasseKick::suit)
    {
        for (size_t i = 0; i < kicks.size(); ++i)
            attaques.push_back ({ kicks[i], i + 1 < kicks.size() ? kicks[i + 1] : fin, "batterie-basse-suit : sur le kick" });
    }
    else
    {
        for (size_t i = 0; i < kicks.size(); ++i)
        {
            const double suivant = i + 1 < kicks.size() ? kicks[i + 1] : fin;
            const double milieu = kicks[i] + std::floor ((suivant - kicks[i]) / 2.0 / pas + epsilon) * pas;
            if (milieu - kicks[i] >= pas - epsilon && suivant - milieu >= pas - epsilon)
                attaques.push_back ({ milieu, suivant, "batterie-basse-evite : entre deux kicks, tue au kick suivant" });
        }
    }

    LigneRole l;
    l.verdicts = basse.verdicts;
    l.remarques = basse.remarques;
    const size_t n = c.accords.size();
    for (size_t k = 0; k < n; ++k)
    {
        const double a = npc * static_cast<double> (k), b = a + npc;
        std::vector<Attaque> ici;
        for (const auto& x : attaques)
            if (x.debut >= a - epsilon && x.debut < b - epsilon)
                ici.push_back ({ x.debut, std::min (x.fin, b), x.raison });
        // Un changement d'accord garde une attaque sur sa cible : en Suit au debut de la case s'il n'y a pas de kick
        // la ; en Evite, seulement si la case n'a aucune attaque (jusqu'au premier kick).
        if (relation == BasseKick::suit && (ici.empty() || ici.front().debut > a + epsilon))
            ici.insert (ici.begin(), { a, ici.empty() ? b : ici.front().debut, "batterie-basse-suit : changement d'accord sans kick" });
        if (relation == BasseKick::evite && ici.empty())
        {
            // Pas d'attaque entre deux kicks dans la case : au debut, ou un pas apres le kick qui y tombe, jusqu'au kick
            // suivant ; jamais avec un kick.
            double d = a;
            for (double kk : kicks)
                if (std::abs (kk - d) < epsilon)
                    d += pas;
            double f = b;
            for (double kk : kicks)
                if (kk > d + epsilon && kk < f)
                    f = kk;
            if (d < b - epsilon)
                ici.push_back ({ d, f, "batterie-basse-evite : changement d'accord sans place entre deux kicks" });
        }
        for (const auto& x : ici)
        {
            if (x.fin <= x.debut + epsilon)
                continue;
            NoteRythmee nr;
            nr.debut = x.debut;
            nr.fin = x.fin;
            nr.voix = 0;
            nr.hauteur = cibles[k];
            nr.force = forceAttaque;
            l.notes.push_back (nr);
            l.raisons.push_back (x.raison);
        }
    }
    return l;
}

SwingRoles swingDesRoles (const Base& base, const Recette& r)
{
    SwingRoles s;
    if (std::abs (facteurMesure (r) - 1.0) > epsilon)
        return s; // etape AL : 6/8, 12/8, 7/8, pas de swing sur une grille qui n'est pas en noires (regle batterie-mesures)
    const double t = r.ternaire ? 1.0 : 0.0;
    s.accords = s.basse = s.arpege = s.melodie = s.batterie = s.nappe = s.contrechant = t;
    if (r.roles.batterie)
    {
        s.batterie = std::max (t, std::clamp (r.roles.reglagesBatterie.swing, 0.0, 1.0));
        if (r.roles.basse && basseKickDe (base, r.roles) != BasseKick::libre)
            s.basse = s.batterie;
    }
    return s;
}

void reglerBatterie (LigneRole& l, const ReglagesBatterie& r, double mesure)
{
    // Ouverture du charley (regle batterie-ouverture) : les contretemps de croche, par mesure de T temps (une noire
    // chacun), dans l'ordre "et" du dernier temps, du 2, du 3, du 1, puis les suivants (4/4 : du 4, du 2, du 3, du 1). Le
    // charley ferme y devient ouvert (meme force, meme duree). Etape AL : mesure = duree de la mesure en noires de la
    // ligne ; 0 (6/8, 12/8, 7/8 : la ligne n'est pas en noires) : pas d'ouverture.
    const int T = mesure > 0.0 ? static_cast<int> (std::lround (mesure)) : 0;
    const int ouverts = T > 0 && std::abs (mesure - T) < epsilon
                            ? std::clamp (static_cast<int> (std::lround (T * std::clamp (r.ouverture, 0.0, 1.0))), 0, T) : 0;
    if (ouverts > 0)
    {
        std::vector<int> ordre { T - 1 };
        for (int b : { 1, 2, 0 })
            if (b < T - 1)
                ordre.push_back (b);
        for (int b = 3; b < T - 1; ++b)
            ordre.push_back (b);
        const int ferme = instrumentsBatterie()[static_cast<size_t> (rangInstrument ("charley-ferme"))].note;
        const int ouvert = rangInstrument ("charley-ouvert");
        for (auto& n : l.notes)
        {
            if (n.hauteur != ferme)
                continue;
            const double t = std::fmod (n.debut, static_cast<double> (T));
            const double temps = std::floor (t + epsilon);
            if (std::abs (t - temps - 0.5) > 1.0e-6)
                continue;
            const int b = static_cast<int> (temps);
            if (std::find (ordre.begin(), ordre.begin() + ouverts, b) == ordre.begin() + ouverts)
                continue;
            n.hauteur = instrumentsBatterie()[static_cast<size_t> (ouvert)].note;
            n.voix = ouvert;
        }
        // Un ouvert et un ferme a la meme date (regle batterie-charley) : l'ouvert seul. Ici, le patron avait deja un ouvert.
        const int noteOuvert = instrumentsBatterie()[static_cast<size_t> (ouvert)].note;
        for (size_t i = 0; i < l.notes.size(); ++i)
            for (size_t j = i + 1; j < l.notes.size() && l.notes[i].hauteur == noteOuvert && l.notes[j].debut < l.notes[i].debut + epsilon; ++j)
                if (l.notes[j].hauteur == noteOuvert && std::abs (l.notes[i].debut - l.notes[j].debut) < epsilon)
                    l.notes[j].hauteur = -1; // doublon (deux ouverts a la meme date) : retire plus bas
        for (size_t i = 0; i < l.raisons.size() && i < l.notes.size(); ++i)
            if (l.notes[i].hauteur == instrumentsBatterie()[static_cast<size_t> (ouvert)].note
                && l.raisons[i].find ("charley-ferme") != std::string::npos)
                l.raisons[i] += ", ouvert (batterie-ouverture)";
    }
    // Force des fantomes (regle batterie-fantomes) : les notes a la force fantome du patron.
    const double f = std::clamp (r.fantomes, 0.0, 1.0);
    const int force = static_cast<int> (std::lround (forceAttaque * f));
    LigneRole garde;
    garde.verdicts = l.verdicts;
    garde.remarques = l.remarques;
    garde.erreur = l.erreur;
    for (size_t i = 0; i < l.notes.size(); ++i)
    {
        auto n = l.notes[i];
        if (n.hauteur < 0)
            continue;
        if (n.force == forceFantome)
        {
            if (force <= 0)
                continue;
            n.force = force;
        }
        garde.notes.push_back (n);
        garde.raisons.push_back (i < l.raisons.size() ? l.raisons[i] : std::string());
    }
    l = std::move (garde);
}

const char* nomBasseKick (BasseKick b)
{
    switch (b)
    {
        case BasseKick::suit: return "suit";
        case BasseKick::evite: return "evite";
        case BasseKick::libre: return "libre";
    }
    return "";
}

const char* nomRemplissage (Remplissage r)
{
    switch (r)
    {
        case Remplissage::aucun: return "aucun";
        case Remplissage::quatre: return "4";
        case Remplissage::huit: return "8";
        case Remplissage::section: return "section";
    }
    return "";
}
}
