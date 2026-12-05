// Mesures de la batterie hors 4/4 (chaine 6, etape AL ; regle 17 de paliers/CHAINE-6.md : un test de MESURE).
// Chaque recette de recettes/ecoute/ dont la mesure n'est pas 4/4 et qui pose une batterie est composee et exportee.
// AVANT (moteur 0.29.0, Compost 0.1.29) : ces recettes etaient refusees (mesure 5/4, 6/8, 7/8, 12/8 inconnue ; 3/4 :
// "les patrons de batterie sont en 4/4"), et le plugin taisait sa batterie hors 4/4 : 0 frappe, aucune basse sur un kick.
// APRES, mesures sur le fichier MIDI exporte (dates en temps reel) :
// - frappes : nombre de frappes par mesure (moyenne) ;
// - grille : part des frappes posees sur la grille du patron dans la vraie mesure (date dans la mesure = multiple de la
//   mesure / pas du patron) ;
// - temps 1 : part des mesures dont le premier temps porte un kick ;
// - basse et kick : en Suit, part des kicks (fantomes exclus) qui portent une attaque de basse a la meme date ;
// - export : signature de la mesure (meta 0x58) et duree = mesures x duree reelle de la mesure ; meme fichier a chaque export.
// Et sur les recettes en 4/4 avec batterie : aucun patron remplace (part des patrons joues tels quels).
// Usage : compost_moteur_batterie_mesures <savoir> <recettes> [--verifier]. Avec --verifier, objectifs de l'etape AL
// (echec = code 1) : au moins une recette par mesure 3/4, 5/4, 6/8, 7/8, 12/8 ; aucune composition qui echoue ; grille,
// temps 1, signature, duree et basse sur kick (Suit) a 100 % ; 100 % des patrons de 4/4 joues tels quels.
#include "compost/batterie.h"
#include "compost/recette.h"
#include "compost/savoir.h"
#include "compost/version.h"

#include <algorithm>
#include <cmath>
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

struct EvMidi
{
    std::uint32_t tick = 0;
    std::uint8_t statut = 0, a = 0, b = 0;
    std::vector<std::uint8_t> meta;
    int typeMeta = -1;
};

// Un fichier MIDI de format 1 tel que l'export l'ecrit (un octet de statut a chaque evenement).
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
                EvMidi e { tick, s, 0, 0, {}, o[j++] };
                const auto n = vlq (j);
                e.meta.assign (o.begin() + static_cast<long> (j), o.begin() + static_cast<long> (std::min (fin, j + n)));
                j += n;
                ev.push_back (e);
                continue;
            }
            EvMidi e { tick, s, 0, 0, {}, -1 };
            e.a = o[j++];
            if ((s & 0xF0) != 0xC0 && (s & 0xF0) != 0xD0)
                e.b = o[j++];
            ev.push_back (e);
        }
        i = fin;
    }
    return ev;
}

struct Releve
{
    std::string nom, mesure, patron;
    bool ok = false;
    double frappesParMesure = 0.0;
    int frappes = 0, surGrille = 0, mesures = 0, temps1 = 0, kicks = 0, kicksBasse = 0;
    bool suit = false, signature = false, duree = false, deterministe = false;
};

std::string pc (int a, int b) { return b <= 0 ? "-" : std::to_string (static_cast<int> (std::lround (100.0 * a / b))) + " %"; }
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_batterie_mesures <savoir> <recettes> [--verifier]\n");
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

    std::vector<Releve> lignes;
    int quatre = 0, quatreTelsQuels = 0, echecs = 0;
    std::set<std::string> mesuresVues;
    for (const auto& p : fichiers)
    {
        const auto lu = lireRecette (base, lire (p));
        if (! lu || ! lu.valeur->roles.batterie)
            continue;
        const Recette& r = *lu.valeur;
        const int num = numerateurMesure (r), den = denominateurMesure (r);
        const auto c = composer (base, r);
        if (num == 4 && den == 4)
        {
            ++quatre;
            bool remplace = false;
            for (const auto& rq : c.batterie.remarques)
                remplace = remplace || rq.rfind ("batterie-mesures", 0) == 0;
            quatreTelsQuels += c && ! remplace ? 1 : 0;
            echecs += c ? 0 : 1;
            continue;
        }
        Releve x;
        x.nom = p.stem().string();
        x.mesure = nomMesure (num, den);
        mesuresVues.insert (x.mesure);
        x.ok = static_cast<bool> (c);
        if (! c)
        {
            ++echecs;
            lignes.push_back (x);
            continue;
        }
        const auto* demande = base.patron (r.roles.reglagesBatterie.patron);
        const auto* joue = demande != nullptr ? patronPourMesure (base, *demande, num, den) : nullptr;
        x.patron = joue != nullptr ? joue->id : "?";
        const double L = noiresParMesure (r);
        const auto octets = exporterMidi (base, c);
        x.deterministe = octets == exporterMidi (base, composer (base, r));
        int division = 0;
        const auto ev = lireMidi (octets, division);
        const double tpn = division > 0 ? division : 480.0;
        x.mesures = static_cast<int> (std::llround (static_cast<double> (c.accords.size()) * r.temps / r.accordsParMesure / r.temps));
        std::set<long long> basse, kicksTemps1;
        std::vector<std::pair<double, int>> frappes; // (date reelle, force) des kicks
        double finMidi = 0.0;
        for (const auto& e : ev)
        {
            if (e.typeMeta == 0x58 && e.meta.size() >= 2)
                x.signature = e.meta[0] == num && (1 << e.meta[1]) == den;
            const bool on = (e.statut & 0xF0) == 0x90 && e.b > 0;
            const bool off = (e.statut & 0xF0) == 0x80 || ((e.statut & 0xF0) == 0x90 && e.b == 0);
            const double t = e.tick / tpn;
            if (off)
                finMidi = std::max (finMidi, t);
            if (! on)
                continue;
            const int canal = e.statut & 0x0F;
            if (canal == 0)
                basse.insert (e.tick);
            if (canal != 9)
                continue;
            ++x.frappes;
            const double dans = std::fmod (t, L);
            const double pas = joue != nullptr ? L / joue->pas : L;
            const double k = dans / pas;
            x.surGrille += std::abs (k - std::round (k)) < 1.0e-3 || std::abs (dans - L) < 1.0e-6 ? 1 : 0;
            if (e.a == 36)
            {
                if (dans < 1.0e-6 || std::abs (dans - L) < 1.0e-6)
                    kicksTemps1.insert (std::llround (t / L));
                frappes.push_back ({ t, e.b });
            }
        }
        x.temps1 = static_cast<int> (kicksTemps1.size());
        x.frappesParMesure = x.mesures > 0 ? static_cast<double> (x.frappes) / x.mesures : 0.0;
        x.duree = std::abs (finMidi - x.mesures * L) < 1.0e-6;
        x.suit = r.roles.basse && basseKickDe (base, r.roles) == BasseKick::suit;
        if (x.suit)
            for (const auto& [t, v] : frappes)
                if (v > 40) // fantomes exclus
                {
                    ++x.kicks;
                    x.kicksBasse += basse.count (std::llround (t * tpn)) > 0 ? 1 : 0;
                }
        lignes.push_back (x);
    }

    std::printf ("Batterie hors 4/4 (etape AL), moteur %s : %d recettes d'ecoute hors 4/4 avec batterie\n\n", versionMoteur,
                 static_cast<int> (lignes.size()));
    std::printf ("| Recette | Mesure | Patron joue | Avant (0.1.29) | Frappes / mesure | Sur la grille | Kick au temps 1 | Basse sur kick (Suit) | Signature, duree |\n");
    std::printf ("|---|---|---|---|---|---|---|---|---|\n");
    bool tout = echecs == 0;
    for (const auto& x : lignes)
    {
        std::printf ("| %s | %s | %s | refusee, 0 frappe | %.1f | %s | %s | %s | %s |\n", x.nom.c_str(), x.mesure.c_str(), x.patron.c_str(),
                     x.frappesParMesure, pc (x.surGrille, x.frappes).c_str(), pc (x.temps1, x.mesures).c_str(),
                     x.suit ? pc (x.kicksBasse, x.kicks).c_str() : "libre", x.signature && x.duree ? "oui" : "NON");
        tout = tout && x.ok && x.frappes > 0 && x.surGrille == x.frappes && x.temps1 == x.mesures && x.signature && x.duree && x.deterministe
               && (! x.suit || (x.kicks > 0 && x.kicksBasse == x.kicks));
    }
    std::printf ("\nRecettes en 4/4 avec batterie : %d, patron joue tel quel : %s. Compositions qui echouent : %d.\n", quatre,
                 pc (quatreTelsQuels, quatre).c_str(), echecs);
    for (const char* m : { "3/4", "5/4", "6/8", "7/8", "12/8" })
        tout = tout && mesuresVues.count (m) > 0;
    tout = tout && quatreTelsQuels == quatre;
    if (verifier)
    {
        std::printf ("%s\n", tout ? "objectifs de l'etape AL : atteints" : "objectifs de l'etape AL : MANQUES");
        return tout ? 0 : 1;
    }
    return 0;
}
