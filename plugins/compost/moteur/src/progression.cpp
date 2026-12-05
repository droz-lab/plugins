#include "compost/progression.h"

#include "compost/calcul.h"
#include "compost/hasard.h"
#include "compost/modele.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <optional>
#include <queue>
#include <set>
#include <tuple>

namespace compost
{
namespace
{
constexpr double jamais = -std::numeric_limits<double>::infinity();

// Un accord de l'univers de la demande : ceux du mode, les emprunts, puis les accords imposes
// qui n'en sont pas. Deux elements n'ont jamais le meme symbole.
struct Element
{
    Accord accord;
    int symbole = -1;
    bool permis = false; // accord du mode ou emprunt : une case libre peut le prendre
};

// Un evenement : un accord nouveau. Des cases voisines au meme accord impose n'en font qu'un.
struct Evenement
{
    bool libre = true;
    Accord ecrit;                // l'accord impose, tel que demande
    int horsMode = -1;           // element impose qui n'est ni du mode ni un emprunt
    std::vector<int> candidats;  // elements possibles a cet endroit
    int premiereCase = 0;
    // Place dans la phrase (regle progression-cadence) : ln du facteur de chaque element, avant l'exposant b. Vide :
    // aucun (milieu de phrase, ou cadence a 0). Garde avec l'evenement : il tourne avec lui (suggestions).
    std::vector<double> place;
};

// Le style apres un contexte : ln de la probabilite de chaque element, parmi ceux permis a cet endroit.
struct Ligne
{
    std::vector<double> ln;
    double entropie = 0.0;
    int candidats = 0;
    int ordre = -1;
    bool repli = false;
    bool uniforme = false;
};

double combiner (const std::vector<double>& valeurs, bool maximum)
{
    double plusGrand = jamais;
    for (double v : valeurs)
        plusGrand = std::max (plusGrand, v);
    if (maximum || plusGrand == jamais)
        return plusGrand;
    double somme = 0.0;
    for (double v : valeurs)
        if (v != jamais)
            somme += exponentielle (v - plusGrand);
    return plusGrand + logarithme (somme);
}

// Rend le rang choisi dans "poids" (des logarithmes), ou -1 si rien n'est possible.
// "maximum" : le premier des plus grands. Sinon : tirage proportionnel, "u" dans [0, 1).
int choisir (const std::vector<double>& poids, bool maximum, double u)
{
    double plusGrand = jamais;
    for (double v : poids)
        plusGrand = std::max (plusGrand, v);
    if (plusGrand == jamais)
        return -1;
    if (maximum)
    {
        for (size_t i = 0; i < poids.size(); ++i)
            if (poids[i] == plusGrand)
                return static_cast<int> (i);
    }
    std::vector<double> parts (poids.size(), 0.0);
    double somme = 0.0;
    for (size_t i = 0; i < poids.size(); ++i)
        if (poids[i] != jamais)
        {
            parts[i] = exponentielle (poids[i] - plusGrand);
            somme += parts[i];
        }
    const double seuil = u * somme;
    double cumul = 0.0;
    int dernier = -1;
    for (size_t i = 0; i < poids.size(); ++i)
    {
        if (parts[i] <= 0.0)
            continue;
        cumul += parts[i];
        dernier = static_cast<int> (i);
        if (seuil < cumul)
            return dernier;
    }
    return dernier; // arrondi du cumul : le dernier possible
}

struct Calcul
{
    const Systeme& systeme;
    const Modele& modele;
    std::vector<Element> univers;
    std::vector<Evenement> evenements;
    bool maximum = false;
    double b = 1.0;
    std::map<std::tuple<int, int, int>, Ligne> lignes;
    std::vector<double> tampon {};

    int taille() const { return static_cast<int> (univers.size()); }
    size_t rang (int avant, int courant) const { return static_cast<size_t> ((avant + 1) * taille() + courant); }

    // Le style a l'evenement t, apres les elements "avant2" puis "avant1" (-1 : pas d'accord).
    const Ligne& ligne (int t, int avant2, int avant1)
    {
        const int horsMode = evenements[static_cast<size_t> (t)].horsMode;
        const auto cle = std::make_tuple (horsMode, avant2, avant1);
        const auto trouve = lignes.find (cle);
        if (trouve != lignes.end())
            return trouve->second;

        std::vector<int> contexte;
        if (avant1 >= 0)
        {
            if (avant2 >= 0)
                contexte.push_back (univers[static_cast<size_t> (avant2)].symbole);
            contexte.push_back (univers[static_cast<size_t> (avant1)].symbole);
        }
        std::vector<double> p;
        Ligne l;
        l.ordre = modele.distribution (contexte, p);
        const int attendu = std::min (modele.ordre(), static_cast<int> (contexte.size()));
        l.repli = ! modele.vide() && l.ordre < attendu;
        l.ln.assign (univers.size(), jamais);

        double somme = 0.0;
        l.uniforme = true;
        for (int e = 0; e < taille(); ++e)
        {
            const auto& element = univers[static_cast<size_t> (e)];
            if (e == avant1 || ! (element.permis || e == horsMode))
                continue;
            somme += p[static_cast<size_t> (element.symbole)];
            ++l.candidats;
            // A-t-il ete compte apres ce contexte, ou apres un plus court ?
            for (int k = 0; k <= attendu && l.uniforme; ++k)
            {
                std::vector<int> suite (contexte.end() - k, contexte.end());
                suite.push_back (element.symbole);
                l.uniforme = modele.compte (suite) == 0;
            }
        }
        for (int e = 0; e < taille() && somme > 0.0; ++e)
        {
            const auto& element = univers[static_cast<size_t> (e)];
            if (e == avant1 || ! (element.permis || e == horsMode))
                continue;
            const double q = p[static_cast<size_t> (element.symbole)] / somme;
            l.ln[static_cast<size_t> (e)] = logarithme (q);
            if (q > 0.0)
                l.entropie -= q * logarithme2 (q);
        }
        return lignes.emplace (cle, std::move (l)).first->second;
    }

    // Copie dense des poids deja lus, par element hors mode de l'evenement (-1 : aucun) : memes valeurs que "ligne",
    // sans la recherche dans la table associative a chaque appel. "b" ne change plus une fois le premier poids lu.
    std::vector<std::vector<double>> denses;

    // Le poids d'un element : celui du style (poidsStyle) et celui de sa place dans la phrase, sous le meme exposant.
    double poids (int t, int avant2, int avant1, int element)
    {
        const double v = poidsStyle (t, avant2, avant1, element);
        const auto& place = evenements[static_cast<size_t> (t)].place;
        return place.empty() || v == jamais ? v : v + b * place[static_cast<size_t> (element)];
    }

    double poidsStyle (int t, int avant2, int avant1, int element)
    {
        const int horsMode = evenements[static_cast<size_t> (t)].horsMode;
        const auto m = static_cast<size_t> (taille());
        if (denses.size() != m + 1)
            denses.assign (m + 1, {});
        auto& dense = denses[static_cast<size_t> (horsMode + 1)];
        if (dense.empty())
            dense.assign ((m + 1) * (m + 1) * m, std::numeric_limits<double>::quiet_NaN());
        auto& valeur = dense[(static_cast<size_t> (avant2 + 1) * (m + 1) + static_cast<size_t> (avant1 + 1)) * m + static_cast<size_t> (element)];
        if (std::isnan (valeur))
        {
            const double v = ligne (t, avant2, avant1).ln[static_cast<size_t> (element)];
            valeur = v == jamais ? jamais : b * v;
        }
        return valeur;
    }

    const std::vector<int>& candidats (int t) const { return evenements[static_cast<size_t> (t)].candidats; }
};

double plus (double x, double y) { return x == jamais || y == jamais ? jamais : x + y; }

double tirage (const Demande& d, const Calcul& c, int t)
{
    Cle cle;
    cle.graine = d.graine;
    cle.role = roleHarmonie;
    cle.section = d.section;
    cle.mesure = static_cast<std::uint32_t> (c.evenements[static_cast<size_t> (t)].premiereCase);
    cle.usage = Usage::accord;
    return tirer (cle).unite();
}

using Table = std::vector<std::vector<double>>;

// Progression jouee une fois : suite[t][(avant, courant)] = poids de toutes les fins possibles apres l'evenement t.
Table remonterLineaire (Calcul& c)
{
    const int n = static_cast<int> (c.evenements.size());
    const int m = c.taille();
    Table suite (static_cast<size_t> (n), std::vector<double> (static_cast<size_t> ((m + 1) * m), jamais));
    const std::vector<int> debut { -1 };
    std::vector<double> valeurs;
    for (int t = n - 1; t >= 0; --t)
        for (int avant : (t == 0 ? debut : c.candidats (t - 1)))
            for (int courant : c.candidats (t))
            {
                if (t == n - 1)
                {
                    suite[static_cast<size_t> (t)][c.rang (avant, courant)] = 0.0;
                    continue;
                }
                valeurs.clear();
                for (int apres : c.candidats (t + 1))
                    valeurs.push_back (plus (c.poids (t + 1, avant, courant, apres), suite[static_cast<size_t> (t + 1)][c.rang (courant, apres)]));
                suite[static_cast<size_t> (t)][c.rang (avant, courant)] = combiner (valeurs, c.maximum);
            }
    return suite;
}

// Progression en boucle : le poids de toutes les boucles qui commencent par (premier, second). Remplit "suite".
double remonterBoucle (Calcul& c, Table& suite, int premier, int second)
{
    const int n = static_cast<int> (c.evenements.size());
    std::vector<double>& valeurs = c.tampon;
    for (int t = n - 1; t >= 1; --t)
        for (int avant : c.candidats (t - 1))
            for (int courant : c.candidats (t))
            {
                double valeur = jamais;
                if (t == n - 1)
                    valeur = plus (c.poids (0, avant, courant, premier), c.poids (1, courant, premier, second));
                else
                {
                    valeurs.clear();
                    for (int apres : c.candidats (t + 1))
                        valeurs.push_back (plus (c.poids (t + 1, avant, courant, apres), suite[static_cast<size_t> (t + 1)][c.rang (courant, apres)]));
                    valeur = combiner (valeurs, c.maximum);
                }
                suite[static_cast<size_t> (t)][c.rang (avant, courant)] = valeur;
            }
    return suite[1][c.rang (premier, second)];
}

Table tableVide (const Calcul& c)
{
    const int m = c.taille();
    return Table (c.evenements.size(), std::vector<double> (static_cast<size_t> ((m + 1) * m), jamais));
}

// Progression jouee une fois. Rend faux si rien ne respecte les contraintes.
bool lineaire (const Demande& d, Calcul& c, std::vector<int>& choisis)
{
    const int n = static_cast<int> (c.evenements.size());
    const auto suite = remonterLineaire (c);
    for (int t = 0; t < n; ++t)
    {
        const int avant1 = t >= 1 ? choisis[static_cast<size_t> (t - 1)] : -1;
        const int avant2 = t >= 2 ? choisis[static_cast<size_t> (t - 2)] : -1;
        std::vector<double> valeurs;
        for (int e : c.candidats (t))
            valeurs.push_back (plus (c.poids (t, avant2, avant1, e), suite[static_cast<size_t> (t)][c.rang (avant1, e)]));
        const int k = choisir (valeurs, c.maximum, tirage (d, c, t));
        if (k < 0)
            return false;
        choisis[static_cast<size_t> (t)] = c.candidats (t)[static_cast<size_t> (k)];
    }
    return true;
}

// Progression en boucle, au moins deux evenements : le contexte du premier est la fin de la boucle.
bool enBoucle (const Demande& d, Calcul& c, std::vector<int>& choisis)
{
    const int n = static_cast<int> (c.evenements.size());
    auto suite = tableVide (c);

    const auto& premiers = c.candidats (0);
    const auto& seconds = c.candidats (1);
    std::vector<std::vector<double>> total (premiers.size(), std::vector<double> (seconds.size(), jamais));
    std::vector<double> parPremier;
    for (size_t i = 0; i < premiers.size(); ++i)
    {
        for (size_t j = 0; j < seconds.size(); ++j)
            if (premiers[i] != seconds[j])
                total[i][j] = remonterBoucle (c, suite, premiers[i], seconds[j]);
        parPremier.push_back (combiner (total[i], c.maximum));
    }
    const int i = choisir (parPremier, c.maximum, tirage (d, c, 0));
    if (i < 0)
        return false;
    const int j = choisir (total[static_cast<size_t> (i)], c.maximum, tirage (d, c, 1));
    if (j < 0)
        return false;
    choisis[0] = premiers[static_cast<size_t> (i)];
    choisis[1] = seconds[static_cast<size_t> (j)];
    remonterBoucle (c, suite, choisis[0], choisis[1]);
    for (int t = 2; t < n; ++t)
    {
        const int avant2 = choisis[static_cast<size_t> (t - 2)], avant1 = choisis[static_cast<size_t> (t - 1)];
        std::vector<double> valeurs;
        for (int e : c.candidats (t))
            valeurs.push_back (plus (c.poids (t, avant2, avant1, e), suite[static_cast<size_t> (t)][c.rang (avant1, e)]));
        const int k = choisir (valeurs, c.maximum, tirage (d, c, t));
        if (k < 0)
            return false;
        choisis[static_cast<size_t> (t)] = c.candidats (t)[static_cast<size_t> (k)];
    }
    return true;
}

// Logarithme du poids total de toutes les progressions permises (somme, jamais le maximum ici).
double logTotal (Calcul& c, bool boucle)
{
    if (boucle)
    {
        auto suite = tableVide (c);
        std::vector<double> valeurs;
        for (int premier : c.candidats (0))
            for (int second : c.candidats (1))
                if (premier != second)
                    valeurs.push_back (remonterBoucle (c, suite, premier, second));
        return combiner (valeurs, false);
    }
    const auto suite = remonterLineaire (c);
    std::vector<double> valeurs;
    for (int e : c.candidats (0))
        valeurs.push_back (plus (c.poids (0, -1, -1, e), suite[0][c.rang (-1, e)]));
    return combiner (valeurs, false);
}

// Tout ce que le generateur prepare avant de tirer : profil, modele, univers, evenements, candidats.
// Construite sur place (le calcul garde une reference au modele).
struct Preparation
{
    const Profil* profil = nullptr;
    const Mode* mode = nullptr;
    const Systeme* s = nullptr;
    Modele modele;
    bool mesure = false;                // le modele repose sur au moins une table
    std::optional<Calcul> c;
    std::vector<int> evenementDe;
    std::vector<bool> tenue;
    std::vector<Accord> ecrits;
    std::vector<int> imposeDe;          // element impose de chaque case, -1 si elle est libre
    std::vector<double> versTonique;    // regle progression-cadence : ln du facteur de chaque element (calcule une fois)
    bool boucle = false;
    std::string erreur;                 // "champ \"x\" : message"
    std::vector<std::string> remarques;
};

// Cases par phrase (regle progression-cadence) : "phrase" de la demande, sinon 4 quand le cycle en a au moins 8 et un
// multiple de 4 (deux phrases de quatre et plus : antecedent et consequent, Caplin 1998), sinon tout le cycle.
int longueurPhrase (const Demande& d)
{
    const int n = static_cast<int> (d.cases.size());
    if (d.phrase > 0)
        return std::min (d.phrase, n);
    return n >= 8 && n % 4 == 0 ? 4 : n;
}

// Les cadences (regle progression-cadence). A la fin de chaque phrase, chaque accord libre pese en plus
// (P(tonique | accord) / P(tonique))^cadence, lu dans le modele du style a l'ordre 1 (les accords que le style fait
// suivre de la tonique : V partout, IV et bVII en pop rock), borne de x0,22 a x7,4 ; la tonique y pese donc moins
// (elle ne se suit pas elle-meme dans les tables). C'est la demi-cadence au milieu, et en boucle la fin qui ramene au
// premier accord. Progression jouee une fois : la derniere case prend la tonique (x3^cadence, SUPPOSE) et l'avant-
// derniere le poids d'avant la tonique : cadence conclusive. Modele vide (aucune table) : V pese x2 (SUPPOSE).
void poserCadence (const Demande& d, Preparation& p)
{
    auto& c = *p.c;
    for (auto& e : c.evenements)
        e.place.clear();
    const int cases = static_cast<int> (d.cases.size());
    if (d.cadence <= 0.0 || cases < 2)
        return;
    const int m = c.taille();
    const int parRacine = p.modele.taille() / p.s->periode;
    const auto racine = [&] (int e) { return c.univers[static_cast<size_t> (e)].symbole / parRacine; };
    auto& versTonique = p.versTonique;
    if (static_cast<int> (versTonique.size()) == m)
        ; // deja calcule (il ne depend pas des evenements)
    else if (versTonique.assign (static_cast<size_t> (m), 0.0); p.modele.vide())
    {
        for (int e = 0; e < m; ++e)
            versTonique[static_cast<size_t> (e)] = racine (e) * 12 == 7 * p.s->periode ? logarithme (2.0) : 0.0;
    }
    else
    {
        std::vector<double> q;
        const auto surTonique = [&] {
            double somme = 0.0;
            for (size_t sym = 0; sym < q.size(); ++sym)
                if (static_cast<int> (sym) / parRacine == 0)
                    somme += q[sym];
            return somme;
        };
        p.modele.distribution ({}, q);
        const double fond = surTonique();
        for (int e = 0; e < m; ++e)
        {
            const std::vector<int> contexte { c.univers[static_cast<size_t> (e)].symbole };
            p.modele.distribution (contexte, q);
            const double vers = surTonique();
            versTonique[static_cast<size_t> (e)] = fond > 0.0 && vers > 0.0 ? std::clamp (logarithme (vers / fond), -1.5, 2.0) : -1.5;
        }
    }
    std::vector<bool> pose (c.evenements.size(), false); // un evenement qui couvre deux fins ne compte qu'une fois
    const auto poser = [&] (int t, auto facteur) {
        if (t < 0 || pose[static_cast<size_t> (t)])
            return;
        pose[static_cast<size_t> (t)] = true;
        auto& ev = c.evenements[static_cast<size_t> (t)];
        if (! ev.libre)
            return;
        if (ev.place.empty())
            ev.place.assign (static_cast<size_t> (m), 0.0);
        for (int k : ev.candidats)
            ev.place[static_cast<size_t> (k)] += d.cadence * facteur (k);
    };
    const auto avantTonique = [&] (int k) { return versTonique[static_cast<size_t> (k)]; };
    const int longueur = longueurPhrase (d);
    std::vector<int> fins;
    for (int i = longueur - 1; i < cases - 1; i += longueur)
        fins.push_back (i);
    fins.push_back (cases - 1);
    for (int i : fins)
    {
        const int t = p.evenementDe[static_cast<size_t> (i)];
        if (i == cases - 1 && ! p.boucle)
        {
            poser (t, [&] (int k) { return racine (k) == 0 ? logarithme (3.0) : 0.0; });
            poser (t - 1, avantTonique);
        }
        else
            poser (t, avantTonique);
    }
}

// Les cases en evenements (un accord nouveau chacun) : cases voisines au meme accord impose, et cases libres reprises
// ("tenues", regle progression-repetition : la case reprend l'accord de la case libre d'avant). Puis les accords
// possibles de chaque evenement, la boucle, la cadence et la garde de cout. Se refait pour chaque motif de reprises :
// l'univers et les poids deja lus restent valables (ils ne dependent pas des evenements).
bool grouper (const Demande& d, Preparation& p, const std::vector<bool>* tenues, bool garde)
{
    auto& c = *p.c;
    const auto& modele = p.modele;
    const auto* s = p.s;
    const auto refuser = [&] (const std::string& champ, const std::string& message) {
        p.erreur = "champ \"" + champ + "\" : " + message;
        return false;
    };
    c.evenements.clear();
    auto& evenementDe = p.evenementDe;
    auto& tenue = p.tenue;
    evenementDe.assign (d.cases.size(), 0);
    tenue.assign (d.cases.size(), false);
    std::vector<int> imposes; // element impose de chaque evenement, -1 s'il est libre
    for (size_t i = 0; i < d.cases.size(); ++i)
    {
        const int impose = p.imposeDe[i];
        const bool memeImpose = impose >= 0 && ! imposes.empty() && imposes.back() == impose;
        const bool reprise = impose < 0 && tenues != nullptr && i > 0 && (*tenues)[i] && p.imposeDe[i - 1] < 0;
        if (memeImpose || reprise)
        {
            evenementDe[i] = static_cast<int> (imposes.size()) - 1;
            tenue[i] = true;
            continue;
        }
        Evenement e;
        e.premiereCase = static_cast<int> (i);
        if (impose >= 0)
        {
            e.libre = false;
            e.ecrit = p.ecrits[i];
        }
        evenementDe[i] = static_cast<int> (imposes.size());
        imposes.push_back (impose);
        c.evenements.push_back (std::move (e));
    }
    // En boucle, un accord impose au debut et a la fin est le meme accord, tenu par-dessus la reprise.
    if (d.boucle && imposes.size() > 1 && imposes.front() >= 0 && imposes.front() == imposes.back())
    {
        const int dernier = static_cast<int> (imposes.size()) - 1;
        for (size_t i = 0; i < d.cases.size(); ++i)
            if (evenementDe[i] == dernier)
            {
                evenementDe[i] = 0;
                tenue[i] = true;
            }
        imposes.pop_back();
        c.evenements.pop_back();
    }

    const int n = static_cast<int> (c.evenements.size());
    for (int t = 0; t < n; ++t)
    {
        auto& e = c.evenements[static_cast<size_t> (t)];
        const int impose = imposes[static_cast<size_t> (t)];
        if (impose >= 0)
        {
            e.candidats = { impose };
            if (! c.univers[static_cast<size_t> (impose)].permis)
                e.horsMode = impose;
            continue;
        }
        for (int k = 0; k < c.taille(); ++k)
            if (c.univers[static_cast<size_t> (k)].permis)
                e.candidats.push_back (k);
        if (t == 0 && d.departTonique)
        {
            std::vector<int> surTonique;
            for (int k : e.candidats)
                if (c.univers[static_cast<size_t> (k)].symbole / (modele.taille() / s->periode) == 0)
                    surTonique.push_back (k);
            if (surTonique.empty())
            {
                const std::string r = "le mode ne construit aucun accord sur son premier degre : le depart est libre";
                if (std::find (p.remarques.begin(), p.remarques.end(), r) == p.remarques.end())
                    p.remarques.push_back (r);
            }
            else
                e.candidats = std::move (surTonique);
        }
    }

    p.boucle = d.boucle && n >= 2;
    poserCadence (d, p);
    if (! garde)
        return true;
    // Garde de cout : le calcul parcourt (accords possibles)^3 par evenement, et en boucle une fois par
    // couple de depart. Au-dela, on refuse plutot que de bloquer plusieurs secondes.
    {
        const double departs = p.boucle ? static_cast<double> (c.candidats (0).size()) * static_cast<double> (c.candidats (1).size()) : 1.0;
        const double combinaisons = departs * n * static_cast<double> (c.taille()) * c.taille() * c.taille();
        if (combinaisons > 3.0e7)
            return refuser ("cases", "trop de combinaisons (" + std::to_string (c.taille()) + " accords possibles sur " + std::to_string (n)
                                         + " cases) : raccourcir la section, imposer des accords ou reduire les emprunts");
    }
    return true;
}

// Le rythme harmonique du style (regle progression-repetition) : repetition et acceleration du profil, ou des styles
// pesees (moyenne des repetitions pesee par les poids ; acceleration pesee par poids x repetition). La demande les
// remplace quand elle les donne (>= 0).
void rythmeDuStyle (const Base& base, const Demande& d, double& repetition, double& acceleration)
{
    double sw = 0.0, swr = 0.0, swra = 0.0;
    const auto ajouter = [&] (const Profil* pr, double w) {
        if (pr == nullptr || ! (w > 0.0))
            return;
        sw += w;
        swr += w * pr->repetition;
        swra += w * pr->repetition * pr->acceleration;
    };
    if (! d.styles.empty())
        for (const auto& [id, w] : d.styles)
            ajouter (base.profil (id), w);
    else
        ajouter (base.profil (d.profil), 1.0);
    repetition = sw > 0.0 ? swr / sw : 0.0;
    acceleration = swr > 0.0 ? swra / swr : 0.0;
    if (d.repetition >= 0.0)
        repetition = d.repetition;
    if (d.acceleration >= 0.0)
        acceleration = d.acceleration;
}

// Une frontiere ou une case libre peut reprendre l'accord de la case libre d'avant, et la probabilite qu'elle le fasse.
// Jamais au debut d'une phrase (une phrase commence sur un accord nouveau). Dans la phrase, la probabilite est
// repetition x (1 + acceleration x (1 - 2x)), x de 0 a 1 la place de la frontiere : la moyenne reste la repetition,
// les reprises glissent vers le debut quand l'acceleration monte (le rythme harmonique s'accelere vers la cadence).
struct Frontiere
{
    int cas = 0;        // la case qui reprendrait
    double p = 0.0;
};

std::vector<Frontiere> frontieres (const Base& base, const Demande& d)
{
    double repetition = 0.0, acceleration = 0.0;
    rythmeDuStyle (base, d, repetition, acceleration);
    std::vector<Frontiere> r;
    if (! (repetition > 0.0))
        return r;
    const int n = static_cast<int> (d.cases.size());
    const int longueur = longueurPhrase (d);
    for (int i = 1; i < n; ++i)
    {
        if (d.cases[static_cast<size_t> (i)] != "?" || d.cases[static_cast<size_t> (i - 1)] != "?")
            continue;
        const int debut = (i / longueur) * longueur;
        const int l = std::min (longueur, n - debut);
        const int j = i - debut;
        if (j == 0 || l < 2)
            continue;
        const double x = (j - 0.5) / (l - 1);
        const double q = std::clamp (repetition * (1.0 + acceleration * (1.0 - 2.0 * x)), 0.0, 0.9);
        if (q > 0.0)
            r.push_back ({ i, q });
    }
    return r;
}

// Un motif de reprises est admis s'il laisse au moins deux accords nouveaux (cycle de deux cases ou plus) et si chaque
// evenement libre garde un accord possible different des accords imposes voisins (une reprise peut coller un depart
// sur la tonique contre une tonique imposee). Verifie sur le regroupement courant de "p".
bool admis (const Demande& d, const Preparation& p)
{
    const auto& c = *p.c;
    const int n = static_cast<int> (c.evenements.size());
    if (d.cases.size() >= 2 && n < 2)
        return false;
    for (int t = 0; t < n; ++t)
    {
        const auto& e = c.evenements[static_cast<size_t> (t)];
        if (! e.libre)
            continue;
        const auto impose = [&] (int u) {
            if (u < 0 || u >= n || u == t)
                return -1;
            const auto& v = c.evenements[static_cast<size_t> (u)];
            return v.libre ? -1 : v.candidats.front();
        };
        const int avant = impose (p.boucle ? (t - 1 + n) % n : t - 1), apres = impose (p.boucle ? (t + 1) % n : t + 1);
        bool reste = false;
        for (int k : e.candidats)
            reste = reste || (k != avant && k != apres);
        if (! reste)
            return false;
    }
    return true;
}

// Les reprises tirees pour une demande (generateur, queue du catalogue) : chaque frontiere a sa cle de hasard (graine
// et section de la demande, usage tenue, mesure = la case, pas = "pas").
std::vector<bool> tirerTenues (const Demande& d, const std::vector<Frontiere>& fr, std::uint32_t pas, double& lnMotif)
{
    std::vector<bool> tenues (d.cases.size(), false);
    lnMotif = 0.0;
    for (const auto& f : fr)
    {
        Cle cle;
        cle.graine = d.graine;
        cle.role = roleHarmonie;
        cle.section = d.section;
        cle.mesure = static_cast<std::uint32_t> (f.cas);
        cle.pas = pas;
        cle.usage = Usage::tenue;
        tenues[static_cast<size_t> (f.cas)] = tirer (cle).unite() < f.p;
        lnMotif += logarithme (tenues[static_cast<size_t> (f.cas)] ? f.p : 1.0 - f.p);
    }
    return tenues;
}

bool preparer (const Base& base, const Demande& d, Preparation& p, bool garde = true)
{
    const auto refuser = [&] (const std::string& champ, const std::string& message) {
        p.erreur = "champ \"" + champ + "\" : " + message;
        return false;
    };

    // Les styles pesees : chacun un profil connu ; sans profil nomme, la theorie du style le plus lourd.
    std::vector<const Profil*> styles;
    for (size_t i = 0; i < d.styles.size(); ++i)
    {
        const auto* st = base.profil (d.styles[i].first);
        if (st == nullptr)
            return refuser ("styles[" + std::to_string (i) + "]", "\"" + d.styles[i].first + "\" : profil inconnu");
        if (st->style.empty())
            return refuser ("styles[" + std::to_string (i) + "]", "\"" + d.styles[i].first + "\" n'est pas un style pesable (profil sans champ \"style\")");
        if (! std::isfinite (d.styles[i].second) || d.styles[i].second < 0.0)
            return refuser ("styles[" + std::to_string (i) + "]", "poids negatif ou non fini");
        styles.push_back (st);
    }
    const Profil* profil = nullptr;
    if (! d.profil.empty() || styles.empty())
    {
        profil = base.profil (d.profil);
        if (profil == nullptr)
            return refuser ("profil", "\"" + d.profil + "\" : profil inconnu");
    }
    else
    {
        double lourd = -1.0;
        for (size_t i = 0; i < styles.size(); ++i)
            if (d.styles[i].second > lourd)
            {
                lourd = d.styles[i].second;
                profil = styles[i];
            }
    }
    for (size_t i = 0; i < styles.size(); ++i)
        if (styles[i]->systeme != profil->systeme)
            return refuser ("styles[" + std::to_string (i) + "]", "le style et le profil ne sont pas dans le meme systeme de hauteurs");
    const auto* mode = base.mode (d.mode);
    if (mode == nullptr)
        return refuser ("mode", "\"" + d.mode + "\" : mode inconnu");
    const auto* s = base.systeme (profil->systeme);
    if (s == nullptr || mode->systeme != profil->systeme)
        return refuser ("mode", "le mode et le profil ne sont pas dans le meme systeme de hauteurs");
    if (d.sons != 3 && d.sons != 4)
        return refuser ("sons", "vaut " + std::to_string (d.sons) + ", attendu 3 ou 4");
    if (! (d.surprise >= 0.0 && d.surprise <= 1.0))
        return refuser ("surprise", "attendu un nombre de 0 a 1");
    if (d.cases.empty())
        return refuser ("cases", "vide : il faut au moins un accord");
    if (d.cases.size() > 256)
        return refuser ("cases", "plus de 256 accords dans une section");
    p.profil = profil;
    p.mode = mode;
    p.s = s;

    // Le modele : les tables du profil, ou le melange des styles pesees, lues dans le vocabulaire demande.
    const char* vocabulaire = d.sons == 3 ? "triades" : "accords";
    std::string manque;
    const auto comptagesDe = [&] (const Profil& pr, std::vector<const Comptage*>& comptages) {
        for (const auto& id : pr.tables)
        {
            const auto* table = base.table (id);
            const auto* comptage = table != nullptr ? table->comptage (vocabulaire) : nullptr;
            if (comptage == nullptr)
            {
                manque = "la table \"" + id + "\" n'a pas de comptage \"" + vocabulaire + "\"";
                return false;
            }
            comptages.push_back (comptage);
        }
        return true;
    };
    std::string erreurModele;
    if (styles.empty())
    {
        std::vector<const Comptage*> comptages;
        if (! comptagesDe (*profil, comptages))
            return refuser ("profil", manque);
        p.modele = Modele::depuis (*s, comptages, &erreurModele);
        p.mesure = ! profil->tables.empty();
    }
    else
    {
        std::vector<std::pair<std::vector<const Comptage*>, double>> parts;
        for (size_t i = 0; i < styles.size(); ++i)
        {
            parts.push_back ({ {}, d.styles[i].second });
            if (! comptagesDe (*styles[i], parts.back().first))
                return refuser ("styles[" + std::to_string (i) + "]", manque);
            p.mesure = p.mesure || (d.styles[i].second > 0.0 && ! styles[i]->tables.empty());
        }
        p.modele = Modele::melange (*s, parts, &erreurModele);
        if (! erreurModele.empty())
            return refuser ("styles", erreurModele);
    }
    if (! erreurModele.empty())
        return refuser ("profil", erreurModele);
    const auto& modele = p.modele;

    p.c.emplace (Calcul { *s, modele, {}, {}, d.surprise == 0.0, 1.0, {}, {}, {} });
    auto& c = *p.c;
    if (d.surprise > 0.0)
    {
        c.b = (1.0 - d.surprise) / d.surprise;
        // Un reglage si petit que l'exposant deborde : c'est le cas limite, la plus probable.
        if (! (c.b < 1.0e300))
        {
            c.b = 1.0;
            c.maximum = true;
        }
    }
    // Rend le rang de l'element qui a ce symbole, en l'ajoutant au besoin. -1 : accord hors du vocabulaire.
    const auto element = [&] (const Accord& a, bool permis) {
        const int symbole = modele.symbole (*s, a);
        if (symbole < 0)
            return -1;
        for (size_t i = 0; i < c.univers.size(); ++i)
            if (c.univers[i].symbole == symbole)
            {
                c.univers[i].permis = c.univers[i].permis || permis;
                return static_cast<int> (i);
            }
        c.univers.push_back ({ a, symbole, permis });
        return static_cast<int> (c.univers.size()) - 1;
    };

    // Contrainte dure : les accords du mode, construits par la regle du systeme.
    for (int sons = 3; sons <= d.sons; ++sons)
        for (const auto& a : accordsDuMode (*s, mode->degres, sons))
            element (a, true);
    if (c.univers.empty())
        return refuser ("mode", "\"" + mode->id + "\" ne construit aucun accord de " + std::to_string (d.sons) + " sons");
    for (size_t i = 0; i < d.emprunts.size(); ++i)
    {
        const auto lu = lireAccord (*s, mode->degres, d.emprunts[i]);
        if (! lu || element (*lu.valeur, true) < 0)
            return refuser ("emprunts[" + std::to_string (i) + "]", "\"" + d.emprunts[i] + "\" : " + (lu ? "accord hors du vocabulaire du profil" : lu.erreur));
    }

    // Les cases imposees : leur accord, ajoute a l'univers s'il n'y est pas (avant tout calcul de poids : l'univers ne
    // change plus ensuite, les regroupements des reprises se refont sans lui toucher).
    p.ecrits.assign (d.cases.size(), Accord {});
    p.imposeDe.assign (d.cases.size(), -1);
    for (size_t i = 0; i < d.cases.size(); ++i)
    {
        if (d.cases[i] == "?")
            continue;
        const auto lu = lireAccord (*s, mode->degres, d.cases[i]);
        if (! lu)
            return refuser ("cases[" + std::to_string (i) + "]", "\"" + d.cases[i] + "\" : " + lu.erreur);
        const int impose = element (*lu.valeur, false);
        if (impose < 0)
            return refuser ("cases[" + std::to_string (i) + "]", "\"" + d.cases[i] + "\" : accord hors du vocabulaire du profil");
        p.ecrits[i] = *lu.valeur;
        p.imposeDe[i] = impose;
    }
    if (! (d.cadence >= 0.0 && d.cadence <= 2.0))
        return refuser ("cadence", "attendu un nombre de 0 a 2");
    if (d.phrase < 0 || d.phrase > 256)
        return refuser ("phrase", "attendu un nombre de cases de 0 a 256");
    if (! (d.repetition == -1.0 || (d.repetition >= 0.0 && d.repetition <= 0.9)))
        return refuser ("repetition", "attendu -1 (celle du style) ou un nombre de 0 a 0,9");
    if (! (d.acceleration == -1.0 || (d.acceleration >= 0.0 && d.acceleration <= 1.0)))
        return refuser ("acceleration", "attendu -1 (celle du style) ou un nombre de 0 a 1");
    return grouper (d, p, nullptr, garde);
}
}

namespace
{
struct Motifs
{
    std::vector<std::pair<std::vector<bool>, double>> liste; // (reprises par case, vide = aucune ; ln P du motif)
    bool coupe = false;
};
Motifs motifsProbables (const Base& base, const Demande& d, Preparation& p);
}

Progression progression (const Base& base, const Demande& d)
{
    Progression r;
    Preparation p;
    if (! preparer (base, d, p))
    {
        r.erreur = p.erreur;
        r.remarques = p.remarques;
        return r;
    }
    // Les reprises (regle progression-repetition) : tirees d'abord, une cle par frontiere ; un motif non admis (moins de
    // deux accords nouveaux, ou plus aucune progression possible) est retire, jusqu'a 16 fois, puis aucune reprise. A
    // Surprise 0 : le motif admis le plus probable, sans tirage.
    int reprises = 0;
    if (const auto fr = frontieres (base, d); ! fr.empty())
    {
        const auto essayer = [&] (const std::vector<bool>& tenues) {
            std::vector<int> brouillon (p.c->evenements.size(), -1);
            if (! grouper (d, p, &tenues, true) || ! admis (d, p))
                return false;
            brouillon.assign (p.c->evenements.size(), -1);
            return p.boucle ? enBoucle (d, *p.c, brouillon) : lineaire (d, *p.c, brouillon);
        };
        bool trouve = false;
        if (p.c->maximum)
        {
            const auto motifs = motifsProbables (base, d, p);
            const auto& tenues = motifs.liste.front().first;
            trouve = ! tenues.empty() && essayer (tenues);
            if (trouve)
                reprises = static_cast<int> (std::count (tenues.begin(), tenues.end(), true));
        }
        else
            for (std::uint32_t essai = 0; essai < 16 && ! trouve; ++essai)
            {
                double lnMotif = 0.0;
                const auto tenues = tirerTenues (d, fr, essai == 0 ? 0 : 1000 + essai, lnMotif);
                trouve = essayer (tenues);
                if (trouve)
                    reprises = static_cast<int> (std::count (tenues.begin(), tenues.end(), true));
            }
        if (! trouve)
        {
            reprises = 0;
            p.erreur.clear();
            grouper (d, p, nullptr, true);
        }
    }
    r.remarques = p.remarques;
    if (reprises > 0)
        r.remarques.push_back (std::to_string (reprises) + " case(s) reprennent l'accord d'avant (repetition du style)");
    auto& c = *p.c;
    const auto* profil = p.profil;
    const auto* mode = p.mode;
    const auto* s = p.s;
    const auto& evenementDe = p.evenementDe;
    const auto& tenue = p.tenue;
    const auto& ecrits = p.ecrits;
    const bool boucle = p.boucle;
    const int n = static_cast<int> (c.evenements.size());
    const auto refuser = [&] (const std::string& champ, const std::string& message) {
        r.erreur = "champ \"" + champ + "\" : " + message;
        r.pas.clear();
        return r;
    };

    std::vector<int> choisis (static_cast<size_t> (n), -1);
    if (! (boucle ? enBoucle (d, c, choisis) : lineaire (d, c, choisis)))
        return refuser ("cases", "aucune progression ne respecte les contraintes (deux accords qui se suivent doivent differer)");

    // Le rapport, case par case.
    const auto* fonction = profil->fonction.empty() ? nullptr : base.fonction (profil->fonction);
    int replis = 0, uniformes = 0;
    r.pas.resize (d.cases.size());
    for (size_t i = 0; i < d.cases.size(); ++i)
    {
        const int t = evenementDe[i];
        const int choisi = choisis[static_cast<size_t> (t)];
        auto& pas = r.pas[i];
        pas.impose = d.cases[i] != "?";
        pas.accord = pas.impose ? ecrits[i] : c.univers[static_cast<size_t> (choisi)].accord;
        pas.chiffrage = ecrireAccord (*s, mode->degres, pas.accord);
        pas.tenu = tenue[i];
        if (fonction != nullptr)
            pas.fonctions = etiquettesDe (*fonction, degresAccord (*s, pas.accord));
        if (pas.tenu)
            continue;
        int avant1 = -1, avant2 = -1;
        if (boucle)
        {
            avant1 = choisis[static_cast<size_t> ((t - 1 + n) % n)];
            avant2 = choisis[static_cast<size_t> ((t - 2 + 2 * n) % n)];
        }
        else
        {
            avant1 = t >= 1 ? choisis[static_cast<size_t> (t - 1)] : -1;
            avant2 = t >= 2 ? choisis[static_cast<size_t> (t - 2)] : -1;
        }
        const auto& l = c.ligne (t, avant2, avant1);
        pas.information = 0.0 - l.ln[static_cast<size_t> (choisi)] / ln2;
        pas.entropie = l.entropie;
        pas.candidats = l.candidats;
        pas.ordre = l.ordre;
        pas.repli = l.repli;
        pas.uniforme = l.uniforme;
        r.information += pas.information;
        replis += l.repli ? 1 : 0;
        uniformes += l.uniforme ? 1 : 0;
    }
    if (! p.mesure)
        r.remarques.push_back ("le profil \"" + profil->id + "\" n'a pas encore de table : tirage a egalite parmi les accords permis");
    else
    {
        if (uniformes > 0)
            r.remarques.push_back (std::to_string (uniformes) + " accord(s) tire(s) a egalite : aucun accord permis n'a ete compte dans les tables a cet endroit");
        if (replis > 0)
            r.remarques.push_back (std::to_string (replis) + " accord(s) juge(s) sur un contexte plus court : la suite precedente ne se rencontre pas dans les tables");
    }
    return r;
}

Suggestions suggestions (const Base& base, const Demande& demande, int indice)
{
    Suggestions r;
    if (indice < 0 || indice >= static_cast<int> (demande.cases.size()))
    {
        r.erreur = "champ \"case\" : " + std::to_string (indice) + " hors du cycle (" + std::to_string (demande.cases.size()) + " cases)";
        return r;
    }
    // La case est a choisir : elle devient libre, et le depart sur la tonique ne la filtre pas (une case imposee ne
    // l'est jamais). Le style tel qu'il est mesure (Surprise 0,5) : chaque progression pese sa probabilite.
    Demande d = demande;
    d.cases[static_cast<size_t> (indice)] = "?";
    d.surprise = 0.5;
    if (indice == 0)
        d.departTonique = false;

    Preparation p;
    if (! preparer (base, d, p, false)) // garde de cout propre a ce calcul, ci-dessous
    {
        r.erreur = p.erreur;
        return r;
    }
    r.remarques = p.remarques;
    auto& c = *p.c;
    c.b = 1.0;
    c.maximum = false;
    c.denses.clear(); // les poids se relisent avec ce "b" (aucun n'a encore ete lu : par prudence)

    // En boucle, le poids d'une progression ne depend pas de l'evenement par lequel on la commence. Le calcul part
    // d'un couple d'evenements voisins, une fois par couple d'accords possibles : la boucle commence a la case choisie
    // (un accord a la fois) et a celle de ses deux voisines qui a le moins d'accords possibles.
    const int n = static_cast<int> (c.evenements.size());
    int t = p.evenementDe[static_cast<size_t> (indice)];
    double voisine = 1.0;
    if (p.boucle)
    {
        const int avant = (t - 1 + n) % n, apres = (t + 1) % n;
        const int debut = c.candidats (avant).size() < c.candidats (apres).size() ? avant : t;
        voisine = static_cast<double> (std::min (c.candidats (avant).size(), c.candidats (apres).size()));
        std::rotate (c.evenements.begin(), c.evenements.begin() + debut, c.evenements.end());
        t = (t - debut + n) % n;
    }
    // Garde de cout : environ (accords de la case) x (accords de la voisine) x evenements x (accords possibles)^3.
    {
        const double m = c.taille();
        if (static_cast<double> (c.candidats (t).size()) * voisine * n * m * m * m > 6.0e7)
        {
            r.erreur = "champ \"cases\" : trop de combinaisons pour classer les accords de cette case : raccourcir la section, imposer des accords ou reduire les emprunts";
            return r;
        }
    }

    const auto tous = c.candidats (t); // les accords du mode et les emprunts
    std::vector<double> poids;
    for (int e : tous)
    {
        c.evenements[static_cast<size_t> (t)].candidats = { e };
        poids.push_back (logTotal (c, p.boucle));
    }
    const double total = combiner (poids, false);
    if (total == jamais)
    {
        r.erreur = "champ \"cases\" : aucun accord ne respecte les contraintes a cette case (deux accords qui se suivent doivent differer)";
        return r;
    }

    const auto* fonction = p.profil->fonction.empty() ? nullptr : base.fonction (p.profil->fonction);
    for (size_t k = 0; k < tous.size(); ++k)
    {
        if (poids[k] == jamais)
            continue; // impossible ici : le meme accord qu'une case imposee voisine, ou aucune suite permise
        Suggestion sug;
        sug.accord = c.univers[static_cast<size_t> (tous[k])].accord;
        sug.chiffrage = ecrireAccord (*p.s, p.mode->degres, sug.accord);
        sug.probabilite = exponentielle (poids[k] - total);
        sug.information = 0.0 - (poids[k] - total) / ln2;
        if (fonction != nullptr)
            sug.fonctions = etiquettesDe (*fonction, degresAccord (*p.s, sug.accord));
        r.accords.push_back (std::move (sug));
    }
    // Les plus probables d'abord ; a egalite, l'ordre des accords du mode puis des emprunts.
    std::stable_sort (r.accords.begin(), r.accords.end(), [] (const Suggestion& a, const Suggestion& b) { return a.information < b.information; });
    if (! p.mesure)
        r.remarques.push_back ("le profil \"" + p.profil->id + "\" n'a pas encore de table : accords permis a egalite, a peu pres");
    return r;
}

namespace
{
// Le catalogue et la queue partent de la meme preparation : contraintes et modele du generateur, poids du style tel
// qu'il est mesure (b = 1), garde de cout du generateur (le catalogue refait trois fois son calcul au plus).
using Sommes = std::vector<std::vector<double>>; // une table de la programmation dynamique (nom propre au catalogue)

bool preparerCatalogue (const Base& base, const Demande& demande, Preparation& p)
{
    Demande d = demande;
    d.surprise = 0.5;
    if (! preparer (base, d, p))
        return false;
    auto& c = *p.c;
    c.b = 1.0;
    c.maximum = false;
    c.denses.clear();
    return true;
}

// Les motifs de reprises que le catalogue classe (regle progression-repetition) : toutes les facons de reprendre au
// plus "reprisesMaximum" cases, de la plus probable a la moins, tant que leur masse n'atteint pas "masseMotifs" et
// qu'on en a moins de "motifsMaximum" (SUPPOSE : temps de calcul). Un motif qui laisse moins de deux accords nouveaux
// sur un cycle de deux cases ou plus est ecarte. "coupe" : des motifs ne sont pas classes (leur masse va a la queue).
constexpr int motifsMaximum = 12;     // triades sans emprunt
constexpr int motifsMaximumRiche = 6; // quatre sons ou emprunts : chaque motif coute dix fois plus
constexpr double masseMotifs = 0.995;

Motifs motifsProbables (const Base& base, const Demande& d, Preparation& p)
{
    Motifs r;
    const auto fr = frontieres (base, d);
    if (fr.empty())
    {
        r.liste.push_back ({ {}, 0.0 });
        return r;
    }
    const int nb = static_cast<int> (fr.size());
    const int reprisesMaximum = nb <= 16 ? 4 : (nb <= 64 ? 2 : 1);
    std::vector<std::pair<std::vector<bool>, double>> tous;
    std::vector<int> choix;
    const auto visiter = [&] (auto& self, int depuis) -> void {
        std::vector<bool> tenues (d.cases.size(), false);
        for (int k : choix)
            tenues[static_cast<size_t> (fr[static_cast<size_t> (k)].cas)] = true;
        double ln = 0.0;
        for (const auto& f : fr)
            ln += logarithme (tenues[static_cast<size_t> (f.cas)] ? f.p : 1.0 - f.p);
        tous.push_back ({ std::move (tenues), ln });
        if (static_cast<int> (choix.size()) == reprisesMaximum)
            return;
        for (int k = depuis; k < nb; ++k)
        {
            choix.push_back (k);
            self (self, k + 1);
            choix.pop_back();
        }
    };
    visiter (visiter, 0);
    r.coupe = reprisesMaximum < nb;
    std::stable_sort (tous.begin(), tous.end(), [] (const auto& a, const auto& b) { return a.second > b.second; });
    // Les motifs ecartes (moins de deux accords nouveaux) sortent de la loi : les autres sont renormalises.
    std::vector<bool> retenu (tous.size(), true);
    double ecartes = 0.0;
    for (size_t i = 0; i < tous.size(); ++i)
        if (! grouper (d, p, &tous[i].first, false) || ! admis (d, p))
        {
            p.erreur.clear();
            retenu[i] = false;
            ecartes += exponentielle (tous[i].second);
        }
    const double lnZ = ecartes < 1.0 ? logarithme (1.0 - ecartes) : 0.0;
    double masse = 0.0;
    for (size_t i = 0; i < tous.size(); ++i)
    {
        if (! retenu[i])
            continue;
        if (static_cast<int> (r.liste.size()) >= (d.sons == 4 || ! d.emprunts.empty() ? motifsMaximumRiche : motifsMaximum) || masse >= masseMotifs)
        {
            r.coupe = true;
            break;
        }
        tous[i].second -= lnZ;
        masse += exponentielle (tous[i].second);
        r.liste.push_back (std::move (tous[i]));
    }
    if (r.liste.empty())
        r.liste.push_back ({ {}, 0.0 });
    return r;
}

// Logarithme de la probabilite d'une progression (un element par evenement) : la somme des logarithmes de chaque accord
// apres ses deux voisins d'avant (en boucle, la fin de la boucle pour les premiers). Les termes s'additionnent du plus
// petit au plus grand : deux rotations d'une meme boucle ont les memes termes, donc exactement la meme valeur, et
// l'egalite se tranche par l'ordre des accords (sinon l'arrondi d'une addition dans un autre ordre la trancherait).
double logProbabilite (Calcul& c, const std::vector<int>& e, bool boucle)
{
    const int n = static_cast<int> (e.size());
    std::vector<double> termes;
    for (int t = 0; t < n; ++t)
    {
        int avant1 = -1, avant2 = -1;
        if (boucle)
        {
            avant1 = e[static_cast<size_t> ((t - 1 + n) % n)];
            avant2 = e[static_cast<size_t> ((t - 2 + 2 * n) % n)];
        }
        else
        {
            avant1 = t >= 1 ? e[static_cast<size_t> (t - 1)] : -1;
            avant2 = t >= 2 ? e[static_cast<size_t> (t - 2)] : -1;
        }
        const double w = c.poids (t, avant2, avant1, e[static_cast<size_t> (t)]);
        if (w == jamais)
            return jamais;
        termes.push_back (w);
    }
    std::sort (termes.begin(), termes.end());
    double s = 0.0;
    for (double w : termes)
        s += w;
    return s;
}

EntreeCatalogue entree (const Demande& d, const Preparation& p, const std::vector<int>& e, double logP, double logTotal)
{
    EntreeCatalogue r;
    const auto& c = *p.c;
    for (size_t i = 0; i < d.cases.size(); ++i)
    {
        const bool impose = d.cases[i] != "?";
        const int t = p.evenementDe[i];
        r.accords.push_back (impose ? p.ecrits[i] : c.univers[static_cast<size_t> (e[static_cast<size_t> (t)])].accord);
        r.cases.push_back (ecrireAccord (*p.s, p.mode->degres, r.accords.back()));
    }
    // Une seule progression permise : logP et logTotal ne different que par l'arrondi ; la part reste au plus 1.
    const double ecart = std::min (0.0, logP - logTotal);
    r.part = exponentielle (ecart);
    r.information = 0.0 - ecart / ln2;
    return r;
}

// Gardes de memoire du catalogue : une table de maximums par couple de depart (en boucle), et les debuts de
// progression gardes par la recherche (au plus de l'ordre de K x evenements x accords possibles).
constexpr double noeudsMaximum = 4.0e6;

bool tropGros (const Calcul& c, bool boucle, int k)
{
    const double m = c.taille();
    const double n = static_cast<double> (c.evenements.size());
    const double departs = boucle ? static_cast<double> (c.candidats (0).size()) * static_cast<double> (c.candidats (1).size()) : 1.0;
    return departs * n * (m + 1.0) * m > 4.0e6 || static_cast<double> (k) * n * m > noeudsMaximum;
}
}

Catalogue catalogue (const Base& base, const Demande& demande, int k)
{
    Catalogue r;
    if (k < 1 || k > catalogueMaximum)
    {
        r.erreur = "champ \"k\" : vaut " + std::to_string (k) + ", attendu de 1 a " + std::to_string (catalogueMaximum);
        return r;
    }
    Preparation p;
    if (! preparerCatalogue (base, demande, p))
    {
        r.erreur = p.erreur;
        r.remarques = p.remarques;
        return r;
    }
    r.remarques = p.remarques;
    auto& c = *p.c;

    // Les motifs de reprises (regle progression-repetition) : le catalogue est le melange de leurs listes, chaque
    // progression pesant P(motif) x sa part parmi les progressions de son motif. Sans repetition : un seul motif,
    // aucune reprise, P = 1 : le catalogue d'avant.
    const auto motifs = motifsProbables (base, demande, p);
    struct Trouvee
    {
        EntreeCatalogue entree;
        double lnPart = 0.0;
    };
    std::vector<Trouvee> toutes;
    double permises = 0.0;
    double perdue = 0.0; // masse des motifs listes sans aucune progression : les autres sont renormalises
    for (const auto& [tenues, lnMotif] : motifs.liste)
    {
        if (! grouper (demande, p, tenues.empty() ? nullptr : &tenues, true))
        {
            r.erreur = p.erreur;
            return r;
        }
        const bool boucle = p.boucle;
        const int n = static_cast<int> (c.evenements.size());
        const auto motifCatalogue = [&] () -> bool {
            if (tropGros (c, boucle, k))
            {
                r.erreur = "champ \"cases\" : trop de combinaisons pour classer les progressions : raccourcir la section, imposer des accords ou reduire les emprunts";
                return false;
            }
            // Le nombre de progressions permises : la meme somme, chaque progression permise pesant 1 (b = 0).
            c.b = 0.0;
            c.denses.clear();
            const double logNombre = logTotal (c, boucle);
            const double permisesIci = logNombre == jamais ? 0.0 : std::floor (exponentielle (logNombre) + 0.5);
            c.b = 1.0;
            c.denses.clear();
            const double total = logTotal (c, boucle);
            if (total == jamais)
            {
                perdue += exponentielle (lnMotif); // aucune progression avec ces reprises : hors de la loi
                return true;
            }

            // Les K meilleures, du meilleur d'abord. Une progression commencee (ses premiers accords) a pour valeur ce qu'elle
            // a deja (g) plus le maximum exact de ce qui peut la finir (h, programmation dynamique en arriere, comme Surprise 0).
            // Comme h est exact, les progressions completes sortent de la file de la plus probable a la moins : la liste est
            // celle du tri de l'enumeration complete, sans parcourir les autres. Les valeurs de la recherche s'additionnent
            // dans un autre ordre que logProbabilite : on garde aussi celles qui suivent la K-ieme a une marge d'arrondi pres,
            // puis on les classe par logProbabilite et, a egalite, par la suite d'elements la plus petite (ordre des accords du
            // mode, puis des emprunts, case apres case), et on coupe a K. L'ordre ne depend que de la demande.
            c.maximum = true;
            std::vector<Sommes> tables; // en boucle, une par couple de depart ; sinon une seule
            struct Noeud                // un debut de progression : son dernier element et le debut d'ou il vient
            {
                int parent = -1;
                int element = -1;
                int longueur = 0;
                int table = 0;
                double g = 0.0;
            };
            std::vector<Noeud> noeuds;
            using Entree = std::pair<double, int>; // (valeur, rang dans noeuds)
            const auto apres = [] (const Entree& a, const Entree& b) { return a.first < b.first || (a.first == b.first && a.second > b.second); };
            std::priority_queue<Entree, std::vector<Entree>, decltype (apres)> file (apres);
            const auto ajouter = [&] (int parent, int element, int longueur, int table, double g, double f) {
                noeuds.push_back ({ parent, element, longueur, table, g });
                file.push ({ f, static_cast<int> (noeuds.size()) - 1 });
            };
            if (boucle)
            {
                for (int premier : c.candidats (0))
                    for (int second : c.candidats (1))
                    {
                        if (premier == second)
                            continue;
                        auto table = tableVide (c);
                        const double h = remonterBoucle (c, table, premier, second);
                        if (h == jamais)
                            continue;
                        tables.push_back (std::move (table));
                        const int t = static_cast<int> (tables.size()) - 1;
                        noeuds.push_back ({ -1, premier, 1, t, 0.0 });
                        ajouter (static_cast<int> (noeuds.size()) - 1, second, 2, t, 0.0, h);
                    }
            }
            else
            {
                tables.push_back (remonterLineaire (c));
                for (int premier : c.candidats (0))
                {
                    const double g = c.poids (0, -1, -1, premier);
                    const double h = tables[0][0][c.rang (-1, premier)];
                    if (g != jamais && h != jamais)
                        ajouter (-1, premier, 1, 0, g, g + h);
                }
            }
            c.maximum = false;

            const auto suiteDe = [&] (int i) {
                std::vector<int> suite (static_cast<size_t> (noeuds[static_cast<size_t> (i)].longueur));
                for (; i >= 0; i = noeuds[static_cast<size_t> (i)].parent)
                    suite[static_cast<size_t> (noeuds[static_cast<size_t> (i)].longueur - 1)] = noeuds[static_cast<size_t> (i)].element;
                return suite;
            };
            constexpr double marge = 1.0e-9; // en logarithme : tres au-dessus des ecarts d'arrondi, tres au-dessous d'un vrai ecart
            std::vector<std::vector<int>> trouvees;
            double seuil = jamais; // valeur de la K-ieme trouvee, moins la marge
            while (! file.empty() && (static_cast<int> (trouvees.size()) < k || file.top().first >= seuil))
            {
                const auto [f, i] = file.top();
                file.pop();
                const Noeud noeud = noeuds[static_cast<size_t> (i)];
                if (noeud.longueur == n)
                {
                    trouvees.push_back (suiteDe (i));
                    if (static_cast<int> (trouvees.size()) == k)
                        seuil = f - marge;
                    continue;
                }
                if (static_cast<double> (noeuds.size()) > noeudsMaximum)
                {
                    r.erreur = "champ \"cases\" : trop de combinaisons pour classer les progressions : raccourcir la section, imposer des accords ou reduire les emprunts";
                    return false;
                }
                const int t = noeud.longueur - 1;
                const int avant1 = noeud.element;
                const int avant2 = noeud.parent >= 0 ? noeuds[static_cast<size_t> (noeud.parent)].element : -1;
                const auto& table = tables[static_cast<size_t> (noeud.table)];
                for (int e : c.candidats (t + 1))
                {
                    const double w = c.poids (t + 1, avant2, avant1, e);
                    const double h = table[static_cast<size_t> (t + 1)][c.rang (avant1, e)];
                    if (w == jamais || h == jamais)
                        continue;
                    ajouter (i, e, noeud.longueur + 1, noeud.table, noeud.g + w, noeud.g + w + h);
                }
            }

            // Probabilite de chaque progression, recalculee dans un ordre fixe, puis le classement, coupe a K.
            std::vector<std::pair<double, size_t>> ordre;
            for (size_t i = 0; i < trouvees.size(); ++i)
                ordre.emplace_back (logProbabilite (c, trouvees[i], boucle), i);
            std::sort (ordre.begin(), ordre.end(), [&] (const auto& a, const auto& b) {
                return a.first > b.first || (a.first == b.first && trouvees[a.second] < trouvees[b.second]);
            });
            if (static_cast<int> (ordre.size()) > k)
                ordre.resize (static_cast<size_t> (k));
            for (const auto& [logP, i] : ordre)
                toutes.push_back ({ entree (demande, p, trouvees[i], logP + lnMotif, total), logP + lnMotif - total });
            permises += permisesIci;
            return true;
        };
        if (! motifCatalogue())
            return r;
    }
    if (toutes.empty())
    {
        r.erreur = "champ \"cases\" : aucune progression ne respecte les contraintes (deux accords qui se suivent doivent differer)";
        return r;
    }
    if (perdue > 0.0 && perdue < 1.0)
        for (auto& t : toutes)
        {
            t.lnPart -= logarithme (1.0 - perdue);
            t.entree.part = std::min (1.0, exponentielle (t.lnPart));
            t.entree.information = 0.0 - t.lnPart / ln2;
        }
    // Les listes des motifs fondues, de la plus probable a la moins (a egalite : l'ordre des motifs, puis celui de
    // chaque liste), coupees a K.
    std::stable_sort (toutes.begin(), toutes.end(), [] (const Trouvee& a, const Trouvee& b) { return a.lnPart > b.lnPart; });
    if (static_cast<int> (toutes.size()) > k)
        toutes.resize (static_cast<size_t> (k));
    for (auto& t : toutes)
    {
        r.masse += t.entree.part;
        r.progressions.push_back (std::move (t.entree));
    }
    r.permises = permises;
    if (motifs.coupe)
    {
        // Des motifs rares ne sont pas listes : leurs progressions sont dans la queue.
        r.permises = std::max (r.permises, static_cast<double> (r.progressions.size()) + 1.0);
        r.remarques.push_back ("reprises : seuls les " + std::to_string (motifs.liste.size()) + " motifs les plus probables sont classes, les autres restent dans la queue");
    }
    r.masse = std::min (r.masse, 1.0);
    if (! p.mesure)
        r.remarques.push_back ("le profil \"" + p.profil->id + "\" n'a pas encore de table : progressions permises a egalite, a peu pres");
    return r;
}

ChoixQueue tirerQueue (const Base& base, const Demande& demande, const Catalogue& liste)
{
    ChoixQueue r;
    if (! liste || liste.progressions.empty())
    {
        r.erreur = liste.erreur.empty() ? "catalogue vide" : liste.erreur;
        return r;
    }
    r.progression = liste.progressions.back();
    if (liste.complet())
        return r; // rien dans la queue

    Preparation p;
    if (! preparerCatalogue (base, demande, p))
    {
        r.erreur = p.erreur;
        return r;
    }
    auto& c = *p.c;
    std::set<std::vector<std::string>> tete;
    for (const auto& e : liste.progressions)
        tete.insert (e.cases);
    const auto fr = frontieres (base, demande);

    const auto u = [&] (int t, int essai) {
        Cle cle;
        cle.graine = demande.graine;
        cle.role = roleHarmonie;
        cle.section = demande.section;
        cle.mesure = static_cast<std::uint32_t> (c.evenements[static_cast<size_t> (t)].premiereCase);
        cle.pas = static_cast<std::uint32_t> (essai);
        cle.usage = Usage::catalogue;
        return tirer (cle).unite();
    };

    // Par motif de reprises : les sommes de toutes les fins, comme le generateur a Surprise 0,5 (en boucle, une table
    // par couple de depart, calculee au premier tirage qui le prend).
    struct Sommes1
    {
        std::vector<int> premiers, seconds;
        std::vector<std::vector<double>> parCouple;
        std::vector<double> parPremier;
        std::map<std::pair<size_t, size_t>, Sommes> tables;
        Sommes lineaireSuite;
        double total = jamais;
    };
    std::map<std::vector<bool>, Sommes1> parMotif;

    for (int essai = 0; essai < essaisQueue; ++essai)
    {
        r.essais = essai + 1;
        // Le motif de reprises : tire a chaque essai (sans repetition : aucun).
        double lnMotif = 0.0;
        std::vector<bool> tenues;
        if (! fr.empty())
            tenues = tirerTenues (demande, fr, static_cast<std::uint32_t> (essai) + 1, lnMotif);
        if (! grouper (demande, p, tenues.empty() ? nullptr : &tenues, false) || ! admis (demande, p))
        {
            p.erreur.clear();
            continue; // motif hors de la loi du catalogue : un autre essai
        }
        const bool boucle = p.boucle;
        const int n = static_cast<int> (c.evenements.size());
        auto [ou, neuf] = parMotif.try_emplace (tenues);
        auto& sm = ou->second;
        if (neuf)
        {
            sm.premiers = c.candidats (0);
            sm.seconds = c.candidats (1 % std::max (n, 1));
            std::vector<double> departs; // comme logTotal, dans le meme ordre : le meme total que le catalogue
            if (boucle)
            {
                auto brouillon = tableVide (c);
                sm.parCouple.assign (sm.premiers.size(), std::vector<double> (sm.seconds.size(), jamais));
                for (size_t i = 0; i < sm.premiers.size(); ++i)
                {
                    for (size_t j = 0; j < sm.seconds.size(); ++j)
                        if (sm.premiers[i] != sm.seconds[j])
                        {
                            sm.parCouple[i][j] = remonterBoucle (c, brouillon, sm.premiers[i], sm.seconds[j]);
                            departs.push_back (sm.parCouple[i][j]);
                        }
                    sm.parPremier.push_back (combiner (sm.parCouple[i], false));
                }
            }
            else
            {
                sm.lineaireSuite = remonterLineaire (c);
                for (int e : c.candidats (0))
                    departs.push_back (plus (c.poids (0, -1, -1, e), sm.lineaireSuite[0][c.rang (-1, e)]));
            }
            sm.total = combiner (departs, false);
        }
        if (sm.total == jamais)
            continue;

        std::vector<int> e (static_cast<size_t> (n), -1);
        const Sommes* suite = &sm.lineaireSuite;
        int depuis = 0;
        if (boucle)
        {
            const int i = choisir (sm.parPremier, false, u (0, essai));
            if (i < 0)
                continue;
            const int j = choisir (sm.parCouple[static_cast<size_t> (i)], false, u (1, essai));
            if (j < 0)
                continue;
            e[0] = sm.premiers[static_cast<size_t> (i)];
            e[1] = sm.seconds[static_cast<size_t> (j)];
            auto& table = sm.tables[{ static_cast<size_t> (i), static_cast<size_t> (j) }];
            if (table.empty())
            {
                table = tableVide (c);
                remonterBoucle (c, table, e[0], e[1]);
            }
            suite = &table;
            depuis = 2;
        }
        bool ok = true;
        for (int t = depuis; t < n && ok; ++t)
        {
            const int avant1 = t >= 1 ? e[static_cast<size_t> (t - 1)] : -1;
            const int avant2 = t >= 2 ? e[static_cast<size_t> (t - 2)] : -1;
            std::vector<double> valeurs;
            for (int x : c.candidats (t))
                valeurs.push_back (plus (c.poids (t, avant2, avant1, x), (*suite)[static_cast<size_t> (t)][c.rang (avant1, x)]));
            const int choix = choisir (valeurs, false, u (t, essai));
            ok = choix >= 0;
            if (ok)
                e[static_cast<size_t> (t)] = c.candidats (t)[static_cast<size_t> (choix)];
        }
        if (! ok)
            continue;
        auto trouvee = entree (demande, p, e, logProbabilite (c, e, boucle) + lnMotif, sm.total);
        if (! tete.count (trouvee.cases))
        {
            r.progression = std::move (trouvee);
            r.queue = true;
            return r;
        }
    }
    return r;
}

ChoixRang choisirAuRang (const Base& base, const Demande& demande, const Catalogue& liste, double rang, bool tirage)
{
    ChoixRang r;
    if (! liste || liste.progressions.empty())
    {
        r.erreur = liste.erreur.empty() ? "catalogue vide" : liste.erreur;
        return r;
    }
    if (! std::isfinite (rang))
        rang = 0.5;
    rang = std::clamp (rang, 0.0, 1.0);
    double u = rang;
    if (tirage)
    {
        const double bas = std::max (0.0, rang - fenetreRang), haut = std::min (1.0, rang + fenetreRang);
        Cle cle;
        cle.graine = demande.graine;
        cle.role = roleHarmonie;
        cle.section = demande.section;
        cle.usage = Usage::rang;
        u = bas + (haut - bas) * tirer (cle).unite();
    }
    r.position = u;
    // Segments mis bout a bout : [cumul avant ; cumul apres[ ; la position tombe dans le premier qui la depasse.
    double cumul = 0.0;
    const auto n = liste.progressions.size();
    for (size_t i = 0; i < n; ++i)
    {
        cumul += liste.progressions[i].part;
        if (u < cumul)
        {
            r.progression = liste.progressions[i];
            r.indice = static_cast<int> (i);
            return r;
        }
    }
    // Au-dela de la masse listee : la queue (liste complete, ou position au bout a l'arrondi pres : la derniere).
    if (liste.complet())
    {
        r.progression = liste.progressions.back();
        r.indice = static_cast<int> (n - 1);
        return r;
    }
    const auto q = tirerQueue (base, demande, liste);
    if (! q)
    {
        r.erreur = q.erreur;
        return r;
    }
    r.progression = q.progression;
    r.indice = q.queue ? -1 : static_cast<int> (n - 1);
    return r;
}

ScoresStyle scoresStyle (const Base& base, const Demande& demande, const std::vector<std::vector<Accord>>& progressions)
{
    ScoresStyle r;
    std::vector<std::vector<double>> ln (progressions.size()); // ln P_s, par progression puis par style
    for (const auto& profil : base.profils)
    {
        if (profil.style.empty())
            continue;
        r.profils.push_back (profil.id);
        r.noms.push_back (profil.style);
        Demande d = demande;
        d.styles.clear();
        d.profil = profil.id;
        d.surprise = 0.5;
        Preparation p;
        if (! preparer (base, d, p, false)) // aucune enumeration : un calcul par progression, pas de garde de cout
        {
            r.erreur = p.erreur;
            return r;
        }
        auto& c = *p.c;
        c.b = 1.0;
        c.maximum = false;
        c.denses.clear();
        const int n = static_cast<int> (c.evenements.size());
        for (size_t k = 0; k < progressions.size(); ++k)
        {
            const auto& accords = progressions[k];
            if (accords.size() != demande.cases.size())
            {
                r.erreur = "champ \"progressions[" + std::to_string (k) + "]\" : " + std::to_string (accords.size()) + " accords pour "
                           + std::to_string (demande.cases.size()) + " cases";
                return r;
            }
            // L'element de chaque evenement : celui qui a le symbole de l'accord de sa premiere case, s'il est la.
            std::vector<int> e (static_cast<size_t> (n), -1);
            bool connue = true;
            for (size_t i = 0; i < accords.size() && connue; ++i)
            {
                const auto t = static_cast<size_t> (p.evenementDe[i]);
                if (e[t] >= 0)
                    continue;
                const int symbole = p.modele.symbole (*p.s, accords[i]);
                for (int x = 0; x < c.taille() && symbole >= 0; ++x)
                    if (c.univers[static_cast<size_t> (x)].symbole == symbole)
                        e[t] = x;
                connue = e[t] >= 0;
            }
            // Le produit des probabilites, sans le terme propre des cases imposees de la demande (le meme accord pour
            // toutes les progressions notees ensemble : il pencherait toute la liste vers les styles qui l'aiment) ;
            // les transitions qui en partent comptent. Termes additionnes du plus petit au plus grand (logProbabilite).
            // Une case qui reprend l'accord d'avant (regle progression-repetition) ne compte pas : c'est le meme accord
            // tenu, le style se lit sur la suite des accords nouveaux. En boucle, une fin qui reprend le debut non plus.
            double total = connue ? 0.0 : jamais;
            if (connue)
            {
                std::vector<int> garde; // evenements gardes, dans l'ordre
                for (int t = 0; t < n; ++t)
                    if (garde.empty() || e[static_cast<size_t> (garde.back())] != e[static_cast<size_t> (t)])
                        garde.push_back (t);
                while (p.boucle && garde.size() > 1 && e[static_cast<size_t> (garde.back())] == e[static_cast<size_t> (garde.front())])
                    garde.pop_back();
                const int g = static_cast<int> (garde.size());
                const auto element = [&] (int j) { return e[static_cast<size_t> (garde[static_cast<size_t> (j)])]; };
                std::vector<double> termes;
                for (int j = 0; j < g && total != jamais; ++j)
                {
                    const int t = garde[static_cast<size_t> (j)];
                    if (! c.evenements[static_cast<size_t> (t)].libre)
                        continue;
                    int avant1 = -1, avant2 = -1;
                    if (p.boucle && g >= 2)
                    {
                        avant1 = element ((j - 1 + g) % g);
                        avant2 = element ((j - 2 + 2 * g) % g);
                    }
                    else
                    {
                        avant1 = j >= 1 ? element (j - 1) : -1;
                        avant2 = j >= 2 ? element (j - 2) : -1;
                    }
                    const double w = c.poidsStyle (t, avant2, avant1, element (j));
                    if (w == jamais)
                        total = jamais;
                    else
                        termes.push_back (w);
                }
                if (total != jamais)
                {
                    std::sort (termes.begin(), termes.end());
                    for (double w : termes)
                        total += w;
                }
            }
            ln[k].push_back (total);
        }
    }
    // Score : P_s divise par la moyenne des P_t, calcule en logarithmes (les P sont tres petites sur de longs cycles).
    const double nombre = static_cast<double> (r.profils.size());
    for (const auto& valeurs : ln)
    {
        const double moyenne = combiner (valeurs, false) - logarithme (nombre);
        std::vector<double> scores;
        for (double v : valeurs)
            scores.push_back (v == jamais || moyenne == jamais ? 0.0 : exponentielle (v - moyenne));
        r.scores.push_back (std::move (scores));
    }
    return r;
}

std::vector<int> filtrerStyle (const ScoresStyle& scores, int style, double seuil)
{
    std::vector<int> r;
    for (size_t k = 0; k < scores.scores.size(); ++k)
    {
        const auto& v = scores.scores[k];
        if (style < 0 || static_cast<size_t> (style) >= v.size() || v[static_cast<size_t> (style)] >= seuil)
            r.push_back (static_cast<int> (k));
    }
    return r;
}
}
