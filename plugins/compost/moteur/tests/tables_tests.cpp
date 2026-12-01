// Tests des tables de comptage : lecture, refus des fichiers fautifs, tableaux publies retrouves.
#include "essais.h"

#include "compost/savoir.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace
{
using namespace compost;

bool contient (const Base& base, const std::string& a, const std::string& b)
{
    for (const auto& e : base.erreurs)
        if (e.find (a) != std::string::npos && e.find (b) != std::string::npos)
            return true;
    return false;
}

std::string contenu (const std::filesystem::path& chemin)
{
    std::ifstream flux (chemin, std::ios::binary);
    std::ostringstream tampon;
    tampon << flux.rdbuf();
    return tampon.str();
}

std::vector<int> rangs (const Comptage& c, std::initializer_list<const char*> ecrits)
{
    std::vector<int> r;
    for (const char* e : ecrits)
        r.push_back (c.rang (e));
    return r;
}

// Une petite table ecrite a la main : deux analyses, "I IV V7 I" puis "I V7".
void petiteTable (const Base& base)
{
    const auto* t = base.table ("exemple-table");
    verifier (t != nullptr, "la petite table est lue");
    if (t == nullptr)
        return;
    verifier (t->systeme == "12-tet" && t->fichier == "petite.json", "systeme et fichier d'origine gardes");
    verifier (t->corpus.analyses == 2 && t->corpus.morceaux == 2 && t->corpus.recupere == "2026-12-01"
                  && t->corpus.archives.size() == 1 && t->corpus.archives[0].sha256.size() == 64, "provenance lue");
    const auto* notice = base.trouver ("exemple-table");
    verifier (notice != nullptr && notice->test == "tables" && notice->niveau == Niveau::imaginaire, "la notice de la table est rangee avec les regles");

    const auto* a = t->comptage ("accords");
    const auto* f = t->comptage ("fondamentales");
    verifier (a != nullptr && f != nullptr && t->comptage ("triades") == nullptr, "comptages trouves par leur nom");
    if (a == nullptr || f == nullptr)
        return;

    verifier (a->enAccords && a->accords.size() == 3 && a->degres.empty(), "genre accords : un accord par symbole");
    verifier (! f->enAccords && f->degres.size() == 3 && f->accords.empty(), "genre degres : un degre par symbole");
    const auto* s = base.systeme ("12-tet");
    verifier (s != nullptr && ecrireAccordReference (*s, a->accords[2]) == "V7" && classesAccord (*s, a->accords[2]) == std::vector<int> ({ 7, 11, 2, 5 }),
              "V7 est lu comme l'accord sol si re fa");
    verifier (f->degres[1] == Degre { 3, 0 }, "le symbole 4 est le quatrieme degre");

    verifier (a->rang ("I") == 0 && a->rang ("V7") == 2 && a->rang ("ii") == -1, "rang d'un symbole, -1 s'il est absent");
    verifier (a->longueur() == 3 && f->longueur() == 2, "longueur des plus longues suites");
    verifier (a->total (1) == 6 && a->total (2) == 4 && a->total (3) == 2 && a->total (4) == 0 && a->total (0) == 0, "totaux par longueur");
    verifier (a->passages == 2 && a->hors.size() == 1 && a->hors[0].first == "sans degre 3" && a->hors[0].second == 1, "passages et accords ecartes");

    verifier (a->occurrences (rangs (*a, { "I" })) == 3 && a->occurrences (rangs (*a, { "V7", "I" })) == 1
                  && a->occurrences (rangs (*a, { "I", "IV", "V7" })) == 1, "occurrences d'une suite rencontree");
    verifier (a->occurrences (rangs (*a, { "IV", "I" })) == 0 && a->occurrences ({}) == 0
                  && a->occurrences ({ 0, 1, 2, 0 }) == 0 && a->occurrences ({ 7 }) == 0, "zero pour une suite jamais rencontree, vide, trop longue ou hors symboles");
    const auto* ligne = a->trouver (rangs (*a, { "I" }));
    verifier (ligne != nullptr && ligne->analyses == 2, "nombre d'analyses lu");

    const auto apresI = a->suivants (rangs (*a, { "I" }));
    verifier (apresI.size() == 2 && apresI[0].suite == std::vector<int> ({ 0, 1 }) && apresI[1].suite == std::vector<int> ({ 0, 2 }),
              "apres I : IV et V7, dans l'ordre des symboles");
    verifier (a->suivants ({}).size() == 3, "contexte vide : tous les symboles");
    verifier (a->suivants (rangs (*a, { "IV", "V7" })).size() == 1 && a->suivants (rangs (*a, { "IV", "I" })).empty()
                  && a->suivants ({ 0, 1, 2 }).empty() && a->suivants ({ 9 }).empty(), "suivants : rien pour un contexte jamais prolonge ou trop long");
    verifier (f->suivants ({ 0, 1 }).empty(), "une table sans suites de trois ne prolonge pas un contexte de deux");
}

// de Clercq et Temperley 2011, "A corpus analysis of rock harmony", Popular Music 30(1), tableaux 2, 3
// et 7. Les auteurs publient la moyenne de leurs deux analyses ; la table d'essai additionne les deux.
// Chaque nombre publie, double, doit donc tomber a une unite pres (l'arrondi de la moyenne).
// Ordre : I bII II bIII III IV #IV V bVI VI bVII VII.
constexpr int tableau2[12] = { 3058, 46, 336, 240, 174, 2104, 23, 1516, 372, 674, 748, 38 };
constexpr int tableau2Morceaux[12] = { 99, 5, 39, 18, 23, 90, 4, 88, 21, 39, 37, 7 };
constexpr int tableau3[12][12] = {
    {    0, 25, 132, 94, 44, 1052, 2, 710, 104, 302, 470, 16 },
    {   31,  0,   0,  0,  2,    0, 0,   0,   0,   0,   0, 12 },
    {  120,  1,   0,  2, 20,   58, 0,  97,   0,  24,  10,  0 },
    {   50,  6,   6,  0,  0,   64, 2,   2,  67,   0,  41,  0 },
    {   16,  0,  39,  0,  0,   46, 0,   6,   0,  60,   3,  4 },
    { 1162, 14,  30, 98, 45,    0, 4, 514,  57,  72,  90,  4 },
    {    7,  0,   0,  6,  0,   10, 0,   0,   0,   0,   0,  0 },
    {  788,  0,  36,  6, 17,  392, 4,   0,   6, 191,  48,  0 },
    {  208,  0,   1, 20,  0,   22, 6,  22,   0,  10,  78,  0 },
    {  144,  0,  87,  0, 32,  260, 0, 124,  21,   0,   3,  0 },
    {  386,  0,   0, 11,  2,  188, 2,  26, 114,   6,   0,  0 },
    {   18,  0,   0,  0, 12,    0, 4,   0,   0,   3,   0,  0 },
};
struct Triplet
{
    int a, b, c, publie;
};
// Tableau 7 : les triplets qui finissent sur la tonique sans y commencer, du plus frequent au moins frequent.
constexpr Triplet tableau7[] = {
    { 5, 7, 0, 352 }, { 7, 5, 0, 292 }, { 10, 5, 0, 146 }, { 9, 5, 0, 126 }, { 10, 8, 0, 103 },
    { 3, 8, 0, 66 },  { 2, 7, 0, 63 },  { 8, 10, 0, 60 },  { 7, 9, 0, 42 },  { 5, 10, 0, 39 },
};

bool aUnePres (std::int64_t somme, int publie)
{
    return somme >= 2 * static_cast<std::int64_t> (publie) - 1 && somme <= 2 * static_cast<std::int64_t> (publie) + 1;
}

void tableauxPublies (const Base& base)
{
    const auto* t = base.table ("table-declercq-temperley-2011");
    const auto* s = base.systeme ("12-tet");
    verifier (t != nullptr && s != nullptr, "la table des analyses de 2011 est lue");
    if (t == nullptr || s == nullptr)
        return;
    verifier (t->corpus.analyses == 198 && t->corpus.morceaux == 99, "2011 : 99 morceaux, deux analyses chacun");
    const auto* f = t->comptage ("fondamentales");
    verifier (f != nullptr && f->degres.size() == 12 && f->longueur() == 3, "2011 : douze fondamentales, suites jusqu'a trois");
    if (f == nullptr || f->degres.size() != 12 || f->longueur() != 3)
        return;

    // Rang du symbole de chaque classe (0 = I, 1 = bII...).
    std::vector<int> rang (12, -1);
    for (size_t i = 0; i < f->degres.size(); ++i)
        rang[static_cast<size_t> (s->classeRelative (f->degres[i]))] = static_cast<int> (i);
    for (int r : rang)
        if (r < 0)
            return verifier (false, "2011 : une fondamentale par classe");

    int ecarts = 0;
    for (size_t c = 0; c < 12; ++c)
    {
        const auto* ligne = f->trouver ({ rang[c] });
        if (ligne == nullptr || ! aUnePres (ligne->occurrences, tableau2[c]) || ! aUnePres (ligne->analyses, tableau2Morceaux[c]))
            ++ecarts;
    }
    verifier (ecarts == 0, "tableau 2 retrouve : occurrences et nombre de morceaux de chaque fondamentale (" + std::to_string (ecarts) + " ecart(s))");
    verifier (f->total (1) == 18653, "tableau 2 : 18653 accords pour les deux analyses, soit 9326,5 en moyenne");

    ecarts = 0;
    for (size_t a = 0; a < 12; ++a)
        for (size_t c = 0; c < 12; ++c)
            if (! aUnePres (f->occurrences ({ rang[a], rang[c] }), tableau3[a][c]))
                ++ecarts;
    verifier (ecarts == 0, "tableau 3 retrouve : les 144 transitions d'une fondamentale a l'autre (" + std::to_string (ecarts) + " ecart(s))");

    ecarts = 0;
    for (const auto& tr : tableau7)
        if (! aUnePres (f->occurrences ({ rang[static_cast<size_t> (tr.a)], rang[static_cast<size_t> (tr.b)], rang[static_cast<size_t> (tr.c)] }), tr.publie))
            ++ecarts;
    verifier (ecarts == 0, "tableau 7 retrouve : les dix triplets publies (" + std::to_string (ecarts) + " ecart(s))");

    // Et ce sont bien les dix plus frequents, dans l'ordre publie.
    std::vector<const Ligne*> versTonique;
    for (const auto& l : f->suites[2])
        if (l.suite[2] == rang[0] && l.suite[0] != rang[0])
            versTonique.push_back (&l);
    std::stable_sort (versTonique.begin(), versTonique.end(), [] (const Ligne* x, const Ligne* y) { return x->occurrences > y->occurrences; });
    bool ordre = versTonique.size() >= std::size (tableau7);
    for (size_t i = 0; ordre && i < std::size (tableau7); ++i)
        ordre = versTonique[i]->suite == std::vector<int> ({ rang[static_cast<size_t> (tableau7[i].a)], rang[static_cast<size_t> (tableau7[i].b)], rang[0] });
    verifier (ordre, "tableau 7 : memes dix triplets en tete, dans le meme ordre");
}

void tablesFautives (const std::filesystem::path& dossier)
{
    const auto base = chargerBase (dossier);
    verifier (! base.valide() && base.tables.empty() && base.regles.empty(), "les tables fautives sont refusees, rien n'est rendu");

    struct Attendu
    {
        const char* champ;
        const char* mot;
    };
    const Attendu attendus[] = {
        { "tables[0].systeme", "inconnu" },
        { "tables[1].corpus", "manquant" },
        { "tables[2].corpus.recupere", "date" },
        { "tables[3].corpus.archives[0].sha256", "hexadecimaux" },
        { "tables[4].corpus.morceaux", "plus de morceaux" },
        { "tables[5].comptages[0].genre", "degres ou accords" },
        { "tables[6].comptages[0].symboles[2]", "Xyz" },
        { "tables[7].comptages[0].symboles[1]", "etat fondamental" },
        { "tables[8].comptages[0].symboles[2]", "sans accord applique" },
        { "tables[9].comptages[0].symboles[2]", "meme chose" },
        { "tables[10].comptages[0].suites[1][0]", "nombres entiers" },
        { "tables[11].comptages[0].suites[1][3]", "numerotes depuis 0" },
        { "tables[12].comptages[0].suites[1][0]", "deux fois de suite" },
        { "tables[13].comptages[0].suites[0][1]", "analyses" },
        { "tables[14].comptages[0].suites[1][1]", "non triees" },
        { "tables[15].comptages[0].suites[0]", "une ligne par symbole" },
        { "tables[16].comptages[0].suites[2]", "n'est pas comptee" },
        { "tables[17].comptages[0].suites[1]", "prolongements" },
        { "tables[18].comptages[0].suites[1]", "moins d'analyses" },
        { "tables[19].comptages[0].passages", "vaut 3" },
        { "tables[20].comptages[0].suites[2]", "ne se tiennent pas" },
        { "tables[21].comptages[0].pasages", "champ inconnu" },
        { "tables[22].comptages[1].nom", "existe deja" },
        { "tables[23].comptages[0].hors", "une seule fois" },
        { "tables[24].comptages[0].suites", "attendu de 1 a" },
        { "tables[25].comptages[0].suites[0][0]", "occurrences" },
        { "tables[26].comptages[0].suites[0][0]", "nombres entiers" },
        { "tables[27].comptages[0].suites[0][0]", "analyses du corpus" },
        { "tables[28].comptages[0].hors", "paires" },
        { "tables[29].comptages[0].suites", "attendu de 1 a" },
        { "tables[30].comptages[0].symboles", "liste de textes" },
        { "tables[31].corpus.recupere", "date" },
        { "tables[32].comptages[0].suites[0][0]", "occurrences" },
    };
    for (const auto& a : attendus)
        verifier (contient (base, std::string ("fautes.json : champ \"") + a.champ + "\"", a.mot),
                  std::string ("faute signalee : ") + a.champ + " (" + a.mot + ")");
    verifier (contient (base, "absente.json", "introuvable"), "fichier de table absent signale");
    verifier (base.erreurs.size() == std::size (attendus) + 1,
              "une erreur par table fautive, pas une de plus (" + std::to_string (base.erreurs.size()) + ")");
    if (base.erreurs.size() != std::size (attendus) + 1)
        for (const auto& e : base.erreurs)
            std::cout << "  " << e << "\n";
}

struct Repere
{
    const char* table;
    const char* comptage;
    size_t symboles;
    std::int64_t passages, total1, total2, total3;
};

// Les vraies tables. Les nombres ci-dessous sont des reperes : ils changent seulement si le corpus,
// le vocabulaire du systeme ou une convention de comptage change, et alors c'est voulu et ecrit.
void tablesReelles (const Base& base)
{
    const Repere reperes[] = {
        { "table-rock-corpus", "fondamentales", 12, 667, 36570, 35903, 35273 },
        { "table-rock-corpus", "triades", 36, 1057, 36452, 35395, 34475 },
        { "table-rock-corpus", "accords", 74, 1057, 36811, 35754, 34828 },
        { "table-billboard", "fondamentales", 12, 1034, 80604, 79570, 78554 },
        { "table-billboard", "triades", 79, 1534, 81962, 80428, 79052 },
        { "table-billboard", "accords", 151, 1657, 83872, 82215, 80774 },
    };
    for (const auto& r : reperes)
    {
        const std::string nom = std::string (r.table) + ", " + r.comptage;
        const auto* t = base.table (r.table);
        const auto* c = t != nullptr ? t->comptage (r.comptage) : nullptr;
        verifier (c != nullptr, nom + " : comptage present");
        if (c == nullptr)
            continue;
        verifier (c->ecrits.size() == r.symboles && c->passages == r.passages && c->total (1) == r.total1
                      && c->total (2) == r.total2 && c->total (3) == r.total3,
                  nom + " : reperes (" + std::to_string (c->ecrits.size()) + " symboles, " + std::to_string (c->passages) + " passages, "
                      + std::to_string (c->total (1)) + ", " + std::to_string (c->total (2)) + ", " + std::to_string (c->total (3)) + ")");
    }

    const auto* rock = base.table ("table-rock-corpus");
    const auto* billboard = base.table ("table-billboard");
    verifier (rock != nullptr && rock->corpus.analyses == 400 && rock->corpus.morceaux == 200 && rock->corpus.version == "2.1",
              "Rock Corpus : 200 morceaux, deux analyses chacun, version 2.1");
    verifier (billboard != nullptr && billboard->corpus.analyses == 890 && billboard->corpus.version == "2.0",
              "Billboard : 890 annotations, version 2.0");
    for (const auto& t : base.tables)
    {
        const auto* notice = base.trouver (t.id);
        verifier (notice != nullptr && notice->niveau == Niveau::prouve && ! notice->source.licence.empty() && ! notice->source.url.empty(),
                  t.id + " : niveau P, licence et adresse de la source dans la notice");
    }
    if (rock != nullptr)
        if (const auto* f = rock->comptage ("fondamentales"))
            verifier (f->occurrences ({ f->rang ("4"), f->rang ("1") }) == 4711 && f->occurrences ({ f->rang ("5"), f->rang ("1") }) == 3642
                          && f->occurrences ({ f->rang ("b7"), f->rang ("4"), f->rang ("1") }) == 448,
                      "Rock Corpus : IV-I 4711 fois, V-I 3642 fois, bVII-IV-I 448 fois");
    if (billboard != nullptr)
        if (const auto* a = billboard->comptage ("accords"))
        {
            const auto* cadence = a->trouver ({ a->rang ("ii7"), a->rang ("V7"), a->rang ("I") });
            verifier (a->occurrences ({ a->rang ("V7"), a->rang ("I") }) == 1567 && cadence != nullptr
                          && cadence->occurrences == 204 && cadence->analyses == 50,
                      "Billboard : V7-I 1567 fois, ii7-V7-I 204 fois dans 50 annotations");
        }
    // Accords sans tierce (dans le vocabulaire depuis le 2026-12-01) : comptes, et lus comme des accords du systeme.
    const auto* s = base.systeme ("12-tet");
    if (rock != nullptr && billboard != nullptr && s != nullptr)
    {
        const auto* rt = rock->comptage ("triades");
        const auto* bt = billboard->comptage ("triades");
        const auto* ba = billboard->comptage ("accords");
        if (rt != nullptr && bt != nullptr && ba != nullptr)
        {
            const auto* sus = bt->trouver ({ bt->rang ("Vsus4") });
            const auto* sus7 = ba->trouver ({ ba->rang ("V7sus4") });
            const auto* cadence = ba->trouver ({ ba->rang ("IV"), ba->rang ("V7sus4"), ba->rang ("I") });
            verifier (rt->occurrences ({ rt->rang ("Vsus4") }) == 135 && sus != nullptr && sus->occurrences == 1583 && sus->analyses == 206
                          && bt->occurrences ({ bt->rang ("Vsus4"), bt->rang ("V") }) == 415 && bt->occurrences ({ bt->rang ("I5") }) == 735,
                      "accords sans tierce : Vsus4 135 fois dans le Rock Corpus, 1583 fois dans Billboard ; Vsus4-V 415 fois ; I5 735 fois");
            verifier (sus7 != nullptr && sus7->occurrences == 947 && sus7->analyses == 145 && cadence != nullptr
                          && cadence->occurrences == 156 && cadence->analyses == 26,
                      "Billboard : V7sus4 947 fois dans 145 annotations, IV-V7sus4-I 156 fois");
            const int r = ba->rang ("V7sus4");
            verifier (r >= 0 && classesAccord (*s, ba->accords[static_cast<size_t> (r)]) == std::vector<int> ({ 7, 0, 2, 5 })
                          && bt->rang ("V7sus4") < 0 && rt->rang ("I5") < 0,
                      "V7sus4 = sol do re fa ; pas de septieme dans les triades ; pas de quinte a vide notee dans le Rock Corpus");
        }
    }
    std::cout << "tables : " << base.tables.size() << " table(s) dans savoir/\n";
}
}

void essaisTables (const std::filesystem::path& exemples, const std::filesystem::path& savoir)
{
    const auto essai = chargerBase (exemples / "tables");
    for (const auto& e : essai.erreurs)
        std::cout << "  " << e << "\n";
    verifier (essai.valide() && essai.tables.size() == 2, "la base d'essai des tables se charge");
    petiteTable (essai);
    tableauxPublies (essai);
    tablesFautives (exemples / "invalide-tables");

    // Les bases d'essai lisent une copie du systeme de la vraie base : elle ne doit pas s'en ecarter.
    const auto vrai = contenu (savoir / "systemes" / "12-tet.json");
    verifier (! vrai.empty() && contenu (exemples / "tables" / "systemes" / "12-tet.json") == vrai
                  && contenu (exemples / "invalide-tables" / "systemes" / "12-tet.json") == vrai,
              "les copies d'essai du systeme 12-tet sont identiques a celui de savoir/ (sinon : python tables.py faire)");

    tablesReelles (chargerBase (savoir));
}
