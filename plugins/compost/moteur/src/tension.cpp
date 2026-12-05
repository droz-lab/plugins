#include "compost/tension.h"

#include "compost/recette.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace compost
{
const std::vector<ProfilPartie>& profilsParties()
{
    // Regle forme-profil. Sens des ecarts : refrain plus haut (hauteur moyenne plus aigue, Van Balen et al. 2013) et
    // plus plein (rugosite et variete du timbre plus fortes, ibid.) que le couplet ; montee qui monte et drop au sommet,
    // break et intro nus (Solberg 2014 ; Raveform, recherche/passe2-D 2.3) ; intro, outro et coda plus nues (consigne de
    // l'etape AE, convention). Cadence : refrain, outro et coda conclusives, intro, pont, montee, break, solo ouverts
    // (convention d'ecole, demi-cadence / cadence parfaite). Les valeurs elles-memes : SUPPOSE, a regler a l'oreille.
    static const std::vector<ProfilPartie> profils {
        //  partie           energie densite registre cadence pente
        { "boucle",          0.50,   0.60,   0,       1.0,    0.0 },
        { "intro",           0.30,   0.40,   -2,      0.5,    0.1 },
        { "couplet",         0.45,   0.60,   0,       1.0,    0.0 },
        { "pre-refrain",     0.60,   0.70,   1,       1.0,    0.2 },
        { "refrain",         0.80,   0.90,   2,       1.5,    0.0 },
        { "post-refrain",    0.60,   0.70,   1,       1.0,    -0.1 },
        { "pont",            0.50,   0.60,   0,       0.5,    0.1 },
        { "outro",           0.30,   0.40,   -2,      1.5,    -0.2 },
        { "a",               0.50,   0.60,   0,       1.0,    0.0 },
        { "b",               0.60,   0.70,   1,       0.5,    0.0 },
        { "c",               0.55,   0.60,   0,       1.0,    0.0 },
        { "grille",          0.50,   0.60,   0,       1.0,    0.0 },
        { "montee",          0.65,   0.70,   1,       0.5,    0.3 },
        { "drop",            0.90,   0.95,   2,       1.0,    0.0 },
        { "break",           0.30,   0.40,   0,       0.5,    0.0 },
        { "theme",           0.55,   0.60,   0,       1.0,    0.0 },
        { "solo",            0.70,   0.80,   1,       0.5,    0.0 },
        { "coda",            0.30,   0.40,   -2,      1.5,    -0.2 },
    };
    return profils;
}

ProfilPartie profilPartie (const std::string& partie)
{
    for (const auto& p : profilsParties())
        if (p.partie == partie)
            return p;
    return profilsParties().front();
}

ProfilPartie profilSelon (const std::string& partie, double energie)
{
    auto p = profilPartie (partie);
    if (energie < 0.0)
        return p;
    energie = std::clamp (energie, 0.0, 1.0);
    const double ecart = energie - p.energie;
    p.energie = energie;
    p.densite = std::clamp (p.densite + ecart, 0.0, 1.0);
    p.registre = std::clamp (p.registre + static_cast<int> (std::lround (5.0 * ecart)), -12, 12);
    return p;
}

namespace
{
int mod12 (int x) { return ((x % 12) + 12) % 12; }

std::uint16_t masqueDe (const std::vector<int>& classes)
{
    std::uint16_t m = 0;
    for (int c : classes)
        m = static_cast<std::uint16_t> (m | (1u << static_cast<unsigned> (mod12 (c))));
    return m;
}

std::uint16_t transposer (std::uint16_t m, int pas)
{
    std::uint16_t r = 0;
    for (int c = 0; c < 12; ++c)
        if ((m >> c) & 1u)
            r = static_cast<std::uint16_t> (r | (1u << static_cast<unsigned> (mod12 (c + pas))));
    return r;
}

int compter (std::uint16_t m)
{
    int n = 0;
    for (; m != 0; m = static_cast<std::uint16_t> (m & (m - 1)))
        ++n;
    return n;
}

// Les niveaux de l'espace de base d'un accord dans sa region (Lerdahl) : fondamentale, quinte (fondamentale et
// troisieme son de la triade), triade, diatonique (la collection de la region).
struct Espace
{
    int fondamentale = 0;
    std::uint16_t racine = 0, quinte = 0, triade = 0, diatonique = 0;
    int region = 0; // en quintes depuis la collection du mode
};

std::optional<Espace> espaceDe (const Systeme& s, const Gamme& mode, const Accord& a)
{
    auto fond = a;
    fond.renversement = 0;
    const auto cl = classesAccord (s, fond);
    if (cl.empty())
        return std::nullopt;
    Espace e;
    e.fondamentale = mod12 (cl[0]);
    e.racine = masqueDe ({ cl[0] });
    e.quinte = masqueDe (cl.size() >= 3 ? std::vector<int> { cl[0], cl[2] } : std::vector<int> { cl[0], cl.back() });
    e.triade = masqueDe (std::vector<int> (cl.begin(), cl.begin() + static_cast<long> (std::min<size_t> (3, cl.size()))));
    const auto tout = masqueDe (cl);
    const auto col = masqueDe (mode.classes());
    // Region : la collection du mode transposee du moins de quintes possible qui contient tout l'accord. Exception : un
    // seul son hors du mode, la sensible (un demi-ton sous la tonique) d'un mode qui a la septieme mineure (V et viio du
    // mineur harmonique) : l'accord reste dans la region du mode, la sensible compte au niveau diatonique (k), pas comme
    // un changement de region (SUPPOSE ; sinon V en mineur vaudrait 11 contre 5 en majeur).
    e.region = 7; // aucune : hors de toute region voisine
    e.diatonique = col;
    {
        const auto hors = static_cast<std::uint16_t> (tout & ~col);
        if (compter (hors) == 1)
            for (int c = 0; c < 12; ++c)
                if (((hors >> c) & 1u) && c == 11 && ((col >> 10) & 1u) && compter (col) == 7)
                {
                    e.region = 0;
                    e.diatonique = static_cast<std::uint16_t> (col | tout);
                }
    }
    for (int d = 0; d <= 6 && e.region == 7; ++d)
        for (int sens : { 1, -1 })
        {
            const auto t = transposer (col, sens * d * 7);
            if ((tout & t) == tout)
            {
                e.region = sens * d;
                e.diatonique = t;
                break;
            }
        }
    if (e.region == 7)
        e.diatonique = static_cast<std::uint16_t> (col | tout);
    return e;
}

// Quintes entre deux classes sur le cercle de la collection (cercle diatonique : la quinte diminuee ferme le cercle),
// ou sur le cercle chromatique des quintes si la collection n'a pas ce cercle a sept sons.
int quintesEntre (std::uint16_t collection, int de, int a)
{
    std::array<int, 12> ordre {};
    int n = 0;
    if (compter (collection) == 7 && ((collection >> de) & 1u) && ((collection >> a) & 1u))
    {
        int c = de;
        for (; n < 7; ++n)
        {
            ordre[static_cast<size_t> (n)] = c;
            const int q = mod12 (c + 7), t = mod12 (c + 6);
            c = (collection >> q) & 1u ? q : t;
            if (! ((collection >> c) & 1u))
                break;
        }
        if (n == 7 || (n == 6 && c == de))
            for (int i = 0; i < 7; ++i)
                if (ordre[static_cast<size_t> (i)] == a)
                    return std::min (i, 7 - i);
    }
    for (int k = 0; k < 12; ++k)
        if (mod12 (de + 7 * k) == a)
            return std::min (k, 12 - k);
    return 0;
}

int periodeDouze (const Systeme& s) { return s.periode == 12 ? 12 : 0; }
}

int distanceLerdahl (const Systeme& s, const Gamme& mode, const Accord& depuis, const Accord& vers)
{
    if (periodeDouze (s) == 0 || mode.periode != 12)
        return -1;
    const auto x = espaceDe (s, mode, depuis);
    const auto y = espaceDe (s, mode, vers);
    if (! x || ! y)
        return -1;
    const int i = (y->region == 7 || x->region == 7) ? 7 : std::abs (y->region - x->region);
    const int j = quintesEntre (y->diatonique, x->fondamentale, y->fondamentale);
    const auto nouveaux = [] (std::uint16_t a, std::uint16_t b) { return compter (static_cast<std::uint16_t> (b & ~a)); };
    const int k = nouveaux (x->racine, y->racine) + nouveaux (x->quinte, y->quinte) + nouveaux (x->triade, y->triade)
                  + nouveaux (x->diatonique, y->diatonique);
    return i + j + k;
}

std::vector<int> tensionHarmonique (const Base& base, const Composition& c)
{
    std::vector<int> t;
    if (! c)
        return t;
    const auto* mode = base.mode (c.recette.mode);
    const auto* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (mode == nullptr || s == nullptr || s->periode != 12 || mode->gamme.periode != 12)
        return t;
    // L'accord de tonique : fondamentale, tierce et quinte prises une note sur deux dans la gamme du mode.
    const auto cl = mode->gamme.classes();
    std::optional<Accord> tonique;
    for (const auto& a : accordsDuMode (*s, mode->degres, 3))
        if (! tonique && classesAccord (*s, a).front() == 0)
            tonique = a;
    for (const auto& a : c.accords)
    {
        int d = tonique ? distanceLerdahl (*s, mode->gamme, *tonique, a) : -1;
        if (d < 0)
            return {};
        // Surface (Lerdahl et Krumhansl 2007, d'apres Henry 2017) : +2 renverse, +1 par son au-dela de la triade.
        auto fond = a;
        fond.renversement = 0;
        const int sons = static_cast<int> (classesAccord (*s, fond).size());
        d += (a.renversement != 0 ? 2 : 0) + std::max (0, sons - 3);
        t.push_back (d);
    }
    return t;
}

int casesParPhrase (int cycle, int phrase)
{
    if (phrase > 0)
        return std::clamp (phrase, 1, std::max (1, cycle));
    return cycle >= 8 && cycle % 4 == 0 ? 4 : std::max (1, cycle);
}

std::vector<double> courbeTension (const Base& base, const Composition& c, const std::vector<double>& energies)
{
    std::vector<double> courbe;
    if (! c)
        return courbe;
    const auto harm = tensionHarmonique (base, c);
    const size_t n = c.accords.size();
    courbe.assign (n, 0.5);
    // Par section : l'energie, l'ecart harmonique a la moyenne de la section, l'arche de la phrase, la pente.
    size_t debut = 0;
    while (debut < n)
    {
        const int sec = c.sectionDe[debut];
        size_t fin = debut;
        while (fin < n && c.sectionDe[fin] == sec)
            ++fin;
        const auto& rs = c.recette.sections[static_cast<size_t> (sec)];
        const double voulue = static_cast<size_t> (sec) < energies.size() ? energies[static_cast<size_t> (sec)] : rs.energie;
        const ProfilPartie profil = profilSelon (rs.partie, voulue);
        const double e = profil.energie;
        const int cycle = static_cast<int> (c.progressions[static_cast<size_t> (sec)].pas.size());
        const int phrase = casesParPhrase (std::max (1, cycle), c.recette.phrase);
        double moyenne = 0.0;
        if (! harm.empty())
        {
            for (size_t k = debut; k < fin; ++k)
                moyenne += harm[k];
            moyenne /= static_cast<double> (fin - debut);
        }
        for (size_t k = debut; k < fin; ++k)
        {
            const int dans = static_cast<int> (k - debut);
            // Arche : de -0,5 au debut de la phrase a +0,5 aux deux tiers, puis retour a -0,5 a la fin (sommet vers les
            // deux tiers, comme la melodie de l'etape AC).
            const double p = (static_cast<double> ((dans % std::max (1, cycle)) % phrase) + 0.5) / phrase;
            const double arche = (p <= 2.0 / 3.0 ? p * 1.5 : (1.0 - p) * 3.0) - 0.5;
            const double place = fin - debut > 1 ? static_cast<double> (dans) / static_cast<double> (fin - debut - 1) - 0.5 : 0.0;
            const double h = harm.empty() ? 0.0 : (harm[k] - moyenne) / 12.0; // un ecart de 12 (I -> bVII renverse) = 1
            courbe[k] = std::clamp (e + 0.35 * h + 0.1 * arche + profil.pente * place, 0.0, 1.0);
        }
        debut = fin;
    }
    return courbe;
}

double nuance (double t)
{
    return 0.7 + 0.6 * std::clamp (t, 0.0, 1.0);
}

void nuancerLigne (LigneRole& l, const std::vector<double>& courbe, double noiresParCase)
{
    if (courbe.empty() || noiresParCase <= 0.0)
        return;
    for (auto& nr : l.notes)
    {
        const auto k = static_cast<size_t> (std::clamp (static_cast<long> (std::floor (nr.debut / noiresParCase + 1.0e-9)), 0L,
                                                        static_cast<long> (courbe.size()) - 1));
        nr.force = nuancer (nr.force, courbe[k]);
    }
}

namespace
{
template <typename Garder>
void filtrer (LigneRole& l, Garder garder)
{
    LigneRole r;
    r.verdicts = l.verdicts;
    r.remarques = l.remarques;
    r.erreur = l.erreur;
    for (size_t i = 0; i < l.notes.size(); ++i)
        if (garder (l.notes[i]))
        {
            r.notes.push_back (l.notes[i]);
            if (i < l.raisons.size())
                r.raisons.push_back (l.raisons[i]);
        }
    l = std::move (r);
}

bool surLaGrille (double date, double pas) { return std::abs (date / pas - std::round (date / pas)) < 1.0e-6; }
}

void eclaircirBatterie (LigneRole& l, double densite, double debut, double fin)
{
    if (densite >= 0.5)
        return;
    // Sous 0,5 : sans notes fantomes, charleston sur les temps seulement ; sous 0,3 : charleston un temps sur deux.
    const double grille = densite < 0.3 ? 2.0 : 1.0;
    filtrer (l, [=] (const NoteRythmee& n) {
        if (n.debut < debut - 1.0e-9 || n.debut >= fin - 1.0e-9)
            return true;
        if (n.force <= forceFantome)
            return false;
        const bool charley = n.hauteur == 42 || n.hauteur == 44 || n.hauteur == 46;
        return ! charley || surLaGrille (n.debut - debut, grille);
    });
}

void eclaircirArpege (LigneRole& l, double densite, double debut, double fin)
{
    if (densite >= 0.5 || l.notes.empty())
        return;
    // Le pas de l'arpege : le plus petit ecart entre deux debuts ; on garde les notes d'un pas sur deux.
    double pas = 1.0e9;
    for (size_t i = 1; i < l.notes.size(); ++i)
        if (l.notes[i].debut - l.notes[i - 1].debut > 1.0e-6)
            pas = std::min (pas, l.notes[i].debut - l.notes[i - 1].debut);
    if (pas > 1.0e8)
        return;
    const auto dedans = [=] (const NoteRythmee& n) { return n.debut >= debut - 1.0e-9 && n.debut < fin - 1.0e-9; };
    filtrer (l, [=] (const NoteRythmee& n) { return ! dedans (n) || surLaGrille (n.debut - debut, 2.0 * pas); });
    for (size_t i = 0; i < l.notes.size(); ++i)
    {
        auto& n = l.notes[i];
        if (! dedans (n))
            continue;
        const double voulu = n.debut + 2.0 * (n.fin - n.debut);
        const double suivante = i + 1 < l.notes.size() ? l.notes[i + 1].debut : voulu;
        n.fin = std::max (n.fin, std::min (voulu, suivante));
    }
}

DensiteMelodie densiteSelon (DensiteMelodie d, double densite)
{
    static constexpr DensiteMelodie echelle[] { DensiteMelodie::rondes, DensiteMelodie::blanches, DensiteMelodie::noires,
                                                DensiteMelodie::croches };
    int rang = 0;
    for (int i = 0; i < 4; ++i)
        if (echelle[i] == d)
            rang = i;
    if (densite < 0.45)
        rang = std::max (0, rang - 1);
    else if (densite > 0.85)
        rang = std::min (3, rang + 1);
    return echelle[rang];
}

Tessiture registreSelon (Tessiture t, int registre)
{
    registre = std::clamp (registre, -12, 12);
    return { std::clamp (t.bas + registre, 0, 127), std::clamp (t.haut + registre, 0, 127) };
}

int octavesSelon (int octaves, double energie)
{
    return energie >= 0.75 ? std::min (4, octaves + 1) : octaves;
}

void reglerRoles (Roles& r, const ProfilPartie& profil)
{
    const double energie = profil.energie;
    r.reglagesMelodie.registre = registreSelon (r.reglagesMelodie.registre, profil.registre);
    r.reglagesMelodie.elevation = std::max (0, profil.registre);
    r.reglagesMelodie.densite = densiteSelon (r.reglagesMelodie.densite, profil.densite);
    r.reglagesArpege.octaves = octavesSelon (r.reglagesArpege.octaves, energie);
}
}
