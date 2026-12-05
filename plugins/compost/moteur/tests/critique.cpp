// Mesures du critique visible (chaine 6, etape AJ ; regle 17 de paliers/CHAINE-6.md : un test de MESURE).
// Pour chaque recette de recettes/ecoute/ : les remarques du critique d'une piece entiere (critique-piece) par role et
// par niveau de savoir, AVANT (la piece telle quelle) et APRES la reparation conseillee (critique-reparation).
// Mesures :
// - remarques et erreurs avant / apres, sur toutes les recettes, et part des recettes a remarques que la reparation
//   conseillee ameliore ;
// - visibles : part des remarques dont la regle est dans la base avec un niveau et une source (ce que le survol montre) ;
//   avant l'etape, le plugin n'en montrait aucune (0 %).
// Usage : compost_moteur_critique <savoir> <recettes> [--verifier]. Avec --verifier, objectifs de l'etape AJ (echec =
// code 1) : 100 % des remarques avec niveau et source, 100 % dans une case de la piece ; la reparation conseillee
// n'ajoute jamais d'erreur et ne laisse jamais plus de remarques ; remarques totales apres < avant ; aucune composition
// qui echoue.
#include "compost/critique.h"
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

double pc (int a, int b) { return b > 0 ? 100.0 * a / b : 0.0; }
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_critique <savoir> <recettes> [--verifier]\n");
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

    int recettes = 0, aRemarques = 0, ameliorees = 0, remarques = 0, visibles = 0, dansPiece = 0;
    Bilan avantTotal, apresTotal;
    std::map<std::string, int> parRole, parNiveau, conseillees;
    std::printf ("| Recette | Remarques avant (err.) | Apres (err.) | Reparation conseillee |\n|---|---|---|---|\n");
    for (const auto& f : fichiers)
    {
        const auto lu = lireRecette (base, lire (f));
        if (! lu)
        {
            echec (f.filename().string() + " : " + lu.erreur);
            continue;
        }
        const auto c = composer (base, *lu.valeur);
        if (! c)
        {
            echec (f.filename().string() + " : " + c.erreur);
            continue;
        }
        ++recettes;
        const auto r = critiquerPiece (base, c);
        const auto avant = bilanDe (r);
        for (const auto& x : r)
        {
            ++remarques;
            ++parRole[x.role];
            const auto n = noticeDe (base, x.regle);
            ++parNiveau[n.lettre.empty() ? "?" : n.lettre];
            visibles += ! n.lettre.empty() && ! n.source.empty() ? 1 : 0;
            dansPiece += x.case_ >= 0 && x.case_ < static_cast<int> (c.accords.size()) ? 1 : 0;
        }
        int k = -1;
        const auto p = reparer (base, c, k);
        if (k < 0 || k >= static_cast<int> (p.size()))
        {
            echec (f.filename().string() + " : pas de reparation conseillee");
            continue;
        }
        const auto& choisie = p[static_cast<size_t> (k)];
        if (choisie.apres.erreurs > avant.erreurs || choisie.apres.total() > avant.total())
            echec (f.filename().string() + " : la reparation conseillee ajoute des remarques");
        avantTotal.erreurs += avant.erreurs;
        avantTotal.avertissements += avant.avertissements;
        apresTotal.erreurs += choisie.apres.erreurs;
        apresTotal.avertissements += choisie.apres.avertissements;
        ++conseillees[choisie.id];
        if (avant.total() > 0)
        {
            ++aRemarques;
            ameliorees += choisie.apres.total() < avant.total() ? 1 : 0;
        }
        std::printf ("| %s | %d (%d) | %d (%d) | %s |\n", f.stem().string().c_str(), avant.total(), avant.erreurs,
                     choisie.apres.total(), choisie.apres.erreurs, choisie.id.c_str());
    }
    std::printf ("\nRecettes : %d ; avec remarques : %d ; ameliorees par la reparation conseillee : %d (%.0f %%)\n", recettes,
                 aRemarques, ameliorees, pc (ameliorees, aRemarques));
    std::printf ("Remarques avant : %d (erreurs %d) ; apres : %d (erreurs %d)\n", avantTotal.total(), avantTotal.erreurs,
                 apresTotal.total(), apresTotal.erreurs);
    std::printf ("Par role :");
    for (const auto& [role, n] : parRole)
        std::printf (" %s %d", role.c_str(), n);
    std::printf ("\nPar niveau de savoir :");
    for (const auto& [niveau, n] : parNiveau)
        std::printf (" %s %d", niveau.c_str(), n);
    std::printf ("\nReparations conseillees :");
    for (const auto& [id, n] : conseillees)
        std::printf (" %s %d", id.c_str(), n);
    std::printf ("\nVisibles (regle, niveau et source au survol) : %.0f %% (avant l'etape AJ : 0 %%, rien n'etait montre) ; dans une case "
                 "de la piece : %.0f %%\n",
                 pc (visibles, remarques), pc (dansPiece, remarques));
    if (verifier)
    {
        if (visibles != remarques)
            echec ("des remarques sans niveau ou sans source");
        if (dansPiece != remarques)
            echec ("des remarques hors de la piece");
        if (avantTotal.total() > 0 && apresTotal.total() >= avantTotal.total())
            echec ("la reparation conseillee ne retire rien sur l'ensemble des recettes");
    }
    return echecs == 0 ? 0 : 1;
}
