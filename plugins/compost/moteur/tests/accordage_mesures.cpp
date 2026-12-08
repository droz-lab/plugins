// Mesures de la micro-tonalite (chaine 7, etape BH ; regle 17 de paliers/CHAINE-6.md : un test de MESURE).
// Chaque recette de recettes/ecoute/ (systeme de douze pas) est composee ; dans chaque accord realise, chaque paire de
// voix qui fait une tierce majeure, une tierce mineure ou une quinte (a l'octave pres) est comparee a l'intervalle pur
// (5/4, 6/5, 3/2). AVANT (Compost 0.1.42) : tout sonnait tempere. APRES : la meme piece sous chaque accordage du systeme
// (19-tet, 31-tet, juste), ecarts de chaque note lus dans le ton de la recette (compost::ecartsDuTon, orthographe du mode).
// On mesure l'ecart moyen au pur (cents, en valeur absolue) et la part des intervalles a plus de 10 cents du pur.
// Usage : compost_moteur_accordage_mesures <savoir> <recettes> [--verifier]. Avec --verifier (echec = code 1) : au moins
// 20 recettes ; en juste, tierces majeures 4 fois et mineures 2 fois plus proches du pur qu'en tempere ; en 31 pas,
// tierces majeures a moins de 2 cents en moyenne ; en 19 pas, tierces mineures a moins de 1 cent.
// Resultat a l'etape BH (151 recettes) : tempere 13,7 / 15,6 / 2,0 cents (tierces majeures / mineures / quintes) ;
// 19 pas 7,6 / 0,2 / 7,2 ; 31 pas 1,0 / 6,0 / 5,2 ; juste 0,2 / 3,0 / 3,6 (16,6 % des quintes a plus de 10 cents : le ii).
#include "compost/accordage.h"
#include "compost/recette.h"
#include "compost/savoir.h"
#include "compost/version.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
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

struct Cumul
{
    double somme[3] {};
    int n[3] {}, loin[3] {};
};

// 0 : tierce majeure, 1 : tierce mineure, 2 : quinte.
constexpr int classes[3] = { 4, 3, 7 };
const double purs[3] = { 1200.0 * std::log2 (5.0 / 4.0), 1200.0 * std::log2 (6.0 / 5.0), 1200.0 * std::log2 (3.0 / 2.0) };
const char* noms[3] = { "tierces majeures", "tierces mineures", "quintes" };

void mesurer (const Composition& c, const std::vector<double>& e, Cumul& m)
{
    for (const auto& accord : c.realisation.hauteurs)
        for (size_t i = 0; i < accord.size(); ++i)
            for (size_t j = 0; j < accord.size(); ++j)
            {
                const int bas = accord[i], haut = accord[j];
                if (haut <= bas)
                    continue;
                for (int k = 0; k < 3; ++k)
                    if ((haut - bas) % 12 == classes[k])
                    {
                        const double ecart = e.empty() ? 0.0 : e[static_cast<size_t> (haut % 12)] - e[static_cast<size_t> (bas % 12)];
                        const double d = std::abs (100.0 * classes[k] + ecart - purs[k]);
                        m.somme[k] += d;
                        ++m.n[k];
                        if (d > 10.0)
                            ++m.loin[k];
                    }
            }
}
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_accordage_mesures <savoir> <recettes> [--verifier]\n");
        return 2;
    }
    const bool verifierSeuils = argc > 3 && std::string (argv[3]) == "--verifier";
    const auto base = chargerBase (fs::path (argv[1]));
    if (! base.valide())
    {
        std::fprintf (stderr, "base invalide\n");
        return 1;
    }
    const std::vector<std::string> accordages { "", "19-tet", "31-tet", "juste" };
    std::vector<Cumul> cumuls (accordages.size());
    std::vector<fs::path> fichiers;
    for (const auto& e : fs::recursive_directory_iterator (fs::path (argv[2]) / "ecoute"))
        if (e.is_regular_file() && e.path().extension() == ".json")
            fichiers.push_back (e.path());
    std::sort (fichiers.begin(), fichiers.end());
    int recettes = 0;
    for (const auto& f : fichiers)
    {
        const auto lu = lireRecette (base, lire (f));
        if (! lu)
            continue;
        const auto* mode = base.mode (lu.valeur->mode);
        if (mode == nullptr || mode->systeme != "12-tet")
            continue;
        const auto c = composer (base, *lu.valeur);
        if (! c)
            continue;
        ++recettes;
        for (size_t a = 0; a < accordages.size(); ++a)
        {
            auto r = *lu.valeur;
            r.accordage = accordages[a];
            mesurer (c, ecartsDeRecette (base, r), cumuls[a]);
        }
    }
    std::printf ("Accordages (moteur %s) : %d recettes de recettes/ecoute, intervalles des accords realises.\n", versionMoteur, recettes);
    std::printf ("%-10s", "");
    for (const char* n : noms)
        std::printf (" | %-28s", n);
    std::printf ("\n");
    for (size_t a = 0; a < accordages.size(); ++a)
    {
        std::printf ("%-10s", accordages[a].empty() ? "tempere" : accordages[a].c_str());
        for (int k = 0; k < 3; ++k)
        {
            const auto& m = cumuls[a];
            char t[64];
            std::snprintf (t, sizeof t, "%5.1f cents, %5.1f %% a >10", m.n[k] > 0 ? m.somme[k] / m.n[k] : 0.0, m.n[k] > 0 ? 100.0 * m.loin[k] / m.n[k] : 0.0);
            std::printf (" | %-28s", t);
        }
        std::printf ("\n");
    }
    if (! verifierSeuils)
        return 0;
    const auto moyenne = [&] (size_t a, int k) { return cumuls[a].n[k] > 0 ? cumuls[a].somme[k] / cumuls[a].n[k] : 1.0e9; };
    bool ok = recettes >= 20;
    // Juste : les tierces (majeures et mineures) bien plus pres du pur qu'en tempere ; ses quintes, elles, s'eloignent (le
    // ii a une quinte courte d'un comma : le prix d'une juste intonation fixe sur la tonique, dit par la regle).
    ok = ok && moyenne (3, 0) < moyenne (0, 0) / 4.0 && moyenne (3, 1) < moyenne (0, 1) / 2.0;
    ok = ok && moyenne (2, 0) < 2.0 && moyenne (1, 1) < 1.0; // 31 pas : tierces majeures ; 19 pas : tierces mineures
    std::printf (ok ? "seuils tenus\n" : "ECHEC : seuils non tenus\n");
    return ok ? 0 : 1;
}
