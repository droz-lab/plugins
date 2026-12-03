// Tests des styles (etape H, cadrage du catalogue section 3 et etape 4) : tables par style tirees de ChoCo, regles
// style-ponderation, style-score et style-filtre.
#include "essais.h"

#include "compost/modele.h"
#include "compost/progression.h"
#include "compost/recette.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace
{
using namespace compost;

bool empreinte (const std::string& t)
{
    return t.size() == 64 && std::all_of (t.begin(), t.end(), [] (char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

Demande demande (const char* mode, std::vector<std::string> cases, int sons = 3)
{
    Demande d;
    d.profil = "rock-pop-folk";
    d.mode = mode;
    d.sons = sons;
    d.cases = std::move (cases);
    d.graine = 7;
    return d;
}

bool memeProgression (const Progression& a, const Progression& b)
{
    if (! a || ! b || a.pas.size() != b.pas.size() || a.information != b.information)
        return false;
    for (size_t i = 0; i < a.pas.size(); ++i)
        if (a.pas[i].chiffrage != b.pas[i].chiffrage || a.pas[i].information != b.pas[i].information
            || a.pas[i].ordre != b.pas[i].ordre || a.pas[i].uniforme != b.pas[i].uniforme)
            return false;
    return true;
}

bool memeCatalogue (const Catalogue& a, const Catalogue& b)
{
    if (! a || ! b || a.progressions.size() != b.progressions.size() || a.masse != b.masse)
        return false;
    for (size_t i = 0; i < a.progressions.size(); ++i)
        if (a.progressions[i].cases != b.progressions[i].cases || a.progressions[i].part != b.progressions[i].part)
            return false;
    return true;
}

// Chaque style a sa notice, son empreinte et ses deux vocabulaires d'accords.
void tablesParStyle (const Base& base)
{
    int styles = 0;
    for (const auto& p : base.profils)
    {
        if (p.style.empty())
            continue;
        ++styles;
        const auto* notice = base.trouver (p.id);
        verifier (notice != nullptr && notice->niveau == Niveau::prouve && ! notice->source.licence.empty(),
                  "style " + p.id + " : notice, niveau P, licence");
        verifier (! p.tables.empty(), "style " + p.id + " : au moins une table");
        for (const auto& id : p.tables)
        {
            const auto* t = base.table (id);
            const auto* nt = base.trouver (id);
            verifier (t != nullptr && nt != nullptr && nt->test == "tables" && ! nt->source.licence.empty(),
                      "table " + id + " : notice rangee avec les regles, test et licence");
            if (t == nullptr)
                continue;
            verifier (! t->corpus.archives.empty() && std::all_of (t->corpus.archives.begin(), t->corpus.archives.end(),
                                                                   [] (const Archive& a) { return empreinte (a.sha256) && ! a.url.empty(); }),
                      "table " + id + " : chaque fichier compte a son adresse et son empreinte sha256");
            verifier (t->comptage ("triades") != nullptr && t->comptage ("accords") != nullptr && t->corpus.analyses > 0,
                      "table " + id + " : vocabulaires triades et accords, analyses comptees");
        }
    }
    verifier (styles == 12, "douze styles pesables : pop rock, six styles de ChoCo et cinq de Chordonomicon (" + std::to_string (styles) + ")");
    const auto* pr = base.profil ("rock-pop-folk");
    verifier (pr != nullptr && pr->style == "Pop rock" && pr->tables.size() == 2, "pop rock : le style des deux tables d'avant");
}

// Regle style-ponderation : pop rock pese seul redonne exactement le modele d'avant ; un poids nul ne change rien.
void ponderation (const Base& base)
{
    const std::vector<std::vector<std::pair<std::string, double>>> seuls {
        { { "rock-pop-folk", 1.0 } },
        { { "rock-pop-folk", 0.3 } },
        { { "style-jazz", 0.0 }, { "rock-pop-folk", 1.0 }, { "style-classique", 0.0 } },
    };
    for (const auto& [mode, sons, n] : { std::tuple { "ionien", 3, 4 }, std::tuple { "eolien", 4, 4 }, std::tuple { "dorien", 3, 6 } })
    {
        auto d = demande (mode, std::vector<std::string> (static_cast<size_t> (n), "?"), sons);
        const auto avant = progression (base, d);
        const auto catAvant = catalogue (base, d, 50);
        for (const auto& styles : seuls)
        {
            auto e = d;
            e.styles = styles;
            e.profil.clear();
            const auto apres = progression (base, e);
            verifier (memeProgression (avant, apres), std::string ("pop rock pese seul : la meme progression (") + mode + ")");
            verifier (memeCatalogue (catAvant, catalogue (base, e, 50)), std::string ("pop rock pese seul : le meme catalogue (") + mode + ")");
        }
    }

    // Le melange : la moyenne pesee des distributions, somme 1.
    const auto* s = base.systeme ("12-tet");
    const auto* rock = base.table ("table-choco-latin");
    const auto* jazz = base.table ("table-choco-jazz");
    if (s != nullptr && rock != nullptr && jazz != nullptr)
    {
        const std::vector<const Comptage*> a { rock->comptage ("accords") }, b { jazz->comptage ("accords") };
        const auto ma = Modele::depuis (*s, a), mb = Modele::depuis (*s, b);
        const auto m = Modele::melange (*s, { { a, 1.0 }, { b, 3.0 } });
        verifier (ma.taille() == m.taille() && mb.taille() == m.taille(), "melange : meme alphabet que ses parts (memes qualites)");
        bool juste = true;
        double somme = 0.0;
        for (const std::vector<int> contexte : { std::vector<int> {}, std::vector<int> { 0 }, std::vector<int> { 7 * 0 + 2, 0 } })
        {
            std::vector<double> p, pa, pb;
            m.distribution (contexte, p);
            ma.distribution (contexte, pa);
            mb.distribution (contexte, pb);
            somme = 0.0;
            for (size_t i = 0; i < p.size(); ++i)
            {
                juste = juste && std::abs (p[i] - (0.25 * pa[i] + 0.75 * pb[i])) < 1e-12;
                somme += p[i];
            }
            juste = juste && std::abs (somme - 1.0) < 1e-9;
        }
        verifier (juste, "melange 1 pour 3 : p = 0,25 p_latin + 0,75 p_jazz, et la somme vaut 1");
        std::string erreur;
        Modele::melange (*s, { { a, -1.0 } }, &erreur);
        verifier (! erreur.empty(), "melange : poids negatif refuse");
        erreur.clear();
        Modele::melange (*s, { { a, 0.0 }, { b, 0.0 } }, &erreur);
        verifier (! erreur.empty(), "melange : tous les poids nuls refuses");
    }

    // Demandes refusees : style inconnu, profil qui n'est pas un style, poids negatif, tous nuls ; le champ est nomme.
    for (const auto& [styles, champ] : { std::pair { std::vector<std::pair<std::string, double>> { { "absent", 1.0 } }, "styles[0]" },
                                        std::pair { std::vector<std::pair<std::string, double>> { { "style-jazz", 1.0 }, { "perso", 1.0 } }, "styles[1]" },
                                        std::pair { std::vector<std::pair<std::string, double>> { { "style-jazz", -0.5 } }, "styles[0]" },
                                        std::pair { std::vector<std::pair<std::string, double>> { { "style-jazz", 0.0 } }, "styles" } })
    {
        auto d = demande ("ionien", { "?", "?", "?", "?" });
        d.styles = styles;
        const auto r = progression (base, d);
        verifier (! r && r.erreur.find (std::string ("\"") + champ + "\"") != std::string::npos, "ponderation refusee, champ nomme : " + r.erreur);
    }

    // Le jazz pese seul change le classement : ii7 V7 vient en tete d'un cycle en quatre sons.
    auto d = demande ("ionien", { "?", "?", "?", "?" }, 4);
    d.styles = { { "style-jazz", 1.0 } };
    d.profil.clear();
    const auto cat = catalogue (base, d, 20);
    bool deuxCinq = false;
    for (const auto& e : cat.progressions)
        for (size_t i = 0; i + 1 < e.cases.size(); ++i)
            deuxCinq = deuxCinq || (e.cases[i] == "ii7" && e.cases[i + 1] == "V7");
    verifier (cat && deuxCinq, "jazz pese seul : ii7 V7 dans les 20 premieres progressions");
}

// Regle style-score : les scores d'une progression, leur moyenne vaut 1, et chaque style reconnait la sienne.
void scores (const Base& base)
{
    const auto d = demande ("ionien", { "?", "?", "?", "?" });
    const auto lire = [&] (std::vector<std::string> cases) {
        auto e = d;
        e.cases = std::move (cases);
        const auto p = progression (base, e);
        std::vector<Accord> accords;
        for (const auto& pas : p.pas)
            accords.push_back (pas.accord);
        return accords;
    };
    const std::vector<std::vector<Accord>> progressions { lire ({ "I", "vi", "IV", "V" }), lire ({ "ii", "V", "I", "vi" }) };
    const auto sc = scoresStyle (base, d, progressions);
    verifier (sc && sc.profils.size() == 12 && sc.noms.size() == 12 && sc.scores.size() == 2, "scores : deux progressions, douze styles");
    if (! sc || sc.scores.size() != 2 || sc.profils.size() != 12)
        return;
    const auto plusHaut = [&] (size_t k) {
        return sc.profils[static_cast<size_t> (std::max_element (sc.scores[k].begin(), sc.scores[k].end()) - sc.scores[k].begin())];
    };
    for (const auto& v : sc.scores)
    {
        double somme = 0.0;
        for (double x : v)
            somme += x;
        verifier (std::abs (somme / 12.0 - 1.0) < 1e-9, "scores : leur moyenne vaut 1");
    }
    // Depuis K2, des styles de Chordonomicon proches du pop rock (reggae, punk, electro) peuvent passer devant : la
    // comparaison se fait avec les styles de ChoCo (rangs 1 a 6 des profils pesables, dans l'ordre de la base).
    {
        std::string detail;
        bool devant = sc.scores[0][0] > 1.0;
        for (size_t k = 0; k < sc.profils.size(); ++k)
        {
            detail += sc.profils[k] + " " + std::to_string (sc.scores[0][k]) + " ; ";
            if (sc.profils[k].rfind ("style-", 0) == 0 && base.profil (sc.profils[k]) != nullptr
                && base.profil (sc.profils[k])->tables.size() == 1 && base.profil (sc.profils[k])->tables[0].rfind ("table-choco-", 0) == 0)
                devant = devant && sc.scores[0][0] > sc.scores[0][k];
        }
        verifier (devant, "I vi IV V : pop rock au-dessus de 1 et de chaque style de ChoCo (" + detail + ")");
    }
    verifier (plusHaut (1) == "style-jazz", "ii V I vi : le plus haut score est jazz (" + plusHaut (1) + ")");
    const auto encore = scoresStyle (base, d, progressions);
    verifier (encore.scores == sc.scores, "scores : meme demande, memes scores");

    // La ponderation et le profil de la demande ne changent pas les scores.
    auto e = d;
    e.styles = { { "style-jazz", 1.0 } };
    verifier (scoresStyle (base, e, progressions).scores == sc.scores, "scores : independants de la ponderation de la demande");

    // Une case imposee ne compte pas pour elle-meme : I5 fixe en tete ne fait pas sortir un seul style (les transitions
    // qui partent de lui comptent toujours).
    {
        auto f = d;
        f.cases = { "I5", "?", "?", "?" };
        const auto avec = lire ({ "I5", "V", "vi", "IV" });
        const auto i5 = scoresStyle (base, f, { avec });
        double plusHaut = 0.0;
        for (double x : i5.scores.front())
            plusHaut = std::max (plusHaut, x);
        verifier (i5 && plusHaut < 12.0 - 1e-6, "scores : un accord impose (I5) ne fait pas sortir un style a 12 (toute la masse)");
    }

    // Un nombre d'accords qui ne fait pas la demande : refuse.
    verifier (! scoresStyle (base, d, { { progressions[0][0] } }), "scores : progression d'une autre longueur refusee");

    // Regle style-filtre : rien n'est retire, seules les lignes au-dessus du seuil restent.
    const auto jazz = filtrerStyle (sc, 1);
    verifier (jazz == std::vector<int> { 1 }, "filtre jazz : seulement ii V I vi");
    verifier (filtrerStyle (sc, -1).size() == 2 && filtrerStyle (sc, 99).size() == 2, "sans filtre : toutes");

    // Le catalogue entier se note vite : 500 progressions, quatre sons.
    auto q = demande ("ionien", { "?", "?", "?", "?" }, 4);
    const auto cat = catalogue (base, q);
    std::vector<std::vector<Accord>> toutes;
    for (const auto& x : cat.progressions)
        toutes.push_back (x.accords);
    const auto tout = scoresStyle (base, q, toutes);
    verifier (tout && tout.scores.size() == cat.progressions.size(), "scores du catalogue entier");
}

void recetteAvecStyles (const Base& base)
{
    const std::string debut = R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 3, )";
    const std::string fin = R"("sections": [ { "nom": "A", "mesures": 4, "progression": "auto", "accords": 4 } ] })";
    const auto bonne = lireRecette (base, debut + R"("styles": { "rock-pop-folk": 0.5, "style-jazz": 1 }, )" + fin);
    verifier (bonne && bonne.valeur->styles.size() == 2 && bonne.valeur->styles[1].first == "style-jazz", "recette : styles lus");
    if (bonne)
    {
        const auto d = demandeDe (*bonne.valeur, 0);
        verifier (d.styles == bonne.valeur->styles, "recette : la demande porte les styles");
        const auto c = composer (base, *bonne.valeur);
        const auto r = rapport (base, c);
        verifier (c && r.find ("Styles peses : rock-pop-folk 0.50 style-jazz 1.00") != std::string::npos
                      && r.find ("  styles : Pop rock ") != std::string::npos,
                  "rapport : les poids et les scores de style de chaque section");
    }
    for (const auto& [styles, champ] : { std::pair { R"("styles": { "absent": 1 }, )", "styles.absent" },
                                        std::pair { R"("styles": { "style-jazz": 2 }, )", "styles.style-jazz" },
                                        std::pair { R"("styles": { "style-jazz": 0 }, )", "styles" },
                                        std::pair { R"("styles": [], )", "styles" },
                                        std::pair { R"("styles": { "perso": 1 }, )", "styles.perso" } })
    {
        const auto lu = lireRecette (base, debut + styles + fin);
        verifier (! lu && lu.erreur.find (std::string ("\"") + champ + "\"") != std::string::npos, "recette refusee : " + lu.erreur);
    }
}
}

void essaisStyles (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);
    verifier (base.valide(), "styles : la base se charge");
    if (! base.valide())
        return;
    tablesParStyle (base);
    ponderation (base);
    scores (base);
    recetteAvecStyles (base);
}
