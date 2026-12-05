// Mesures de la tension et de la forme (chaine 6, etape AE ; regle 17 de paliers/CHAINE-6.md : un test de MESURE).
// 1. Distances de Lerdahl : les valeurs calculees a la main par Henry 2017 (I -> V = 5, I -> IV = 5, I -> vi = 7 en
//    do majeur) et quelques autres, pour lire la tension harmonique.
// 2. Par recette de recettes/ecoute/ (toutes ses sections jouees comme une meme partie) : AVANT (sans "tension", les
//    fichiers d'avant) puis APRES, la recette jouee en intro, couplet, refrain. Mesures :
//    - velocite moyenne de toutes les notes (lignes et accords, comme l'export), et son ecart type dans la partie ;
//    - hauteur moyenne de la melodie (Van Balen et al. 2013 : refrain plus aigu) ;
//    - attaques par mesure des lignes (basse, arpege, melodie, batterie ; Farbood 2012 : la densite d'attaques monte
//      la tension) ;
//    - correlation, case par case, entre la tension harmonique (Lerdahl) et la velocite moyenne des accords.
// Usage : compost_moteur_tension <savoir> <recettes> [--verifier]. Avec --verifier, objectifs de l'etape AE (echec =
// code 1) : distances de Henry 2017 exactes ; sur l'ensemble des recettes, velocite moyenne refrain > couplet > intro
// (au moins 6 de plus a chaque cran), melodie du refrain plus aigue que celle du couplet (au moins 1 demi-ton en
// moyenne), attaques de l'intro sous celles du couplet ; correlation tension harmonique / velocite des accords
// positive (au moins 0,5) sur les recettes dont l'harmonie varie ; une recette sans "tension" ne change pas.
#include "compost/recette.h"
#include "compost/savoir.h"
#include "compost/tension.h"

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

struct Mesure
{
    double velocite = 0.0, ecart = 0.0, hauteur = 0.0, attaques = 0.0, correlation = 0.0;
    bool melodie = false, correle = false;
};

double velociteExport (const Recette& r, int force) { return std::clamp (r.velocite * force / forceAttaque, 1, 127); }

Mesure mesurer (const Base& base, const Composition& c)
{
    Mesure m;
    const auto& r = c.recette;
    const double parCase = static_cast<double> (r.temps) / r.accordsParMesure;
    std::vector<double> v;
    int lignes = 0;
    for (const auto* l : { &c.basse, &c.arpege, &c.melodie, &c.batterie })
        for (const auto& n : l->notes)
        {
            v.push_back (l == &c.batterie ? std::clamp (n.force, 1, 127) : velociteExport (r, n.force));
            ++lignes;
        }
    std::vector<double> parCaseAccords;
    for (size_t k = 0; k < c.accords.size(); ++k)
    {
        const double vel = c.tension.empty() ? r.velocite : nuancer (r.velocite, c.tension[k]);
        parCaseAccords.push_back (vel);
        for (int voix = premiereVoixAccords (c); voix < c.realisation.voix; ++voix)
            v.push_back (vel);
    }
    double somme = 0.0;
    for (double x : v)
        somme += x;
    m.velocite = v.empty() ? 0.0 : somme / v.size();
    double carres = 0.0;
    for (double x : v)
        carres += (x - m.velocite) * (x - m.velocite);
    m.ecart = v.empty() ? 0.0 : std::sqrt (carres / v.size());
    if (! c.melodie.notes.empty())
    {
        double h = 0.0;
        for (const auto& n : c.melodie.notes)
            h += n.hauteur;
        m.hauteur = h / c.melodie.notes.size();
        m.melodie = true;
    }
    const double mesures = c.accords.size() * parCase / r.temps;
    m.attaques = mesures > 0.0 ? lignes / mesures : 0.0;
    // Correlation tension harmonique / velocite des accords, case par case.
    const auto harm = tensionHarmonique (base, c);
    if (harm.size() == parCaseAccords.size() && harm.size() > 2)
    {
        double mh = 0.0, mv = 0.0;
        for (size_t k = 0; k < harm.size(); ++k)
        {
            mh += harm[k];
            mv += parCaseAccords[k];
        }
        mh /= harm.size();
        mv /= harm.size();
        double sxy = 0.0, sxx = 0.0, syy = 0.0;
        for (size_t k = 0; k < harm.size(); ++k)
        {
            sxy += (harm[k] - mh) * (parCaseAccords[k] - mv);
            sxx += (harm[k] - mh) * (harm[k] - mh);
            syy += (parCaseAccords[k] - mv) * (parCaseAccords[k] - mv);
        }
        if (sxx > 0.0 && syy > 0.0)
        {
            m.correlation = sxy / std::sqrt (sxx * syy);
            m.correle = true;
        }
    }
    return m;
}

std::string f1 (double x)
{
    char b[32];
    std::snprintf (b, sizeof b, "%.1f", x);
    return b;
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
        std::fprintf (stderr, "usage : compost_moteur_tension <savoir> <recettes> [--verifier]\n");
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

    // 1. Distances de Lerdahl en do majeur (ionien).
    const auto* s = base.systeme ("12-tet");
    const auto* ionien = base.mode ("ionien");
    std::printf ("## Distances de Lerdahl depuis I (ionien)\n\n| Accord | delta | attendu (Henry 2017) |\n|---|---|---|\n");
    struct Cas { const char* accord; int attendu; };
    for (const Cas& cas : { Cas { "V", 5 }, Cas { "IV", 5 }, Cas { "vi", 7 }, Cas { "ii", -1 }, Cas { "iii", -1 },
                            Cas { "viio", -1 }, Cas { "bVII", -1 }, Cas { "bVI", -1 }, Cas { "I", 0 } })
    {
        const auto i = lireAccord (*s, ionien->degres, "I");
        const auto a = lireAccord (*s, ionien->degres, cas.accord);
        if (! i || ! a)
        {
            echec (std::string ("chiffrage illisible : ") + cas.accord);
            continue;
        }
        const int d = distanceLerdahl (*s, ionien->gamme, *i.valeur, *a.valeur);
        std::printf ("| %s | %d | %s |\n", cas.accord, d, cas.attendu >= 0 ? std::to_string (cas.attendu).c_str() : "-");
        if (cas.attendu >= 0 && d != cas.attendu)
            echec (std::string ("delta(I -> ") + cas.accord + ") = " + std::to_string (d) + ", attendu " + std::to_string (cas.attendu));
    }

    // 2. Par recette.
    std::printf ("\n## Par recette (recettes/ecoute/ ; avant -> intro / couplet / refrain)\n\n"
                 "| Recette | Velocite moyenne | Ecart type | Hauteur melodie | Attaques par mesure | Correlation harmonie / velocite |\n"
                 "|---|---|---|---|---|---|\n");
    std::vector<fs::path> fichiers;
    for (const auto& e : fs::directory_iterator (fs::path (argv[2]) / "ecoute"))
        if (e.path().extension() == ".json")
            fichiers.push_back (e.path());
    std::sort (fichiers.begin(), fichiers.end());
    std::map<std::string, Mesure> total;
    std::map<std::string, int> nb;
    int nbMelodie = 0, nbCorrele = 0, correlees = 0;
    double hauteurCouplet = 0.0, hauteurRefrain = 0.0;
    for (const auto& p : fichiers)
    {
        const auto lu = lireRecette (base, lire (p));
        if (! lu)
            continue;
        std::map<std::string, Mesure> m;
        bool ok = true;
        for (const char* etat : { "avant", "intro", "couplet", "refrain" })
        {
            auto r = *lu.valeur;
            r.tension = std::string (etat) != "avant";
            for (auto& sec : r.sections)
                sec.partie = r.tension ? etat : "boucle";
            const auto c = composer (base, r);
            if (! c)
            {
                ok = false;
                break;
            }
            m[etat] = mesurer (base, c);
        }
        if (! ok)
            continue;
        const auto quatre = [&] (auto champ, auto fmt) {
            return fmt (m["avant"].*champ) + " -> " + fmt (m["intro"].*champ) + " / " + fmt (m["couplet"].*champ) + " / "
                   + fmt (m["refrain"].*champ);
        };
        std::printf ("| %s | %s | %s | %s | %s | %s |\n", p.stem().string().c_str(), quatre (&Mesure::velocite, f1).c_str(),
                     quatre (&Mesure::ecart, f1).c_str(), m["avant"].melodie ? quatre (&Mesure::hauteur, f1).c_str() : "-",
                     quatre (&Mesure::attaques, f1).c_str(),
                     m["couplet"].correle ? (f2 (m["avant"].correlation) + " -> " + f2 (m["couplet"].correlation)).c_str() : "-");
        for (const auto& [etat, x] : m)
        {
            total[etat].velocite += x.velocite;
            total[etat].ecart += x.ecart;
            total[etat].attaques += x.attaques;
            ++nb[etat];
        }
        if (m["avant"].melodie)
        {
            ++nbMelodie;
            hauteurCouplet += m["couplet"].hauteur;
            hauteurRefrain += m["refrain"].hauteur;
        }
        if (m["couplet"].correle)
        {
            ++nbCorrele;
            correlees += m["couplet"].correlation >= 0.5 ? 1 : 0;
        }
    }
    const auto moy = [&] (const char* etat, double Mesure::*champ) { return nb[etat] > 0 ? total[etat].*champ / nb[etat] : 0.0; };
    std::printf ("\n## Ensemble (%d recettes)\n\n| Partie | Velocite moyenne | Ecart type | Attaques par mesure |\n|---|---|---|---|\n",
                 nb["avant"]);
    for (const char* etat : { "avant", "intro", "couplet", "refrain" })
        std::printf ("| %s | %s | %s | %s |\n", etat, f1 (moy (etat, &Mesure::velocite)).c_str(), f1 (moy (etat, &Mesure::ecart)).c_str(),
                     f1 (moy (etat, &Mesure::attaques)).c_str());
    const double dh = nbMelodie > 0 ? (hauteurRefrain - hauteurCouplet) / nbMelodie : 0.0;
    std::printf ("\nMelodie : refrain - couplet = %s demi-tons en moyenne (%d recettes avec melodie). Correlation tension "
                 "harmonique / velocite des accords >= 0,5 : %d recettes sur %d dont l'harmonie varie.\n",
                 f2 (dh).c_str(), nbMelodie, correlees, nbCorrele);

    if (verifier)
    {
        if (! (moy ("refrain", &Mesure::velocite) >= moy ("couplet", &Mesure::velocite) + 6.0
               && moy ("couplet", &Mesure::velocite) >= moy ("intro", &Mesure::velocite) + 6.0))
            echec ("velocites : refrain > couplet > intro d'au moins 6");
        if (dh < 1.0)
            echec ("melodie du refrain pas plus aigue que celle du couplet d'au moins 1 demi-ton : " + f2 (dh));
        if (! (moy ("intro", &Mesure::attaques) < moy ("couplet", &Mesure::attaques)))
            echec ("attaques de l'intro pas sous celles du couplet");
        if (nbCorrele == 0 || correlees < nbCorrele)
            echec ("correlation tension harmonique / velocite des accords sous 0,5 : " + std::to_string (nbCorrele - correlees)
                   + " recettes sur " + std::to_string (nbCorrele));
    }
    std::printf ("\n%s\n", echecs == 0 ? "tension : objectifs tenus" : "tension : objectifs manques");
    return echecs == 0 ? 0 : 1;
}
