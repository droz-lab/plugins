// Mesures des retouches faites dans Live (chaine 7, etape BE ; regle 17 de paliers/CHAINE-6.md : un test de MESURE).
// Chaque recette de recettes/ecoute/ (systeme de douze pas, sorties par roles, ecrite droit : ni ternaire, ni groove, ni
// mesure etiree) est composee, exportee en MIDI puis relue comme un clip glisse depuis Live. AVANT (Compost 0.1.39,
// moteur 0.34.0) : un clip MIDI redonne n'etait pas relu (l'application le refusait) : 0 % partout. APRES :
// - lignes : part des notes du clip retrouvees a l'identique (debut, fin, hauteur) dans la piece recomposee apres
//   retoucherLigne, role par role ; et part des pistes reexportees identiques au clip (forces comprises) ;
// - accords reconnus : part des cases dont l'accord relu (piste Accords, et la Basse si elle est posee) a les memes sons
//   que l'accord compose ; et part de celles dont le chiffrage est le meme, renversement compris ;
// - retouche d'accords : part des notes du clip (sons de l'accord au debut de chaque case) que la piece recomposee joue a
//   la meme hauteur dans la meme case, apres retoucherAccords ; et part des recettes ou elle aboutit.
// Usage : compost_moteur_retouche_mesures <savoir> <recettes> [--verifier]. Avec --verifier (echec = code 1) : au moins 20
// recettes ; lignes et pistes a 100 % ; accords reconnus (memes sons) au moins 95 % ; notes d'accords retrouvees au moins
// 95 % ; retouche d'accords aboutie sur toutes les recettes sans modulation.
#include "compost/accords.h"
#include "compost/recette.h"
#include "compost/retouche.h"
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

const LigneRole* ligneDuRole (const Composition& c, const std::string& role)
{
    if (role == "basse") return &c.basse;
    if (role == "arpege") return &c.arpege;
    if (role == "melodie") return &c.melodie;
    if (role == "nappe") return &c.nappe;
    if (role == "contrechant") return &c.contrechant;
    if (role == "batterie") return &c.batterie;
    return nullptr;
}

std::vector<NoteClip> duRole (const Clip& clip, const std::string& role)
{
    for (auto& r : separerRoles (clip, "melodie"))
        if (r.role == role)
            return r.notes;
    return {};
}

struct Cumul
{
    int recettes = 0, notes = 0, retrouvees = 0, pistes = 0, pistesMemes = 0, cases = 0, memesSons = 0, memeChiffrage = 0,
        notesAccords = 0, notesAccordsJouees = 0, essais = 0, abouties = 0;
    void ajouter (const Cumul& c)
    {
        recettes += c.recettes; notes += c.notes; retrouvees += c.retrouvees; pistes += c.pistes; pistesMemes += c.pistesMemes;
        cases += c.cases; memesSons += c.memesSons; memeChiffrage += c.memeChiffrage; notesAccords += c.notesAccords;
        notesAccordsJouees += c.notesAccordsJouees; essais += c.essais; abouties += c.abouties;
    }
};

std::string pc (int a, int b)
{
    if (b <= 0)
        return "-";
    char t[16];
    std::snprintf (t, sizeof t, "%.1f %%", 100.0 * a / b);
    return t;
}

Cumul mesurer (const Base& base, const Recette& lue)
{
    Cumul m;
    const auto c = composer (base, lue);
    const auto midi = exporterMidi (base, c);
    if (! c || midi.empty())
        return m;
    const auto clip = lireClip (midi);
    if (! clip)
        return m;
    m.recettes = 1;
    for (const std::string role : { "basse", "arpege", "melodie", "nappe", "contrechant", "batterie" })
    {
        const auto* l = ligneDuRole (c, role);
        const auto notes = duRole (clip, role);
        if (l == nullptr || l->notes.empty() || notes.empty() || (role == "batterie" && lue.roles.reglagesBatterie.swing > 0.0))
            continue;
        Recette r = c.lue;
        if (! retoucherLigne (base, r, role, notes).erreur.empty())
            continue;
        const auto d = composer (base, r);
        ++m.pistes;
        m.notes += static_cast<int> (l->notes.size());
        if (! d)
            continue;
        const auto& apres = ligneDuRole (d, role)->notes;
        for (const auto& n : l->notes)
            m.retrouvees += std::any_of (apres.begin(), apres.end(), [&n] (const NoteRythmee& x) {
                return x.hauteur == n.hauteur && std::abs (x.debut - n.debut) < 1.0e-3 && std::abs (x.fin - n.fin) < 1.0e-3;
            }) ? 1 : 0;
        m.pistesMemes += duRole (lireClip (exporterMidi (base, d)), role) == notes ? 1 : 0;
    }
    const std::vector<NoteClip> accords = lue.roles.aucun() ? clip.notes : duRole (clip, "accords");
    const auto basse = duRole (clip, "basse");
    const auto* md = base.mode (lue.mode);
    const auto* s = md != nullptr ? base.systeme (md->systeme) : nullptr;
    const auto ton = s != nullptr ? s->lireNote (lue.tonique) : std::nullopt;
    if (s == nullptr || ! ton || accords.empty())
        return m;
    const double npc = static_cast<double> (lue.temps) / lue.accordsParMesure;
    const auto rec = reconnaitreAccords (*s, md->degres, s->classeNote (*ton), accords, static_cast<int> (c.accords.size()), npc, basse,
                                         lue.roles.basse);
    for (size_t k = 0; k < rec.size(); ++k)
    {
        ++m.cases;
        const auto a = lireAccord (*s, md->degres, c.chiffrages[k]);
        if (! a || rec[k].chiffrage.empty())
            continue;
        auto x = classesAccord (*s, *a.valeur), y = classesAccord (*s, rec[k].accord);
        std::sort (x.begin(), x.end());
        std::sort (y.begin(), y.end());
        m.memesSons += x == y ? 1 : 0;
        m.memeChiffrage += rec[k].chiffrage == c.chiffrages[k] ? 1 : 0;
    }
    bool module = false;
    for (const auto& sec : lue.sections)
        module = module || sec.module;
    if (module)
        return m;
    ++m.essais;
    Recette r = c.lue;
    const auto fait = retoucherAccords (base, r, c, accords, basse);
    const auto d = fait.erreur.empty() ? composer (base, r) : Composition {};
    if (! d)
        return m;
    ++m.abouties;
    // Les notes du clip au debut de chaque case qui sont des sons de l'accord compose : jouees par la piece retouchee ?
    const int premiere = premiereVoixAccords (d);
    for (size_t k = 0; k < c.accords.size() && k < d.realisation.hauteurs.size(); ++k)
    {
        const double t0 = static_cast<double> (k) * npc;
        for (const auto& n : accords)
            if (n.debut <= t0 + npc / 8.0 + 1.0e-9 && n.fin > t0 + 1.0e-9 && n.debut >= t0 - npc + 1.0e-9)
            {
                const auto& h = d.realisation.hauteurs[k];
                ++m.notesAccords;
                m.notesAccordsJouees += std::find (h.begin() + std::min<long> (premiere, static_cast<long> (h.size())), h.end(), n.hauteur) != h.end() ? 1 : 0;
            }
    }
    return m;
}
}

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_retouche_mesures <savoir> <recettes> [--verifier]\n");
        return 2;
    }
    const bool verifier = argc > 3 && std::string (argv[3]) == "--verifier";
    const auto base = chargerBase (fs::path (argv[1]));
    if (! base.valide())
    {
        std::fprintf (stderr, "base illisible : %s\n", base.erreurs.front().c_str());
        return 2;
    }
    std::vector<fs::path> fichiers;
    for (const auto& e : fs::recursive_directory_iterator (fs::path (argv[2]) / "ecoute"))
        if (e.is_regular_file() && e.path().extension() == ".json")
            fichiers.push_back (e.path());
    std::sort (fichiers.begin(), fichiers.end());
    std::map<std::string, Cumul> parDossier;
    Cumul total;
    for (const auto& f : fichiers)
    {
        const auto lu = lireRecette (base, lire (f));
        if (! lu || lu.valeur->sorties != Sorties::roles || lu.valeur->ternaire || lu.valeur->groove != Groove::aucun
            || std::abs (facteurMesure (*lu.valeur) - 1.0) > 1.0e-9)
            continue;
        const auto m = mesurer (base, *lu.valeur);
        const auto dossier = f.parent_path().filename().string();
        parDossier[dossier == "ecoute" ? "(racine)" : dossier].ajouter (m);
        total.ajouter (m);
    }
    std::printf ("Retouches faites dans Live (moteur %s) : AVANT (0.34.0) aucun clip relu, 0 %% partout.\n\n", versionMoteur);
    std::printf ("%-16s %4s %8s %8s %8s %9s %9s %9s %8s\n", "dossier", "rec.", "lignes", "pistes", "cases", "sons", "chiffrage",
                 "notes acc", "abouties");
    const auto ligne = [] (const std::string& nom, const Cumul& c) {
        std::printf ("%-16s %4d %8s %8s %8d %9s %9s %9s %8s\n", nom.c_str(), c.recettes, pc (c.retrouvees, c.notes).c_str(),
                     pc (c.pistesMemes, c.pistes).c_str(), c.cases, pc (c.memesSons, c.cases).c_str(), pc (c.memeChiffrage, c.cases).c_str(),
                     pc (c.notesAccordsJouees, c.notesAccords).c_str(), pc (c.abouties, c.essais).c_str());
    };
    for (const auto& [nom, c] : parDossier)
        ligne (nom, c);
    ligne ("TOTAL", total);
    std::printf ("\nlignes : notes du clip retrouvees ; pistes : pistes reexportees identiques ; sons / chiffrage : accords relus ;\n"
                 "notes acc : notes d'accords du clip jouees apres la retouche d'accords ; abouties : retouches d'accords composees.\n");
    if (! verifier)
        return 0;
    int echecs = 0;
    const auto exiger = [&echecs] (bool ok, const char* quoi) {
        if (! ok)
        {
            ++echecs;
            std::printf ("ECHEC : %s\n", quoi);
        }
    };
    exiger (total.recettes >= 20, "au moins 20 recettes");
    exiger (total.notes > 0 && total.retrouvees == total.notes, "lignes : 100 % des notes retrouvees");
    exiger (total.pistes > 0 && total.pistesMemes == total.pistes, "pistes reexportees : 100 % identiques");
    exiger (total.cases > 0 && total.memesSons * 100 >= total.cases * 95, "accords reconnus (memes sons) : au moins 95 %");
    exiger (total.notesAccords > 0 && total.notesAccordsJouees * 100 >= total.notesAccords * 95, "notes d'accords jouees : au moins 95 %");
    exiger (total.essais > 0 && total.abouties == total.essais, "retouche d'accords : aboutie partout");
    return echecs == 0 ? 0 : 1;
}
