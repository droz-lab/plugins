// Mesures des progressions (chaine 6, etape AD ; regle 17 de paliers/CHAINE-6.md : un test de MESURE). Deux tableaux,
// AVANT (cadence 0, aucune reprise : le generateur d'avant l'etape AD) et APRES (cadence 1, repetition et acceleration
// du style : les valeurs par defaut de la recette).
// 1. Par style : "tirages" progressions par le generateur au style tel qu'il est mesure (Surprise 0,5, graines 1 a N),
//    en boucle partant de la tonique, ionien, triades, cycles de 4 cases (une phrase) et de 8 cases (deux phrases).
// 2. Par recette de recettes/ et recettes/ecoute/ : les cycles de toutes les sections, composes.
// Mesures, sur les fins de phrase (regle progression-cadence) :
// - cadence : part des fins de phrase qui finissent sur V (demi-cadence), sur I apres V, IV ou bVII (conclusive), ou
//   sur IV ou bVII suivis de I (retour) ; la meme definition que outils/donnees/repetitions.py sur McGill Billboard
//   (fins de section 0,72, fins de ligne au milieu d'une section 0,63) ; "V" : part qui finit sur V seul ;
// - reprises : part des frontieres entre deux cases voisines du cycle ou l'accord est repris (Billboard et Rock
//   Corpus : 0,355 ; regle progression-repetition), et la meme dans la premiere et la seconde moitie des phrases
//   (Billboard : 0,394 et 0,339).
// Usage : compost_moteur_cadences <savoir> <recettes> [--verifier] [tirages]. Avec --verifier, les objectifs de l'etape
// AD deviennent des echecs (code de sortie 1) : aucun style n'a moins de cadences en fin de cycle qu'avant (0,03
// pres) ; en pop rock sur 8 cases, les demi-cadences du milieu montent d'au moins 0,10, la part des fins du milieu
// sur une cadence reste dans la fourchette du corpus (0,55 a 0,85), les reprises tombent a 0,10 pres de celles du
// corpus avec plus de reprises en premiere moitie de phrase qu'en seconde ; aucun autre style (pas de duree dans
// leurs corpus) ne reprend d'accord ; aucune case libre d'une recette ne reprend l'accord d'avant sans la repetition
// du style. Les fins sont comptees a part : "fin du cycle" (la derniere case, suivie du premier accord en boucle) et
// "milieu" (les autres fins de phrase, cycles de 8 cases).
#include "compost/progression.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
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

struct Compte
{
    int fins = 0, cadences = 0, surV = 0;
    int finsMilieu = 0, cadencesMilieu = 0, surVMilieu = 0; // fins de phrase avant la derniere
    int frontieres = 0, reprises = 0;
    int frontieresDebut = 0, reprisesDebut = 0, frontieresFin = 0, reprisesFin = 0;

    void ajouter (const Compte& o)
    {
        fins += o.fins;
        cadences += o.cadences;
        surV += o.surV;
        finsMilieu += o.finsMilieu;
        cadencesMilieu += o.cadencesMilieu;
        surVMilieu += o.surVMilieu;
        frontieres += o.frontieres;
        reprises += o.reprises;
        frontieresDebut += o.frontieresDebut;
        reprisesDebut += o.reprisesDebut;
        frontieresFin += o.frontieresFin;
        reprisesFin += o.reprisesFin;
    }
    static double part (int n, int d) { return d > 0 ? static_cast<double> (n) / d : 0.0; }
    double cadence() const { return part (cadences, fins); }
    double v() const { return part (surV, fins); }
    double cadenceMilieu() const { return part (cadencesMilieu, finsMilieu); }
    double vMilieu() const { return part (surVMilieu, finsMilieu); }
    double reprise() const { return part (reprises, frontieres); }
    double debut() const { return part (reprisesDebut, frontieresDebut); }
    double fin() const { return part (reprisesFin, frontieresFin); }
};

int racine (const Systeme& s, Accord a)
{
    a.renversement = 0;
    const auto classes = classesAccord (s, a);
    return classes.empty() ? -1 : classes.front();
}

// Un cycle d'accords (un par case), joue en boucle ou une fois, decoupe en phrases de "longueur" cases.
Compte mesurer (const Systeme& s, const std::vector<Accord>& cycle, bool boucle, int longueur, const std::vector<bool>& libres)
{
    Compte c;
    const int n = static_cast<int> (cycle.size());
    if (n < 2)
        return c;
    std::vector<int> r;
    for (const auto& a : cycle)
        r.push_back (racine (s, a));
    std::vector<int> fins;
    for (int i = longueur - 1; i < n - 1; i += longueur)
        fins.push_back (i);
    fins.push_back (n - 1);
    for (int i : fins)
    {
        const int fin = r[static_cast<size_t> (i)];
        int avant = -1;
        for (int j = i - 1; j >= 0; --j)
            if (! (cycle[static_cast<size_t> (j)] == cycle[static_cast<size_t> (i)]))
            {
                avant = r[static_cast<size_t> (j)];
                break;
            }
        const int apres = i + 1 < n ? r[static_cast<size_t> (i + 1)] : (boucle ? r[0] : -1);
        const bool demi = fin == 7;
        const bool conclusive = fin == 0 && (avant == 7 || avant == 5 || avant == 10);
        const bool retour = (fin == 5 || fin == 10) && apres == 0;
        const bool milieu = i != n - 1;
        (milieu ? c.finsMilieu : c.fins) += 1;
        (milieu ? c.cadencesMilieu : c.cadences) += demi || conclusive || retour ? 1 : 0;
        (milieu ? c.surVMilieu : c.surV) += demi ? 1 : 0;
    }
    for (int i = 1; i < n; ++i)
    {
        if (! libres[static_cast<size_t> (i)] || ! libres[static_cast<size_t> (i - 1)])
            continue;
        const int debut = (i / longueur) * longueur;
        const int l = std::min (longueur, n - debut);
        const int j = i - debut;
        if (j == 0 || l < 2)
            continue;
        const bool meme = cycle[static_cast<size_t> (i)] == cycle[static_cast<size_t> (i - 1)];
        ++c.frontieres;
        c.reprises += meme ? 1 : 0;
        if ((j - 0.5) / (l - 1) < 0.5)
        {
            ++c.frontieresDebut;
            c.reprisesDebut += meme ? 1 : 0;
        }
        else
        {
            ++c.frontieresFin;
            c.reprisesFin += meme ? 1 : 0;
        }
    }
    return c;
}

int longueurDe (int n, int phrase)
{
    if (phrase > 0)
        return std::min (phrase, n);
    return n >= 8 && n % 4 == 0 ? 4 : n;
}
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_cadences <savoir> <recettes> [--verifier] [tirages]\n");
        return 2;
    }
    const bool verifier = argc > 3 && std::string (argv[3]) == "--verifier";
    const int tirages = argc > 4 ? std::max (1, std::atoi (argv[4])) : 120;
    const Base base = chargerBase (argv[1]);
    if (! base.erreurs.empty())
    {
        std::fprintf (stderr, "base illisible : %s\n", base.erreurs.front().c_str());
        return 2;
    }
    const auto* s = base.systeme ("12-tet");
    int echecs = 0;
    const auto echec = [&] (const std::string& m) {
        std::printf ("ECHEC : %s\n", m.c_str());
        ++echecs;
    };

    // 1. Par style.
    std::printf ("## Par style (%d tirages par case, ionien, en boucle depuis la tonique ; avant -> apres)\n\n", tirages);
    std::printf ("| Style | Cases | Fin du cycle : cadence | sur V | Milieu : cadence | sur V | Reprises | 1re / 2e moitie |\n"
                 "|---|---|---|---|---|---|---|---|\n");
    for (const auto& profil : base.profils)
    {
        if (profil.style.empty())
            continue;
        for (int cases : { 4, 8 })
        {
            Compte avant, apres;
            for (int g = 1; g <= tirages; ++g)
                for (int etape = 0; etape < 2; ++etape)
                {
                    Demande d;
                    d.profil = profil.id;
                    d.mode = "ionien";
                    d.cases.assign (static_cast<size_t> (cases), "?");
                    d.graine = static_cast<std::uint64_t> (g);
                    d.cadence = etape == 0 ? 0.0 : 1.0;
                    d.repetition = etape == 0 ? 0.0 : -1.0;
                    const auto p = progression (base, d);
                    if (! p)
                    {
                        echec (profil.id + " : " + p.erreur);
                        continue;
                    }
                    std::vector<Accord> cycle;
                    for (const auto& pas : p.pas)
                        cycle.push_back (pas.accord);
                    (etape == 0 ? avant : apres).ajouter (mesurer (*s, cycle, true, longueurDe (cases, 0), std::vector<bool> (cycle.size(), true)));
                }
            std::string milieu = "-", milieuV = "-";
            if (apres.finsMilieu > 0)
            {
                char t[64];
                std::snprintf (t, sizeof t, "%.2f -> %.2f", avant.cadenceMilieu(), apres.cadenceMilieu());
                milieu = t;
                std::snprintf (t, sizeof t, "%.2f -> %.2f", avant.vMilieu(), apres.vMilieu());
                milieuV = t;
            }
            std::printf ("| %s | %d | %.2f -> %.2f | %.2f -> %.2f | %s | %s | %.3f -> %.3f | %.3f / %.3f |\n", profil.style.c_str(), cases,
                         avant.cadence(), apres.cadence(), avant.v(), apres.v(), milieu.c_str(), milieuV.c_str(), avant.reprise(), apres.reprise(),
                         apres.debut(), apres.fin());
            if (! verifier)
                continue;
            if (avant.reprises > 0)
                echec (profil.style + " " + std::to_string (cases) + " cases : une reprise sans la repetition du style");
            if (profil.repetition <= 0.0 && apres.reprises > 0)
                echec (profil.style + " " + std::to_string (cases) + " cases : reprise d'accord alors que le style n'en mesure pas");
            if (apres.cadence() < avant.cadence() - 0.03)
                echec (profil.style + " " + std::to_string (cases) + " cases : moins de cadences en fin de cycle qu'avant");
            if (profil.id == "rock-pop-folk" && cases == 8)
            {
                if (apres.vMilieu() < avant.vMilieu() + 0.10)
                    echec ("pop rock 8 cases : demi-cadences au milieu " + std::to_string (apres.vMilieu()) + " (attendu au moins +0,10)");
                if (apres.cadenceMilieu() < 0.55 || apres.cadenceMilieu() > 0.85)
                    echec ("pop rock 8 cases : cadences au milieu " + std::to_string (apres.cadenceMilieu()) + " (corpus 0,63 a 0,72 : attendu 0,55 a 0,85)");
                if (apres.reprise() < 0.255 || apres.reprise() > 0.455 || apres.debut() <= apres.fin())
                    echec ("pop rock 8 cases : reprises " + std::to_string (apres.reprise()) + " (attendu 0,355 a 0,10 pres, plus en debut de phrase)");
            }
        }
    }
    std::printf ("\nCorpus (McGill Billboard, outils/donnees/repetitions.py) : cadence 0.72 en fin de section, 0.63 au milieu ; "
                 "sur V 0.34 et 0.25 ; reprises 0.355 (Billboard et Rock Corpus), 0.394 / 0.339.\n\n");

    // 2. Par recette.
    std::printf ("## Par recette (cycles de toutes les sections ; avant -> apres)\n\n");
    std::printf ("| Recette | Fins | Cadence | Reprises |\n|---|---|---|---|\n");
    std::vector<fs::path> fichiers;
    for (const auto& dossier : { fs::path (argv[2]), fs::path (argv[2]) / "ecoute" })
        if (fs::is_directory (dossier))
            for (const auto& f : fs::directory_iterator (dossier))
                if (f.path().extension() == ".json")
                    fichiers.push_back (f.path());
    std::sort (fichiers.begin(), fichiers.end());
    Compte totalAvant, totalApres;
    for (const auto& f : fichiers)
    {
        const auto lu = lireRecette (base, lire (f));
        if (! lu)
            continue; // les recettes d'essai d'erreur
        Compte comptes[2];
        bool ok = true;
        for (int etape = 0; etape < 2 && ok; ++etape)
        {
            auto rec = *lu.valeur;
            if (etape == 0)
            {
                rec.cadence = 0.0;
                rec.repetition = 0.0;
            }
            const auto c = composer (base, rec);
            ok = static_cast<bool> (c);
            if (! ok)
                break;
            const auto* m = base.mode (rec.mode);
            const auto* sys = m != nullptr ? base.systeme (m->systeme) : nullptr;
            if (sys == nullptr || sys->periode != 12)
            {
                ok = false;
                break;
            }
            for (size_t i = 0; i < rec.sections.size() && i < c.progressions.size(); ++i)
            {
                const auto d = demandeDe (rec, i);
                std::vector<Accord> cycle;
                std::vector<bool> libres;
                for (size_t k = 0; k < c.progressions[i].pas.size(); ++k)
                {
                    cycle.push_back (c.progressions[i].pas[k].accord);
                    libres.push_back (k < d.cases.size() && d.cases[k] == "?");
                }
                comptes[etape].ajouter (mesurer (*sys, cycle, rec.boucle, longueurDe (static_cast<int> (cycle.size()), rec.phrase), libres));
            }
        }
        if (! ok)
            continue;
        totalAvant.ajouter (comptes[0]);
        totalApres.ajouter (comptes[1]);
        std::printf ("| %s | %d | %.2f -> %.2f | %.2f -> %.2f |\n", f.stem().string().c_str(), comptes[1].fins, comptes[0].cadence(),
                     comptes[1].cadence(), comptes[0].reprise(), comptes[1].reprise());
        if (verifier && comptes[0].reprises > 0)
            echec (f.stem().string() + " : une case libre reprend l'accord d'avant sans la repetition du style");
    }
    std::printf ("| **%zu recettes** | %d | **%.2f -> %.2f** | **%.2f -> %.2f** |\n", fichiers.size(), totalApres.fins, totalAvant.cadence(),
                 totalApres.cadence(), totalAvant.reprise(), totalApres.reprise());
    if (verifier)
        std::printf ("\n%d echec(s)\n", echecs);
    return verifier && echecs > 0 ? 1 : 0;
}
