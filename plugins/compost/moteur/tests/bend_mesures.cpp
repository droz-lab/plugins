// Mesures du pitch bend de la melodie et des reperes de la forme (chaine 6, etape AM ; regle 17 de paliers/CHAINE-6.md :
// un test de MESURE). Chaque recette de recettes/ecoute/ qui pose une melodie est composee et exportee deux fois : telle
// quelle (AVANT : moteur 0.30.0, Compost 0.1.30, aucune molette n'existait) et avec "bend": { "etendue": 12 } (APRES).
// Mesures sur le fichier MIDI exporte, piste de la melodie (canal 4) :
// - liaisons : attaques qui suivent la note d'avant sans silence, d'une autre hauteur (la premiere note exceptee) ;
// - glissees : part de ces liaisons dont l'attaque part tournee, a la valeur juste (l'ecart, borne a l'etendue) ;
// - centre : part des autres attaques qui partent molette au centre ;
// - retours : part des glissades revenues au centre en une double croche au plus ; fin de piece au centre ;
// - messages par noire (au plus) ; notes identiques avec et sans molette ;
// - a +/-2 : part des liaisons dont l'ecart depasse l'etendue (la glissade part de 2 demi-tons).
// Et les reperes de la forme : une phrase par repere de debut de phrase, les lettres comme la melodie les compose.
// Usage : compost_moteur_bend_mesures <savoir> <recettes> [--verifier]. Avec --verifier (echec = code 1) : aucune
// molette avant ; glissees, centre, retours, fin au centre, notes identiques et reperes a 100 % ; au plus 128 messages
// par noire ; au moins 20 recettes avec melodie.
#include "compost/bend.h"
#include "compost/lignes.h"
#include "compost/recette.h"
#include "compost/savoir.h"
#include "compost/version.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <climits>
#include <cstdint>
#include <cstring>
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

struct EvMidi
{
    std::uint32_t tick = 0;
    std::uint8_t statut = 0, a = 0, b = 0;
};

std::vector<EvMidi> lireMidi (const std::vector<std::uint8_t>& o, int& division)
{
    std::vector<EvMidi> ev;
    division = o.size() >= 14 ? (o[12] << 8) | o[13] : 0;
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
            const int hi = s >> 4;
            e.a = o[j++];
            if (hi != 0xC && hi != 0xD)
                e.b = o[j++];
            ev.push_back (e);
        }
        i = fin;
    }
    return ev;
}

struct Releve
{
    int liaisons = 0, glissees = 0, autres = 0, centre = 0, glissades = 0, retours = 0, bornees2 = 0;
    int molettesAvant = 0, messagesMax = 0;
    bool finCentre = true, memesNotes = true, reperes = true;
    int phrases = 0, parts = 0;
};

Releve mesurer (const Base& base, const Recette& r)
{
    Releve x;
    const auto avant = composer (base, r);
    Recette rb = r;
    rb.roles.reglagesMelodie.bend = { true, 12, dureeBendDefaut };
    const auto apres = composer (base, rb);
    if (! avant || ! apres)
    {
        x.reperes = false;
        return x;
    }
    x.memesNotes = avant.melodie.notes == apres.melodie.notes;
    int division = 0;
    for (const auto& e : lireMidi (exporterMidi (base, avant), division))
        x.molettesAvant += (e.statut & 0xF0) == 0xE0 ? 1 : 0;
    const auto ev = lireMidi (exporterMidi (base, apres), division);
    // Les evenements de la piste de la melodie (canal 4), dans l'ordre du fichier.
    int valeur = centreBend, hauteurAvant = -1;
    std::int64_t finAvant = -1;
    std::uint32_t debutTourne = 0;
    bool tourne = false;
    std::vector<std::uint32_t> datesMolette;
    for (const auto& e : ev)
    {
        if (e.statut == 0xE3)
        {
            valeur = e.a | (e.b << 7);
            datesMolette.push_back (e.tick);
            if (valeur != centreBend && ! tourne)
            {
                tourne = true;
                debutTourne = e.tick;
                ++x.glissades;
            }
            else if (valeur == centreBend && tourne)
            {
                tourne = false;
                x.retours += e.tick - debutTourne <= static_cast<std::uint32_t> (std::lround (0.25 * division)) ? 1 : 0;
            }
            continue;
        }
        if (e.statut == 0x83 || (e.statut == 0x93 && e.b == 0))
        {
            if (e.a == hauteurAvant)
                finAvant = e.tick; // la fin de la derniere note attaquee (celle d'avant, chevauchee, ne compte plus)
            continue;
        }
        if (e.statut != 0x93)
            continue;
        const bool liaison = hauteurAvant >= 0 && hauteurAvant != e.a && finAvant >= static_cast<std::int64_t> (e.tick);
        if (liaison)
        {
            ++x.liaisons;
            x.glissees += valeur == valeurBend (hauteurAvant - e.a, 12) ? 1 : 0;
            x.bornees2 += std::abs (hauteurAvant - e.a) > 2 ? 1 : 0;
        }
        else
        {
            ++x.autres;
            x.centre += valeur == centreBend ? 1 : 0;
        }
        hauteurAvant = e.a;
        finAvant = INT64_MAX; // elle sonne : la suivante qui attaque avant sa fin la chevauche (glide), elle la touche
    }
    x.finCentre = valeur == centreBend && ! tourne;
    // Messages par noire : le plus dans une fenetre d'une noire.
    for (size_t i = 0, j = 0; i < datesMolette.size(); ++i)
    {
        while (datesMolette[i] - datesMolette[j] >= static_cast<std::uint32_t> (division))
            ++j;
        x.messagesMax = std::max (x.messagesMax, static_cast<int> (i - j + 1));
    }
    // Reperes de la forme : un debut de phrase par phrase, chaque part a la lettre de la forme.
    const auto& rm = r.roles.reglagesMelodie;
    const auto reps = reperesForme (avant, rm);
    int attendues = 0;
    for (const auto& s : r.sections)
        attendues += (s.mesures + std::max (1, rm.phrase) - 1) / std::max (1, rm.phrase);
    for (const auto& p : reps)
    {
        x.phrases += p.debutPhrase ? 1 : 0;
        x.parts += p.lettre != 0 ? 1 : 0;
        const bool avecParts = rm.forme != FormePhrase::egale && rm.forme != FormePhrase::melangee;
        x.reperes = x.reperes && (p.lettre != 0) == avecParts && p.mesures >= 1;
    }
    x.reperes = x.reperes && x.phrases == attendues;
    return x;
}

std::string pc (int a, int b) { return b <= 0 ? "-" : std::to_string (static_cast<int> (std::lround (100.0 * a / b))) + " %"; }
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_bend_mesures <savoir> <recettes> [--verifier]\n");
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

    Releve t;
    int recettes = 0, echecs = 0, avecBendDeja = 0;
    bool finCentre = true, memesNotes = true, reperes = true;
    std::string detail;
    for (const auto& p : fichiers)
    {
        const auto lu = lireRecette (base, lire (p));
        if (! lu || ! lu.valeur->roles.melodie || lu.valeur->sorties != Sorties::roles)
            continue;
        if (lu.valeur->roles.reglagesMelodie.bend.actif)
        {
            ++avecBendDeja; // les recettes de l'etape AM elles-memes : mesurees comme les autres, sans leur bend
        }
        Recette r = *lu.valeur;
        r.roles.reglagesMelodie.bend = {};
        const auto x = mesurer (base, r);
        ++recettes;
        if (x.liaisons + x.autres == 0)
        {
            ++echecs;
            detail += "  " + p.stem().string() + " : aucune attaque de melodie\n";
            continue;
        }
        t.liaisons += x.liaisons;
        t.glissees += x.glissees;
        t.autres += x.autres;
        t.centre += x.centre;
        t.glissades += x.glissades;
        t.retours += x.retours;
        t.bornees2 += x.bornees2;
        t.molettesAvant += x.molettesAvant;
        t.messagesMax = std::max (t.messagesMax, x.messagesMax);
        t.phrases += x.phrases;
        t.parts += x.parts;
        finCentre = finCentre && x.finCentre;
        memesNotes = memesNotes && x.memesNotes;
        reperes = reperes && x.reperes;
        if (! x.finCentre || ! x.memesNotes || ! x.reperes || x.glissees != x.liaisons || x.centre != x.autres || x.retours != x.glissades)
            detail += "  " + p.stem().string() + " : liaisons " + std::to_string (x.glissees) + "/" + std::to_string (x.liaisons) + ", centre "
                      + std::to_string (x.centre) + "/" + std::to_string (x.autres) + ", retours " + std::to_string (x.retours) + "/"
                      + std::to_string (x.glissades) + (x.finCentre ? "" : ", fin tournee") + (x.memesNotes ? "" : ", notes changees")
                      + (x.reperes ? "" : ", reperes faux") + "\n";
    }

    std::printf ("Pitch bend de la melodie et reperes de la forme (etape AM), moteur %s : %d recettes d'ecoute avec melodie\n\n", versionMoteur, recettes);
    std::printf ("| Mesure (toutes les recettes) | Avant (0.1.30) | Apres (bend +/-12) |\n|---|---|---|\n");
    std::printf ("| Glissades a la molette | 0 (aucune molette) | %d |\n", t.glissades);
    std::printf ("| Liaisons (attaque sans silence, autre hauteur) qui glissent, a la valeur juste | 0 %% | %s (%d sur %d) |\n",
                 pc (t.glissees, t.liaisons).c_str(), t.glissees, t.liaisons);
    std::printf ("| Autres attaques parties molette au centre | 100 %% | %s (%d sur %d) |\n", pc (t.centre, t.autres).c_str(), t.centre, t.autres);
    std::printf ("| Glissades revenues au centre en une double croche | - | %s |\n", pc (t.retours, t.glissades).c_str());
    std::printf ("| Pieces finies molette au centre | - | %s |\n", finCentre ? "100 %" : "non");
    std::printf ("| Notes identiques avec et sans molette | - | %s |\n", memesNotes ? "100 %" : "non");
    std::printf ("| Messages de molette par noire (au plus) | 0 | %d |\n", t.messagesMax);
    std::printf ("| Liaisons plus larges que +/-2 (partent de 2 demi-tons a l'etendue par defaut) | - | %s |\n", pc (t.bornees2, t.liaisons).c_str());
    std::printf ("| Reperes de la forme : phrases, parts (lettres) | aucun dessin | %d phrases, %d parts, %s |\n", t.phrases, t.parts,
                 reperes ? "100 % justes" : "faux");
    if (! detail.empty())
        std::printf ("\nEcarts :\n%s", detail.c_str());

    if (verifier)
    {
        const bool tout = recettes >= 20 && echecs == 0 && t.molettesAvant == 0 && t.liaisons > 0 && t.glissees == t.liaisons && t.centre == t.autres
                          && t.retours == t.glissades && finCentre && memesNotes && reperes && t.messagesMax <= 128;
        std::printf ("\nobjectifs de l'etape AM : %s\n", tout ? "atteints" : "NON ATTEINTS");
        return tout ? 0 : 1;
    }
    (void) avecBendDeja;
    return 0;
}
