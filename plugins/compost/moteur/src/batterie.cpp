#include "compost/batterie.h"

#include "compost/motifs.h"
#include "compost/recette.h"

#include <algorithm>
#include <cmath>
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
    const auto* p = base.patron (reglages.patron);
    if (p == nullptr || p->remplissage)
    {
        l.erreur = "champ \"roles.batterie.patron\" : \"" + reglages.patron + "\" : patron inconnu";
        return l;
    }
    if (r.temps != 4)
    {
        l.erreur = "champ \"roles.batterie\" : les patrons de batterie sont en 4/4, la recette est en " + std::to_string (r.temps)
                   + "/4 (regle batterie-lecture)";
        return l;
    }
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
    const double pas = static_cast<double> (r.temps) / p->pas; // en noires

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
    for (int m = 0; m < mesures; ++m)
    {
        int debutSection = m;
        while (debutSection > 0 && section[static_cast<size_t> (debutSection - 1)] == section[static_cast<size_t> (m)])
            --debutSection;
        const int pm = (m - debutSection) % p->mesures; // le patron repart au debut de chaque section
        const bool rempli = remplie (m);
        const bool apres = m > 0 && remplie (m - 1);
        // Une frappe par instrument et par pas : (rang instrument, pas) -> symbole.
        std::vector<std::vector<char>> grille (instruments.size(), std::vector<char> (static_cast<size_t> (p->pas), '.'));
        std::vector<std::vector<bool>> deFill (instruments.size(), std::vector<bool> (static_cast<size_t> (p->pas), false));
        for (const auto& lg : p->lignes)
        {
            const int i = rangInstrument (lg.instrument);
            if (i < 0)
                continue;
            const bool garde = ! rempli || std::find (fill->garde.begin(), fill->garde.end(), lg.instrument) != fill->garde.end();
            for (int s = 0; s < p->pas; ++s)
                if (garde || s < fill->debut - 1)
                    grille[static_cast<size_t> (i)][static_cast<size_t> (s)] = lg.grille[static_cast<size_t> (pm * p->pas + s)];
        }
        if (rempli)
            for (const auto& lg : fill->lignes)
            {
                const int i = rangInstrument (lg.instrument);
                if (i < 0)
                    continue;
                for (int s = fill->debut - 1; s < p->pas; ++s)
                    if (frappe (lg.grille[static_cast<size_t> (s)]))
                    {
                        grille[static_cast<size_t> (i)][static_cast<size_t> (s)] = lg.grille[static_cast<size_t> (s)];
                        deFill[static_cast<size_t> (i)][static_cast<size_t> (s)] = true;
                    }
            }
        if (apres)
        {
            // Crash et kick au premier temps qui suit un remplissage.
            grille[static_cast<size_t> (rangInstrument ("crash"))][0] = 'X';
            auto& k = grille[static_cast<size_t> (rangInstrument ("kick"))][0];
            if (! frappe (k) || k == 'g')
                k = 'X';
        }
        // Regle batterie-charley : charley ouvert et ferme au meme pas, seul l'ouvert sonne.
        const auto ouvert = static_cast<size_t> (rangInstrument ("charley-ouvert"));
        const auto ferme = static_cast<size_t> (rangInstrument ("charley-ferme"));
        for (size_t s = 0; s < static_cast<size_t> (p->pas); ++s)
            if (frappe (grille[ouvert][s]))
                grille[ferme][s] = '.';

        for (int s = 0; s < p->pas; ++s)
            for (size_t i = 0; i < instruments.size(); ++i)
            {
                const char sym = grille[i][static_cast<size_t> (s)];
                if (! frappe (sym))
                    continue;
                NoteRythmee n;
                n.debut = m * r.temps + s * pas;
                n.fin = n.debut + pas;
                n.voix = static_cast<int> (i);
                n.hauteur = instruments[i].note;
                n.force = forceDe (sym);
                l.notes.push_back (n);
                std::string raison;
                if (apres && s == 0 && (instruments[i].nom == std::string ("crash") || instruments[i].nom == std::string ("kick")))
                    raison = "batterie-remplissage : " + std::string (instruments[i].nom) + " au premier temps apres le remplissage";
                else if (deFill[i][static_cast<size_t> (s)])
                    raison = "batterie-remplissage : " + fill->id + ", " + instruments[i].nom;
                else
                    raison = "batterie-lecture : " + p->id + ", " + instruments[i].nom;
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
