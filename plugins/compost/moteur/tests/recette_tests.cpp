// Tests de la recette, de la composition et des exports (regles recette-*, export-*).
#include "essais.h"

#include "compost/recette.h"

#include <choc/audio/choc_MIDIFile.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>

using namespace compost;

namespace
{
std::string lireFichier (const std::filesystem::path& p)
{
    std::ifstream f (p, std::ios::binary);
    std::ostringstream t;
    t << f.rdbuf();
    return t.str();
}

bool contient (const std::string& t, const std::string& morceau) { return t.find (morceau) != std::string::npos; }

int compter (const std::string& t, const std::string& morceau)
{
    int n = 0;
    for (size_t p = t.find (morceau); p != std::string::npos; p = t.find (morceau, p + 1))
        ++n;
    return n;
}

// Une recette minimale, completee par "plus" (des champs JSON de premier niveau, avec leur virgule finale).
std::string recette (const std::string& plus, const std::string& sections = R"([{ "mesures": 4, "progression": "auto", "accords": 4 }])")
{
    return R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 3, )" + plus
           + R"( "sections": )" + sections + " }";
}

void refus (const Base& base, const std::string& json, const std::string& champ)
{
    const auto r = lireRecette (base, json);
    verifier (! r && (champ.empty() || contient (r.erreur, "\"" + champ + "\"")), "recette refusee, champ " + champ + " nomme ; rendu : " + r.erreur);
}

// Relit le fichier MIDI avec le lecteur de choc (une autre implementation que celle qui l'a ecrit) et
// verifie : une piste de tempo puis les pistes de notes, chaque debut de note a sa fin, et a la meme date
// les fins passent avant les debuts.
void relireMidi (const std::vector<std::uint8_t>& octets, int pistesAttendues, const std::string& quoi)
{
    choc::midi::File f;
    try
    {
        f.load (octets.data(), octets.size());
    }
    catch (const std::exception& e)
    {
        verifier (false, quoi + " : relu par choc : " + e.what());
        return;
    }
    verifier (f.timeFormat == 480, quoi + " : 480 ticks par noire");
    verifier (static_cast<int> (f.tracks.size()) == 1 + pistesAttendues, quoi + " : nombre de pistes");
    verifier (octets.size() > 14 && octets[8] == 0 && octets[9] == 1, quoi + " : format 1");
    for (size_t p = 0; p < f.tracks.size(); ++p)
    {
        const auto& ev = f.tracks[p].events;
        verifier (! ev.empty() && ev.back().message.isMetaEventOfType (0x2F), quoi + " : fin de piste a la fin");
        std::map<std::pair<int, int>, int> ouvertes; // (canal, note) -> nombre
        std::uint32_t dernierDebut = 0;
        bool debutAvant = false;
        for (const auto& e : ev)
        {
            const auto& m = e.message;
            if (m.isMetaEvent())
            {
                verifier (p == 0 || m.isMetaEventOfType (0x03) || m.isMetaEventOfType (0x2F), quoi + " : meta de tempo dans la piste 1 seulement");
                continue;
            }
            verifier (p > 0, quoi + " : aucune note dans la piste de tempo");
            const auto cle = std::make_pair (static_cast<int> (m.getChannel0to15()), static_cast<int> (m.getNoteNumber().note));
            if (m.isNoteOn())
            {
                verifier (++ouvertes[cle] == 1, quoi + " : une note deja ouverte est rejouee");
                dernierDebut = e.tickPosition;
                debutAvant = true;
            }
            else if (m.isNoteOff())
            {
                verifier (ouvertes[cle]-- == 1, quoi + " : fin d'une note qui ne sonne pas");
                verifier (! debutAvant || e.tickPosition > dernierDebut, quoi + " : une fin passe apres un debut a la meme date");
            }
        }
        for (const auto& [cle, n] : ouvertes)
            verifier (n == 0, quoi + " : note sans fin");
    }
}
}

void essaisRecette (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);
    verifier (base.valide(), "recette : la base se charge");
    if (! base.valide())
        return;
    const Systeme& s = *base.systeme ("12-tet");

    // Quantite a longueur variable : les exemples de la norme Standard MIDI File 1.0.
    const std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> vlq {
        { 0x00, { 0x00 } }, { 0x40, { 0x40 } }, { 0x7F, { 0x7F } }, { 0x80, { 0x81, 0x00 } }, { 0x2000, { 0xC0, 0x00 } },
        { 0x3FFF, { 0xFF, 0x7F } }, { 0x4000, { 0x81, 0x80, 0x00 } }, { 0x100000, { 0xC0, 0x80, 0x00 } },
        { 0x1FFFFF, { 0xFF, 0xFF, 0x7F } }, { 0x200000, { 0x81, 0x80, 0x80, 0x00 } }, { 0x08000000, { 0xC0, 0x80, 0x80, 0x00 } },
        { 0x0FFFFFFF, { 0xFF, 0xFF, 0xFF, 0x7F } }
    };
    for (const auto& [v, o] : vlq)
        verifier (quantiteVariable (v) == o, "quantite variable " + std::to_string (v));

    // Recettes refusees : le message nomme le champ.
    refus (base, "{", "");
    refus (base, recette (R"("couleur": "bleu",)"), "couleur");
    refus (base, recette (R"("harmonie": { "sons": 5 },)"), "harmonie.sons");
    refus (base, recette (R"("harmonie": { "acords_par_mesure": 2 },)"), "harmonie.acords_par_mesure");
    refus (base, recette (R"("mesure": "9/8",)"), "mesure");
    refus (base, recette (R"("mesure": "6/8", "ternaire": true,)"), "mesure"); // etape AL : le 6/8 est deja ternaire
    refus (base, recette (R"("mesure": "3/4", "harmonie": { "accords_par_mesure": 2 },)"), "harmonie.accords_par_mesure");
    refus (base, R"({ "recette": 2, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 3, "sections": [{ "mesures": 4 }] })", "recette");
    refus (base, R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "graine": 3, "sections": [{ "mesures": 4 }] })", "tempo");
    refus (base, R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": -1, "sections": [{ "mesures": 4 }] })", "graine");
    refus (base, R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 9007199254740992, "sections": [{ "mesures": 4 }] })", "graine");
    refus (base, R"({ "recette": 1, "tonique": "do", "mode": "majeur-imaginaire", "style": "rock-pop-folk", "tempo": 100, "graine": 3, "sections": [{ "mesures": 4 }] })", "mode");
    refus (base, R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "baroque", "tempo": 100, "graine": 3, "sections": [{ "mesures": 4 }] })", "style");
    refus (base, R"({ "recette": 1, "tonique": "ut", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 3, "sections": [{ "mesures": 4 }] })", "tonique");
    refus (base, recette ("", "[]"), "sections");
    refus (base, recette ("", R"([{ "mesures": 4, "accords": 3 }])"), "sections[0].accords");
    refus (base, recette ("", R"([{ "mesures": 4, "progression": ["I", "IV", "V"] }])"), "sections[0].progression");
    refus (base, recette ("", R"([{ "mesures": 4, "progression": ["I", "V"], "accords": 2 }])"), "sections[0].accords");
    refus (base, recette ("", R"([{ "mesures": 4, "surprise": 1.5 }])"), "sections[0].surprise");
    refus (base, recette ("", R"([{ "mesures": 4 }, { "mesures": 0 }])"), "sections[1].mesures");
    refus (base, recette ("", R"([{ "mesures": 4, "progression": "presque" }])"), "sections[0].progression");
    refus (base, recette (R"("voix": { "nombre": 1 },)"), "voix.nombre");
    refus (base, recette (R"("voix": { "texture": "soudee" },)"), "voix.texture");
    refus (base, recette (R"("voix": { "ecriture": "ecriture-baroque" },)"), "voix.ecriture");
    refus (base, recette (R"("voix": { "eteintes": ["voix-sons"] },)"), "voix.eteintes");
    refus (base, recette (R"("voix": { "tessitures": [["sol5", "fa2"]] },)"), "voix.tessitures[0]");
    refus (base, recette (R"("export": { "pistes": "deux" },)"), "export.pistes");
    refus (base, recette (R"("export": { "velocite": 0 },)"), "export.velocite");
    refus (base, std::string (40, '[') + std::string (40, ']'), "");
    // Bornes du moteur : 256 accords par section et dans la piece.
    refus (base, recette (R"("harmonie": { "accords_par_mesure": 2 },)", R"([{ "mesures": 129 }])"), "sections[0].mesures");
    refus (base, recette ("", R"([{ "mesures": 200 }, { "mesures": 57 }])"), "sections");
    refus (base, recette ("", R"([{ "mesures": 4, "accords": 257 }])"), "sections[0].accords");
    // Armature au-dela de sept dieses : refusee, la tonique enharmonique est proposee.
    {
        const auto r = lireRecette (base, R"({ "recette": 1, "tonique": "sol#", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 3, "sections": [{ "mesures": 4 }] })");
        verifier (! r && contient (r.erreur, "\"tonique\"") && contient (r.erreur, "\"lab\""), "armature de 8 dieses refusee, lab propose : " + r.erreur);
    }
    // Marque d'ordre des octets en tete : lue.
    verifier (static_cast<bool> (lireRecette (base, "\xEF\xBB\xBF" + recette (""))), "recette precedee d'une marque d'ordre des octets");
    // Les erreurs du generateur et de la conduite des voix nomment un champ de la recette.
    {
        const auto r = lireRecette (base, recette (R"("voix": { "tessitures": [["do4", "re4"]] },)"));
        const auto c = r ? composer (base, *r.valeur) : Composition {};
        verifier (r && ! c && c.erreur.rfind ("champ \"voix.", 0) == 0, "erreur des voix traduite : " + c.erreur);
        const auto r2 = lireRecette (base, recette ("", R"([{ "mesures": 2, "progression": ["I", "?"], "emprunts": ["XIV"] }])"));
        const auto c2 = r2 ? composer (base, *r2.valeur) : Composition {};
        verifier (r2 && ! c2 && contient (c2.erreur, "\"sections[0].emprunts[0]\""), "erreur du generateur traduite : " + c2.erreur);
    }

    // Notes imposees (etape Z ; regle voix-note-imposee) : lues, appliquees, refusees en nommant le champ.
    {
        const std::string sec = R"([{ "mesures": 4, "progression": ["I", "IV", "V", "I"] }])";
        refus (base, recette (R"("voix": { "imposees": [{ "accord": 0, "note": "do5" }] },)", sec), "voix.imposees[0].accord");
        refus (base, recette (R"("voix": { "imposees": [{ "accord": 2, "note": "xx" }] },)", sec), "voix.imposees[0].note");
        refus (base, recette (R"("voix": { "imposees": [{ "accord": 2, "note": "do5", "couleur": 1 }] },)", sec), "voix.imposees[0].couleur");
        refus (base, recette (R"("voix": { "imposees": {} },)", sec), "voix.imposees");
        const auto r = lireRecette (base, recette (R"("voix": { "nombre": 4, "imposees": [{ "accord": 2, "voix": 4, "note": "do5" }] },)", sec));
        verifier (r && r.valeur->imposees.size() == 1 && r.valeur->imposees[0].accord == 1 && r.valeur->imposees[0].voix == 3
                      && r.valeur->imposees[0].hauteur == 72, "notes imposees lues : " + r.erreur);
        const auto c = r ? composer (base, *r.valeur) : Composition {};
        verifier (c && c.realisation.hauteurs.size() == 4 && c.realisation.hauteurs[1][3] == 72, "note imposee : le IV porte do5 au soprano : " + c.erreur);
        const auto r2 = lireRecette (base, recette (R"("voix": { "nombre": 4, "imposees": [{ "accord": 2, "voix": 4, "note": "mi5" }] },)", sec));
        const auto c2 = r2 ? composer (base, *r2.valeur) : Composition {};
        verifier (r2 && ! c2 && contient (c2.erreur, "\"voix.imposees\"") && contient (c2.erreur, "voix-note-imposee"),
                  "note imposee impossible : refus qui nomme le champ et la regle : " + c2.erreur);
        const auto r3 = lireRecette (base, recette (R"("voix": { "imposees": [{ "accord": 9, "note": "do5" }] },)", sec));
        const auto c3 = r3 ? composer (base, *r3.valeur) : Composition {};
        verifier (r3 && ! c3 && contient (c3.erreur, "\"voix.imposees\""), "note imposee au-dela de la piece : " + c3.erreur);
    }

    // Une recette lue : les valeurs par defaut, et une progression ecrite a la main repetee en cycle.
    {
        const auto r = lireRecette (base, recette ("", R"([{ "mesures": 4, "progression": ["I", "V"] }])"));
        verifier (static_cast<bool> (r), "recette minimale lue : " + r.erreur);
        if (r)
        {
            verifier (r.valeur->voix == 0 && r.valeur->temps == 4 && r.valeur->sons == 3 && r.valeur->titre == "Compost",
                      "recette : valeurs par defaut");
            const auto c = composer (base, *r.valeur);
            verifier (static_cast<bool> (c) && c.chiffrages == std::vector<std::string> { "I", "V", "I", "V" },
                      "recette : un cycle de deux accords remplit quatre mesures");
            verifier (c.progressions.size() == 1 && c.progressions[0].pas.size() == 2, "recette : le cycle est calcule une fois");
        }
    }
    // Une section dont la progression est impossible : erreur qui nomme la section, aucun export.
    {
        const auto r = lireRecette (base, recette ("", R"([{ "nom": "Pont", "mesures": 2, "progression": ["I", "XIV"] }])"));
        const auto c = r ? composer (base, *r.valeur) : Composition {};
        verifier (r && ! c && contient (c.erreur, "Pont") && contient (c.erreur, "sections[0].progression[1]"), "recette : progression impossible nommee : " + c.erreur);
        verifier (exporterMidi (base, c).empty() && exporterMusicXml (base, c).empty(), "recette : rien n'est exporte apres une erreur");
    }

    // Armature (regle export-armature).
    struct CasArmature
    {
        const char* tonique;
        const char* mode;
        int quintes;
        const char* nom;
        bool modale;
    };
    for (const auto& a : std::vector<CasArmature> {
             { "do", "ionien", 0, "major", true },    { "mi", "ionien", 4, "major", true },
             { "lab", "ionien", -4, "major", true },  { "re", "dorien", 0, "dorian", true },
             { "mi", "phrygien", 0, "phrygian", true }, { "fa", "lydien", 0, "lydian", true },
             { "do", "lydien", 1, "lydian", true },   { "sol", "mixolydien", 0, "mixolydian", true },
             { "la", "eolien", 0, "minor", true },    { "do", "eolien", -3, "minor", true },
             { "si", "locrien", 0, "locrian", true }, { "la", "mineur-harmonique", 0, "minor", false },
             { "la", "fx-mineur-plus", 0, "minor", false }, { "re", "mineur-melodique", -1, "minor", false },
             { "fa#", "ionien", 6, "major", true },   { "sol#", "ionien", 8, "major", true },
         })
    {
        const Mode* m = base.mode (a.mode);
        const auto t = s.lireNote (a.tonique);
        Armature arm;
        const bool ok = m != nullptr && t && armature (s, *m, *t, arm);
        verifier (ok && arm.quintes == a.quintes && arm.mode == a.nom && arm.modale == a.modale,
                  std::string ("armature ") + a.tonique + " " + a.mode + " : " + std::to_string (arm.quintes) + " " + arm.mode);
    }

    // Ecriture de la tonique (regle tonique-ecriture) : l'armature la plus simple. Do = 0 ... si = 11.
    {
        const auto nom = [&] (const char* mode, int classe)
        {
            const Mode* m = base.mode (mode);
            const auto t = m != nullptr ? toniqueSimple (s, *m, classe) : std::nullopt;
            return t ? s.nomNote (*t) : std::string ("?");
        };
        const std::vector<std::string> majeur { "do", "reb", "re", "mib", "mi", "fa", "fa#", "sol", "lab", "la", "sib", "si" };
        const std::vector<std::string> mineur { "do", "do#", "re", "re#", "mi", "fa", "fa#", "sol", "sol#", "la", "sib", "si" };
        for (int c = 0; c < 12; ++c)
        {
            verifier (nom ("ionien", c) == majeur[static_cast<size_t> (c)], "tonique ionien " + std::to_string (c) + " : " + nom ("ionien", c));
            verifier (nom ("eolien", c) == mineur[static_cast<size_t> (c)], "tonique eolien " + std::to_string (c) + " : " + nom ("eolien", c));
        }
        verifier (nom ("dorien", 3) == "mib" && nom ("dorien", 1) == "do#" && nom ("lydien", 10) == "sib" && nom ("mixolydien", 6) == "fa#",
                  "tonique : modes d'eglise lus dans leur armature modale");
        verifier (nom ("mineur-harmonique", 8) == "sol#" && nom ("fx-mineur-plus", 10) == "sib", "tonique : mineurs hors rotation");
        verifier (nom ("ionien", -2) == "sib" && nom ("ionien", 22) == "sib", "tonique : classe ramenee dans l'octave");
        // A egalite de quintes (six dieses ou six bemols), les dieses (decision de Fx, 2026-12-02) : fa# majeur, re#
        // mineur, pas solb majeur ni mib mineur.
        verifier (nom ("ionien", 6) == "fa#" && nom ("eolien", 3) == "re#" && nom ("mineur-harmonique", 3) == "re#",
                  "tonique : a egalite de quintes, les dieses (fa# majeur, re# mineur)");
        // A egalite de quintes, le nom sans alteration passe avant : si lydien (6 dieses), pas dob lydien (6 bemols) ;
        // fa locrien (6 bemols), pas mi# locrien (6 dieses).
        verifier (nom ("lydien", 11) == "si" && nom ("locrien", 5) == "fa", "tonique : a egalite, le nom le moins altere");

        // Propriete, pour chaque mode de la base et chaque classe : un nom de cette classe, armature d'au plus six
        // quintes, et aucune autre ecriture de la classe n'en a moins.
        bool tout = true;
        std::string premier;
        for (const auto& m : base.modes)
            if (m.systeme == "12-tet")
                for (int c = 0; c < 12; ++c)
                {
                    const auto t = toniqueSimple (s, m, c);
                    Armature a;
                    bool ok = t && s.classeNote (*t) == c && armature (s, m, *t, a) && std::abs (a.quintes) <= 6;
                    for (int n = 0; ok && n < 7; ++n)
                        for (int alt = -2; alt <= 2; ++alt)
                        {
                            Armature b;
                            const Degre d { n, alt };
                            if (s.classeNote (d) == c && armature (s, m, d, b) && std::abs (b.quintes) < std::abs (a.quintes))
                                ok = false;
                        }
                    if (! ok && premier.empty())
                        premier = m.id + " " + std::to_string (c);
                    tout = tout && ok;
                }
        verifier (tout, "tonique : armature minimale pour chaque mode et chaque classe" + (premier.empty() ? std::string() : " (" + premier + ")"));
    }

    // Enharmonique proposee par la recette (regles export-armature, tonique-ecriture).
    for (const auto& [ton, attendu] : std::vector<std::pair<const char*, const char*>> { { "sol#", "lab" }, { "mi##", "fa#" }, { "fab", "mi" } })
    {
        const auto r = lireRecette (base, std::string (R"({ "recette": 1, "tonique": ")") + ton
                                              + R"(", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 3, "sections": [{ "mesures": 4 }] })");
        verifier (! r && contient (r.erreur, std::string ("ecrire \"") + attendu + "\""), std::string ("enharmonique de ") + ton + " : " + r.erreur);
    }

    // Orthographe (regle export-orthographe) : en lab majeur, V7 = mib sol sib reb, jamais re# ni la#.
    {
        const auto r = lireRecette (base, R"({ "recette": 1, "tonique": "lab", "mode": "ionien", "style": "classique-savante",
            "tempo": 60, "graine": 1, "sections": [{ "mesures": 2, "progression": ["I", "V7"] }], "harmonie": { "boucle": false },
            "voix": { "nombre": 4 } })");
        const auto c = r ? composer (base, *r.valeur) : Composition {};
        const auto x = exporterMusicXml (base, c);
        verifier (! x.empty(), "orthographe : partition ecrite");
        verifier (contient (x, "<step>D</step><alter>-1</alter>") && contient (x, "<step>E</step><alter>-1</alter>")
                      && ! contient (x, "<alter>1</alter>"),
                  "orthographe : V7 de lab majeur ecrit avec des bemols");
        verifier (contient (x, "<fifths>-4</fifths>") && ! contient (x, "<accidental>"), "orthographe : armature de lab, aucune alteration dessinee");
    }
    // Alterations dessinees : en la mineur harmonique, V porte sol#.
    {
        const auto r = lireRecette (base, R"({ "recette": 1, "tonique": "la", "mode": "mineur-harmonique", "style": "classique-savante",
            "tempo": 60, "graine": 1, "harmonie": { "accords_par_mesure": 2, "boucle": false },
            "sections": [{ "mesures": 1, "progression": ["V", "i"] }], "voix": { "nombre": 4 } })");
        const auto c = r ? composer (base, *r.valeur) : Composition {};
        const auto x = exporterMusicXml (base, c);
        verifier (contient (x, "<step>G</step><alter>1</alter>") && contient (x, "<accidental>sharp</accidental>"),
                  "alterations : sol# dessine en la mineur harmonique");
        verifier (contient (x, "<type>half</type>") && compter (x, "<measure ") == 1, "alterations : deux accords dans une mesure");
    }
    // Un sol naturel apres un sol# dans la meme mesure, meme portee, meme octave : becarre. Trois voix, les deux
    // du haut sur la portee de sol : sol#4 (V) puis sol4 (bVII6).
    {
        const auto r = lireRecette (base, R"({ "recette": 1, "tonique": "la", "mode": "mineur-harmonique", "style": "classique-savante",
            "tempo": 60, "graine": 1, "harmonie": { "accords_par_mesure": 2, "boucle": false },
            "sections": [{ "mesures": 1, "progression": ["V", "bVII6"], "emprunts": ["bVII6"] }],
            "voix": { "nombre": 3, "tessitures": [["mi2", "si2"], ["sol4", "re5"], ["sol4", "re5"]] } })");
        const auto c = r ? composer (base, *r.valeur) : Composition {};
        const auto x = exporterMusicXml (base, c);
        verifier (static_cast<bool> (c) && contient (x, "<step>G</step><alter>1</alter><octave>4</octave>")
                      && contient (x, "<step>G</step><octave>4</octave></pitch><duration>2</duration><voice>1</voice><type>half</type><accidental>natural</accidental>"),
                  "alterations : becarre apres sol# dans la mesure : " + (c ? x.substr (0, 0) : c.erreur));
    }

    // Les recettes du depot : une par famille de style. Meme recette, meme fichier a l'octet, deux fois de
    // suite et contre les fichiers de reference gardes dans le depot (regle export-deterministe).
    const auto recettes = savoir / ".." / "recettes";
    const auto reference = recettes / "reference";
    int vues = 0;
    for (const char* nom : { "classique-savante", "rock-pop-folk", "jazz-funk-hiphop", "electro", "perso" })
    {
        const std::string quoi = std::string ("recette ") + nom;
        const auto r = lireRecette (base, lireFichier (recettes / (std::string (nom) + ".json")));
        verifier (static_cast<bool> (r), quoi + " : lue : " + r.erreur);
        if (! r)
            continue;
        ++vues;
        const auto c = composer (base, *r.valeur);
        verifier (static_cast<bool> (c), quoi + " : composee : " + c.erreur);
        const auto midi = exporterMidi (base, c);
        const auto xml = exporterMusicXml (base, c);
        const auto texte = rapport (base, c);
        const auto c2 = composer (base, *lireRecette (base, lireFichier (recettes / (std::string (nom) + ".json"))).valeur);
        verifier (midi == exporterMidi (base, c2) && xml == exporterMusicXml (base, c2) && texte == rapport (base, c2),
                  quoi + " : meme recette, memes fichiers");
        const std::string refaire = " (si le changement est voulu : compost recettes/" + std::string (nom)
                                    + ".json --sortie recettes/reference, puis ecouter)";
        verifier (std::string (midi.begin(), midi.end()) == lireFichier (reference / (std::string (nom) + ".mid")),
                  quoi + " : MIDI identique a la reference" + refaire);
        verifier (xml == lireFichier (reference / (std::string (nom) + ".musicxml")), quoi + " : MusicXML identique a la reference" + refaire);
        verifier (texte == lireFichier (reference / (std::string (nom) + ".rapport.txt")), quoi + " : rapport identique a la reference" + refaire);
        // Orthographe pour le dessin (portee du plugin) : chaque note dessinee est celle du MusicXML de reference, dans
        // le meme ordre (mesure, portee du haut puis du bas, voix montantes, unissons d'une portee comptes une fois).
        {
            const auto o = orthographier (base, c);
            std::string attendu, lu;
            static const char* lettresEn = "CDEFGAB";
            if (o.has_value() && o->notes.size() == c.accords.size())
            {
                const int voix = c.realisation.voix, grave = voix / 2;
                const size_t parMesure = static_cast<size_t> (r.valeur->accordsParMesure);
                for (size_t m = 0; m * parMesure < c.accords.size(); ++m)
                    for (int portee = 1; portee <= 2; ++portee)
                        for (size_t k = m * parMesure; k < std::min (c.accords.size(), (m + 1) * parMesure); ++k)
                        {
                            std::vector<int> ecrites;
                            for (int v = portee == 1 ? grave : 0; v < (portee == 1 ? voix : grave); ++v)
                            {
                                const int h = c.realisation.hauteurs[k][static_cast<size_t> (v)];
                                if (std::find (ecrites.begin(), ecrites.end(), h) != ecrites.end())
                                    continue;
                                ecrites.push_back (h);
                                const auto& n = o->notes[k][static_cast<size_t> (v)];
                                attendu += lettresEn[n.lettre];
                                attendu += std::to_string (n.alteration) + "/" + std::to_string (n.octave) + " ";
                            }
                        }
            }
            // Relecture du MusicXML : <step>, <alter> (0 par defaut), <octave>.
            for (size_t p = xml.find ("<pitch>"); p != std::string::npos; p = xml.find ("<pitch>", p + 1))
            {
                const auto fin = xml.find ("</pitch>", p);
                const auto bloc = xml.substr (p, fin - p);
                const auto champ = [&bloc] (const std::string& nom) -> std::string
                {
                    const auto a = bloc.find ("<" + nom + ">");
                    if (a == std::string::npos)
                        return {};
                    const auto b = bloc.find ("</" + nom + ">", a);
                    return bloc.substr (a + nom.size() + 2, b - a - nom.size() - 2);
                };
                const auto alter = champ ("alter");
                lu += champ ("step") + (alter.empty() ? std::string ("0") : alter) + "/" + champ ("octave") + " ";
            }
            verifier (o.has_value() && o->quintes == [&xml] {
                          const auto a = xml.find ("<fifths>");
                          return a == std::string::npos ? -99 : std::atoi (xml.c_str() + a + 8);
                      }() && ! attendu.empty() && attendu == lu,
                      quoi + " : orthographe du dessin = notes du MusicXML");
        }
        relireMidi (midi, r.valeur->pistes == Pistes::voix ? c.realisation.voix : 1, quoi);
        const int mesures = static_cast<int> (c.accords.size()) / r.valeur->accordsParMesure;
        verifier (compter (xml, "<measure ") == mesures, quoi + " : une mesure de partition par mesure");

        // Autres graines : les memes proprietes, sans reference.
        for (std::uint64_t g = 1; g <= 12; ++g)
        {
            Recette autre = *r.valeur;
            autre.graine = g * 7919;
            const auto ca = composer (base, autre);
            verifier (static_cast<bool> (ca), quoi + " graine " + std::to_string (autre.graine) + " : " + ca.erreur);
            if (! ca)
                continue;
            relireMidi (exporterMidi (base, ca), autre.pistes == Pistes::voix ? ca.realisation.voix : 1,
                        quoi + " graine " + std::to_string (autre.graine));
            verifier (compter (exporterMusicXml (base, ca), "<measure ") == mesures, quoi + " graine : mesures");
        }
    }
    verifier (vues == 5, "recettes du depot : cinq familles");
}
