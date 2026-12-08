// Tests des retouches faites dans Live (etape BE de la chaine 7 ; regles retouche-clip, retouche-ligne, retouche-accords ;
// test "retouche"). Lecture d'un fichier MIDI ecrit a la main (statut courant, note-on de force 0, note sans fin, refus
// nommes), rangement par role, reconnaissance d'accords, lecture de "retouches" dans une recette, et l'aller-retour (regle
// 21 de CHAINE-7.md) sur les recettes d'ecoute : composer, exporter en MIDI, relire, retoucher le role avec ses propres
// notes, recomposer : meme ligne, meme fichier pour ce role ; les accords relus redonnent la progression.
#include "essais.h"

#include "compost/recette.h"
#include "compost/retouche.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace compost;
namespace fs = std::filesystem;

namespace
{
std::string contenu (const std::filesystem::path& p)
{
    std::ifstream f (p, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}

void mot (std::vector<std::uint8_t>& o, std::uint32_t v, int k)
{
    for (int j = k - 1; j >= 0; --j)
        o.push_back (static_cast<std::uint8_t> (v >> (8 * j)));
}

std::vector<std::uint8_t> fichier (int format, const std::vector<std::vector<std::uint8_t>>& pistes, int division = 96)
{
    std::vector<std::uint8_t> o { 'M', 'T', 'h', 'd' };
    mot (o, 6, 4);
    mot (o, static_cast<std::uint32_t> (format), 2);
    mot (o, static_cast<std::uint32_t> (pistes.size()), 2);
    mot (o, static_cast<std::uint32_t> (division), 2);
    for (const auto& p : pistes)
    {
        o.insert (o.end(), { 'M', 'T', 'r', 'k' });
        mot (o, static_cast<std::uint32_t> (p.size()), 4);
        o.insert (o.end(), p.begin(), p.end());
    }
    return o;
}

const Systeme* systemeDe (const Base& base, const std::string& mode)
{
    const auto* m = base.mode (mode);
    return m != nullptr ? base.systeme (m->systeme) : nullptr;
}

std::string accordDe (const Base& base, const std::string& mode, int tonique, std::vector<int> hauteurs)
{
    const auto* m = base.mode (mode);
    const auto* s = systemeDe (base, mode);
    std::vector<std::pair<int, double>> sons;
    for (int h : hauteurs)
        sons.push_back ({ h, 1.0 });
    return reconnaitreAccord (*s, m->degres, tonique, sons).chiffrage;
}

bool memesNotes (const std::vector<NoteRythmee>& a, const std::vector<NoteRythmee>& b, double tol)
{
    if (a.size() != b.size())
        return false;
    for (size_t k = 0; k < a.size(); ++k)
        if (std::abs (a[k].debut - b[k].debut) > tol || std::abs (a[k].fin - b[k].fin) > tol || a[k].hauteur != b[k].hauteur)
            return false;
    return true;
}

std::vector<NoteRythmee> triees (std::vector<NoteRythmee> v)
{
    std::stable_sort (v.begin(), v.end(), [] (const NoteRythmee& x, const NoteRythmee& y) {
        return x.debut != y.debut ? x.debut < y.debut : x.hauteur < y.hauteur;
    });
    return v;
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
}

void essaisRetouche (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);

    // 1. Lecture d'un fichier ecrit a la main (format 0, 96 ticks par noire).
    {
        std::vector<std::uint8_t> p {
            0x00, 0xFF, 0x03, 0x07, 'M', 'e', 'l', 'o', 'd', 'i', 'e',                 // nom
            0x00, 0xFF, 0x51, 0x03, 0x07, 0xA1, 0x20,                                   // 120 a la noire
            0x00, 0xFF, 0x58, 0x04, 0x03, 0x02, 0x18, 0x08,                             // 3/4
            0x00, 0x93, 60, 100,                                                         // do4, canal 4
            0x60, 64, 90,                                                                // statut courant : mi4 une noire plus tard
            0x00, 60, 0,                                                                 // do4 fini par un note-on de force 0
            0x60, 0x83, 64, 64,                                                          // mi4 fini
            0x00, 0x93, 67, 80,                                                          // sol4 sans fin
            0x81, 0x40, 0xFF, 0x2F, 0x00 };                                              // fin de piste 192 ticks plus loin
        const auto clip = lireClip (fichier (0, { p }));
        verifier (static_cast<bool> (clip), "retouche : fichier ecrit a la main lu (" + clip.erreur + ")");
        verifier (clip.notes.size() == 3, "retouche : trois notes lues");
        if (clip.notes.size() == 3)
        {
            verifier (clip.notes[0].hauteur == 60 && clip.notes[0].debut == 0.0 && clip.notes[0].fin == 1.0 && clip.notes[0].force == 100
                          && clip.notes[0].canal == 3,
                      "retouche : do4 de 0 a 1, force 100, canal 4");
            verifier (clip.notes[1].hauteur == 64 && clip.notes[1].debut == 1.0 && clip.notes[1].fin == 2.0, "retouche : statut courant lu");
            verifier (clip.notes[2].hauteur == 67 && clip.notes[2].debut == 2.0 && clip.notes[2].fin == 4.0,
                      "retouche : une note sans fin se ferme a la fin de la piste");
        }
        verifier (clip.pistes.size() == 1 && clip.pistes[0] == "Melodie", "retouche : nom de piste lu");
        verifier (std::abs (clip.tempo - 120.0) < 1.0e-6 && clip.numerateur == 3 && clip.denominateur == 4, "retouche : tempo et 3/4 lus");
        verifier (std::abs (clip.longueur - 4.0) < 1.0e-9, "retouche : longueur du clip = fin de piste");
        const auto roles = separerRoles (clip, "basse");
        verifier (roles.size() == 1 && roles[0].role == "melodie", "retouche : la piste \"Melodie\" va a la melodie, pas au role choisi");

        // Refus nommes.
        verifier (! lireClip (std::vector<std::uint8_t> { 'R', 'I', 'F', 'F' }), "retouche : un fichier sans MThd est refuse");
        verifier (! lireClip (fichier (2, { p })), "retouche : format 2 refuse");
        verifier (! lireClip (fichier (0, { p }, 0xE728)), "retouche : division SMPTE refusee");
        auto coupe = fichier (0, { p });
        coupe.resize (coupe.size() - 6);
        const auto c2 = lireClip (coupe);
        verifier (! c2 && c2.erreur.find ("piste 1") != std::string::npos, "retouche : piste coupee refusee, la piste nommee (" + c2.erreur + ")");
        std::vector<std::uint8_t> sansStatut { 0x00, 60, 100 };
        verifier (! lireClip (fichier (0, { sansStatut })), "retouche : donnee sans statut refusee");
    }

    // 2. Rangement par role : noms de piste de Compost, canaux de la table, role choisi.
    {
        verifier (roleDePiste ("Basse") == "basse" && roleDePiste ("Voix 3") == "accords" && roleDePiste ("Accords 1") == "accords"
                      && roleDePiste ("M\xC3\xA9lodie") == "melodie" && roleDePiste ("Nappe 2") == "nappe" && roleDePiste ("1-MIDI").empty()
                      && roleDePiste ("Compost-Melodie-la-eolien-i-VI-III-VII") == "melodie" && roleDePiste ("Harmonie") == "accords",
                  "retouche : roles des noms de piste");
        Clip c;
        c.pistes = { "1-MIDI" };
        c.notes = { { 0, 1, 40, 80, 0, 0 }, { 0, 1, 72, 80, 3, 0 }, { 0, 1, 36, 80, 9, 0 } };
        const auto r = separerRoles (c, "nappe");
        verifier (r.size() == 3 && r[0].role == "basse" && r[1].role == "melodie" && r[2].role == "batterie",
                  "retouche : plusieurs canaux, la table des sorties par roles");
        Clip d;
        d.pistes = { "" };
        d.notes = { { 0, 1, 60, 80, 0, 0 }, { 1, 2, 62, 80, 0, 0 } };
        const auto e = separerRoles (d, "contrechant");
        verifier (e.size() == 1 && e[0].role == "contrechant" && e[0].notes.size() == 2, "retouche : un canal sans nom va au role choisi");
    }

    // 3. Reconnaissance d'accords.
    {
        const int la = 9, doo = 0;
        verifier (accordDe (base, "ionien", doo, { 48, 64, 67, 72 }) == "I", "retouche : do mi sol en do majeur = I");
        verifier (accordDe (base, "ionien", doo, { 52, 67, 72 }) == "I6", "retouche : mi sol do = I6 (" + accordDe (base, "ionien", doo, { 52, 67, 72 }) + ")");
        verifier (accordDe (base, "ionien", doo, { 43, 59, 62, 65 }) == "V7", "retouche : sol si re fa = V7 (" + accordDe (base, "ionien", doo, { 43, 59, 62, 65 }) + ")");
        verifier (accordDe (base, "eolien", la, { 45, 60, 64 }) == "i", "retouche : la do mi en la mineur = i");
        verifier (accordDe (base, "eolien", la, { 43, 59, 62 }) == "VII", "retouche : sol si re en la mineur = VII (" + accordDe (base, "eolien", la, { 43, 59, 62 }) + ")");
        const auto v = accordDe (base, "eolien", la, { 40, 56, 59 });
        verifier (v == "V", "retouche : mi sol# si en la mineur = V (" + v + ")");
        const auto quinte = accordDe (base, "ionien", doo, { 48, 64, 72 });
        verifier (quinte == "I", "retouche : quinte omise, encore I (" + quinte + ")");
        const auto passage = accordDe (base, "ionien", doo, { 48, 64, 67, 62 });
        verifier (passage == "I", "retouche : une note de passage ne change pas l'accord (" + passage + ")");
        const auto* s = systemeDe (base, "ionien");
        const auto vide = reconnaitreAccord (*s, base.mode ("ionien")->degres, 0, {});
        verifier (vide.chiffrage.empty() && vide.basse == -1, "retouche : case sans note, aucun accord");
    }

    // 4. "retouches" dans une recette : lu, compose tel quel, refus nommes.
    {
        const std::string tete = R"({ "recette": 1, "tonique": "la", "mode": "eolien", "style": "electro", "tempo": 100, "graine": 7,
            "sections": [ { "nom": "A", "mesures": 4, "progression": ["i", "VI", "III", "VII"] } ], "voix": { "nombre": 4 },
            "roles": { "melodie": {}, "contrechant": {} }, )";
        const auto lu = lireRecette (base, tete + R"("retouches": [ { "role": "melodie", "longueur": 4,
            "notes": [[0, 1, 72, 100], [1, 2, 71, 90], [2, 4, 69, 80]] } ] })");
        verifier (static_cast<bool> (lu), "retouche : recette avec \"retouches\" lue (" + lu.erreur + ")");
        if (lu)
        {
            const auto c = composer (base, *lu.valeur);
            verifier (static_cast<bool> (c), "retouche : recette retouchee composee (" + c.erreur + ")");
            verifier (c.melodie.notes.size() == 12 && c.melodie.notes[3].debut == 4.0 && c.melodie.notes[3].hauteur == 72
                          && c.melodie.notes[0].force == 100,
                      "retouche : la ligne du clip rejouee tous les 4 temps, forces gardees");
            verifier (! c.contrechant.notes.empty(), "retouche : le contrechant se compose contre la melodie retouchee");
            Recette sans = *lu.valeur;
            sans.retouches.clear();
            const auto d = composer (base, sans);
            verifier (d && d.contrechant.notes != c.contrechant.notes, "retouche : le contrechant change avec la melodie retouchee");
        }
        for (const char* faux : { R"("retouches": [ { "role": "accords", "notes": [[0, 1, 60, 80]] } ] })",
                                  R"("retouches": [ { "role": "melodie", "notes": [[1, 1, 60, 80]] } ] })",
                                  R"("retouches": [ { "role": "melodie", "notes": [[0, 1, 128, 80]] } ] })",
                                  R"("retouches": [ { "role": "melodie", "notes": [] } ] })",
                                  R"("retouches": [ { "role": "melodie", "longueur": 2, "notes": [[3, 4, 60, 80]] } ] })",
                                  R"("retouches": [ { "role": "melodie", "notes": [[0, 1, 60, 80]], "x": 1 } ] })" })
        {
            const auto e = lireRecette (base, tete + faux);
            verifier (! e && e.erreur.find ("retouches[0]") != std::string::npos, std::string ("retouche : refus nomme pour ") + faux + " (" + e.erreur + ")");
        }
        // Sans retouche : la recette d'avant, a l'octet.
        const auto avant = lireRecette (base, tete + R"("titre": "x" })");
        verifier (avant && avant.valeur->retouches.empty(), "retouche : sans \"retouches\", rien de pose");
    }

    // 5. Aller-retour sur les recettes d'ecoute (regle 21) : chaque role ligne relu puis retouche avec ses propres notes
    // redonne la meme ligne et, a l'export, la meme piste ; les accords relus redonnent la progression.
    {
        int recettes = 0, lignes = 0, memes = 0, pistesMemes = 0, cases = 0, reconnues = 0, retouchees = 0;
        std::vector<fs::path> fichiers;
        for (const auto& e : fs::recursive_directory_iterator (savoir.parent_path() / "recettes" / "ecoute"))
            if (e.is_regular_file() && e.path().extension() == ".json")
                fichiers.push_back (e.path());
        std::sort (fichiers.begin(), fichiers.end());
        for (const auto& f : fichiers)
        {
            const auto lu = lireRecette (base, contenu (f));
            if (! lu || lu.valeur->sorties != Sorties::roles || lu.valeur->ternaire || lu.valeur->groove != Groove::aucun
                || std::abs (facteurMesure (*lu.valeur) - 1.0) > 1.0e-9)
                continue;
            const auto c = composer (base, *lu.valeur);
            const auto midi = exporterMidi (base, c);
            if (! c || midi.empty())
                continue;
            ++recettes;
            const auto clip = lireClip (midi);
            verifier (static_cast<bool> (clip), "retouche : export de " + f.filename().string() + " relu (" + clip.erreur + ")");
            for (const std::string role : { "basse", "arpege", "melodie", "nappe", "contrechant", "batterie" })
            {
                const auto* l = ligneDuRole (c, role);
                const auto notes = duRole (clip, role);
                if (l == nullptr || l->notes.empty() || notes.empty())
                    continue;
                if (role == "batterie" && lu.valeur->roles.reglagesBatterie.swing > 0.0)
                    continue; // le swing de la batterie se pose a l'export : relue, elle est deja balancee
                ++lignes;
                Recette r = c.lue;
                const auto fait = retoucherLigne (base, r, role, notes);
                const auto d = composer (base, r);
                if (fait.erreur.empty() && d && memesNotes (triees (ligneDuRole (d, role)->notes), triees (l->notes), 1.0e-3))
                    ++memes;
                else
                    std::printf ("  retouche : %s, %s : ligne differente (%s%s)\n", f.filename().string().c_str(), role.c_str(),
                                 fait.erreur.c_str(), d.erreur.c_str());
                if (d)
                {
                    const auto autre = duRole (lireClip (exporterMidi (base, d)), role);
                    pistesMemes += autre == notes ? 1 : 0;
                    if (autre != notes && std::getenv ("RETOUCHE_DETAIL") != nullptr)
                        for (size_t k = 0; k < std::min (autre.size(), notes.size()); ++k)
                            if (! (autre[k] == notes[k]))
                            {
                                std::printf ("    %s %s : %zu/%zu note %zu : %g-%g h%d f%d c%d p%d / %g-%g h%d f%d c%d p%d\n", f.filename().string().c_str(), role.c_str(),
                                             autre.size(), notes.size(), k, autre[k].debut, autre[k].fin, autre[k].hauteur, autre[k].force, autre[k].canal, autre[k].piste,
                                             notes[k].debut, notes[k].fin, notes[k].hauteur, notes[k].force, notes[k].canal, notes[k].piste);
                                break;
                            }
                }
            }
            // Les accords : la piste Accords (et la Basse, si elle est posee), relues et reconnues case par case.
            const std::vector<NoteClip> accords = lu.valeur->roles.aucun() ? clip.notes : duRole (clip, "accords");
            const auto basse = duRole (clip, "basse");
            const auto* m = base.mode (lu.valeur->mode);
            const auto* s = systemeDe (base, lu.valeur->mode);
            const auto ton = s->lireNote (lu.valeur->tonique);
            const auto rec = reconnaitreAccords (*s, m->degres, s->classeNote (*ton), accords, static_cast<int> (c.accords.size()),
                                                 static_cast<double> (lu.valeur->temps) / lu.valeur->accordsParMesure, basse);
            for (size_t k = 0; k < rec.size(); ++k)
            {
                ++cases;
                // Meme accord : memes classes (le chiffrage peut differer d'un renversement ou d'une ecriture).
                const auto a = lireAccord (*s, m->degres, c.chiffrages[k]);
                if (a && classesAccord (*s, *a.valeur) == classesAccord (*s, rec[k].accord) ? true : rec[k].chiffrage == c.chiffrages[k])
                    ++reconnues;
                else if (std::getenv ("RETOUCHE_DETAIL") != nullptr)
                    std::printf ("    %s case %zu : %s lu %s (part %.2f)\n", f.filename().string().c_str(), k, c.chiffrages[k].c_str(),
                                 rec[k].chiffrage.c_str(), rec[k].part);
            }
            bool module = false;
            for (const auto& sec : lu.valeur->sections)
                module = module || sec.module;
            if (! module && ! accords.empty())
            {
                Recette r = c.lue;
                const auto fait = retoucherAccords (base, r, c, accords, basse);
                const auto d = composer (base, r);
                retouchees += fait.erreur.empty() && d && d.chiffrages.size() == c.chiffrages.size() ? 1 : 0;
                if (! fait.erreur.empty() || ! d)
                    std::printf ("  retouche : %s, accords : %s%s\n", f.filename().string().c_str(), fait.erreur.c_str(), d.erreur.c_str());
            }
        }
        std::printf ("  retouche : %d recettes, %d lignes (%d memes, %d pistes memes a l'export), %d cases (%d accords reconnus), %d retouches d'accords\n",
                     recettes, lignes, memes, pistesMemes, cases, reconnues, retouchees);
        verifier (recettes >= 20, "retouche : au moins 20 recettes d'ecoute droites");
        verifier (memes == lignes, "retouche : chaque ligne relue puis retouchee est la meme");
        verifier (pistesMemes == lignes, "retouche : chaque piste reexportee est la meme");
        verifier (cases > 0 && reconnues * 100 >= cases * 95, "retouche : au moins 95 % des accords reconnus");
    }
}
