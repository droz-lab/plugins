// Tests de la saisie accord par accord : suggestions pour une case du cycle (regle progression-suggestions).
#include "essais.h"

#include "compost/calcul.h"
#include "compost/progression.h"

#include <chrono>
#include <iostream>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace
{
using namespace compost;

Demande demande (const char* mode, std::vector<std::string> cases, bool boucle = true)
{
    Demande d;
    d.profil = "rock-pop-folk";
    d.mode = mode;
    d.cases = std::move (cases);
    d.boucle = boucle;
    return d;
}

std::map<std::string, double> parChiffrage (const Suggestions& s)
{
    std::map<std::string, double> m;
    for (const auto& a : s.accords)
        m[a.chiffrage] = a.probabilite;
    return m;
}

bool bienFormees (const Suggestions& s)
{
    double somme = 0.0;
    bool ordre = true, info = true;
    for (size_t i = 0; i < s.accords.size(); ++i)
    {
        somme += s.accords[i].probabilite;
        ordre = ordre && (i == 0 || s.accords[i - 1].probabilite >= s.accords[i].probabilite);
        info = info && s.accords[i].probabilite > 0.0
               && std::abs (s.accords[i].information + logarithme2 (s.accords[i].probabilite)) < 1e-9;
    }
    return s && ! s.accords.empty() && std::abs (somme - 1.0) < 1e-9 && ordre && info;
}

const char* const majeurs[] = { "I", "ii", "iii", "IV", "V", "vi", "vii°" };

// Reference exacte : chaque progression entierement imposee pese 2^-information (c'est le poids du generateur a
// Surprise 0,5). La probabilite d'un accord a une case est la part des progressions qui l'y posent.
void exactes (const Base& base)
{
    for (bool boucle : { true, false })
    {
        const std::string quoi = boucle ? "en boucle" : "jouee une fois";
        // Case 1 de "I ? ?" : somme sur la case 2.
        std::map<std::string, double> attendu;
        double total = 0.0;
        for (const char* a : majeurs)
            for (const char* b : majeurs)
            {
                const std::string sa = a, sb = b;
                if (sa == "I" || sa == sb || (boucle && sb == "I"))
                    continue;
                const auto r = progression (base, demande ("ionien", { "I", a, b }, boucle));
                if (! r)
                    continue;
                const double w = std::exp2 (-r.information);
                attendu[sa] += w;
                total += w;
            }
        const auto s = suggestions (base, demande ("ionien", { "I", "?", "?" }, boucle), 1);
        const auto vu = parChiffrage (s);
        double pire = 0.0;
        for (const auto& [ch, w] : attendu)
            pire = std::max (pire, std::abs ((vu.count (ch) ? vu.at (ch) : -1.0) - w / total));
        verifier (bienFormees (s) && vu.size() == attendu.size() && pire < 1e-9 && ! vu.count ("I"),
                  "suggestions " + quoi + " : case 1 de I ? ?, egales a l'enumeration des progressions (pire ecart " + std::to_string (pire) + ")");

        // Case 0 de "? V ?" : la case est libre de tout depart sur la tonique, somme sur la case 2.
        attendu.clear();
        total = 0.0;
        for (const char* a : majeurs)
            for (const char* b : majeurs)
            {
                const std::string sa = a, sb = b;
                if (sa == "V" || sb == "V" || (boucle && sa == sb))
                    continue;
                const auto r = progression (base, demande ("ionien", { a, "V", b }, boucle));
                if (! r)
                    continue;
                const double w = std::exp2 (-r.information);
                attendu[sa] += w;
                total += w;
            }
        const auto s0 = suggestions (base, demande ("ionien", { "?", "V", "?" }, boucle), 0);
        const auto vu0 = parChiffrage (s0);
        pire = 0.0;
        for (const auto& [ch, w] : attendu)
            pire = std::max (pire, std::abs ((vu0.count (ch) ? vu0.at (ch) : -1.0) - w / total));
        verifier (bienFormees (s0) && vu0.size() == 6 && pire < 1e-9 && ! vu0.count ("V") && vu0.count ("IV"),
                  "suggestions " + quoi + " : case 0 de ? V ?, hors depart sur la tonique, egales a l'enumeration (pire ecart " + std::to_string (pire) + ")");
    }
}

// Meme modele que le generateur : sur 3000 graines, la frequence de chaque accord a la case 2 d'un cycle libre suit
// la probabilite suggeree.
void frequences (const Base& base)
{
    const auto d = demande ("eolien", { "?", "?", "?", "?" });
    const auto s = suggestions (base, d, 2);
    const int tirages = 3000;
    std::map<std::string, int> vues;
    auto g = d;
    for (std::uint64_t graine = 1; graine <= static_cast<std::uint64_t> (tirages); ++graine)
    {
        g.graine = graine;
        const auto r = progression (base, g);
        if (r)
            ++vues[r.pas[2].chiffrage];
    }
    double pire = 0.0;
    int total = 0;
    for (const auto& a : s.accords)
    {
        const double p = a.probabilite;
        const double ecartType = std::sqrt (std::max (p * (1.0 - p), 1e-12) / tirages);
        pire = std::max (pire, std::abs (vues[a.chiffrage] / static_cast<double> (tirages) - p) / ecartType);
        total += vues[a.chiffrage];
    }
    verifier (bienFormees (s) && total == tirages && pire < 4.5,
              "suggestions : le generateur tire chaque accord en proportion de sa probabilite suggeree (pire ecart " + std::to_string (pire) + " ecarts types)");
}

void contraintes (const Base& base)
{
    // Une case voisine imposee : son accord n'est pas propose (deux accords qui se suivent different).
    const auto s = suggestions (base, demande ("ionien", { "I", "?", "IV", "V" }), 1);
    const auto vu = parChiffrage (s);
    verifier (bienFormees (s) && ! vu.count ("I") && ! vu.count ("IV") && vu.size() == 5, "suggestions : ni l'accord d'avant ni celui d'apres");

    // La case n'est pas lue : ce qu'elle impose ne change rien.
    const auto t = suggestions (base, demande ("ionien", { "I", "vi", "IV", "V" }), 1);
    verifier (parChiffrage (t) == vu, "suggestions : la case choisie est consideree libre");

    // Les emprunts sont proposes, un accord hors du mode impose ailleurs ne l'est pas.
    auto d = demande ("ionien", { "I", "?", "bVI", "?" });
    d.emprunts = { "bVII" };
    const auto e = parChiffrage (suggestions (base, d, 1));
    verifier (e.count ("bVII") && ! e.count ("bVI") && e.count ("IV"), "suggestions : emprunts proposes, accord hors mode impose ailleurs non");

    // Quatre sons : les septiemes en plus.
    d = demande ("ionien", { "I", "?", "?", "?" });
    d.sons = 4;
    const auto q = suggestions (base, d, 2);
    verifier (bienFormees (q) && parChiffrage (q).count ("V7") && q.accords.size() == 14, "suggestions : quatre sons, quatorze accords");

    // Surprise et graine sans effet.
    d.surprise = 0.0;
    d.graine = 77;
    const auto q2 = suggestions (base, d, 2);
    verifier (parChiffrage (q2) == parChiffrage (q), "suggestions : ni la Surprise ni la graine ne changent le classement");

    // Fonctions du profil classique (sans table : a egalite, remarque).
    d = demande ("ionien", { "I", "?", "?", "?" });
    d.profil = "classique-savante";
    const auto c = suggestions (base, d, 1);
    verifier (bienFormees (c) && ! c.remarques.empty(), "suggestions : profil sans table, remarque");
    bool etiquettes = false;
    for (const auto& a : c.accords)
        etiquettes = etiquettes || ! a.fonctions.empty();
    verifier (etiquettes, "suggestions : etiquettes de fonction du profil");

    // Refus nommes.
    const auto horsCycle = suggestions (base, demande ("ionien", { "I", "?" }), 2);
    verifier (! horsCycle && horsCycle.erreur.find ("\"case\"") != std::string::npos && horsCycle.accords.empty(), "suggestions : case hors du cycle refusee");
    const auto negatif = suggestions (base, demande ("ionien", { "I", "?" }), -1);
    verifier (! negatif, "suggestions : case negative refusee");
    auto inconnu = demande ("ionien", { "I", "?" });
    inconnu.profil = "nimporte";
    verifier (! suggestions (base, inconnu, 1), "suggestions : profil inconnu refuse");
    // Pentatonique, triades : deux accords seulement ; un cycle de trois en boucle est impossible.
    const auto penta = suggestions (base, demande ("pentatonique-majeure", { "I", "?", "?" }), 1);
    verifier (! penta && penta.erreur.find ("aucun accord") != std::string::npos, "suggestions : aucune possibilite, refus nomme");

    // Le plus long cycle du plugin, quatre sons, fx-mineur-plus (21 accords possibles) : en moins de 2 s (0,5 s mesure).
    d = demande ("fx-mineur-plus", { "?", "?", "?", "?", "?", "?", "?", "?" });
    d.sons = 4;
    const auto debut = std::chrono::steady_clock::now();
    const auto longue = suggestions (base, d, 5);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds> (std::chrono::steady_clock::now() - debut).count();
    verifier (bienFormees (longue) && ms < 2000, "suggestions : 8 cases, quatre sons, fx-mineur-plus en " + std::to_string (ms) + " ms " + longue.erreur);
}
} // namespace

void essaisSuggestions (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);
    if (! base.valide())
        return;
    exactes (base);
    frequences (base);
    contraintes (base);
}
