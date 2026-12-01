#include "compost/progression.h"

#include "compost/calcul.h"
#include "compost/hasard.h"
#include "compost/modele.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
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

    double poids (int t, int avant2, int avant1, int element)
    {
        const double v = ligne (t, avant2, avant1).ln[static_cast<size_t> (element)];
        return v == jamais ? jamais : b * v;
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

// Progression jouee une fois. Rend faux si rien ne respecte les contraintes.
bool lineaire (const Demande& d, Calcul& c, std::vector<int>& choisis)
{
    const int n = static_cast<int> (c.evenements.size());
    const int m = c.taille();
    std::vector<std::vector<double>> suite (static_cast<size_t> (n), std::vector<double> (static_cast<size_t> ((m + 1) * m), jamais));
    const std::vector<int> debut { -1 };
    for (int t = n - 1; t >= 0; --t)
        for (int avant : (t == 0 ? debut : c.candidats (t - 1)))
            for (int courant : c.candidats (t))
            {
                if (t == n - 1)
                {
                    suite[static_cast<size_t> (t)][c.rang (avant, courant)] = 0.0;
                    continue;
                }
                std::vector<double> valeurs;
                for (int apres : c.candidats (t + 1))
                    valeurs.push_back (plus (c.poids (t + 1, avant, courant, apres), suite[static_cast<size_t> (t + 1)][c.rang (courant, apres)]));
                suite[static_cast<size_t> (t)][c.rang (avant, courant)] = combiner (valeurs, c.maximum);
            }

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
    const int m = c.taille();
    std::vector<std::vector<double>> suite (static_cast<size_t> (n), std::vector<double> (static_cast<size_t> ((m + 1) * m), jamais));

    // Le poids de toutes les boucles qui commencent par (premier, second).
    const auto remonter = [&] (int premier, int second) {
        for (int t = n - 1; t >= 1; --t)
            for (int avant : c.candidats (t - 1))
                for (int courant : c.candidats (t))
                {
                    double valeur = jamais;
                    if (t == n - 1)
                        valeur = plus (c.poids (0, avant, courant, premier), c.poids (1, courant, premier, second));
                    else
                    {
                        std::vector<double> valeurs;
                        for (int apres : c.candidats (t + 1))
                            valeurs.push_back (plus (c.poids (t + 1, avant, courant, apres), suite[static_cast<size_t> (t + 1)][c.rang (courant, apres)]));
                        valeur = combiner (valeurs, c.maximum);
                    }
                    suite[static_cast<size_t> (t)][c.rang (avant, courant)] = valeur;
                }
        return suite[1][c.rang (premier, second)];
    };

    const auto& premiers = c.candidats (0);
    const auto& seconds = c.candidats (1);
    std::vector<std::vector<double>> total (premiers.size(), std::vector<double> (seconds.size(), jamais));
    std::vector<double> parPremier;
    for (size_t i = 0; i < premiers.size(); ++i)
    {
        for (size_t j = 0; j < seconds.size(); ++j)
            if (premiers[i] != seconds[j])
                total[i][j] = remonter (premiers[i], seconds[j]);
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
    remonter (choisis[0], choisis[1]);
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
}

Progression progression (const Base& base, const Demande& d)
{
    Progression r;
    const auto refuser = [&] (const std::string& champ, const std::string& message) {
        r.erreur = "champ \"" + champ + "\" : " + message;
        r.pas.clear();
        return r;
    };

    const auto* profil = base.profil (d.profil);
    if (profil == nullptr)
        return refuser ("profil", "\"" + d.profil + "\" : profil inconnu");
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

    // Le modele du profil : ses tables, lues dans le vocabulaire demande.
    const char* vocabulaire = d.sons == 3 ? "triades" : "accords";
    std::vector<const Comptage*> comptages;
    for (const auto& id : profil->tables)
    {
        const auto* table = base.table (id);
        const auto* comptage = table != nullptr ? table->comptage (vocabulaire) : nullptr;
        if (comptage == nullptr)
            return refuser ("profil", "la table \"" + id + "\" n'a pas de comptage \"" + vocabulaire + "\"");
        comptages.push_back (comptage);
    }
    std::string erreurModele;
    const auto modele = Modele::depuis (*s, comptages, &erreurModele);
    if (! erreurModele.empty())
        return refuser ("profil", erreurModele);

    Calcul c { *s, modele, {}, {}, d.surprise == 0.0, 1.0, {} };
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

    // Les cases, regroupees en evenements.
    std::vector<int> evenementDe (d.cases.size(), 0);
    std::vector<bool> tenue (d.cases.size(), false);
    std::vector<Accord> ecrits (d.cases.size());
    std::vector<int> imposes; // element impose de chaque evenement, -1 s'il est libre
    for (size_t i = 0; i < d.cases.size(); ++i)
    {
        Evenement e;
        e.premiereCase = static_cast<int> (i);
        int impose = -1;
        if (d.cases[i] != "?")
        {
            const auto lu = lireAccord (*s, mode->degres, d.cases[i]);
            if (! lu)
                return refuser ("cases[" + std::to_string (i) + "]", "\"" + d.cases[i] + "\" : " + lu.erreur);
            impose = element (*lu.valeur, false);
            if (impose < 0)
                return refuser ("cases[" + std::to_string (i) + "]", "\"" + d.cases[i] + "\" : accord hors du vocabulaire du profil");
            ecrits[i] = *lu.valeur;
            e.libre = false;
            e.ecrit = *lu.valeur;
            if (! imposes.empty() && imposes.back() == impose)
            {
                evenementDe[i] = static_cast<int> (imposes.size()) - 1;
                tenue[i] = true;
                continue;
            }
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
                r.remarques.push_back ("le mode ne construit aucun accord sur son premier degre : le depart est libre");
            else
                e.candidats = std::move (surTonique);
        }
    }

    const bool boucle = d.boucle && n >= 2;
    // Garde de cout : le calcul parcourt (accords possibles)^3 par evenement, et en boucle une fois par
    // couple de depart. Au-dela, on refuse plutot que de bloquer plusieurs secondes.
    {
        const double departs = boucle ? static_cast<double> (c.candidats (0).size()) * static_cast<double> (c.candidats (1).size()) : 1.0;
        const double combinaisons = departs * n * static_cast<double> (c.taille()) * c.taille() * c.taille();
        if (combinaisons > 3.0e7)
            return refuser ("cases", "trop de combinaisons (" + std::to_string (c.taille()) + " accords possibles sur " + std::to_string (n)
                                         + " cases) : raccourcir la section, imposer des accords ou reduire les emprunts");
    }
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
    if (profil->tables.empty())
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
}
