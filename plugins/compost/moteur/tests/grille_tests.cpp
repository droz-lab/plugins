// Tests de la grille texte (etape BB de la chaine 7 ; regle grille-texte ; test "grille"). Lecture, ecriture, erreurs
// nommees, durees en pas, et l'aller-retour (regle 21 de CHAINE-7.md) sur toutes les recettes du depot et d'ecoute.
#include "essais.h"

#include "compost/grille.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace compost;

namespace
{
std::string contenu (const std::filesystem::path& p)
{
    std::ifstream f (p, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}

using Mesures = std::vector<std::vector<std::string>>;

std::string montrer (const Grille& g)
{
    std::string t;
    for (const auto& m : g.mesures)
    {
        t += "[";
        for (const auto& a : m)
            t += a + " ";
        t += "]";
    }
    return t;
}
}

void essaisGrille (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);
    verifier (base.valide(), "grille : base valide");
    if (! base.valide())
        return;
    const Mode* eolien = base.mode ("eolien");
    const Mode* ionien = base.mode ("ionien");
    verifier (eolien != nullptr && ionien != nullptr, "grille : modes eolien et ionien");
    if (eolien == nullptr || ionien == nullptr)
        return;
    const Systeme& s = *base.systeme (eolien->systeme);
    const auto& la = eolien->degres;
    const auto& do_ = ionien->degres;

    const auto lire = [&] (const std::string& t, Notation n = Notation::classique) { return lireGrille (s, la, t, n); };

    // Lecture : barres, accords par mesure, sans barre = un accord par mesure.
    {
        const auto g = lire ("i VI III VII | iv V");
        verifier (g && g.valeur->mesures == Mesures { { "i", "VI", "III", "VII" }, { "iv", "V" } }, "grille : deux mesures, quatre puis deux accords");
        const auto h = lire ("i VI III VII");
        verifier (h && h.valeur->mesures.size() == 4, "grille : sans barre, un accord par mesure");
        const auto r = lire ("| i | VI |\n| III | VII |");
        verifier (r && r.valeur->mesures == Mesures { { "i" }, { "VI" }, { "III" }, { "VII" } }, "grille : barres en tete et en fin, retours a la ligne");
        const auto l = lire ("i VI\nIII VII");
        verifier (l && l.valeur->mesures.size() == 2, "grille : un retour a la ligne separe les mesures");
    }
    // "." et "%".
    {
        const auto g = lire ("i | % | iv . | V");
        verifier (g && g.valeur->mesures == Mesures { { "i" }, { "." }, { "iv", "." }, { "V" } }, "grille : % apres une mesure d'un accord = tenu ; . tenu");
        const auto h = lire ("i V | %");
        verifier (h && h.valeur->mesures == Mesures { { "i", "V" }, { "i", "V" } }, "grille : % apres une mesure de deux accords = la meme mesure");
        const auto a = accordsDeGrille (*g.valeur, 2);
        verifier (a && *a.valeur == std::vector<AccordGrille> { { "i", 4 }, { "iv", 2 }, { "V", 2 } }, "grille : durees en demi-mesures, tenues fondues");
        const auto p = progressionDeGrille (*g.valeur, 1);
        verifier (! p, "grille : iv . ne tient pas en un accord par mesure");
        const auto p2 = progressionDeGrille (*g.valeur, 2);
        verifier (p2 && *p2.valeur == std::vector<std::string> { "i", "i", "i", "i", "iv", "iv", "V", "V" }, "grille : progression, accord tenu repete");
    }
    // Chiffrages : emprunts, renversements, retards, ecritures acceptees, moderne.
    {
        const auto g = lire ("V7/V | V65 | V4-3 | viio7 | ?");
        verifier (g.valeur.has_value(), "grille : V7/V, V65, V4-3, viio7, ? : " + g.erreur);
        if (g)
        {
            verifier (g.valeur->mesures[3][0] == "vii°7", "grille : o ecrit ° (" + g.valeur->mesures[3][0] + ")");
            verifier (g.valeur->mesures[4][0] == "?", "grille : ? case libre");
        }
        const auto m = lire ("bVI bVII", Notation::moderne);
        verifier (m && m.valeur->mesures == Mesures { { "VI" }, { "VII" } }, "grille : moderne bVI bVII = VI VII en eolien : " + montrer (m.valeur.value_or (Grille {})));
        verifier (m && ecrireGrille (s, la, *m.valeur, Notation::moderne) == "bVI | bVII", "grille : ecrite en moderne");
        const auto repli = lire ("I IV V", Notation::moderne);
        verifier (repli && repli.valeur->mesures[0][0] == "I", "grille : I en moderne");
        const auto d = lireGrille (s, do_, "ii7 | V7 | I");
        verifier (d && ecrireGrille (s, do_, *d.valeur) == "ii7 | V7 | I", "grille : ii V I en do");
    }
    // Erreurs nommees : caractere, mesure, attendu.
    {
        const auto e = lire ("i | Vx");
        verifier (! e && e.position == 5 && e.mesure == 2 && ! e.attendu.empty(), "grille : erreur au caractere 5, mesure 2 : " + e.erreur);
        const auto p = lire ("% | i");
        verifier (! p && p.position == 1 && p.mesure == 1, "grille : % sans mesure avant : " + p.erreur);
        const auto q = lire ("i | % V");
        verifier (! q && q.mesure == 2, "grille : % pas seul : " + q.erreur);
        const auto r = lire (". i");
        verifier (! r && r.position == 1, "grille : . sans accord avant : " + r.erreur);
        const auto v = lire ("  | ");
        verifier (! v, "grille : vide refusee : " + v.erreur);
        const auto u = lire ("i | VI° | V");
        verifier (u.valeur.has_value() || u.mesure == 2, "grille : accent accepte ou refuse a la bonne mesure");
        const auto w = lire ("i ii° | V");
        verifier (w.valeur.has_value(), "grille : ° en UTF-8 : " + w.erreur);
        const auto x = lire ("i ii° | Vz");
        verifier (! x && x.position == 9, "grille : position comptee en caracteres (UTF-8) : " + std::to_string (x.position));
        const auto t = lire ("i VI III VII | iv V");
        const auto a = accordsDeGrille (*t.valeur, 2);
        verifier (! a && a.erreur.find ("mesure 1") != std::string::npos, "grille : quatre accords dans une mesure de deux pas : " + a.erreur);
    }
    // Ecriture : le moins de jetons, % et ., une seule mesure, derniere mesure completee.
    {
        const auto g = grilleDAccords ({ { "i", 4 }, { "iv", 2 }, { "V", 1 }, { "I", 1 } }, 2);
        verifier (ecrireGrille (s, la, g) == "i | % | iv | V I", "grille : ecrite i | % | iv | V I : " + ecrireGrille (s, la, g));
        const auto h = grilleDAccords ({ { "i", 1 }, { "V", 2 }, { "i", 1 } }, 2);
        verifier (ecrireGrille (s, la, h) == "i V | . i", "grille : tenue a cheval : " + ecrireGrille (s, la, h));
        const auto u = grilleDAccords ({ { "i", 1 }, { "V", 1 } }, 2);
        verifier (ecrireGrille (s, la, u) == "i V |", "grille : une mesure de deux accords garde sa barre");
        const auto relu = lire (ecrireGrille (s, la, u));
        verifier (relu && relu.valeur->mesures.size() == 1, "grille : i V | relu en une mesure");
        const auto c = grilleDAccords ({ { "i", 3 } }, 2);
        verifier (c.mesures == Mesures { { "i" }, { "." } } && ecrireGrille (s, la, c) == "i | %", "grille : derniere mesure completee");
        // Ecrire puis relire : la meme grille, dans les deux notations.
        for (const char* t : { "i VI III VII | iv V", "i | % | iv . | V", "V7/V V65 | V4-3 ?", "i V | . i | %" })
            for (const auto n : { Notation::classique, Notation::moderne })
            {
                const auto a = lire (t);
                const auto texte = ecrireGrille (s, la, *a.valeur, n);
                const auto b = lire (texte, n);
                verifier (b && *b.valeur == *a.valeur, std::string ("grille : aller-retour de \"") + t + "\" -> \"" + texte + "\"");
            }
    }

    // Recette : "grille" a la place de "progression", meme fichier MIDI a l'octet.
    {
        const std::string debut = R"({ "recette": 1, "tonique": "la", "mode": "eolien", "style": "rock-pop-folk", "tempo": 110, "graine": 7,
          "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 2, "depart_tonique": true, "boucle": true },
          "sections": [ { "nom": "A", )";
        const std::string fin = R"( } ], "voix": { "nombre": 4, "texture": "independantes" },
          "roles": { "basse": { "jeu": "fondamentale" }, "melodie": {} } })";
        const auto a = lireRecette (base, debut + R"("mesures": 4, "progression": [ "i", "i", "VI", "VII", "iv", "iv", "V", "V" ])" + fin);
        const auto b = lireRecette (base, debut + R"("grille": "i | VI VII | iv | V")" + fin);
        verifier (a.valeur.has_value() && b.valeur.has_value(), "grille : recette avec grille lue : " + a.erreur + b.erreur);
        if (a && b)
        {
            verifier (b.valeur->sections[0].mesures == 4 && b.valeur->sections[0].progression == a.valeur->sections[0].progression,
                      "grille : la grille donne le cycle et les mesures");
            verifier (exporterMidi (base, composer (base, *a.valeur)) == exporterMidi (base, composer (base, *b.valeur)),
                      "grille : meme MIDI qu'avec la progression");
        }
        const auto deux = lireRecette (base, debut + R"("mesures": 8, "grille": "i | VI VII | iv | V")" + fin);
        verifier (deux && deux.valeur->sections[0].mesures == 8, "grille : mesures donnees, le cycle se repete");
        const auto e = lireRecette (base, debut + R"("grille": "i | VI VII Vx | iv")" + fin);
        verifier (! e && e.erreur.find ("sections[0].grille") != std::string::npos && e.erreur.find ("caractere") != std::string::npos,
                  "grille : erreur de la recette nommee : " + e.erreur);
        const auto f = lireRecette (base, debut + R"("grille": "i VI VII | iv")" + fin);
        verifier (! f && f.erreur.find ("mesure 1") != std::string::npos, "grille : trois accords dans une mesure de deux cases : " + f.erreur);
        const auto g = lireRecette (base, debut + R"("grille": "i", "progression": [ "i" ])" + fin);
        verifier (! g, "grille : grille et progression ensemble refusees");
    }

    // Aller-retour sur toutes les recettes du depot et d'ecoute (regle 21) : la grille de chaque section, relue, redonne
    // ses accords ; une section ecrite en "progression" redonne le meme fichier MIDI une fois posee en grille.
    {
        std::vector<std::filesystem::path> fichiers;
        const auto racine = savoir / ".." / "recettes";
        for (const auto& e : std::filesystem::recursive_directory_iterator (racine))
            if (e.is_regular_file() && e.path().extension() == ".json" && e.path().generic_string().find ("/reference/") == std::string::npos)
                fichiers.push_back (e.path());
        std::sort (fichiers.begin(), fichiers.end());
        int composees = 0, sections = 0, posees = 0;
        for (const auto& f : fichiers)
        {
            const auto lu = lireRecette (base, contenu (f));
            if (! lu)
                continue;
            const auto c = composer (base, *lu.valeur);
            if (! c)
                continue;
            ++composees;
            const Mode* mode = base.mode (lu.valeur->mode);
            const Systeme& sy = *base.systeme (mode->systeme);
            const auto grilles = grillesDe (base, c);
            const auto moderne = grillesDe (base, c, true);
            const auto nom = f.filename().string();
            verifier (grilles.size() == lu.valeur->sections.size(), "grille : une grille par section (" + nom + ")");
            for (size_t i = 0; i < grilles.size(); ++i)
            {
                ++sections;
                std::vector<std::string> attendu;
                for (size_t k = 0; k < c.chiffrages.size(); ++k)
                    if (c.sectionDe[k] == static_cast<int> (i))
                        attendu.push_back (c.chiffrages[k]);
                for (const auto& [texte, n] : { std::pair { grilles[i], Notation::classique }, std::pair { moderne[i], Notation::moderne } })
                {
                    const auto g = lireGrille (sy, mode->degres, texte, n);
                    const auto p = g ? progressionDeGrille (*g.valeur, lu.valeur->accordsParMesure) : Lu<std::vector<std::string>> {};
                    // Comparer accord par accord (meme accord, meme si l'ecriture du moteur differe de celle de la recette).
                    bool memes = p && p.valeur->size() == attendu.size();
                    for (size_t k = 0; memes && k < attendu.size(); ++k)
                    {
                        const auto x = lireAccords (sy, mode->degres, (*p.valeur)[k]);
                        const auto y = lireAccords (sy, mode->degres, attendu[k]);
                        memes = (*p.valeur)[k] == attendu[k] || (x && y && *x.valeur == *y.valeur);
                    }
                    verifier (memes, "grille : aller-retour " + nom + " section " + std::to_string (i) + " \"" + texte + "\" " + g.erreur + p.erreur);
                }
                // Une section en "progression" (sans modulation) posee en grille : meme MIDI.
                const auto& sec = lu.valeur->sections[i];
                if (! sec.progression.empty() && ! sec.module)
                {
                    auto r = *lu.valeur;
                    const auto texte = ecrireGrille (sy, mode->degres, grilleDeProgression (sec.progression, r.accordsParMesure));
                    const auto e = poserGrille (base, r, i, texte);
                    verifier (e.empty() && r.sections[i].mesures == sec.mesures, "grille : poser \"" + texte + "\" dans " + nom + " : " + e);
                    if (e.empty())
                    {
                        ++posees;
                        verifier (exporterMidi (base, composer (base, r)) == exporterMidi (base, c), "grille : meme MIDI une fois posee en grille (" + nom + ", \"" + texte + "\")");
                    }
                }
            }
        }
        verifier (composees >= 40 && sections >= composees && posees >= 20,
                  "grille : aller-retour sur " + std::to_string (composees) + " recettes, " + std::to_string (sections) + " sections, "
                      + std::to_string (posees) + " posees en grille");
    }
}
