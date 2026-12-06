// Mesures du contrechant (chaine 6, etape AO ; regle 17 de paliers/CHAINE-6.md : un test de MESURE). Chaque recette de
// recettes/ecoute/ (systeme de douze pas, sorties par roles) est composee avec une melodie (celle de la recette, sinon
// la melodie par defaut) et le contrechant. AVANT (moteur 0.32.0, Compost 0.1.32 : pas de contrechant) : la seconde
// ligne qu'on entendait a cote de la melodie etait la voix haute des accords, tenue a chaque accord. APRES : le
// contrechant, dans chacun de ses jeux (Dessous) et en Complementaire Dessus.
// Mesures, sur les attaques de la ligne :
// - fautes : quintes, octaves, unissons paralleles ou consecutifs contre la melodie ou la basse (critiquerContrechant,
//   licences comprises), pour 100 attaques ;
// - croisements et unissons avec la melodie, pour 100 attaques ;
// - mouvement contraire : part des paires d'attaques ou les deux lignes bougent et vont en sens oppose ;
// - attaques ensemble : part des attaques de la ligne, hors changements d'accord, qui tombent avec une attaque de la
//   melodie (rythme complementaire : plus bas, mieux) ;
// - notes guides : part des attaques sur temps fort qui sont la tierce ou la septieme de l'accord ;
// - degres : part des intervalles d'au plus un ton.
// Usage : compost_moteur_contrechant_mesures <savoir> <recettes> [--verifier]. Avec --verifier (echec = code 1) : au moins
// 20 recettes ; determinisme a 100 % ; en Complementaire Dessous : moins de fautes et plus de mouvement contraire qu'avant,
// moins de 1 faute pour 100 attaques, attaques ensemble sous 10 %, plus de notes guides qu'avant.
#include "compost/accords.h"
#include "compost/lignes.h"
#include "compost/recette.h"
#include "compost/savoir.h"
#include "compost/version.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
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
int signe (int v) { return (v > 0) - (v < 0); }

int sonneA (const LigneRole& l, double t)
{
    int h = -1;
    for (const auto& n : l.notes)
    {
        if (n.debut > t + 1.0e-9)
            break;
        if (n.fin > t + 1.0e-9)
            h = n.hauteur;
    }
    return h;
}

struct Cumul
{
    int attaques = 0, fautes = 0, croisements = 0, bougent = 0, contraires = 0, ensemble = 0, forts = 0, guides = 0,
        intervalles = 0, degres = 0;
    void ajouter (const Cumul& c)
    {
        attaques += c.attaques;
        fautes += c.fautes;
        croisements += c.croisements;
        bougent += c.bougent;
        contraires += c.contraires;
        ensemble += c.ensemble;
        forts += c.forts;
        guides += c.guides;
        intervalles += c.intervalles;
        degres += c.degres;
    }
};

Cumul mesurer (const Base& base, const Composition& c, const LigneRole& l, const std::vector<int>& tierces,
               const std::vector<int>& septiemes)
{
    Cumul x;
    const double npc = static_cast<double> (c.recette.temps) / c.recette.accordsParMesure;
    const double mesure = static_cast<double> (std::max (1, c.recette.temps));
    for (const auto& v : critiquerContrechant (base, c, l))
    {
        if (v.texte.find ("paralleles") != std::string::npos || v.texte.find ("consecutives") != std::string::npos)
            ++x.fautes;
        else if (v.texte.find ("croisement") != std::string::npos || v.texte.find ("unisson") != std::string::npos)
            ++x.croisements;
    }
    for (size_t i = 0; i < l.notes.size(); ++i)
    {
        const auto& n = l.notes[i];
        ++x.attaques;
        const bool changement = std::abs (n.debut / npc - std::round (n.debut / npc)) < 1.0e-6;
        for (const auto& m : c.melodie.notes)
            if (! changement && std::abs (m.debut - n.debut) < 1.0e-6)
            {
                ++x.ensemble;
                break;
            }
        const size_t k = std::min (c.accords.size() - 1, static_cast<size_t> (std::floor (n.debut / npc + 1.0e-9)));
        const bool fort = std::abs (n.debut / npc - std::round (n.debut / npc)) < 1.0e-6 || std::fmod (n.debut + 1.0e-9, mesure) < 2.0e-9;
        if (fort)
        {
            ++x.forts;
            x.guides += classe (n.hauteur) == tierces[k] || classe (n.hauteur) == septiemes[k] ? 1 : 0;
        }
        if (i == 0)
            continue;
        const auto& p = l.notes[i - 1];
        ++x.intervalles;
        x.degres += std::abs (n.hauteur - p.hauteur) <= 2 ? 1 : 0;
        const int m1 = sonneA (c.melodie, p.debut), m2 = sonneA (c.melodie, n.debut);
        if (m1 >= 0 && m2 >= 0 && m1 != m2 && n.hauteur != p.hauteur)
        {
            ++x.bougent;
            x.contraires += signe (m2 - m1) == -signe (n.hauteur - p.hauteur) ? 1 : 0;
        }
    }
    return x;
}

std::string pc (int a, int b)
{
    if (b <= 0)
        return "-";
    char t[32];
    std::snprintf (t, sizeof t, "%d %%", static_cast<int> (std::lround (100.0 * a / b)));
    return t;
}

double pour100 (int a, int b) { return b > 0 ? 100.0 * a / b : 0.0; }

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
        std::fprintf (stderr, "usage : compost_moteur_contrechant_mesures <savoir> <recettes> [--verifier]\n");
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
    constexpr int nbCas = 4;
    const char* const noms[nbCas] = { "Longues", "Complementaire", "Reponse", "Complementaire dessus" };
    Cumul avant, apres[nbCas];
    int recettes = 0, echecs = 0, deterministes = 0;
    std::string detail;
    for (const auto& p : fichiers)
    {
        const auto lu = lireRecette (base, lire (p));
        if (! lu || lu.valeur->sorties != Sorties::roles)
            continue;
        Recette r = *lu.valeur;
        r.roles.melodie = true; // la melodie de la recette, sinon celle par defaut
        r.roles.contrechant = true;
        r.roles.reglagesContrechant = {};
        const auto c = composer (base, r);
        if (! c)
        {
            if (c.erreur.find ("douze pas") == std::string::npos)
            {
                ++echecs;
                detail += "  echec : " + p.filename().string() + " : " + c.erreur + "\n";
            }
            continue;
        }
        ++recettes;
        // Tierce et septieme de chaque accord (en etat fondamental), comme le contrechant les appelle notes guides.
        std::vector<int> tierces (c.accords.size(), -1), septiemes (c.accords.size(), -1);
        const double npc = static_cast<double> (r.temps) / r.accordsParMesure;
        {
            const Mode* mode = base.mode (r.mode);
            const Systeme* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
            const auto ton = s != nullptr ? s->lireNote (r.tonique) : std::nullopt;
            for (size_t k = 0; s != nullptr && ton && k < c.accords.size(); ++k)
            {
                Accord droit = c.accords[k];
                droit.renversement = 0;
                const auto d = classesAccord (*s, droit);
                const int t0 = s->classeNote (*ton);
                if (d.size() >= 3) tierces[k] = classe (d[1] + t0);
                if (d.size() >= 4) septiemes[k] = classe (d[3] + t0);
            }
        }
        // AVANT : la voix haute des accords, une note par case (tenue).
        LigneRole haute;
        for (size_t k = 0; k < c.realisation.hauteurs.size(); ++k)
            if (! c.realisation.hauteurs[k].empty())
            {
                const int h = c.realisation.hauteurs[k].back();
                if (! haute.notes.empty() && haute.notes.back().hauteur == h)
                    haute.notes.back().fin = (k + 1) * npc;
                else
                    haute.notes.push_back ({ k * npc, (k + 1) * npc, 0, h, 85 });
            }
        avant.ajouter (mesurer (base, c, haute, tierces, septiemes));
        for (int cas = 0; cas < nbCas; ++cas)
        {
            ReglagesContrechant rc;
            rc.jeu = cas == 3 ? JeuContrechant::complementaire : static_cast<JeuContrechant> (cas);
            rc.place = cas == 3 ? PlaceContrechant::dessus : PlaceContrechant::dessous;
            const auto l = composerContrechant (base, c, rc);
            if (! l)
            {
                ++echecs;
                detail += "  echec : " + p.filename().string() + " (" + noms[cas] + ") : " + l.erreur + "\n";
                continue;
            }
            apres[cas].ajouter (mesurer (base, c, l, tierces, septiemes));
        }
        const auto encore = composer (base, r);
        deterministes += encore && encore.contrechant.notes == c.contrechant.notes ? 1 : 0;
    }
    std::string t = "Contrechant (etape AO), moteur " + std::string (versionMoteur) + " : " + std::to_string (recettes) + " recettes d'ecoute\n\n";
    t += "| Mesure (toutes les recettes) | Avant : voix haute des accords (0.1.32) |";
    for (const char* n : noms)
        t += std::string (" ") + n + " |";
    t += "\n|---|---|---|---|---|---|\n";
    const auto ligne = [&] (const char* nom, auto f) {
        std::string s = std::string ("| ") + nom + " | " + f (avant) + " |";
        for (const auto& a : apres)
            s += " " + f (a) + " |";
        return s + "\n";
    };
    t += ligne ("Fautes contre melodie ou basse (quintes, octaves, unissons), pour 100 attaques",
                [] (const Cumul& c) { return un (pour100 (c.fautes, c.attaques)); });
    t += ligne ("Croisements et unissons avec la melodie, pour 100 attaques",
                [] (const Cumul& c) { return un (pour100 (c.croisements, c.attaques)); });
    t += ligne ("Mouvement contraire (quand les deux lignes bougent)", [] (const Cumul& c) { return pc (c.contraires, c.bougent); });
    t += ligne ("Attaques en meme temps que la melodie, hors changements d'accord", [] (const Cumul& c) { return pc (c.ensemble, c.attaques); });
    t += ligne ("Notes guides (tierce, septieme) sur les temps forts", [] (const Cumul& c) { return pc (c.guides, c.forts); });
    t += ligne ("Intervalles d'au plus un ton", [] (const Cumul& c) { return pc (c.degres, c.intervalles); });
    t += ligne ("Attaques", [] (const Cumul& c) { return std::to_string (c.attaques); });
    t += "\nMeme recette, meme contrechant : " + pc (deterministes, recettes) + "\n";
    if (! detail.empty())
        t += "\n" + detail;
    const auto& comp = apres[1];
    const bool ok = recettes >= 20 && echecs == 0 && deterministes == recettes
                    && pour100 (comp.fautes, comp.attaques) < pour100 (avant.fautes, avant.attaques)
                    && pour100 (comp.fautes, comp.attaques) < 1.0
                    && comp.contraires * std::max (1, avant.bougent) > avant.contraires * std::max (1, comp.bougent)
                    && comp.ensemble * 10 < comp.attaques
                    && comp.guides * std::max (1, avant.forts) > avant.guides * std::max (1, comp.forts);
    t += std::string ("\nobjectifs de l'etape AO : ") + (ok ? "atteints" : "PAS atteints") + "\n";
    std::fputs (t.c_str(), stdout);
    return verifier && ! ok ? 1 : 0;
}
