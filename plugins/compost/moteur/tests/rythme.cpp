// Mesures du ternaire, du swing, des reglages de la batterie et des jeux de basse (chaine 6, etape AG ; regle 17 de
// paliers/CHAINE-6.md : un test de MESURE).
// - Ternaire (regle rythme-ternaire) : sur chaque recette de recettes/ecoute/ avec des roles, l'export MIDI AVANT puis
//   APRES "ternaire" ; par piste (basse, accords, arpege, melodie, batterie) : part des attaques sur le contretemps de
//   croche droit (1/2 du temps) et au tiers de temps qui suit (2/3), rapport longue / courte moyen des croches (1 droit,
//   2 ternaire), attaques sur les temps (elles ne bougent pas).
// - Swing de la batterie a 0, 50 et 100 % : rapport longue / courte des croches de la piste de batterie.
// - Force des fantomes (regle batterie-fantomes) : nombre et force moyenne des notes fantomes, de 0 a 100 %.
// - Ouverture du charley (regle batterie-ouverture) : charleys ouverts par mesure, de 0 a 100 %.
// - Jeux de basse (regle basse-jeu-dessins) : attaques par mesure, part sur les temps, part avec un kick du patron du
//   style, hauteurs differentes par accord.
// Usage : compost_moteur_rythme <savoir> <recettes> [--verifier]. Avec --verifier, objectifs de l'etape AG (echec =
// code 1) : sans ternaire, l'export d'avant a l'octet ; en ternaire, plus aucune attaque sur le contretemps droit et un
// rapport longue / courte de 2 a 0,05 pres sur chaque piste qui a des croches ; attaques sur les temps inchangees ;
// fantomes a 35 % = le patron d'avant, a 0 % aucun ; ouverture a 100 % : chaque contretemps a charley ferme ouvert,
// jamais deux ouverts a la meme date ; chaque jeu de basse se compose, deterministe.
#include "compost/batterie.h"
#include "compost/recette.h"
#include "compost/savoir.h"
#include "compost/ternaire.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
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

std::string f2 (double x)
{
    char b[32];
    std::snprintf (b, sizeof b, "%.2f", x);
    return b;
}

// Les attaques d'un fichier MIDI du moteur (format 1, statut toujours ecrit), par nom de piste : (tic, hauteur).
struct Attaque
{
    std::uint32_t tic;
    int hauteur, velocite;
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
            const auto st = o[q++];
            if (st == 0xFF)
            {
                const auto type = o[q++];
                const auto l = varlen (q);
                if (type == 0x03)
                    nom.assign (reinterpret_cast<const char*> (&o[q]), l);
                q += l;
            }
            else
            {
                const int h = o[q], vel = o[q + 1];
                q += 2;
                if ((st & 0xF0) == 0x90 && vel > 0)
                    v.push_back ({ t, h, vel });
            }
        }
        if (! nom.empty() && ! v.empty())
        {
            auto& d = r[nom.rfind ("Voix", 0) == 0 ? std::string ("Accords") : nom];
            d.insert (d.end(), v.begin(), v.end());
        }
        p = fin;
    }
    return r;
}

struct Croches
{
    int attaques = 0, surTemps = 0, droites = 0, tiers = 0, paires = 0;
    double rapport = 0.0;
    void ajouter (const std::vector<Attaque>& v, int tpb)
    {
        for (const auto& a : v)
        {
            ++attaques;
            const double f = static_cast<double> (a.tic % static_cast<std::uint32_t> (tpb)) / tpb;
            if (f < 1.0e-6)
                ++surTemps;
            if (std::abs (f - 0.5) < 0.01)
                ++droites;
            if (std::abs (f - 2.0 / 3.0) < 0.01)
                ++tiers;
            if (f > 0.45 && f < 0.72)
            {
                ++paires;
                rapport += f / (1.0 - f);
            }
        }
    }
    double moyenne() const { return paires > 0 ? rapport / paires : 0.0; }
};

const char* pistes[] = { "Basse", "Accords", "Arpege", "Melodie", "Batterie" };
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_rythme <savoir> <recettes> [--verifier]\n");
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
    std::vector<Recette> recettes;
    std::vector<fs::path> fichiers;
    for (const auto& e : fs::directory_iterator (fs::path (argv[2]) / "ecoute"))
        if (e.path().extension() == ".json")
            fichiers.push_back (e.path());
    std::sort (fichiers.begin(), fichiers.end());
    for (const auto& p : fichiers)
        if (const auto lu = lireRecette (base, lire (p)); lu && ! lu.valeur->roles.aucun())
            recettes.push_back (*lu.valeur);

    // 1. Ternaire de la piece.
    std::map<std::string, Croches> avant, apres;
    int identiques = 0, nb = 0;
    for (const auto& r0 : recettes)
    {
        const auto c0 = composer (base, r0);
        if (! c0)
            continue;
        ++nb;
        int tpb = 480;
        const auto m0 = exporterMidi (base, c0);
        auto r1 = r0;
        r1.ternaire = false;
        if (exporterMidi (base, composer (base, r1)) == m0)
            ++identiques;
        r1.ternaire = true;
        const auto c1 = composer (base, r1);
        const auto m1 = exporterMidi (base, c1);
        const auto a0 = attaques (m0, tpb);
        const auto a1 = attaques (m1, tpb);
        for (const auto& [nom, v] : a0)
            avant[nom].ajouter (v, tpb);
        for (const auto& [nom, v] : a1)
            apres[nom].ajouter (v, tpb);
    }
    std::printf ("## Ternaire de la piece (regle rythme-ternaire), %d recettes d'ecoute avec des roles, export MIDI\n\n"
                 "| Piste | Attaques | Sur les temps avant / apres | Contretemps droit (1/2) avant / apres | Au tiers de temps (2/3) avant / apres | Rapport longue / courte avant / apres |\n"
                 "|---|---|---|---|---|---|\n",
                 nb);
    for (const char* p : pistes)
    {
        const auto& a = avant[p];
        const auto& b = apres[p];
        if (a.attaques == 0)
            continue;
        std::printf ("| %s | %d | %d / %d | %d / %d | %d / %d | %s / %s |\n", p, a.attaques, a.surTemps, b.surTemps, a.droites, b.droites, a.tiers, b.tiers,
                     f2 (a.moyenne()).c_str(), f2 (b.moyenne()).c_str());
        if (a.surTemps != b.surTemps)
            echec (std::string (p) + " : les attaques sur les temps ont bouge");
        if (b.droites != 0)
            echec (std::string (p) + " : des contretemps droits restent en ternaire");
        if (b.paires > 0 && std::abs (b.moyenne() - 2.0) > 0.05)
            echec (std::string (p) + " : rapport longue / courte en ternaire loin de 2 (" + f2 (b.moyenne()) + ")");
    }
    std::printf ("\nSans ternaire : %d / %d exports identiques a l'octet a ceux d'avant.\n\n", identiques, nb);
    if (identiques != nb)
        echec ("sans ternaire, un export a change");

    // Recettes avec batterie.
    std::vector<Recette> batteries;
    for (const auto& r : recettes)
        if (r.roles.batterie && composer (base, r))
            batteries.push_back (r);

    // 2. Swing de la batterie.
    std::printf ("## Swing de la batterie, %d recettes avec batterie\n\n| Swing | Croches de la batterie : rapport longue / courte | Basse calee sur le kick : rapport |\n|---|---|---|\n",
                 static_cast<int> (batteries.size()));
    double precedent = 0.0;
    for (const double sw : { 0.0, 0.5, 1.0 })
    {
        Croches b, ba;
        for (auto r : batteries)
        {
            r.roles.reglagesBatterie.swing = sw;
            int tpb = 480;
            const auto a = attaques (exporterMidi (base, composer (base, r)), tpb);
            if (const auto it = a.find ("Batterie"); it != a.end())
                b.ajouter (it->second, tpb);
            if (const auto it = a.find ("Basse"); it != a.end() && basseKickDe (base, r.roles) != BasseKick::libre)
                ba.ajouter (it->second, tpb);
        }
        const double attendu = (0.5 + sw / 6.0) / (0.5 - sw / 6.0);
        std::printf ("| %d %% | %s (attendu sur une grille droite : %s) | %s |\n", static_cast<int> (std::lround (sw * 100)), f2 (b.moyenne()).c_str(), f2 (attendu).c_str(),
                     ba.paires > 0 ? f2 (ba.moyenne()).c_str() : "-");
        // Les patrons deja ternaires (shuffle, jazz : douze pas) gardent leurs croches aux deux tiers : a 0 %, le rapport
        // depasse 1 ; il doit monter avec le swing et atteindre 2 a 100 %.
        if (b.moyenne() < precedent - 1.0e-9)
            echec ("swing " + f2 (sw) + " : rapport de la batterie qui baisse");
        precedent = b.moyenne();
        if (sw == 1.0 && std::abs (b.moyenne() - attendu) > 0.05)
            echec ("swing 100 % : rapport de la batterie loin de 2");
    }

    // 3. Force des fantomes.
    std::printf ("\n## Force des fantomes (regle batterie-fantomes)\n\n| Fantomes | Notes fantomes | Force moyenne | Notes de batterie |\n|---|---|---|---|\n");
    std::vector<std::vector<NoteRythmee>> patrons;
    for (const auto& r : batteries)
        patrons.push_back (composer (base, r).batterie.notes);
    for (const double f : { 0.0, 0.35, 0.7, 1.0 })
    {
        int fant = 0, total = 0;
        double force = 0.0;
        bool memes = true;
        for (size_t i = 0; i < batteries.size(); ++i)
        {
            auto r = batteries[i];
            r.roles.reglagesBatterie.fantomes = f;
            const auto c = composer (base, r);
            total += static_cast<int> (c.batterie.notes.size());
            // Les fantomes : les notes a la force fantome du patron (comparees au patron a 35 %).
            std::set<std::pair<long, int>> fantomes;
            for (const auto& n : patrons[i])
                if (n.force == forceFantome)
                    fantomes.insert ({ std::lround (n.debut * 3840.0), n.hauteur });
            for (const auto& n : c.batterie.notes)
                if (fantomes.count ({ std::lround (n.debut * 3840.0), n.hauteur }) > 0)
                {
                    ++fant;
                    force += n.force;
                }
            if (f == 0.35 && c.batterie.notes != patrons[i])
                memes = false;
            if (f == 0.0 && ! fantomes.empty() && c.batterie.notes.size() + fantomes.size() != patrons[i].size())
                echec ("fantomes 0 % : des notes autres que les fantomes ont disparu");
        }
        std::printf ("| %d %% | %d | %s | %d |\n", static_cast<int> (std::lround (f * 100)), fant, fant > 0 ? f2 (force / fant).c_str() : "-", total);
        if (! memes)
            echec ("fantomes 35 % : la batterie d'avant a change");
        if (f == 0.0 && fant != 0)
            echec ("fantomes 0 % : des fantomes jouent encore");
    }

    // 4. Ouverture du charley.
    std::printf ("\n## Ouverture du charley (regle batterie-ouverture)\n\n| Ouverture | Charleys ouverts par mesure | Fermes sur les contretemps par mesure | Doublons |\n|---|---|---|---|\n");
    for (const double o : { 0.0, 0.25, 0.5, 1.0 })
    {
        int ouverts = 0, fermesContre = 0, doublons = 0, mesures = 0;
        for (auto r : batteries)
        {
            r.roles.reglagesBatterie.ouverture = o;
            const auto c = composer (base, r);
            mesures += static_cast<int> (c.accords.size()) / r.accordsParMesure;
            std::set<long> dates;
            for (const auto& n : c.batterie.notes)
            {
                const double fr = n.debut - std::floor (n.debut);
                if (n.hauteur == 46)
                {
                    ++ouverts;
                    if (! dates.insert (std::lround (n.debut * 3840.0)).second)
                        ++doublons;
                }
                if (n.hauteur == 42 && std::abs (fr - 0.5) < 1.0e-6)
                    ++fermesContre;
            }
        }
        std::printf ("| %d %% | %s | %s | %d |\n", static_cast<int> (std::lround (o * 100)), f2 (ouverts / std::max (1.0, 1.0 * mesures)).c_str(),
                     f2 (fermesContre / std::max (1.0, 1.0 * mesures)).c_str(), doublons);
        if (doublons > 0)
            echec ("ouverture : deux charleys ouverts a la meme date");
        if (o == 1.0 && fermesContre > 0)
            echec ("ouverture 100 % : un contretemps garde son charley ferme");
    }

    // 5. Jeux de basse, sur une recette fixe (la eolien, i VI III VII, 8 mesures) avec une batterie rock.
    const char* gabarit = R"({ "recette": 1, "tonique": "la", "mode": "eolien", "style": "rock-pop-folk", "tempo": 100, "graine": 20261205,
      "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true },
      "sections": [ { "nom": "A", "mesures": 8, "progression": [ "i", "VI", "III", "VII", "i", "VI", "III", "VII" ] } ],
      "voix": { "nombre": 4, "texture": "independantes" },
      "roles": { "basse": { "jeu": "JEU" }, "batterie": { "style": "rock", "basse_kick": "libre" } } })";
    std::printf ("\n## Jeux de basse (regle basse-jeu-dessins), la eolien, i VI III VII, 8 mesures, batterie rock\n\n"
                 "| Jeu | Attaques par mesure | Sur les temps | Avec un kick | Hauteurs par accord |\n|---|---|---|---|---|\n");
    for (const char* jeu : { "tenue", "pedale", "pulsee", "croches", "contretemps", "octaves", "fondamentale-quinte", "fondamentale-quinte-octave",
                             "arpege-1-3-5", "poussee", "reggae", "tumbao", "funk", "shuffle", "marchante", "roulante", "psytrance", "pointee",
                             "galop", "slap", "dub", "drum-and-bass", "hip-hop", "bossa", "afrobeat", "deux-doubles" })
    {
        std::string t = gabarit;
        t.replace (t.find ("JEU"), 3, jeu);
        const auto lu = lireRecette (base, t);
        const auto c = lu ? composer (base, *lu.valeur) : Composition {};
        if (! lu || ! c)
        {
            echec (std::string (jeu) + " : ne se compose pas");
            continue;
        }
        if (composer (base, *lu.valeur).basse.notes != c.basse.notes)
            echec (std::string (jeu) + " : pas deterministe");
        std::set<long> kicks;
        for (const auto& n : c.batterie.notes)
            if (n.hauteur == 36)
                kicks.insert (std::lround (n.debut * 3840.0));
        int surTemps = 0, avecKick = 0;
        std::map<int, std::set<int>> hauteurs;
        for (const auto& n : c.basse.notes)
        {
            surTemps += std::abs (n.debut - std::round (n.debut)) < 1.0e-6 ? 1 : 0;
            avecKick += kicks.count (std::lround (n.debut * 3840.0)) > 0 ? 1 : 0;
            hauteurs[static_cast<int> (n.debut / 4.0 + 1.0e-9)].insert (n.hauteur);
        }
        double h = 0.0;
        for (const auto& [k, s] : hauteurs)
            h += static_cast<double> (s.size());
        const double n = static_cast<double> (std::max<size_t> (1, c.basse.notes.size()));
        std::printf ("| %s | %s | %s | %s | %s |\n", jeu, f2 (c.basse.notes.size() / 8.0).c_str(), f2 (surTemps / n).c_str(), f2 (avecKick / n).c_str(),
                     f2 (h / std::max<size_t> (1, hauteurs.size())).c_str());
        if (c.basse.notes.empty())
            echec (std::string (jeu) + " : aucune note");
    }

    std::printf ("\n%s\n", echecs == 0 ? "objectifs de l'etape AG tenus" : "objectifs de l'etape AG NON tenus");
    return verifier && echecs > 0 ? 1 : 0;
}
