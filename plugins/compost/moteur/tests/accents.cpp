// Mesures des grooves et de la grille rythmique commune (chaine 6, etape AH ; regle 17 de paliers/CHAINE-6.md : un
// test de MESURE).
// - Grille commune (regles accents-grille-commune, melodie-caisse-claire) : chaque recette de recettes/ecoute/ avec une
//   melodie, jouee sur cinq batteries (rock, funk, house, boom bap, reggae ; sa propre batterie si elle en a une) :
//   part des attaques de la melodie sur un accent de la batterie, sur la caisse claire (styles a backbeat), sur une
//   attaque des accords ; melodie libre, puis calee sur la batterie, puis sur les accords. Accords : part des attaques
//   sur un accent de la batterie, motif puis accents de la batterie.
// - Grooves (regle groove-gabarits) : sur l'export MIDI, retard moyen des doubles croches paires (en % de croche : 50 %
//   droit), retard des temps 2 et 4 (millisecondes a 120 BPM), forces moyennes par place dans la mesure.
// Usage : compost_moteur_accents <savoir> <recettes> [--verifier]. Avec --verifier, objectifs de l'etape AH (echec =
// code 1) : melodie libre et groove aucun = l'export d'avant a l'octet ; aucune note de melodie perdue ; calee sur la
// batterie, plus d'attaques sur les accents et moins sur la caisse claire en backbeat ; accords sur la batterie : toutes
// leurs attaques sur un accent ; MPC n % : la seconde double croche a n % de la croche (a 1 % pres).
#include "compost/batterie.h"
#include "compost/groove.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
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

std::string pc (double x)
{
    char b[32];
    std::snprintf (b, sizeof b, "%.0f %%", 100.0 * x);
    return b;
}

std::string f1 (double x)
{
    char b[32];
    std::snprintf (b, sizeof b, "%.1f", x);
    return b;
}

bool dans (const std::vector<double>& v, double x)
{
    const auto it = std::lower_bound (v.begin(), v.end(), x - 1.0e-4);
    return it != v.end() && std::abs (*it - x) < 1.0e-4;
}

struct Part
{
    long oui = 0, tout = 0;
    void ajouter (bool b) { oui += b ? 1 : 0; ++tout; }
    double valeur() const { return tout > 0 ? static_cast<double> (oui) / tout : 0.0; }
};

// Les attaques (tic, velocite) d'une piste nommee d'un fichier MIDI du moteur.
struct Attaque
{
    std::uint32_t tic;
    int velocite;
};
std::map<std::string, std::vector<Attaque>> attaques (const std::vector<std::uint8_t>& o, int& tpb)
{
    std::map<std::string, std::vector<Attaque>> r;
    tpb = o.size() > 13 ? (o[12] << 8) | o[13] : 480;
    size_t p = 14;
    const auto varlen = [&] (size_t& q) {
        std::uint32_t v = 0;
        while (q < o.size())
        {
            const auto b = o[q++];
            v = (v << 7) | (b & 0x7F);
            if ((b & 0x80) == 0)
                break;
        }
        return v;
    };
    while (p + 8 <= o.size())
    {
        const std::uint32_t longueur = (static_cast<std::uint32_t> (o[p + 4]) << 24) | (o[p + 5] << 16) | (o[p + 6] << 8) | o[p + 7];
        size_t q = p + 8;
        const size_t fin = q + longueur;
        std::uint32_t t = 0;
        std::string nom;
        std::vector<Attaque> v;
        while (q < fin)
        {
            t += varlen (q);
            const auto statut = o[q++];
            if (statut == 0xFF)
            {
                const auto type = o[q++];
                const auto n = varlen (q);
                if (type == 0x03)
                    nom.assign (reinterpret_cast<const char*> (&o[q]), n);
                q += n;
            }
            else if ((statut & 0xF0) == 0x90)
            {
                if (o[q + 1] > 0)
                    v.push_back ({ t, o[q + 1] });
                q += 2;
            }
            else
                q += 2;
        }
        if (! nom.empty() && ! v.empty())
            r[nom] = v;
        p = fin;
    }
    return r;
}
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_accents <savoir> <recettes> [--verifier]\n");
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
    std::vector<std::pair<std::string, Recette>> recettes;
    for (const auto& p : fichiers)
        if (const auto lu = lireRecette (base, lire (p)); lu && lu.valeur->roles.melodie && lu.valeur->temps == 4)
            recettes.push_back ({ p.stem().string(), *lu.valeur });

    // 1. Grille commune.
    const char* styles[] = { "", "rock", "funk", "house", "boom-bap", "reggae" };
    struct Ligne
    {
        Part librePermis, batPermis, libreAcc, batAcc, accAcc, libreCaisse, batCaisse, accCaisse, libreAccords, accAccords;
        Part accordsMotif, accordsBat;
        int pieces = 0, deplacees = 0, notes = 0;
        bool backbeat = false;
    };
    std::map<std::string, Ligne> parStyle;
    int identiques = 0, nb = 0, perdues = 0;
    for (const auto& [nom, r0] : recettes)
        for (const char* st : styles)
        {
            auto r = r0;
            std::string cle = st;
            if (*st == 0)
            {
                if (! r.roles.batterie)
                    continue; // sa propre batterie seulement
                cle = "(sa batterie)";
            }
            else
            {
                const auto liste = patronsDuStyle (base, st);
                if (liste.empty())
                {
                    if (verifier)
                        echec (std::string ("style de batterie inconnu : ") + st);
                    continue;
                }
                r.roles.batterie = true;
                r.roles.reglagesBatterie = {};
                r.roles.reglagesBatterie.patron = liste[std::min<size_t> (1, liste.size() - 1)]->id;
            }
            r.roles.reglagesMelodie.accents = AccentsMelodie::libre;
            r.accentsAccords = false;
            const auto libre = composer (base, r);
            if (! libre)
                continue;
            auto rb = r;
            rb.roles.reglagesMelodie.accents = AccentsMelodie::batterie;
            auto ra = r;
            ra.roles.reglagesMelodie.accents = AccentsMelodie::accords;
            auto rc = r;
            rc.accentsAccords = true;
            const auto bat = composer (base, rb), acc = composer (base, ra), accordsBat = composer (base, rc);
            if (! bat || ! acc || ! accordsBat)
            {
                if (verifier)
                    echec (nom + " / " + cle + " : composition refusee avec les accents");
                continue;
            }
            ++nb;
            // Libre (le defaut) = la melodie de la recette telle qu'ecrite (les rapports de reference gardent l'avant).
            if (*st == 0 || ! r0.roles.batterie)
            {
                auto r1 = r0;
                if (! r1.roles.batterie)
                    r1.roles = r.roles;
                r1.roles.reglagesMelodie.accents = AccentsMelodie::libre;
                if (exporterMidi (base, composer (base, r1)) == exporterMidi (base, libre))
                    ++identiques;
                else if (verifier)
                    echec (nom + " : melodie libre, l'export a change");
            }
            auto& L = parStyle[cle];
            ++L.pieces;
            const auto accents = accentsBatterie (libre.batterie);
            const bool bb = backbeat (libre.batterie);
            L.backbeat = L.backbeat || bb;
            const auto caisse = caisseClaire (libre.batterie);
            const double parCase = static_cast<double> (r.temps) / r.accordsParMesure;
            const auto attAccords = attaquesAccords (motifDesAccords (base, libre), static_cast<int> (libre.accords.size()), parCase);
            const auto attAccordsBat = attaquesAccords (motifDesAccords (base, accordsBat), static_cast<int> (accordsBat.accords.size()), parCase);
            // Les accents permis : sans la caisse claire en backbeat (regle melodie-caisse-claire).
            std::vector<double> permis;
            for (double d : accents)
                if (! bb || ! dans (caisse, d))
                    permis.push_back (d);
            for (const auto& n : libre.melodie.notes)
            {
                L.librePermis.ajouter (dans (permis, n.debut));
                L.libreAcc.ajouter (dans (accents, n.debut));
                if (bb)
                    L.libreCaisse.ajouter (dans (caisse, n.debut));
                L.libreAccords.ajouter (dans (attAccords, n.debut));
            }
            for (const auto& n : bat.melodie.notes)
            {
                L.batPermis.ajouter (dans (permis, n.debut));
                L.batAcc.ajouter (dans (accents, n.debut));
                if (bb)
                    L.batCaisse.ajouter (dans (caisse, n.debut));
            }
            for (const auto& n : acc.melodie.notes)
            {
                L.accAccords.ajouter (dans (attAccords, n.debut));
                if (bb)
                    L.accCaisse.ajouter (dans (caisse, n.debut));
            }
            for (size_t i = 0; i < libre.melodie.notes.size() && i < bat.melodie.notes.size(); ++i)
                L.deplacees += std::abs (libre.melodie.notes[i].debut - bat.melodie.notes[i].debut) > 1.0e-6 ? 1 : 0;
            L.notes += static_cast<int> (libre.melodie.notes.size());
            if (bat.melodie.notes.size() != libre.melodie.notes.size() || acc.melodie.notes.size() != libre.melodie.notes.size())
                ++perdues;
            for (double d : attAccords)
                L.accordsMotif.ajouter (dans (accents, d));
            for (double d : attAccordsBat)
                L.accordsBat.ajouter (dans (accents, d));
            if (verifier && ! std::all_of (attAccordsBat.begin(), attAccordsBat.end(), [&] (double d) { return dans (accents, d); }))
                echec (nom + " / " + cle + " : une attaque d'accord hors des accents de la batterie");
        }
    std::printf ("## Grille commune (regles accents-grille-commune, melodie-caisse-claire), %d pieces (%zu recettes avec une "
                 "melodie x batteries)\n\n"
                 "Part des attaques de la melodie sur un accent de la batterie (kick, caisse claire, hors fantomes), sur la caisse "
                 "claire (styles a backbeat), sur une attaque des accords ; et des attaques des accords sur un accent.\n\n"
                 "| Batterie | Pieces | Backbeat | Melodie sur un accent permis (kick ; caisse claire hors backbeat) : libre / calee batterie | Melodie sur tous les accents : libre / calee | Melodie sur la caisse claire : libre / batterie / accords | "
                 "Melodie sur les accords : libre / calee accords | Attaques deplacees (batterie) | Accords sur les accents : motif / batterie |\n"
                 "|---|---|---|---|---|---|---|---|---|\n",
                 nb, recettes.size());
    for (const auto& [cle, L] : parStyle)
        std::printf ("| %s | %d | %s | %s / %s | %s / %s | %s | %s / %s | %s | %s / %s |\n", cle.c_str(), L.pieces, L.backbeat ? "oui" : "non",
                     pc (L.librePermis.valeur()).c_str(), pc (L.batPermis.valeur()).c_str(),
                     pc (L.libreAcc.valeur()).c_str(), pc (L.batAcc.valeur()).c_str(),
                     L.backbeat ? (pc (L.libreCaisse.valeur()) + " / " + pc (L.batCaisse.valeur()) + " / " + pc (L.accCaisse.valeur())).c_str() : "-",
                     pc (L.libreAccords.valeur()).c_str(), pc (L.accAccords.valeur()).c_str(),
                     pc (L.notes > 0 ? static_cast<double> (L.deplacees) / L.notes : 0.0).c_str(),
                     pc (L.accordsMotif.valeur()).c_str(), pc (L.accordsBat.valeur()).c_str());
    std::printf ("\nMelodie libre (defaut) : %d pieces, export identique a celui de la recette sans le champ. Notes perdues : %d pieces.\n\n", identiques, perdues);
    if (verifier)
    {
        if (perdues > 0)
            echec ("des notes de melodie perdues par le calage");
        for (const auto& [cle, L] : parStyle)
        {
            if (L.batPermis.valeur() + 1.0e-9 < L.librePermis.valeur())
                echec (cle + " : la melodie calee sur la batterie n'est pas plus sur les accents permis");
            if (L.backbeat && L.batCaisse.valeur() >= L.libreCaisse.valeur() && L.libreCaisse.oui > 0)
                echec (cle + " : la melodie calee double autant la caisse claire");
            if (L.accAccords.valeur() + 1.0e-9 < L.libreAccords.valeur())
                echec (cle + " : la melodie calee sur les accords n'est pas plus sur leurs attaques");
        }
    }

    // 2. Grooves, sur l'export MIDI des recettes a batterie (et des autres, sur leurs propres pistes).
    std::printf ("## Grooves (regle groove-gabarits), export MIDI des %zu recettes avec une melodie, toutes pistes\n\n"
                 "| Groove | Seconde double croche (%% de croche, 50 = droit) | Temps 2 et 4 (ms a 120 BPM) | Force : temps 1 / 3 / 2 et 4 / contretemps / doubles |\n"
                 "|---|---|---|---|\n",
                 recettes.size());
    for (int g = 0; g < nbGrooves; ++g)
    {
        double retard = 0.0, decalTemps = 0.0;
        long nRetard = 0, nTemps = 0;
        double forces[5] {};
        long nForces[5] {};
        int aucunIdentique = 0, aucunNb = 0;
        for (const auto& [nom, r0] : recettes)
        {
            auto r = r0;
            r.groove = static_cast<Groove> (g);
            r.roles.batterie = true;
            r.roles.reglagesBatterie = {};
            r.roles.reglagesBatterie.patron = patronsDuStyle (base, "funk").back()->id; // doubles croches
            const auto c = composer (base, r);
            auto rd = r;
            rd.groove = Groove::aucun;
            const auto cd = composer (base, rd);
            if (! c || ! cd)
                continue;
            int tpb = 480;
            const auto m = exporterMidi (base, c);
            const auto md = exporterMidi (base, cd);
            if (g == 0)
            {
                ++aucunNb;
                aucunIdentique += m == md ? 1 : 0;
            }
            const auto a = attaques (m, tpb);
            const auto ad = attaques (md, tpb);
            for (const auto& [piste, v] : ad)
            {
                const auto it = a.find (piste);
                if (it == a.end() || it->second.size() != v.size())
                    continue;
                // Les attaques gardent leur ordre de piste : on compare rang a rang les dates droites et grooves.
                auto droites = v, groovees = it->second;
                for (size_t i = 0; i < droites.size(); ++i)
                {
                    const double d = static_cast<double> (droites[i].tic) / tpb;
                    const double q = d * 4.0;
                    if (std::abs (q - std::round (q)) > 1.0e-6)
                        continue;
                    const int pas = static_cast<int> (std::lround (q)) % 16;
                    const double dg = static_cast<double> (groovees[i].tic) / tpb;
                    if (pas % 2 == 1)
                    {
                        const double croche = std::floor (d * 2.0 + 1.0e-9) * 0.5;
                        retard += (dg - croche) / 0.5;
                        ++nRetard;
                    }
                    if (pas == 4 || pas == 12)
                    {
                        decalTemps += (dg - d) * 500.0; // une noire = 500 ms a 120 BPM
                        ++nTemps;
                    }
                    const int place = pas == 0 ? 0 : pas == 8 ? 1 : pas % 4 == 0 ? 2 : pas % 2 == 0 ? 3 : 4;
                    forces[place] += groovees[i].velocite;
                    ++nForces[place];
                }
            }
        }
        const double sec = nRetard > 0 ? retard / nRetard : 0.0;
        std::printf ("| %s | %s | %s | %s / %s / %s / %s / %s |\n", nomGroove (static_cast<Groove> (g)), f1 (100.0 * sec).c_str(),
                     f1 (nTemps > 0 ? decalTemps / nTemps : 0.0).c_str(), f1 (nForces[0] ? forces[0] / nForces[0] : 0).c_str(),
                     f1 (nForces[1] ? forces[1] / nForces[1] : 0).c_str(), f1 (nForces[2] ? forces[2] / nForces[2] : 0).c_str(),
                     f1 (nForces[3] ? forces[3] / nForces[3] : 0).c_str(), f1 (nForces[4] ? forces[4] / nForces[4] : 0).c_str());
        if (verifier)
        {
            if (g == 0 && aucunIdentique != aucunNb)
                echec ("groove aucun : un export a change");
            const double attendu[] = { 0.5, 0.54, 0.58, 0.62, 2.0 / 3.0, 0.71, 0.5, 0.5, 0.5 };
            if (nRetard > 0 && std::abs (sec - attendu[g]) > 0.01)
                echec (std::string (nomGroove (static_cast<Groove> (g))) + " : seconde double croche a " + f1 (100.0 * sec) + " %");
        }
    }
    std::printf ("\n");
    if (verifier)
        std::printf ("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
