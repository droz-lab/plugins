// Mesures des messages de controle (chaine 6, etape AK ; regle 17 de paliers/CHAINE-6.md : un test de MESURE).
// Chaque recette de recettes/ecoute/ qui pose une batterie est exportee AVANT (telle quelle : aucun message, comme le
// plugin 0.1.28) puis APRES, dans cinq essais :
// - ducking : chaque role ton pose sort le CC 11, ducking 60 % ; mesures : part des kicks de l'export ou le CC de chaque
//   role descend (a 51, la date du kick meme), part des kicks suivis d'un retour complet (127) avant le kick suivant quand
//   ils sont espaces d'une croche au moins, messages par noire (moyenne, plus grand nombre sur une noire) ;
// - tension (recette avec "tension": true), arche, montee, vague : les accords sortent le CC 1 sur cette courbe, sans
//   ducking ; mesures : etendue utilisee (plus grande valeur - plus petite), messages par noire, et pour la tension la
//   correlation entre la valeur moyenne du CC dans chaque case et la tension de la case (Pearson).
// Usage : compost_moteur_messages <savoir> <recettes> [--verifier]. Avec --verifier, objectifs de l'etape AK (echec =
// code 1) : avant, aucun CC ; apres, 100 % des kicks font descendre chaque role, 100 % des retours complets quand l'ecart
// le permet, au plus 32 messages par noire et par role, meme fichier a chaque export, correlation de la tension >= 0,95,
// etendue >= 100 pour arche, montee et vague ; aucune composition qui echoue.
#include "compost/messages.h"
#include "compost/recette.h"
#include "compost/savoir.h"
#include "compost/version.h"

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

struct EvMidi
{
    std::uint32_t tick = 0;
    std::uint8_t statut = 0, a = 0, b = 0;
};

// Un fichier MIDI de format 1 tel que l'export l'ecrit (un octet de statut a chaque evenement).
std::vector<EvMidi> lireMidi (const std::vector<std::uint8_t>& o)
{
    std::vector<EvMidi> ev;
    size_t i = 14;
    const auto vlq = [&] (size_t& j) {
        std::uint32_t v = 0;
        while (j < o.size())
        {
            const auto x = o[j++];
            v = (v << 7) | (x & 0x7Fu);
            if ((x & 0x80u) == 0)
                break;
        }
        return v;
    };
    while (i + 8 <= o.size())
    {
        const std::uint32_t l = (std::uint32_t (o[i + 4]) << 24) | (std::uint32_t (o[i + 5]) << 16) | (std::uint32_t (o[i + 6]) << 8) | o[i + 7];
        size_t j = i + 8;
        const size_t fin = std::min (o.size(), j + l);
        std::uint32_t tick = 0;
        while (j < fin)
        {
            tick += vlq (j);
            const auto s = o[j++];
            if (s == 0xFF)
            {
                ++j;
                j += vlq (j);
                continue;
            }
            EvMidi e { tick, s, 0, 0 };
            e.a = o[j++];
            if ((s >> 4) != 0xC && (s >> 4) != 0xD)
                e.b = o[j++];
            ev.push_back (e);
        }
        i = fin;
    }
    return ev;
}

constexpr std::uint32_t tN = 480; // ticks par noire de l'export

double pc (long a, long b) { return b > 0 ? 100.0 * static_cast<double> (a) / static_cast<double> (b) : 0.0; }

double pearson (const std::vector<double>& x, const std::vector<double>& y)
{
    const size_t n = std::min (x.size(), y.size());
    if (n < 2)
        return 1.0;
    double mx = 0.0, my = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        mx += x[i];
        my += y[i];
    }
    mx /= static_cast<double> (n);
    my /= static_cast<double> (n);
    double sxy = 0.0, sxx = 0.0, syy = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        sxy += (x[i] - mx) * (y[i] - my);
        sxx += (x[i] - mx) * (x[i] - mx);
        syy += (y[i] - my) * (y[i] - my);
    }
    return sxx > 0.0 && syy > 0.0 ? sxy / std::sqrt (sxx * syy) : 1.0;
}

struct Cumul
{
    long pieces = 0, echecs = 0, ccAvant = 0;
    long kicks = 0, descentes = 0, retoursPossibles = 0, retours = 0;
    long messages = 0;
    double noires = 0.0;
    int maxParNoire = 0;
    int mini = 127, maxi = 0;
    std::vector<double> correlations;
    bool deterministe = true;
};
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_messages <savoir> <recettes> [--verifier]\n");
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

    const char* const essais[] = { "ducking", "tension", "arche", "montee", "vague" };
    std::map<int, Cumul> table;
    int recettes = 0;
    for (const auto& p : fichiers)
    {
        const auto lu = lireRecette (base, lire (p));
        if (! lu || ! lu.valeur->roles.batterie || lu.valeur->sorties != Sorties::roles)
            continue;
        ++recettes;
        Recette r0 = *lu.valeur;
        r0.messages = {}; // les recettes de l'etape AK en portent : avant = sans, comme la 0.1.28
        r0.roles.fx = false; // etape CF : la courbe des FX n'est pas un message de l'etape AK (ses recettes en portent)
        long ccAvant = 0;
        {
            const auto c = composer (base, r0);
            for (const auto& e : lireMidi (exporterMidi (base, c)))
                ccAvant += (e.statut & 0xF0) == 0xB0 ? 1 : 0;
        }
        for (int essai = 0; essai < 5; ++essai)
        {
            Cumul& t = table[essai];
            t.ccAvant += ccAvant;
            Recette r = r0;
            const bool poses[4] { r.roles.basse, true, r.roles.arpege, r.roles.melodie };
            if (essai == 0)
            {
                for (int k = 0; k < 4; ++k)
                    if (poses[k])
                        r.messages[static_cast<size_t> (k)] = { Courbe::aucune, 11, 0.6 };
            }
            else
            {
                r.messages[1] = { static_cast<Courbe> (essai), 1, 0.0 };
                if (essai == 1)
                    r.tension = true;
            }
            const auto c = composer (base, r);
            if (! c || c.accords.empty())
            {
                ++t.echecs;
                continue;
            }
            ++t.pieces;
            const auto midi = exporterMidi (base, c);
            t.deterministe = t.deterministe && midi == exporterMidi (base, composer (base, r));
            const auto ev = lireMidi (midi);
            std::uint32_t finTick = 0;
            std::vector<std::uint32_t> kicks;
            std::map<int, std::vector<EvMidi>> cc; // par canal
            for (const auto& e : ev)
            {
                finTick = std::max (finTick, e.tick);
                if (e.statut == 0x99 && (e.a == 35 || e.a == 36) && e.b > 0)
                    kicks.push_back (e.tick);
                if ((e.statut & 0xF0) == 0xB0)
                    cc[e.statut & 0x0F].push_back (e);
            }
            std::sort (kicks.begin(), kicks.end());
            kicks.erase (std::unique (kicks.begin(), kicks.end()), kicks.end());
            const double noires = static_cast<double> (r.temps) * static_cast<double> (c.accords.size()) / r.accordsParMesure;
            for (const auto& [canal, liste] : cc)
            {
                t.messages += static_cast<long> (liste.size());
                t.noires += noires;
                std::map<std::uint32_t, int> parNoire;
                for (const auto& e : liste)
                {
                    ++parNoire[e.tick / tN];
                    t.mini = std::min (t.mini, static_cast<int> (e.b));
                    t.maxi = std::max (t.maxi, static_cast<int> (e.b));
                }
                for (const auto& [n, k] : parNoire)
                    t.maxParNoire = std::max (t.maxParNoire, k);
                if (essai == 0)
                    for (size_t i = 0; i < kicks.size(); ++i)
                    {
                        ++t.kicks;
                        bool descend = false;
                        for (const auto& e : liste)
                            descend = descend || (e.tick == kicks[i] && e.b == 51);
                        t.descentes += descend ? 1 : 0;
                        const std::uint32_t suivant = i + 1 < kicks.size() ? kicks[i + 1] : finTick + 1;
                        if (suivant - kicks[i] >= tN / 2 && i + 1 < kicks.size())
                        {
                            ++t.retoursPossibles;
                            bool retour = false;
                            for (const auto& e : liste)
                                retour = retour || (e.tick > kicks[i] && e.tick < suivant && e.b == 127);
                            t.retours += retour ? 1 : 0;
                        }
                    }
            }
            if (essai == 1 && c.tension.size() == c.accords.size() && cc.count (1) > 0)
            {
                // Valeur moyenne du CC sur chaque case (en echantillonnant la valeur tenue a chaque 32e de noire).
                const auto& liste = cc[1];
                const double noiresCase = static_cast<double> (r.temps) / r.accordsParMesure;
                std::vector<double> moyennes, tensions;
                for (size_t k = 0; k < c.accords.size(); ++k)
                {
                    double somme = 0.0;
                    int n = 0;
                    for (double d = k * noiresCase; d < (k + 1) * noiresCase - 1.0e-9; d += pasMessages)
                    {
                        const auto tick = static_cast<std::uint32_t> (std::llround (d * tN * facteurMesure (r))); // etape AL : grille -> temps reel
                        int v = 127;
                        for (const auto& e : liste)
                            if (e.tick <= tick)
                                v = e.b;
                        somme += v;
                        ++n;
                    }
                    moyennes.push_back (n > 0 ? somme / n : 0.0);
                    // La rampe va de la tension de la case a celle de la suivante : la moyenne vise leur milieu.
                    const double suivante = c.tension[(k + 1) % c.tension.size()];
                    tensions.push_back (0.5 * (c.tension[k] + suivante));
                }
                t.correlations.push_back (pearson (moyennes, tensions));
            }
        }
    }

    int echecs = 0;
    const auto echec = [&] (const std::string& m) {
        std::printf ("ECHEC : %s\n", m.c_str());
        ++echecs;
    };
    std::printf ("# Mesures de l'etape AK (messages de controle)\n\n");
    std::printf ("Produit par `compost_moteur_messages savoir recettes` (moteur %s). Regle 17 de paliers/CHAINE-6.md : avant (0.1.28, "
                 "aucun message) et apres. %d recettes d'ecoute avec une batterie.\n\n", versionMoteur, recettes);
    std::printf ("| Essai | Pieces | CC avant | Kicks ou le CC descend (par role) | Retours complets avant le kick suivant | Messages par noire (moyenne / plus) | Etendue | Correlation avec la tension |\n");
    std::printf ("|---|---|---|---|---|---|---|---|\n");
    for (int essai = 0; essai < 5; ++essai)
    {
        const auto& t = table[essai];
        double correlation = 1.0;
        for (const double x : t.correlations)
            correlation = std::min (correlation, x);
        std::printf ("| %s | %ld | %ld | %s | %s | %.1f / %d | %d a %d | %s |\n", essais[essai], t.pieces, t.ccAvant,
                     essai == 0 ? (std::to_string (t.descentes) + " sur " + std::to_string (t.kicks) + " (" + std::to_string (static_cast<int> (std::lround (pc (t.descentes, t.kicks)))) + " %)").c_str() : "-",
                     essai == 0 ? (std::to_string (t.retours) + " sur " + std::to_string (t.retoursPossibles) + " (" + std::to_string (static_cast<int> (std::lround (pc (t.retours, t.retoursPossibles)))) + " %)").c_str() : "-",
                     t.noires > 0.0 ? static_cast<double> (t.messages) / t.noires : 0.0, t.maxParNoire, t.maxi >= t.mini ? t.mini : 0, t.maxi,
                     essai == 1 ? (t.correlations.empty() ? std::string ("-") : (std::to_string (correlation).substr (0, 5) + " (la plus faible, " + std::to_string (t.correlations.size()) + " pieces)")).c_str() : "-");
        if (! verifier)
            continue;
        if (t.echecs > 0)
            echec (std::string (essais[essai]) + " : " + std::to_string (t.echecs) + " composition(s) en echec");
        if (t.ccAvant != 0)
            echec ("avant : des CC dans un export sans messages");
        if (! t.deterministe)
            echec (std::string (essais[essai]) + " : deux exports differents de la meme recette");
        if (t.maxParNoire > 32)
            echec (std::string (essais[essai]) + " : plus de 32 messages sur une noire");
        if (essai == 0 && (t.kicks == 0 || t.descentes != t.kicks))
            echec ("ducking : un kick ne fait pas descendre un role");
        if (essai == 0 && t.retours != t.retoursPossibles)
            echec ("ducking : un retour incomplet avant le kick suivant");
        if (essai == 1 && (t.correlations.empty() || correlation < 0.95))
            echec ("tension : correlation sous 0,95");
        if (essai >= 2 && t.maxi - t.mini < 100)
            echec (std::string (essais[essai]) + " : etendue sous 100");
    }
    std::printf ("\nEssai ducking : chaque role ton pose sort le CC 11, ducking 60 %% (127 x 0,4 = 51 au kick). Essais de courbe : les "
                 "accords sortent le CC 1, sans ducking ; tension avec \"tension\": true. Grille d'un 32e de noire : 32 messages par "
                 "noire au plus.\n");
    return echecs == 0 ? 0 : 1;
}
