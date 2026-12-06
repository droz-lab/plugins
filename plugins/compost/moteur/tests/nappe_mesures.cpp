// Mesures de la nappe (chaine 6, etape AN ; regle 17 de paliers/CHAINE-6.md : un test de MESURE). Chaque recette de
// recettes/ecoute/ (systeme de douze pas, sorties par roles) est composee avec la nappe par defaut (4 voix, ouverte,
// tenue, autour). AVANT (moteur 0.31.0, Compost 0.1.31 : pas de nappe) : pour tenir une nappe, on posait les accords
// eux-memes, plaques et tenus (la realisation, voix d'accord sans la basse posee). APRES : la nappe.
// Mesures, case par case :
// - ecart : voix du haut moins voix du bas (demi-tons), en moyenne ;
// - deplacement : demi-tons parcourus par voix et par changement d'accord (voix triees, retour au debut compris) ;
// - sons complets : part des cases ou sonnent tous les sons de l'accord ;
// - notes communes tenues : part des voix qui gardent leur hauteur d'un accord au suivant et ne sont pas rejouees ;
// - duree moyenne d'une note, en noires ;
// - registre : part des notes entre sol2 et mi6 ; grave : part des cases dont la voix du bas est sous sol2 (43).
// Usage : compost_moteur_nappe_mesures <savoir> <recettes> [--verifier]. Avec --verifier (echec = code 1) : au moins 20
// recettes ; sons complets, registre et determinisme a 100 % ; ecart moyen d'au moins une octave ; deplacement moyen
// de 3 demi-tons au plus ; duree moyenne plus longue que celle des accords.
#include "compost/lignes.h"
#include "compost/recette.h"
#include "compost/savoir.h"
#include "compost/version.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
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

int classe (int h) { return ((h % 12) + 12) % 12; }

struct Cumul
{
    double ecart = 0.0, deplacement = 0.0, duree = 0.0;
    int hauteurs = 0, cases = 0, changements = 0, complets = 0, communes = 0, tenues = 0, notes = 0, dansRegistre = 0, graves = 0;
    void ajouter (const Cumul& c)
    {
        ecart += c.ecart;
        deplacement += c.deplacement;
        duree += c.duree;
        cases += c.cases;
        hauteurs += c.hauteurs;
        changements += c.changements;
        complets += c.complets;
        communes += c.communes;
        tenues += c.tenues;
        notes += c.notes;
        dansRegistre += c.dansRegistre;
        graves += c.graves;
    }
};

// "disp" : par case, les hauteurs triees ; "tenir" : une voix qui garde sa hauteur n'est pas rejouee ; "sons" : par case,
// les classes de l'accord ; npc : noires par case.
Cumul mesurerSuite (const std::vector<std::vector<int>>& disp, const std::vector<std::set<int>>& sons, double npc, bool tenir, bool boucle)
{
    Cumul x;
    const size_t n = disp.size();
    std::vector<double> longueur; // par note jouee, sa duree
    std::vector<int> notesOuvertes;
    for (size_t k = 0; k < n; ++k)
    {
        const auto& d = disp[k];
        if (d.empty())
            continue;
        ++x.cases;
        x.hauteurs += static_cast<int> (d.size());
        x.ecart += d.back() - d.front();
        std::set<int> ici;
        for (int h : d)
        {
            ici.insert (classe (h));
            x.dansRegistre += h >= 43 && h <= 88 ? 1 : 0;
        }
        x.graves += d.front() < 43 ? 1 : 0;
        bool complet = true;
        for (int s : sons[k])
            complet = complet && ici.count (s) > 0;
        x.complets += complet ? 1 : 0;
        if (k + 1 < n || boucle)
        {
            const auto& e = disp[(k + 1) % n];
            for (size_t v = 0; v < d.size() && v < e.size(); ++v)
            {
                x.deplacement += std::abs (d[v] - e[v]);
                ++x.changements;
                if (d[v] == e[v])
                {
                    ++x.communes;
                    x.tenues += tenir && k + 1 < n ? 1 : 0;
                }
            }
        }
        // Durees : une note par voix et par case, prolongee si tenue.
        for (size_t v = 0; v < d.size(); ++v)
        {
            if (tenir && k > 0 && v < disp[k - 1].size() && disp[k - 1][v] == d[v] && ! longueur.empty() && v < notesOuvertes.size())
            {
                longueur[static_cast<size_t> (notesOuvertes[v])] += npc;
                continue;
            }
            if (notesOuvertes.size() <= v)
                notesOuvertes.resize (v + 1, -1);
            notesOuvertes[v] = static_cast<int> (longueur.size());
            longueur.push_back (npc);
        }
    }
    for (double l : longueur)
        x.duree += l;
    x.notes = static_cast<int> (longueur.size());
    return x;
}

std::string pc (int a, int b) { return b <= 0 ? "-" : std::to_string (static_cast<int> (std::lround (100.0 * a / b))) + " %"; }
std::string un (double v)
{
    char t[32];
    std::snprintf (t, sizeof t, "%.1f", v);
    return t;
}
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_nappe_mesures <savoir> <recettes> [--verifier]\n");
        return 2;
    }
    const bool verifier = argc > 3 && std::string (argv[3]) == "--verifier";
    const Base base = chargerBase (argv[1]);
    if (! base.erreurs.empty())
    {
        std::fprintf (stderr, "base illisible : %s\n", base.erreurs.front().c_str());
        return 2;
    }
    std::vector<fs::path> fichiers;
    for (const auto& e : fs::recursive_directory_iterator (fs::path (argv[2]) / "ecoute"))
        if (e.path().extension() == ".json")
            fichiers.push_back (e.path());
    std::sort (fichiers.begin(), fichiers.end());
    Cumul avant, apres, serree, large;
    int recettes = 0, echecs = 0, deterministes = 0;
    std::string detail;
    for (const auto& p : fichiers)
    {
        const auto lu = lireRecette (base, lire (p));
        if (! lu || lu.valeur->sorties != Sorties::roles)
            continue;
        Recette r = *lu.valeur;
        r.roles.nappe = true;
        r.roles.reglagesNappe = {};
        const auto c = composer (base, r);
        if (! c)
        {
            // Un systeme autre que douze pas ne fait pas de lignes : la recette n'est pas comptee.
            if (c.erreur.find ("douze pas") == std::string::npos)
            {
                ++echecs;
                detail += "  echec : " + p.filename().string() + " : " + c.erreur + "\n";
            }
            continue;
        }
        ++recettes;
        const double npc = static_cast<double> (r.temps) / r.accordsParMesure;
        // Les sons de chaque accord (realisation, et basse de l'accord en basse libre).
        std::vector<std::set<int>> sons (c.accords.size());
        std::vector<std::vector<int>> accords (c.accords.size());
        const int premiere = premiereVoixAccords (c);
        for (size_t k = 0; k < c.accords.size(); ++k)
        {
            const auto& h = c.realisation.hauteurs[k];
            for (int x : h)
                sons[k].insert (classe (x));
            if (c.basseLibre && k < c.basseDe.size())
                sons[k].insert (classe (c.basseDe[k]));
            for (size_t v = static_cast<size_t> (premiere); v < h.size(); ++v)
                accords[k].push_back (h[v]);
            std::sort (accords[k].begin(), accords[k].end());
        }
        // Les sons de l'accord lui-meme (une quinte omise par la realisation compte) : ceux de la nappe a 6 voix serree.
        auto rn = r.roles.reglagesNappe;
        const auto disp = dispositionsNappe (base, c, rn);
        const auto encore = composer (base, r);
        deterministes += encore && encore.nappe.notes == c.nappe.notes ? 1 : 0;
        avant.ajouter (mesurerSuite (accords, sons, npc, false, r.boucle));
        apres.ajouter (mesurerSuite (disp, sons, npc, true, r.boucle));
        rn.ouverture = OuvertureNappe::serree;
        serree.ajouter (mesurerSuite (dispositionsNappe (base, c, rn), sons, npc, true, r.boucle));
        rn.ouverture = OuvertureNappe::large;
        large.ajouter (mesurerSuite (dispositionsNappe (base, c, rn), sons, npc, true, r.boucle));
    }
    const auto ligne = [] (const char* nom, const std::string& a, const std::string& b, const std::string& s, const std::string& l)
    { return std::string ("| ") + nom + " | " + a + " | " + b + " | " + s + " | " + l + " |\n"; };
    const auto ecart = [] (const Cumul& c) { return c.cases > 0 ? c.ecart / c.cases : 0.0; };
    const auto depl = [] (const Cumul& c) { return c.changements > 0 ? c.deplacement / c.changements : 0.0; };
    const auto duree = [] (const Cumul& c) { return c.notes > 0 ? c.duree / c.notes : 0.0; };
    std::string t = "Nappe (etape AN), moteur " + std::string (versionMoteur) + " : " + std::to_string (recettes) + " recettes d'ecoute\n\n";
    t += "| Mesure (toutes les recettes) | Avant : les accords tenus (0.1.31) | Apres : nappe 4 voix ouverte tenue | Nappe serree | Nappe large |\n";
    t += "|---|---|---|---|---|\n";
    t += ligne ("Ecart moyen voix du haut - voix du bas (demi-tons)", un (ecart (avant)), un (ecart (apres)), un (ecart (serree)), un (ecart (large)));
    t += ligne ("Deplacement moyen par voix et par changement (demi-tons)", un (depl (avant)), un (depl (apres)), un (depl (serree)), un (depl (large)));
    t += ligne ("Cases ou sonnent tous les sons de l'accord", pc (avant.complets, avant.cases), pc (apres.complets, apres.cases), pc (serree.complets, serree.cases), pc (large.complets, large.cases));
    t += ligne ("Voix qui gardent leur note d'un accord au suivant", pc (avant.communes, avant.changements), pc (apres.communes, apres.changements), pc (serree.communes, serree.changements), pc (large.communes, large.changements));
    t += ligne ("... tenues sans etre rejouees", "0 % (rejouees)", pc (apres.tenues, apres.changements), pc (serree.tenues, serree.changements), pc (large.tenues, large.changements));
    t += ligne ("Duree moyenne d'une note (noires)", un (duree (avant)), un (duree (apres)), un (duree (serree)), un (duree (large)));
    t += ligne ("Notes entre sol2 et mi6", pc (avant.dansRegistre, avant.hauteurs), pc (apres.dansRegistre, apres.hauteurs), pc (serree.dansRegistre, serree.hauteurs), pc (large.dansRegistre, large.hauteurs));
    t += ligne ("Cases dont la voix du bas est sous sol2", pc (avant.graves, avant.cases), pc (apres.graves, apres.cases), pc (serree.graves, serree.cases), pc (large.graves, large.cases));
    t += "\nMeme recette, meme nappe : " + pc (deterministes, recettes) + "\n";
    t += "(Avant : voix d'accord sans la basse posee.)\n";
    if (! detail.empty())
        t += "\n" + detail;
    bool ok = true;
    if (verifier)
    {
        ok = recettes >= 20 && echecs == 0 && apres.complets == apres.cases && serree.complets == serree.cases && large.complets == large.cases
             && apres.dansRegistre == apres.hauteurs && deterministes == recettes && ecart (apres) >= 12.0 && depl (apres) <= 3.0
             && depl (serree) <= 3.0 && duree (apres) > duree (avant);
        t += std::string ("\nobjectifs de l'etape AN : ") + (ok ? "atteints" : "PAS ATTEINTS") + "\n";
    }
    std::fputs (t.c_str(), stdout);
    return ok ? 0 : 1;
}
