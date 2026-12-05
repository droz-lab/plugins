// Mesures de la modulation (chaine 6, etape AI ; regle 17 de paliers/CHAINE-6.md : un test de MESURE).
// Chaque recette de recettes/ecoute/ (sa premiere section) donne le ton principal ; elle est rejouee dans chacun des
// huit tons voisins, AVANT (la partie seulement transposee, sans passage : ce que faisait le plugin avec une Tonique par
// partie) puis APRES (passage pivot, puis dominante, retour au ton principal). Mesures, par ton voisin :
// - entree : notes du premier accord de la partie hors de la gamme du ton principal (0 : l'oreille passe sans heurt ;
//   Open Music Theory : le pivot est commun aux deux tons), et part des premiers accords communs aux deux gammes ;
// - etabli : part des parties ou la dominante du nouveau ton va a sa tonique (la cadence qui etablit le ton) ;
// - retour : part des parties dont la derniere case est la dominante (majeure) du ton principal (la partie suivante
//   entre sur une cadence).
// Usage : compost_moteur_modulation <savoir> <recettes> [--verifier]. Avec --verifier, objectifs de l'etape AI (echec =
// code 1) : apres, retour 100 % (cycles de 3 cases et plus), etabli 100 % (pivot et dominante) ; apres pivot, notes
// hors du ton principal a l'entree en moyenne au plus la moitie d'avant pour les tons voisins (une alteration), et
// premier accord commun aux deux gammes dans 100 % des cycles de 4 cases et plus quand un pivot existe ; aucune composition qui echoue.
#include "compost/accords.h"
#include "compost/modulation.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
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

int c12 (int x) { return ((x % 12) + 12) % 12; }

struct Cumul
{
    int parties = 0, horsEntree = 0, communs = 0, etablis = 0, retours = 0, longs = 0, communsLongs = 0, retoursPossibles = 0, echecs = 0;
    void ajouter (const Cumul& o)
    {
        parties += o.parties; horsEntree += o.horsEntree; communs += o.communs; etablis += o.etablis; retours += o.retours;
        longs += o.longs; communsLongs += o.communsLongs; retoursPossibles += o.retoursPossibles; echecs += o.echecs;
    }
};

double pc (int a, int b) { return b > 0 ? 100.0 * a / b : 0.0; }
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_modulation <savoir> <recettes> [--verifier]\n");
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
    std::vector<fs::path> fichiers;
    for (const auto& e : fs::directory_iterator (fs::path (argv[2]) / "ecoute"))
        if (e.path().extension() == ".json")
            fichiers.push_back (e.path());
    std::sort (fichiers.begin(), fichiers.end());

    const TonVoisin voisins[] { TonVoisin::dominante, TonVoisin::sousDominante, TonVoisin::relatif, TonVoisin::relatifDominante,
                                TonVoisin::relatifSousDominante, TonVoisin::homonyme, TonVoisin::demiTon, TonVoisin::ton };
    const char* const manieres[] { "avant", "pivot", "dominante" };
    std::map<std::pair<int, int>, Cumul> table; // (ton voisin, maniere)
    int recettes = 0;
    for (const auto& p : fichiers)
    {
        const auto lu = lireRecette (base, lire (p));
        if (! lu || lu.valeur->sections.empty())
            continue;
        Recette r0 = *lu.valeur;
        r0.sections.resize (1);
        const auto* mode0 = base.mode (r0.mode);
        const auto* s = mode0 != nullptr ? base.systeme (mode0->systeme) : nullptr;
        const auto ton0 = s != nullptr ? s->lireNote (r0.tonique) : std::nullopt;
        if (s == nullptr || ! ton0 || s->periode != 12 || mode0->degres.size() < 7)
            continue;
        ++recettes;
        const Tonalite principal { s->classeNote (*ton0), mode0->id };
        for (int v = 0; v < static_cast<int> (std::size (voisins)); ++v)
        {
            const auto cible = tonDe (base, principal, voisins[v]);
            const auto* mc = cible ? base.mode (cible->mode) : nullptr;
            const auto tc = mc != nullptr ? toniqueSimple (*s, *mc, cible->classe) : std::nullopt;
            if (! tc)
                continue;
            for (int m = 0; m < 3; ++m)
            {
                Recette r = r0;
                r.tonique = s->nomNote (*tc);
                r.mode = mc->id;
                const int cycle = static_cast<int> (demandeDe (r, 0).cases.size());
                if (m > 0)
                {
                    auto& sec = r.sections[0];
                    sec.module = true;
                    sec.depuis = principal;
                    sec.passage = m == 1 ? Passage::pivot : Passage::dominante;
                    sec.retour = true;
                    sec.passages = casesDePassage (base, *cible, principal, sec.passage, true, cycle, r.sons);
                }
                const auto c = composer (base, r);
                Cumul& t = table[{ v, m }];
                if (! c || c.accords.empty())
                {
                    ++t.echecs;
                    continue;
                }
                ++t.parties;
                const auto abs = [&] (size_t i) {
                    std::vector<int> cl;
                    for (const int x : classesAccord (*s, c.accords[i]))
                        cl.push_back (c12 (x + cible->classe));
                    return cl;
                };
                const auto premier = abs (0);
                int hors = 0;
                bool commun = true;
                for (const int x : premier)
                {
                    hors += mode0->gamme.contient (c12 (x - principal.classe)) ? 0 : 1;
                    commun = commun && mode0->gamme.contient (c12 (x - principal.classe)) && mc->gamme.contient (c12 (x - cible->classe));
                }
                t.horsEntree += hors;
                t.communs += commun ? 1 : 0;
                if (cycle >= 4 && ! pivotEntre (base, *cible, principal, false).empty()) // un pivot existe
                {
                    ++t.longs;
                    t.communsLongs += commun ? 1 : 0;
                }
                // Etabli : un accord majeur sur la dominante du nouveau ton suivi de sa tonique (dans le cycle).
                bool etabli = false;
                for (int i = 0; i + 1 < cycle && i + 1 < static_cast<int> (c.accords.size()); ++i)
                {
                    const auto a = abs (static_cast<size_t> (i)), b = abs (static_cast<size_t> (i + 1));
                    const int dom = c12 (cible->classe + 7);
                    etabli = etabli || (! a.empty() && ! b.empty() && a.front() == dom && std::find (a.begin(), a.end(), c12 (dom + 4)) != a.end()
                                        && b.front() == cible->classe);
                }
                t.etablis += etabli ? 1 : 0;
                // Retour : derniere case du cycle = dominante majeure du ton principal.
                const auto fin = abs (static_cast<size_t> (cycle - 1));
                const int domP = c12 (principal.classe + 7);
                const bool retour = ! fin.empty() && fin.front() == domP && std::find (fin.begin(), fin.end(), c12 (domP + 4)) != fin.end();
                t.retours += retour ? 1 : 0;
                t.retoursPossibles += cycle >= 3 ? 1 : 0;
            }
        }
    }

    std::printf ("## Modulation : %d recettes d'ecoute, rejouees dans chaque ton voisin de leur ton (premiere section)\n\n", recettes);
    std::printf ("| Ton de la partie | Maniere | Parties | Notes hors du ton principal au 1er accord (moyenne) | 1er accord commun aux deux tons | Nouveau ton etabli (V -> I) | Retour (derniere case = V du ton principal) |\n"
                 "|---|---|---|---|---|---|---|\n");
    std::map<int, Cumul> parManiere;
    for (int v = 0; v < static_cast<int> (std::size (voisins)); ++v)
        for (int m = 0; m < 3; ++m)
        {
            const auto& t = table[{ v, m }];
            parManiere[m].ajouter (t);
            std::printf ("| %s | %s | %d | %.2f | %.0f %% | %.0f %% | %.0f %% |\n", nomTonVoisin (voisins[v]), manieres[m], t.parties,
                         t.parties > 0 ? static_cast<double> (t.horsEntree) / t.parties : 0.0, pc (t.communs, t.parties), pc (t.etablis, t.parties),
                         pc (t.retours, t.parties));
            if (t.echecs > 0)
                echec (std::string (nomTonVoisin (voisins[v])) + " " + manieres[m] + " : " + std::to_string (t.echecs) + " composition(s) en echec");
        }
    std::printf ("\n| Ensemble | Parties | Notes hors du ton principal au 1er accord | 1er accord commun | Etabli | Retour |\n|---|---|---|---|---|---|\n");
    for (int m = 0; m < 3; ++m)
    {
        const auto& t = parManiere[m];
        std::printf ("| %s | %d | %.2f | %.0f %% | %.0f %% | %.0f %% |\n", manieres[m], t.parties,
                     t.parties > 0 ? static_cast<double> (t.horsEntree) / t.parties : 0.0, pc (t.communs, t.parties), pc (t.etablis, t.parties),
                     pc (t.retours, t.parties));
    }

    if (verifier)
    {
        for (int m = 1; m < 3; ++m)
        {
            const auto& t = parManiere[m];
            if (t.retours < t.retoursPossibles)
                echec (std::string (manieres[m]) + " : retour " + std::to_string (t.retours) + " sur " + std::to_string (t.retoursPossibles));
            if (t.etablis < t.parties)
                echec (std::string (manieres[m]) + " : nouveau ton etabli " + std::to_string (t.etablis) + " sur " + std::to_string (t.parties));
        }
        // Tons voisins a une alteration (dominante a relatif de la sous-dominante) : le pivot adoucit l'entree.
        int horsAvant = 0, horsPivot = 0, longs = 0, communsLongs = 0;
        for (int v = 0; v < 5; ++v)
        {
            horsAvant += table[{ v, 0 }].horsEntree;
            horsPivot += table[{ v, 1 }].horsEntree;
            longs += table[{ v, 1 }].longs;
            communsLongs += table[{ v, 1 }].communsLongs;
        }
        if (2 * horsPivot > horsAvant)
            echec ("pivot : notes hors du ton principal a l'entree " + std::to_string (horsPivot) + ", avant " + std::to_string (horsAvant));
        if (communsLongs < longs)
            echec ("pivot : premier accord commun " + std::to_string (communsLongs) + " sur " + std::to_string (longs) + " cycles de 4 cases et plus avec un pivot");
        std::printf ("\n%s\n", echecs == 0 ? "objectifs de l'etape AI : atteints" : "objectifs de l'etape AI : manques");
    }
    return echecs == 0 ? 0 : 1;
}
