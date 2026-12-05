// Mesures de la melodie (chaine 6, etape AC ; regle 17 de paliers/CHAINE-6.md : un test de MESURE, pas seulement de
// contrainte). Pour chaque recette de recettes/ (et recettes/ecoute/), la melodie par defaut est posee si la recette
// n'en a pas, puis on mesure :
// - etendue : ecart entre la note la plus grave et la plus aigue de chaque phrase, en part de l'ambitus (moyenne) ;
// - hauteurs : nombre de hauteurs differentes de la piece ;
// - sommet : place de la premiere attaque de la note la plus aigue de chaque phrase, de 0 (debut) a 1 (fin), moyenne ;
//   "unique" : part des phrases ou cette note n'est attaquee qu'une fois ;
// - doublures et croisements de la voix haute des accords sur les TEMPS FORTS (temps 1, temps 3 en 4/4, changement
//   d'accord), d'apres le critique "melodie contre accords" (regles critique-doublure, critique-croisement), et en tout ;
// - velocites : nombre de valeurs differentes, plus petite et plus grande.
// Usage : compost_moteur_mesures <savoir> <recettes> [--verifier]. Avec --verifier, les objectifs de l'etape AC
// deviennent des echecs (code de sortie 1) : zero doublure ou croisement sur les temps forts, etendue utilisee d'au
// moins 70 % de l'ambitus en moyenne (avant : 59 %), sommet moyen entre 0,40 et 0,80 de la phrase (avant : 0,21 ; la
// derniere mesure, fin longue, compte dans la phrase : un sommet aux deux tiers des mesures qui chantent tombe a 0,5
// sur une phrase de 4 mesures), sommet unique dans 75 % des phrases (avant : 23 %), au moins 4 velocites par recette.
// MESURES_DETAIL=<nom de recette> : imprime en plus ses notes (hauteur, voix haute des accords, velocite, raison).
#include "compost/lignes.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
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

// Pose une melodie par defaut si la recette n'en a pas.
std::string avecMelodie (std::string json)
{
    if (json.find ("\"melodie\"") != std::string::npos)
        return json;
    const auto r = json.find ("\"roles\"");
    if (r != std::string::npos)
    {
        const auto acc = json.find ('{', r);
        return json.substr (0, acc + 1) + " \"melodie\": {}, " + json.substr (acc + 1);
    }
    const auto fin = json.rfind ('}');
    return json.substr (0, fin) + ", \"roles\": { \"melodie\": {} } }";
}

struct Mesure
{
    std::string nom;
    double etendue = 0.0;   // part de l'ambitus, moyenne des phrases
    int hauteurs = 0;
    double sommet = 0.0;    // place moyenne
    double unique = 0.0;    // part des phrases a sommet unique
    int fortsDoublure = 0, fortsCroisement = 0, doublures = 0, croisements = 0;
    int velocites = 0, vmin = 127, vmax = 0;
    int notes = 0;
};
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_mesures <savoir> <recettes> [--verifier]\n");
        return 2;
    }
    const bool verifier = argc > 3 && std::string (argv[3]) == "--verifier";
    const Base base = chargerBase (argv[1]);
    std::vector<fs::path> fichiers;
    for (const auto& d : { fs::path (argv[2]), fs::path (argv[2]) / "ecoute" })
        if (fs::is_directory (d))
            for (const auto& e : fs::directory_iterator (d))
                if (e.path().extension() == ".json")
                    fichiers.push_back (e.path());
    std::sort (fichiers.begin(), fichiers.end());

    std::vector<Mesure> mesures;
    int sautees = 0;
    for (const auto& f : fichiers)
    {
        const auto lu = lireRecette (base, avecMelodie (lire (f)));
        if (! lu)
        {
            std::fprintf (stderr, "%s : %s\n", f.filename().string().c_str(), lu.erreur.c_str());
            ++sautees;
            continue;
        }
        const Composition c = composer (base, *lu.valeur);
        if (! c || c.melodie.notes.empty())
        {
            std::fprintf (stderr, "%s : %s%s\n", f.filename().string().c_str(), c.erreur.c_str(), c.melodie.erreur.c_str());
            ++sautees;
            continue;
        }
        const auto& r = c.recette;
        const auto& rm = r.roles.reglagesMelodie;
        const auto& m = c.melodie;
        const double npc = static_cast<double> (r.temps) / r.accordsParMesure;
        Mesure x;
        x.nom = f.parent_path().filename().string() == "ecoute" ? f.stem().string() : "(base) " + f.stem().string();
        x.notes = static_cast<int> (m.notes.size());
        // Phrases : comme le moteur, "phrase" mesures dans chaque section.
        std::vector<std::pair<double, double>> phrases;
        int m0 = 0;
        for (const auto& s : r.sections)
        {
            for (int j = 0; j * rm.phrase < s.mesures; ++j)
                phrases.push_back ({ (m0 + j * rm.phrase) * r.temps, (m0 + std::min (s.mesures, (j + 1) * rm.phrase)) * r.temps });
            m0 += s.mesures;
        }
        double sommeEtendue = 0.0, sommeSommet = 0.0;
        int uniques = 0, comptees = 0;
        for (const auto& [t0, t1] : phrases)
        {
            int lo = 128, hi = -1;
            for (const auto& n : m.notes)
                if (n.debut >= t0 - 1e-9 && n.debut < t1 - 1e-9)
                {
                    lo = std::min (lo, n.hauteur);
                    hi = std::max (hi, n.hauteur);
                }
            if (hi < 0)
                continue;
            ++comptees;
            sommeEtendue += static_cast<double> (hi - lo) / rm.ambitus;
            int fois = 0;
            double premier = -1.0;
            for (const auto& n : m.notes)
                if (n.debut >= t0 - 1e-9 && n.debut < t1 - 1e-9 && n.hauteur == hi)
                {
                    ++fois;
                    if (premier < 0.0)
                        premier = n.debut;
                }
            sommeSommet += (premier - t0) / (t1 - t0);
            uniques += fois == 1;
        }
        if (comptees > 0)
        {
            x.etendue = sommeEtendue / comptees;
            x.sommet = sommeSommet / comptees;
            x.unique = static_cast<double> (uniques) / comptees;
        }
        std::set<int> h, v;
        for (const auto& n : m.notes)
        {
            h.insert (n.hauteur);
            v.insert (n.force);
            x.vmin = std::min (x.vmin, n.force);
            x.vmax = std::max (x.vmax, n.force);
        }
        x.hauteurs = static_cast<int> (h.size());
        x.velocites = static_cast<int> (v.size());
        for (const auto& a : c.avis)
        {
            const bool doublure = a.regle == "critique-doublure", croisement = a.regle == "critique-croisement";
            if (! doublure && ! croisement)
                continue;
            const double dansMesure = a.date - std::floor (a.date / r.temps + 1e-9) * r.temps;
            const double dansCase = a.date - std::floor (a.date / npc + 1e-9) * npc;
            const bool fort = std::abs (dansMesure) < 1e-9 || std::abs (dansCase) < 1e-9 || (r.temps == 4 && std::abs (dansMesure - 2.0) < 1e-9);
            (doublure ? x.doublures : x.croisements)++;
            if (fort)
                (doublure ? x.fortsDoublure : x.fortsCroisement)++;
        }
        if (std::getenv ("MESURES_DETAIL") != nullptr && f.stem().string() == std::getenv ("MESURES_DETAIL"))
        {
            const size_t premiere = static_cast<size_t> (premiereVoixAccords (c));
            for (size_t i = 0; i < m.notes.size(); ++i)
            {
                const auto& n = m.notes[i];
                const size_t k = std::min (c.realisation.hauteurs.size() - 1, static_cast<size_t> (n.debut / npc + 1e-9));
                int top = -1;
                for (size_t v = premiere; v < c.realisation.hauteurs[k].size(); ++v)
                    top = std::max (top, c.realisation.hauteurs[k][v]);
                std::printf ("%6.2f-%6.2f h=%d haut=%d v=%d %s\n", n.debut, n.fin, n.hauteur, top, n.force, m.raisons[i].c_str());
            }
            for (const auto& a : c.avis)
                std::printf ("avis %s %s\n", a.regle.c_str(), a.texte.c_str());
            for (const auto& rq : m.remarques)
                std::printf ("remarque %s\n", rq.c_str());
        }
        mesures.push_back (x);
    }

    std::printf ("| Recette | Notes | Etendue / ambitus | Hauteurs | Sommet (place) | Sommet unique | Doubl. forts | Crois. forts | Doubl. tout | Crois. tout | Velocites |\n");
    std::printf ("|---|---|---|---|---|---|---|---|---|---|---|\n");
    Mesure t;
    for (const auto& x : mesures)
    {
        std::printf ("| %s | %d | %.2f | %d | %.2f | %.0f %% | %d | %d | %d | %d | %d (%d-%d) |\n", x.nom.c_str(), x.notes, x.etendue, x.hauteurs, x.sommet,
                     100.0 * x.unique, x.fortsDoublure, x.fortsCroisement, x.doublures, x.croisements, x.velocites, x.vmin, x.vmax);
        t.etendue += x.etendue;
        t.hauteurs += x.hauteurs;
        t.sommet += x.sommet;
        t.unique += x.unique;
        t.fortsDoublure += x.fortsDoublure;
        t.fortsCroisement += x.fortsCroisement;
        t.doublures += x.doublures;
        t.croisements += x.croisements;
        t.velocites = std::max (t.velocites, 0) + x.velocites;
    }
    const double nb = std::max<double> (1.0, static_cast<double> (mesures.size()));
    std::printf ("| **Moyenne / total (%zu recettes, %d sautees)** | | %.2f | %.1f | %.2f | %.0f %% | %d | %d | %d | %d | %.1f |\n", mesures.size(), sautees,
                 t.etendue / nb, t.hauteurs / nb, t.sommet / nb, 100.0 * t.unique / nb, t.fortsDoublure, t.fortsCroisement, t.doublures,
                 t.croisements, t.velocites / nb);
    if (! verifier)
        return 0;
    int echecs = 0;
    const auto attendre = [&] (bool ok, const std::string& quoi) {
        if (! ok)
        {
            std::fprintf (stderr, "ECHEC : %s\n", quoi.c_str());
            ++echecs;
        }
    };
    attendre (mesures.size() >= 10 && sautees == 0, "au moins 10 recettes mesurees, aucune sautee");
    attendre (t.fortsDoublure == 0 && t.fortsCroisement == 0, "zero doublure et zero croisement sur les temps forts");
    attendre (t.etendue / nb >= 0.70, "etendue utilisee d'au moins 70 % de l'ambitus en moyenne");
    attendre (t.sommet / nb >= 0.40 && t.sommet / nb <= 0.80, "sommet moyen entre 0,40 et 0,80 de la phrase");
    attendre (t.unique / nb >= 0.75, "sommet unique dans au moins 75 % des phrases en moyenne");
    for (const auto& x : mesures)
        attendre (x.velocites >= 4, x.nom + " : au moins 4 velocites differentes");
    return echecs == 0 ? 0 : 1;
}
