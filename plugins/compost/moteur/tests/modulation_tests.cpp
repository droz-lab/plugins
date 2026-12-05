// Tests de la modulation (etape AI ; regles modulation-tons-voisins, modulation-pivot, modulation-retour,
// modulation-directe ; test "modulation").
#include "essais.h"

#include "compost/accords.h"
#include "compost/modulation.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <string>

using namespace compost;

namespace
{
std::string recette (const std::string& tonique, const std::string& mode, const std::string& progression, const std::string& modulation,
                     int sons = 3)
{
    return std::string (R"({ "recette": 1, "tonique": ")") + tonique + R"(", "mode": ")" + mode
           + R"(", "style": "rock-pop-folk", "tempo": 100, "graine": 7, "mesure": "4/4",
      "harmonie": { "sons": )" + std::to_string (sons) + R"(, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true },
      "sections": [ { "nom": "A", "mesures": 8, "progression": )" + progression
           + (modulation.empty() ? std::string() : ", \"modulation\": " + modulation) + R"( } ],
      "voix": { "nombre": 4, "texture": "independantes" } })";
}

Composition faire (const Base& base, const std::string& json, std::string* erreur = nullptr)
{
    const auto lu = lireRecette (base, json);
    if (! lu && erreur != nullptr)
        *erreur = lu.erreur;
    return lu ? composer (base, *lu.valeur) : Composition {};
}

// Classes absolues (0 = do) d'un accord de la piece, tonique donnee.
std::vector<int> classes (const Base& base, const Composition& c, size_t i, int tonique)
{
    const auto* m = base.mode (c.recette.mode);
    const auto* s = m != nullptr ? base.systeme (m->systeme) : nullptr;
    std::vector<int> v;
    if (s != nullptr && i < c.accords.size())
        for (const int x : classesAccord (*s, c.accords[i]))
            v.push_back (((x + tonique) % 12 + 12) % 12);
    return v;
}

bool dansGamme (const Base& base, const std::string& mode, int tonique, const std::vector<int>& cl)
{
    const auto* m = base.mode (mode);
    return m != nullptr && ! cl.empty()
           && std::all_of (cl.begin(), cl.end(), [&] (int x) { return m->gamme.contient (((x - tonique) % 12 + 12) % 12); });
}
}

void essaisModulation (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const Base base = chargerBase (savoir);
    if (! base.valide())
    {
        verifier (false, "modulation : base illisible");
        return;
    }
    // Les tons voisins (regle modulation-tons-voisins) : do majeur et la mineur.
    const auto ton = [&] (int c, const char* m, TonVoisin v) { return tonDe (base, Tonalite { c, m }, v); };
    verifier (ton (0, "ionien", TonVoisin::dominante) == Tonalite { 7, "ionien" } && ton (0, "ionien", TonVoisin::sousDominante) == Tonalite { 5, "ionien" }
                  && ton (0, "ionien", TonVoisin::relatif) == Tonalite { 9, "eolien" }
                  && ton (0, "ionien", TonVoisin::relatifDominante) == Tonalite { 4, "eolien" }
                  && ton (0, "ionien", TonVoisin::relatifSousDominante) == Tonalite { 2, "eolien" }
                  && ton (0, "ionien", TonVoisin::homonyme) == Tonalite { 0, "eolien" }
                  && ton (0, "ionien", TonVoisin::demiTon) == Tonalite { 1, "ionien" } && ton (0, "ionien", TonVoisin::ton) == Tonalite { 2, "ionien" },
              "modulation-tons-voisins : do majeur -> sol, fa, la mineur, mi mineur, re mineur, do mineur, reb, re");
    verifier (ton (9, "eolien", TonVoisin::relatif) == Tonalite { 0, "ionien" } && ton (9, "eolien", TonVoisin::dominante) == Tonalite { 4, "eolien" }
                  && ton (9, "eolien", TonVoisin::relatifDominante) == Tonalite { 7, "ionien" }
                  && ton (9, "eolien", TonVoisin::relatifSousDominante) == Tonalite { 5, "ionien" },
              "modulation-tons-voisins : la mineur -> do (III), mi mineur (v), sol (VII), fa (VI)");
    // Les tons voisins majeurs et mineurs sont a une alteration au plus (Open Music Theory).
    {
        bool voisins = true;
        for (const auto v : { TonVoisin::dominante, TonVoisin::sousDominante, TonVoisin::relatif, TonVoisin::relatifDominante,
                              TonVoisin::relatifSousDominante })
            for (const char* m : { "ionien", "eolien" })
            {
                const auto t = ton (0, m, v);
                const auto* a = base.mode (m);
                const auto* b = t ? base.mode (t->mode) : nullptr;
                int ecart = 0;
                for (int k = 0; k < 12 && a != nullptr && b != nullptr; ++k)
                    ecart += a->gamme.contient (k) != b->gamme.contient (((k - t->classe) % 12 + 12) % 12) ? 1 : 0;
                voisins = voisins && b != nullptr && ecart <= 2; // une note changee = deux classes differentes
            }
        verifier (voisins, "modulation-tons-voisins : armatures a une alteration au plus");
    }
    for (const char* n : { "principal", "dominante", "sous-dominante", "relatif", "relatif-dominante", "relatif-sous-dominante", "homonyme", "demi-ton", "ton" })
        verifier (lireTonVoisin (n) && std::string (nomTonVoisin (*lireTonVoisin (n))) == n, std::string ("modulation : nom du ton ") + n);

    // Le pivot (regle modulation-pivot) : do majeur -> sol majeur. Aucun accord n'est sous-dominante dans les deux tons ;
    // le second choix d'Open Music Theory : l'ancienne tonique devient sous-dominante (do = IV de sol).
    verifier (pivotEntre (base, { 7, "ionien" }, { 0, "ionien" }, false) == "IV", "modulation-pivot : do -> sol, pivot IV de sol (I de do)");
    verifier (pivotEntre (base, { 7, "ionien" }, { 0, "ionien" }, true) == "ii", "modulation-pivot : retour sol -> do, pivot ii de sol (vi de do)");
    verifier (pivotEntre (base, { 9, "eolien" }, { 0, "ionien" }, false) == "iv", "modulation-pivot : do -> la mineur, pivot iv de la (ii de do)");
    verifier (pivotEntre (base, { 0, "eolien" }, { 0, "ionien" }, false).empty(), "modulation-pivot : do majeur -> do mineur, aucun accord commun");
    {
        const auto c = casesDePassage (base, { 7, "ionien" }, { 0, "ionien" }, Passage::pivot, true, 8, 3);
        verifier (c.size() == 8 && c[0] == "IV" && c[1] == "V/I" && c[2] == "I" && c[3].empty() && c[6] == "ii" && c[7] == "V/IV",
                  "modulation-pivot : do -> sol en 8 cases : IV, V/I, I, ..., ii (vi de do), V/IV (dominante de do)");
        const auto d = casesDePassage (base, { 7, "ionien" }, { 0, "ionien" }, Passage::dominante, true, 4, 4);
        verifier (d == std::vector<std::string> { "V7/I", "I", "", "V7/IV" }, "modulation-retour : dominante en 4 cases, V7/I, I, libre, V7/IV");
        const auto e = casesDePassage (base, { 2, "ionien" }, { 0, "ionien" }, Passage::directe, false, 4, 3);
        verifier (std::all_of (e.begin(), e.end(), [] (const std::string& x) { return x.empty(); }), "modulation-directe : rien de prepare");
        const auto f = casesDePassage (base, { 7, "ionien" }, { 0, "ionien" }, Passage::pivot, true, 2, 3);
        verifier (f == std::vector<std::string> { "V/I", "I" }, "modulation : cycle de 2, l'entree seulement");
        const auto g = casesDePassage (base, { 0, "ionien" }, { 0, "ionien" }, Passage::pivot, true, 4, 3);
        verifier (std::all_of (g.begin(), g.end(), [] (const std::string& x) { return x.empty(); }), "modulation : meme ton, aucun passage");
        const auto h = casesDePassage (base, { 0, "eolien" }, { 0, "ionien" }, Passage::pivot, true, 4, 3);
        verifier (! h[0].empty() && h[0] == "V/i" && h[3] == "V/I", "modulation : homonyme sans pivot, la dominante");
    }

    // Composition : la section dans son ton, entree et sortie preparees.
    const std::string depuisDo = R"({ "depuis": { "tonique": "do", "mode": "ionien" }, "passage": "pivot" })";
    std::string err;
    const auto sol = faire (base, recette ("sol", "ionien", R"("auto", "accords": 8)", depuisDo), &err);
    verifier (static_cast<bool> (sol) && sol.accords.size() == 8, "modulation : une partie en sol composee (" + err + sol.erreur + ")");
    if (sol && sol.accords.size() == 8)
    {
        verifier (dansGamme (base, "ionien", 0, classes (base, sol, 0, 7)) && dansGamme (base, "ionien", 7, classes (base, sol, 0, 7)),
                  "modulation-pivot : premier accord commun a do et a sol");
        const auto v = classes (base, sol, 1, 7);
        verifier (! v.empty() && v.front() == 2 && std::find (v.begin(), v.end(), 6) != v.end(), "modulation-pivot : puis re majeur (fa# : le nouveau ton)");
        const auto fin = classes (base, sol, 7, 7);
        verifier (! fin.empty() && fin.front() == 7 && std::find (fin.begin(), fin.end(), 11) != fin.end() && std::find (fin.begin(), fin.end(), 5) == fin.end(),
                  "modulation-retour : derniere case sur sol majeur, dominante de do");
        verifier (sol.progressions[0].pas[0].impose && sol.progressions[0].pas[7].impose, "modulation : cases de passage imposees");
    }
    // Les cases de passage remplacent les cases ecrites ; une recette sans modulation reste a l'octet.
    {
        const auto avec = faire (base, recette ("sol", "ionien", R"([ "I", "IV", "V", "I" ])", depuisDo));
        verifier (avec && avec.chiffrages.size() == 8 && avec.chiffrages[0] == "IV" && avec.chiffrages[3] == "V/IV",
                  "modulation : le cycle ecrit garde ses cases hors passage");
        const auto sans = faire (base, recette ("sol", "ionien", R"([ "I", "IV", "V", "I" ])", ""));
        const auto lu = lireRecette (base, recette ("sol", "ionien", R"([ "I", "IV", "V", "I" ])", ""));
        verifier (sans && sans.chiffrages[0] == "I" && lu && ! lu.valeur->sections[0].module, "modulation : absente, rien ne change");
    }
    // "garder" : une case fixee a la main l'emporte sur le passage.
    {
        const auto g = faire (base, recette ("sol", "ionien", R"([ "vi", "IV", "V", "I" ])",
                                             R"({ "depuis": { "tonique": "do", "mode": "ionien" }, "passage": "pivot", "garder": [ 1 ] })"));
        verifier (g && g.chiffrages[0] == "vi" && g.chiffrages[1] == "V/I" && g.chiffrages[3] == "V/IV", "modulation : garder, la case 1 reste vi");
        const auto lu = lireRecette (base, recette ("sol", "ionien", R"("auto", "accords": 4)",
                                                    R"({ "depuis": { "tonique": "do" }, "garder": [ 5 ] })"));
        verifier (! lu && lu.erreur.find ("garder") != std::string::npos, "modulation : garder hors du cycle refuse");
    }
    // Directe : seulement le ton (rien d'impose) ; retour demande a la main : la dominante du ton principal.
    {
        const auto d = faire (base, recette ("re", "ionien", R"("auto", "accords": 4)",
                                             R"({ "depuis": { "tonique": "do", "mode": "ionien" }, "passage": "directe" })"));
        verifier (d && std::none_of (d.progressions[0].pas.begin(), d.progressions[0].pas.end(), [] (const Pas& p) { return p.impose; }),
                  "modulation-directe : aucune case imposee");
        const auto r = faire (base, recette ("re", "ionien", R"("auto", "accords": 4)",
                                             R"({ "depuis": { "tonique": "do", "mode": "ionien" }, "passage": "directe", "retour": true })"));
        verifier (r && r.chiffrages.size() == 8 && r.chiffrages[3] == "V/bVII", "modulation-directe : retour demande, V/bVII (sol majeur en re)");
    }
    // Champs refuses.
    for (const auto& [mod, champ] : std::vector<std::pair<std::string, std::string>> {
             { R"({ "passage": "pivot" })", "modulation.depuis" },
             { R"({ "depuis": { "tonique": "zz" } })", "depuis.tonique" },
             { R"({ "depuis": { "tonique": "do", "mode": "nulle" } })", "depuis.mode" },
             { R"({ "depuis": { "tonique": "do" }, "passage": "saut" })", "modulation.passage" },
             { R"({ "depuis": { "tonique": "do" }, "vers": 1 })", "modulation.vers" } })
    {
        const auto lu = lireRecette (base, recette ("sol", "ionien", R"("auto", "accords": 4)", mod));
        verifier (! lu && lu.erreur.find (champ) != std::string::npos, "modulation : champ refuse " + champ + " (" + lu.erreur + ")");
    }
    // Rapport : la modulation se lit.
    if (sol)
        verifier (rapport (base, sol).find ("modulation : depuis do ionien, passage pivot") != std::string::npos, "modulation : rapport");
}
