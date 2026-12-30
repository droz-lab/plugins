// Temoins musicaux du moteur (chaine 9, etape DT ; docs/METHODE.md, parties 4.1 et 6.12). Chaque recette du depot
// (recettes/*.json et recettes/ecoute/**/*.json, hors banque) est composee, et ce qu'elle joue est ecrit en clair :
// la grille de chaque section, les accords realises case par case, puis les notes de chaque role (basse, arpege,
// melodie, batterie, nappe, contrechant, FX) et la courbe des FX, telles que composer() les rend. Ce que l'export pose
// ensuite (rythme et ornements des accords, ternaire, swing, groove) est garde en empreinte : pour chaque piste du
// fichier MIDI, le nombre de notes et une empreinte de leurs debuts, fins, canaux, hauteurs et forces. Pas dans le
// temoin : pitch bend, messages de controle, accordage (ils passent par cos et pow, qui ne donnent pas le meme dernier
// chiffre sous Linux et Windows). Le tout est compare ligne a ligne au fichier garde
// dans recettes/temoins/. Un accord ou une note qui change fait echouer le test, qui dit quelle recette, quelle ligne,
// ce qui etait attendu et ce qui sort. Orbiter et Cosmogony utilisent ce moteur : leurs PR lancent ce test aussi.
// Usage : compost_moteur_temoins <savoir> <recettes> [--refaire]
//   sans option : compare (echec = code 1) ; une recette sans temoin ou un temoin sans recette est un echec.
//   --refaire   : recrit recettes/temoins/. A faire seulement quand le changement de musique est voulu, dans la meme
//                 PR, qui le dit en clair (regle 26 de paliers/CHAINE-9.md) ; reecouter avant de fusionner.
#include "compost/recette.h"
#include "compost/savoir.h"

#include <choc/audio/choc_MIDIFile.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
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
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

// Dates en milliemes de noire, arrondies : lisible, et sans le dernier chiffre d'un double.
long long milli (double noires) { return std::llround (noires * 1000.0); }

void ecrireLigne (std::string& s, const char* nom, const LigneRole& l)
{
    if (l.notes.empty())
        return;
    s += std::string ("[") + nom + "] " + std::to_string (l.notes.size()) + " notes (debut fin hauteur force voix)\n";
    char t[96];
    for (const auto& n : l.notes)
    {
        std::snprintf (t, sizeof t, "%lld %lld %d %d %d\n", milli (n.debut), milli (n.fin), n.hauteur, n.force, n.voix);
        s += t;
    }
}

std::string temoinDe (const Base& base, const Composition& c)
{
    std::string s;
    const auto grilles = grillesDe (base, c);
    for (size_t i = 0; i < grilles.size(); ++i)
        s += "[grille " + std::to_string (i + 1) + "] " + grilles[i] + "\n";
    s += "[accords] " + std::to_string (c.realisation.hauteurs.size()) + " cases (chiffrage : hauteurs de la basse vers le haut)\n";
    for (size_t i = 0; i < c.realisation.hauteurs.size(); ++i)
    {
        s += i < c.chiffrages.size() ? c.chiffrages[i] : std::string ("?");
        s += " :";
        for (const int h : c.realisation.hauteurs[i])
            s += " " + std::to_string (h);
        s += "\n";
    }
    ecrireLigne (s, "basse", c.basse);
    ecrireLigne (s, "arpege", c.arpege);
    ecrireLigne (s, "melodie", c.melodie);
    ecrireLigne (s, "batterie", c.batterie);
    ecrireLigne (s, "nappe", c.nappe);
    ecrireLigne (s, "contrechant", c.contrechant);
    ecrireLigne (s, "fx", c.fx);
    if (! c.rampesFx.empty())
    {
        s += "[courbe fx] " + std::to_string (c.rampesFx.size()) + " rampes (debut fin de a)\n";
        char t[96];
        for (const auto& r : c.rampesFx)
        {
            std::snprintf (t, sizeof t, "%lld %lld %lld %lld\n", milli (r.debut), milli (r.fin), milli (r.de), milli (r.a));
            s += t;
        }
    }
    // Apres l'export : une empreinte (FNV-1a 64 bits) des notes de chaque piste du fichier MIDI.
    const auto octets = exporterMidi (base, c);
    choc::midi::File f;
    try
    {
        f.load (octets.data(), octets.size());
    }
    catch (const std::exception& e)
    {
        return s + "[export] illisible : " + e.what() + "\n";
    }
    for (size_t p = 0; p < f.tracks.size(); ++p)
    {
        std::uint64_t h = 1469598103934665603ull;
        const auto meler = [&h] (std::uint64_t v) {
            for (int i = 0; i < 8; ++i)
            {
                h ^= (v >> (8 * i)) & 0xffu;
                h *= 1099511628211ull;
            }
        };
        int notes = 0;
        for (const auto& e : f.tracks[p].events)
        {
            const auto& m = e.message;
            if (! m.isNoteOn() && ! m.isNoteOff())
                continue;
            notes += m.isNoteOn() ? 1 : 0;
            meler (static_cast<std::uint64_t> (e.tickPosition));
            meler (m.isNoteOn() ? 1u : 0u);
            meler (static_cast<std::uint64_t> (m.getChannel0to15()));
            meler (static_cast<std::uint64_t> (m.getNoteNumber()));
            meler (static_cast<std::uint64_t> (m.getVelocity()));
        }
        if (notes == 0)
            continue;
        char t[96];
        std::snprintf (t, sizeof t, "[export piste %zu] %d notes, empreinte %016llx\n", p + 1, notes, static_cast<unsigned long long> (h));
        s += t;
    }
    return s;
}

std::vector<std::string> lignes (const std::string& s)
{
    std::vector<std::string> v;
    std::istringstream f (s);
    for (std::string l; std::getline (f, l);)
    {
        if (! l.empty() && l.back() == '\r')
            l.pop_back();
        v.push_back (l);
    }
    return v;
}

// Nom du temoin : le chemin de la recette sous recettes/, les "/" remplaces par "--", sans ".json".
std::string nomTemoin (const fs::path& recettes, const fs::path& recette)
{
    auto rel = fs::relative (recette, recettes).generic_string();
    rel.resize (rel.size() - 5);
    std::string n;
    for (const char ch : rel)
        n += ch == '/' ? std::string ("--") : std::string (1, ch);
    return n + ".notes.txt";
}
} // namespace

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_temoins <savoir> <recettes> [--refaire]\n");
        return 2;
    }
    const bool refaire = argc > 3 && std::string (argv[3]) == "--refaire";
    const fs::path recettes (argv[2]);
    if (! fs::is_directory (argv[1]) || ! fs::is_directory (recettes))
    {
        std::fprintf (stderr, "ECHEC : dossier de la base ou des recettes introuvable\n");
        return 2;
    }
    const Base base = chargerBase (argv[1]);
    const fs::path dossier = recettes / "temoins";

    std::vector<fs::path> fichiers;
    for (const auto& e : fs::directory_iterator (recettes))
        if (e.is_regular_file() && e.path().extension() == ".json")
            fichiers.push_back (e.path());
    if (fs::exists (recettes / "ecoute"))
        for (const auto& e : fs::recursive_directory_iterator (recettes / "ecoute"))
            if (e.is_regular_file() && e.path().extension() == ".json")
                fichiers.push_back (e.path());
    std::sort (fichiers.begin(), fichiers.end());
    if (fichiers.empty())
    {
        std::fprintf (stderr, "ECHEC : aucune recette dans %s\n", recettes.generic_string().c_str());
        return 2;
    }

    if (refaire)
        fs::create_directories (dossier);
    int echecs = 0, faits = 0;
    std::set<std::string> attendus;
    for (const auto& f : fichiers)
    {
        const auto nom = nomTemoin (recettes, f);
        const auto lu = lireRecette (base, lire (f));
        if (! lu)
        {
            std::printf ("ECHEC %s : recette illisible (%s)\n", nom.c_str(), lu.erreur.c_str());
            ++echecs;
            continue;
        }
        const auto c = composer (base, *lu.valeur);
        if (! c)
        {
            std::printf ("ECHEC %s : rien de compose (%s)\n", nom.c_str(), c.erreur.c_str());
            ++echecs;
            continue;
        }
        const auto obtenu = temoinDe (base, c);
        if (temoinDe (base, composer (base, *lu.valeur)) != obtenu)
        {
            std::printf ("ECHEC %s : deux compositions de la meme recette different\n", nom.c_str());
            ++echecs;
            continue;
        }
        attendus.insert (nom);
        ++faits;
        if (refaire)
        {
            std::ofstream sortie (dossier / nom, std::ios::binary);
            sortie << obtenu;
            sortie.close();
            if (! sortie)
            {
                std::printf ("ECHEC %s : temoin pas ecrit\n", nom.c_str());
                ++echecs;
            }
            continue;
        }
        if (! fs::exists (dossier / nom))
        {
            std::printf ("ECHEC %s : pas de temoin pour cette recette (--refaire l'ecrit)\n", nom.c_str());
            ++echecs;
            continue;
        }
        const auto a = lignes (lire (dossier / nom)), o = lignes (obtenu);
        if (a == o)
            continue;
        ++echecs;
        std::printf ("ECHEC %s : la musique a change (%zu lignes attendues, %zu obtenues)\n", nom.c_str(), a.size(), o.size());
        int montrees = 0;
        std::string section;
        for (size_t i = 0; i < std::max (a.size(), o.size()) && montrees < 8; ++i)
        {
            const std::string la = i < a.size() ? a[i] : "(rien)", lo = i < o.size() ? o[i] : "(rien)";
            if (! lo.empty() && lo[0] == '[')
                section = lo;
            if (la == lo)
                continue;
            std::printf ("  ligne %zu %s\n    attendu : %s\n    obtenu  : %s\n", i + 1, section.c_str(), la.c_str(), lo.c_str());
            ++montrees;
        }
    }
    if (fs::exists (dossier))
        for (const auto& e : fs::directory_iterator (dossier))
        {
            const auto nom = e.path().filename().string();
            if (nom.size() > 10 && nom.ends_with (".notes.txt") && ! attendus.contains (nom))
            {
                if (refaire && echecs == 0) // une recette qui n'a pas compose garde son temoin
                    fs::remove (e.path());
                else if (! refaire)
                {
                    std::printf ("ECHEC %s : temoin sans recette (recette retiree ou renommee ; --refaire le retire)\n", nom.c_str());
                    ++echecs;
                }
            }
        }
    std::printf ("%d recettes, %d temoins %s, %d echecs\n", (int) fichiers.size(), faits, refaire ? "ecrits" : "compares", echecs);
    if (echecs > 0 && ! refaire)
        std::printf ("Si ce changement de musique est voulu : compost_moteur_temoins <savoir> <recettes> --refaire, le dire dans la PR\n"
                     "(docs/METHODE.md, 4.1), prevenir les responsables d'Orbiter et de Cosmogony, et reecouter.\n");
    if (echecs > 0 && refaire)
        std::printf ("Rien n'a ete retire de recettes/temoins/ : corriger les echecs d'abord.\n");
    return echecs > 0 ? 1 : 0;
}
