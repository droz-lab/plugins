// Mesures des ornements d'accords (chaine 6, etape AF ; regle 17 de paliers/CHAINE-6.md : un test de MESURE).
// Pour chaque recette de recettes/ecoute/ (accords seuls, son motif ou le plaque, comme l'export), AVANT (sans ornement)
// puis APRES, chaque type a 30, 60 et 100 % :
// - part des accords ornes (la quantite demandee, moins les accords ou l'ornement ne se pose pas) ;
// - notes etrangeres a l'accord dans la voix du haut aux changements d'accord (temps forts) : 0 avant ; l'appoggiature
//   en pose, resolue par degre descendant dans l'accord (part des appoggiatures resolues ainsi) ;
// - notes ajoutees : dans la gamme, jamais doublees, ecart moyen a la note de l'accord la plus proche (demi-tons) ;
// - anticipations : une croche avant l'accord, la note du haut de l'accord suivant ;
// - attaques de la voix du haut par accord (l'ornement en ajoute au plus une).
// Usage : compost_moteur_ornements <savoir> <recettes> [--verifier]. Avec --verifier, objectifs de l'etape AF (echec =
// code 1) : 0 % ne change aucune note ; chaque contrainte tenue a 100 % (resolutions, gamme, aucune doublure, dates) ;
// part des accords ornes croissante avec la quantite, au moins 0,6 a 100 % pour l'appoggiature et la note ajoutee,
// a 0,1 pres de la quantite a 30 % (appoggiature).
#include "compost/ornements.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace
{
using namespace compost;
namespace fs = std::filesystem;

std::string lire (const fs::path& p)
{
    std::ifstream f (p, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

struct Somme
{
    int accords = 0, ornes = 0;
    int etrangeres = 0, changements = 0;
    int appoggiatures = 0, resolues = 0;
    int ajoutees = 0, dansGamme = 0, doublees = 0;
    double ecart = 0.0;
    int anticipations = 0, justes = 0;
    int attaquesDessus = 0;
};

std::vector<int> gammeDe (const Base& base, const Recette& r)
{
    const auto* mode = base.mode (r.mode);
    const auto* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (s == nullptr || s->periode != 12)
        return {};
    const auto t = s->lireNote (r.tonique);
    if (! t)
        return {};
    std::vector<int> g;
    for (int x : mode->gamme.classes())
        g.push_back ((x + s->classeNote (*t)) % 12);
    return g;
}

bool dans (const std::vector<int>& g, int h) { return std::find (g.begin(), g.end(), ((h % 12) + 12) % 12) != g.end(); }

void mesurer (const Base& base, const Composition& c, const ReglagesOrnements& ro, Somme& s, bool& inchange)
{
    const auto& r = c.recette;
    const auto gamme = gammeDe (base, r);
    if (gamme.empty() || c.basseLibre)
        return;
    const double parCase = static_cast<double> (r.temps) / r.accordsParMesure;
    const Motif* motif = r.motif.empty() ? nullptr : base.motif (r.motif);
    MotifCompile jeu = motif != nullptr ? compiler (*motif) : MotifCompile {};
    if (jeu.frappes.empty())
        jeu.frappes.push_back ({ 0.0, 1.0, voixToutes, forceAttaque });
    std::vector<AccordRythme> accords;
    for (size_t k = 0; k < c.accords.size(); ++k)
    {
        if (! accords.empty() && k > 0 && c.accords[k] == c.accords[k - 1] && c.realisation.hauteurs[k] == c.realisation.hauteurs[k - 1])
        {
            accords.back().duree += parCase;
            continue;
        }
        accords.push_back ({ &jeu, c.realisation.hauteurs[k], static_cast<double> (k) * parCase, parCase });
    }
    const auto notes = rythmerAccords (accords, false, voixToutes & ~1u);
    const auto o = orner (notes, accords, gamme, ro);
    if (ro.quantite <= 0.0 && o.notes != notes)
        inchange = false;
    s.accords += static_cast<int> (accords.size());
    std::vector<bool> orne (accords.size(), false);
    for (const auto& x : o.ornements)
        orne[static_cast<size_t> (x.accord)] = true;
    for (bool b : orne)
        s.ornes += b ? 1 : 0;
    for (size_t i = 0; i < accords.size(); ++i)
    {
        const auto& a = accords[i];
        const int tv = static_cast<int> (a.hauteurs.size()) - 1;
        for (const auto& n : o.notes)
        {
            if (n.voix != tv || n.debut < a.debut - 1.0e-9 || n.debut >= a.debut + a.duree - 1.0e-9)
                continue;
            ++s.attaquesDessus;
            if (std::abs (n.debut - a.debut) < 1.0e-9)
            {
                ++s.changements;
                bool accord = false;
                for (int h : a.hauteurs)
                    accord = accord || (h - n.hauteur) % 12 == 0;
                s.etrangeres += accord ? 0 : 1;
            }
        }
    }
    for (const auto& x : o.ornements)
    {
        const auto& a = accords[static_cast<size_t> (x.accord)];
        if (x.type == TypeOrnement::appoggiature)
        {
            ++s.appoggiatures;
            bool resolue = false;
            for (const auto& n : o.notes)
                resolue = resolue || (n.hauteur == x.reelle && n.debut >= x.fin - 1.0e-9 && n.debut < a.debut + a.duree && x.hauteur - x.reelle >= 1
                                      && x.hauteur - x.reelle <= 2);
            s.resolues += resolue ? 1 : 0;
        }
        else if (x.type == TypeOrnement::ajoutee)
        {
            ++s.ajoutees;
            s.dansGamme += dans (gamme, x.hauteur) ? 1 : 0;
            int ecart = 128;
            for (int h : a.hauteurs)
            {
                ecart = std::min (ecart, std::abs (h - x.hauteur));
                s.doublees += h == x.hauteur ? 1 : 0;
            }
            s.ecart += ecart;
        }
        else
        {
            ++s.anticipations;
            s.justes += std::abs (x.debut - (a.debut - ro.avance)) < 1.0e-9 && x.hauteur == a.hauteurs.back() ? 1 : 0;
        }
    }
}

std::string f2 (double x)
{
    char b[32];
    std::snprintf (b, sizeof b, "%.2f", x);
    return b;
}
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_ornements <savoir> <recettes> [--verifier]\n");
        return 2;
    }
    const bool verifier = argc > 3 && std::string (argv[3]) == "--verifier";
    const Base base = chargerBase (argv[1]);
    if (! base.erreurs.empty())
    {
        std::fprintf (stderr, "base illisible : %s\n", base.erreurs.front().c_str());
        return 2;
    }
    int echecs = 0;
    const auto echec = [&] (const std::string& m) {
        std::printf ("ECHEC : %s\n", m.c_str());
        ++echecs;
    };
    std::vector<Composition> compositions;
    std::vector<fs::path> fichiers;
    for (const auto& e : fs::directory_iterator (fs::path (argv[2]) / "ecoute"))
        if (e.path().extension() == ".json")
            fichiers.push_back (e.path());
    std::sort (fichiers.begin(), fichiers.end());
    for (const auto& p : fichiers)
        if (const auto lu = lireRecette (base, lire (p)))
            if (auto c = composer (base, *lu.valeur))
                compositions.push_back (std::move (c));

    std::printf ("## Ornements d'accords sur %d recettes d'ecoute (accords seuls, motif de la recette)\n\n"
                 "| Type | Quantite | Accords ornes | Voix du haut etrangere aux changements | Attaques du haut par accord | Appoggiatures resolues par degre | Notes ajoutees dans la gamme / doublees / ecart moyen | Anticipations a la croche |\n"
                 "|---|---|---|---|---|---|---|---|\n",
                 static_cast<int> (compositions.size()));
    const char* noms[] = { "appoggiature", "note ajoutee", "anticipation", "les trois" };
    bool inchange = true;
    {
        Somme s;
        ReglagesOrnements ro;
        for (const auto& c : compositions)
        {
            ro.graine = c.recette.graine;
            mesurer (base, c, ro, s, inchange);
        }
        std::printf ("| avant (aucun) | 0 %% | %s | %s | %s | - | - | - |\n", f2 (s.ornes / std::max (1.0, 1.0 * s.accords)).c_str(),
                     f2 (s.etrangeres / std::max (1.0, 1.0 * s.changements)).c_str(), f2 (s.attaquesDessus / std::max (1.0, 1.0 * s.accords)).c_str());
        if (s.ornes != 0 || s.etrangeres != 0)
            echec ("avant : des ornements sans quantite");
    }
    if (! inchange)
        echec ("quantite 0 : des notes ont change");
    for (int t = 0; t < nbTypesOrnement; ++t)
    {
        double avant = -1.0;
        for (const double q : { 0.3, 0.6, 1.0 })
        {
            Somme s;
            ReglagesOrnements ro;
            ro.type = static_cast<TypeOrnement> (t);
            ro.quantite = q;
            for (const auto& c : compositions)
            {
                ro.graine = c.recette.graine;
                mesurer (base, c, ro, s, inchange);
            }
            const double part = s.ornes / std::max (1.0, 1.0 * s.accords);
            std::printf ("| %s | %d %% | %s | %s | %s | %s | %s | %s |\n", noms[t], static_cast<int> (std::lround (q * 100)), f2 (part).c_str(),
                         f2 (s.etrangeres / std::max (1.0, 1.0 * s.changements)).c_str(), f2 (s.attaquesDessus / std::max (1.0, 1.0 * s.accords)).c_str(),
                         s.appoggiatures > 0 ? (std::to_string (s.resolues) + " / " + std::to_string (s.appoggiatures)).c_str() : "-",
                         s.ajoutees > 0 ? (std::to_string (s.dansGamme) + " / " + std::to_string (s.doublees) + " / " + f2 (s.ecart / s.ajoutees)).c_str() : "-",
                         s.anticipations > 0 ? (std::to_string (s.justes) + " / " + std::to_string (s.anticipations)).c_str() : "-");
            if (s.resolues != s.appoggiatures)
                echec (std::string (noms[t]) + " : appoggiature non resolue par degre");
            if (s.dansGamme != s.ajoutees || s.doublees != 0)
                echec (std::string (noms[t]) + " : note ajoutee hors gamme ou doublee");
            if (s.justes != s.anticipations)
                echec (std::string (noms[t]) + " : anticipation mal placee");
            if (part < avant - 1.0e-9)
                echec (std::string (noms[t]) + " : part des accords ornes qui baisse quand la quantite monte");
            avant = part;
            if (q == 1.0 && t <= 1 && part < 0.6)
                echec (std::string (noms[t]) + " : moins de 60 % d'accords ornes a 100 %");
            if (q == 0.3 && t == 0 && std::abs (part - q) > 0.1)
                echec ("appoggiature : a 30 %, part des accords ornes trop loin de la quantite (" + f2 (part) + ")");
        }
    }
    std::printf ("\n%s\n", echecs == 0 ? "objectifs de l'etape AF tenus" : "objectifs de l'etape AF NON tenus");
    return verifier && echecs > 0 ? 1 : 0;
}
