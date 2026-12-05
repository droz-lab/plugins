// Tests du modele de style, des fonctions, des profils et du generateur de progressions.
#include "essais.h"

#include "compost/calcul.h"
#include "compost/modele.h"
#include "compost/progression.h"

#include <cmath>
#include <iostream>
#include <set>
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

std::string ecrite (const Progression& p)
{
    std::string t;
    for (const auto& pas : p.pas)
        t += (t.empty() ? "" : " ") + pas.chiffrage;
    return p ? t : "ERREUR " + p.erreur;
}

int symbole (const Systeme& s, const Modele& m, const char* reference)
{
    const auto a = lireAccordReference (s, reference);
    return a ? m.symbole (s, *a.valeur) : -2;
}

double somme (const std::vector<double>& p)
{
    double t = 0.0;
    for (double v : p)
        t += v;
    return t;
}

// La petite table d'essai : deux analyses, "I IV V7 I" puis "I V7".
void petitModele (const Base& essai)
{
    const auto* s = essai.systeme ("12-tet");
    const auto* t = essai.table ("exemple-table");
    verifier (s != nullptr && t != nullptr && t->comptage ("accords") != nullptr, "base d'essai : systeme et table");
    if (s == nullptr || t == nullptr || t->comptage ("accords") == nullptr)
        return;
    std::string erreur;
    const auto m = Modele::depuis (*s, { t->comptage ("accords") }, &erreur);
    verifier (erreur.empty() && m.taille() == 180 && m.ordre() == 2 && ! m.vide(), "alphabet : 12 fondamentales x 15 qualites de trois ou quatre sons ; contexte de 2 accords");
    const int un = symbole (*s, m, "I"), quatre = symbole (*s, m, "IV"), cinq7 = symbole (*s, m, "V7"), deux = symbole (*s, m, "ii");
    verifier (un >= 0 && quatre >= 0 && cinq7 >= 0 && deux >= 0 && std::set<int> ({ un, quatre, cinq7, deux }).size() == 4, "symboles distincts");
    verifier (m.compte (std::vector<int> { un }) == 3 && m.compte (std::vector<int> { un, quatre }) == 1
                  && m.compte (std::vector<int> { quatre, un }) == 0 && m.compte (std::vector<int> {}) == 0, "comptes repris de la table");

    // Sans contexte : (compte + 3 / 180) / (6 + 3). Apres I : (compte + 2 p0) / (2 + 2).
    std::vector<double> p;
    verifier (m.distribution (std::vector<int> {}, p) == 0 && std::abs (somme (p) - 1.0) < 1e-12, "ordre zero : somme 1");
    const double p0Quatre = (1.0 + 3.0 / 180.0) / 9.0, p0Deux = (3.0 / 180.0) / 9.0;
    verifier (std::abs (p[static_cast<size_t> (quatre)] - p0Quatre) < 1e-15 && std::abs (p[static_cast<size_t> (deux)] - p0Deux) < 1e-15,
              "ordre zero : valeurs calculees a la main");
    verifier (m.distribution (std::vector<int> { un }, p) == 1 && std::abs (somme (p) - 1.0) < 1e-12
                  && std::abs (p[static_cast<size_t> (quatre)] - (1.0 + 2.0 * p0Quatre) / 4.0) < 1e-15
                  && std::abs (p[static_cast<size_t> (deux)] - 2.0 * p0Deux / 4.0) < 1e-15,
              "apres I : valeurs calculees a la main, somme 1");
    // Apres "ii" (jamais vu) : rien de plus que l'ordre zero. Apres "IV V7" : un seul prolongement, I.
    std::vector<double> q;
    m.distribution (std::vector<int> {}, q);
    verifier (m.distribution (std::vector<int> { deux }, p) == 0 && p == q, "contexte jamais vu : repli sur l'ordre zero");
    verifier (m.distribution (std::vector<int> { quatre, cinq7 }, p) == 2 && p[static_cast<size_t> (un)] > 0.5
                  && std::abs (somme (p) - 1.0) < 1e-12, "apres IV V7 : I domine");
    verifier (m.distribution (std::vector<int> { deux, un, quatre, cinq7 }, q) == 2 && p == q, "seuls les deux derniers accords servent");

    // Le symbole ne depend ni du renversement, ni de l'orthographe ; V/V est II.
    verifier (symbole (*s, m, "I6") == un && symbole (*s, m, "V/V") == symbole (*s, m, "II") && symbole (*s, m, "#I") == symbole (*s, m, "bII"),
              "symbole : renversement et orthographe ignores, accord applique ramene a sa fondamentale");

    const auto vide = Modele::depuis (*s, {});
    verifier (vide.vide() && vide.taille() == 192 && vide.distribution (std::vector<int> { 3 }, p) == -1 && p[0] == 1.0 / 192.0,
              "modele sans table : tout a egalite");
    Modele::depuis (*s, { t->comptage ("fondamentales") }, &erreur);
    verifier (! erreur.empty(), "un comptage de degres est refuse");
}

void vraiModele (const Base& base)
{
    const auto* s = base.systeme ("12-tet");
    const auto* rock = base.table ("table-rock-corpus");
    const auto* billboard = base.table ("table-billboard");
    if (s == nullptr || rock == nullptr || billboard == nullptr)
        return;
    const auto m = Modele::depuis (*s, { rock->comptage ("triades"), billboard->comptage ("triades") });
    verifier (m.taille() == 84 && m.ordre() == 2, "triades : 12 fondamentales x 7 qualites de deux ou trois sons");
    const int un = symbole (*s, m, "I"), quatre = symbole (*s, m, "IV"), cinq = symbole (*s, m, "V");
    verifier (m.compte (std::vector<int> { cinq, un }) == 2685 + 5775 && m.compte (std::vector<int> { quatre, un }) == 4338 + 6780,
              "les comptes des deux corpus s'additionnent : V-I 8460, IV-I 11118");
    verifier (symbole (*s, m, "V7") == cinq && symbole (*s, m, "iiø7") == symbole (*s, m, "ii°"),
              "vocabulaire de triades : V7 compte comme V, iiø7 comme ii°");
    std::vector<double> p;
    bool sommes = true;
    for (int a = 0; a < m.taille(); a += 5)
        for (int b = 0; b < m.taille(); b += 7)
        {
            m.distribution (std::vector<int> { a, b }, p);
            sommes = sommes && std::abs (somme (p) - 1.0) < 1e-12;
            for (double v : p)
                sommes = sommes && v > 0.0;
        }
    verifier (sommes, "toute distribution fait 1 et ne laisse aucun accord a zero");
    m.distribution (std::vector<int> { quatre, cinq }, p);
    verifier (p[static_cast<size_t> (un)] > 0.5, "apres IV V, I est plus probable que tout le reste reuni");
}

void fonctions (const Base& base)
{
    const auto* s = base.systeme ("12-tet");
    const auto* f = base.fonction ("fonction-quinn");
    const auto* majeur = base.mode ("ionien");
    const auto* mineur = base.mode ("eolien");
    verifier (f != nullptr && f->etiquettes.size() == 3 && f->exceptions.size() == 1, "fonction-quinn : trois etiquettes, une exception");
    if (s == nullptr || f == nullptr || majeur == nullptr || mineur == nullptr)
        return;
    const auto de = [&] (const Mode& mode, const char* chiffrage) {
        const auto a = lireAccord (*s, mode.degres, chiffrage);
        std::string t;
        if (a)
            for (const auto& e : etiquettesDe (*f, degresAccord (*s, *a.valeur)))
                t += (t.empty() ? "" : "/") + e;
        return t;
    };
    // Ce que la source ecrit : I, III, VI toniques ; II, IV sous-dominantes ; V, VII dominantes ;
    // 6-1-3 = Tx ; III7 n'entre entierement dans aucune fonction.
    verifier (de (*majeur, "I") == "T" && de (*majeur, "iii") == "T" && de (*majeur, "vi") == "Tx", "I et iii : T ; vi : Tx");
    verifier (de (*majeur, "ii") == "S" && de (*majeur, "IV") == "S", "ii et IV : S (ii entre aussi dans D, S a deux declencheurs)");
    verifier (de (*majeur, "V") == "D" && de (*majeur, "vii°") == "D" && de (*majeur, "V7") == "D", "V, vii° et V7 : D");
    verifier (de (*majeur, "iii7").empty(), "iii7 : aucune fonction ne l'admet en entier");
    verifier (de (*majeur, "ii7") == "S" && de (*majeur, "I6") == "T", "ii7 : S ; le renversement ne change rien");
    verifier (de (*mineur, "i") == "T" && de (*mineur, "VII") == "D" && de (*mineur, "VI") == "Tx" && de (*mineur, "iv") == "S",
              "les alterations ne comptent pas : en mineur i T, VII D, VI Tx, iv S");
    verifier (etiquettesDe (*f, {}).empty(), "aucun son : aucune etiquette");
}

void profils (const Base& base, const std::filesystem::path& exemples)
{
    verifier (base.profils.size() == 16 && base.profil ("rock-pop-folk") != nullptr && base.profil ("perso") != nullptr
                  && base.profil ("style-jazz") != nullptr && base.profil ("style-metal") != nullptr && base.profil ("absent") == nullptr,
              "seize profils : quatre familles, perso, six styles mesures dans ChoCo et cinq dans Chordonomicon");
    if (const auto* p = base.profil ("rock-pop-folk"))
        verifier (p->tables.size() == 2 && p->fonction.empty() && base.trouver (p->id)->niveau == Niveau::prouve,
                  "rock-pop-folk : deux tables, pas d'etiquettes, niveau P");
    if (const auto* p = base.profil ("classique-savante"))
        verifier (p->tables.empty() && p->fonction == "fonction-quinn", "classique-savante : fonction-quinn, pas encore de table");

    const auto fautive = chargerBase (exemples / "invalide-profils");
    const char* attendus[][2] = {
        { "fonctions[1].systeme", "31-tet" },      { "fonctions[2].etiquettes", "manquant" },
        { "fonctions[3].etiquettes[0].degres", "sans alteration" }, { "fonctions[4].etiquettes[0].declencheurs", "n'est pas dans" },
        { "fonctions[5].etiquettes[1].id", "existe deja" },         { "fonctions[6].etiquettes[0].degres", "deux fois" },
        { "fonctions[7].etiquettes[0].poids", "champ inconnu" },    { "fonctions[8].exceptions[0].degres", "sans alteration" },
        { "profils[0].systeme", "31-tet" },        { "profils[1].tables", "table-absente" },
        { "profils[2].fonction", "fonction-absente" }, { "profils[3].tables", "manquant" },
        { "profils[4].ordre", "champ inconnu" },   { "profils[5].style", "au moins une table" },
    };
    for (const auto& a : attendus)
        verifier (contient (fautive, a[0], a[1]), std::string ("fichier fautif refuse : ") + a[0] + " (" + a[1] + ")");
    verifier (fautive.erreurs.size() == std::size (attendus) && fautive.fonctions.empty() && fautive.profils.empty(),
              "une erreur par faute, pas une de plus (" + std::to_string (fautive.erreurs.size()) + "), et rien n'est charge");
    if (fautive.erreurs.size() != std::size (attendus))
        for (const auto& e : fautive.erreurs)
            std::cout << "  " << e << "\n";
}

Demande demande (const char* mode, std::vector<std::string> cases, double surprise, std::uint64_t graine)
{
    Demande d;
    d.profil = "rock-pop-folk";
    d.mode = mode;
    d.cases = std::move (cases);
    d.surprise = surprise;
    d.graine = graine;
    return d;
}

void refus (const Base& base)
{
    const auto bonne = demande ("eolien", { "?", "?" }, 0.5, 1);
    const auto essai = [&] (const char* quoi, const char* champ, auto changer) {
        auto d = bonne;
        changer (d);
        const auto r = progression (base, d);
        verifier (! r && r.pas.empty() && r.erreur.find (std::string ("\"") + champ + "\"") != std::string::npos,
                  std::string ("demande refusee, champ nomme : ") + quoi + " (" + r.erreur + ")");
    };
    essai ("profil inconnu", "profil", [] (Demande& d) { d.profil = "disco"; });
    essai ("mode inconnu", "mode", [] (Demande& d) { d.mode = "hypermixolydien"; });
    essai ("cinq sons", "sons", [] (Demande& d) { d.sons = 5; });
    essai ("surprise hors bornes", "surprise", [] (Demande& d) { d.surprise = 1.5; });
    essai ("surprise non finie", "surprise", [] (Demande& d) { d.surprise = std::nan (""); });
    essai ("aucune case", "cases", [] (Demande& d) { d.cases.clear(); });
    essai ("accord illisible", "cases[1]", [] (Demande& d) { d.cases = { "i", "H7" }; });
    essai ("emprunt illisible", "emprunts[0]", [] (Demande& d) { d.emprunts = { "xyz" }; });
    essai ("boucle de trois accords dans un mode qui n'en construit que deux", "cases", [] (Demande& d) {
        d.mode = "pentatonique-majeure";
        d.cases = { "?", "?", "?" };
    });
    verifier (static_cast<bool> (progression (base, bonne)), "la demande de depart est acceptee");
}

void contraintes (const Base& base)
{
    const auto* s = base.systeme ("12-tet");
    const auto* mode = base.mode ("fx-mineur-plus");
    if (s == nullptr || mode == nullptr)
        return;
    const auto gamme = mode->gamme;
    bool dansLeMode = true, different = true, tonique = true, memes = true, graineCompte = false, imposees = true;
    std::set<std::string> vues;
    for (std::uint64_t graine = 1; graine <= 60; ++graine)
    {
        const auto d = demande ("fx-mineur-plus", { "?", "?", "?", "V", "?", "?", "?", "?" }, 0.25 + 0.25 * static_cast<double> (graine % 4), graine);
        const auto r = progression (base, d);
        if (! r)
        {
            dansLeMode = false;
            continue;
        }
        memes = memes && ecrite (progression (base, d)) == ecrite (r);
        vues.insert (ecrite (r));
        imposees = imposees && r.pas[3].chiffrage == "V" && r.pas[3].impose && ! r.pas[0].impose;
        tonique = tonique && s->classeRelative (r.pas[0].accord.fondamentale) == 0;
        for (size_t i = 0; i < r.pas.size(); ++i)
        {
            dansLeMode = dansLeMode && accordDansGamme (*s, gamme, r.pas[i].accord) && r.pas[i].information >= 0.0
                         && std::isfinite (r.pas[i].information) && r.pas[i].candidats >= 1;
            different = different && r.pas[i].accord != r.pas[(i + 1) % r.pas.size()].accord;
        }
    }
    graineCompte = vues.size() > 10;
    verifier (dansLeMode, "60 graines : chaque accord libre est un accord du mode, son contenu d'information est fini");
    verifier (different, "deux accords qui se suivent different, reprise de la boucle comprise");
    verifier (tonique, "la premiere case libre est posee sur le premier degre");
    verifier (imposees, "la case imposee est respectee");
    verifier (memes, "meme demande, meme graine : meme progression");
    verifier (graineCompte, "la graine change la progression (" + std::to_string (vues.size()) + " progressions sur 60)");

    // Surprise 0 : la plus probable, quelle que soit la graine, et aucune autre ne pese plus.
    const auto plusProbable = progression (base, demande ("eolien", { "?", "?", "?", "?" }, 0.0, 1));
    bool toujours = true, maximale = true;
    for (std::uint64_t graine = 2; graine <= 40; ++graine)
    {
        toujours = toujours && ecrite (progression (base, demande ("eolien", { "?", "?", "?", "?" }, 0.0, graine))) == ecrite (plusProbable);
        maximale = maximale && progression (base, demande ("eolien", { "?", "?", "?", "?" }, 1.0, graine)).information >= plusProbable.information - 1e-9;
    }
    verifier (toujours, "surprise 0 : toujours la meme progression");
    verifier (maximale, "surprise 0 : aucune progression tiree n'est plus probable");

    // Le contenu d'information moyen monte avec le reglage.
    double avant = plusProbable.information;
    bool monte = true;
    std::string moyennes;
    for (double surprise : { 0.25, 0.5, 0.75, 1.0 })
    {
        double total = 0.0;
        for (std::uint64_t graine = 1; graine <= 120; ++graine)
            total += progression (base, demande ("eolien", { "?", "?", "?", "?" }, surprise, graine)).information;
        const double moyenne = total / 120.0;
        monte = monte && moyenne >= avant;
        avant = moyenne;
        moyennes += " " + std::to_string (moyenne);
    }
    verifier (monte, "contenu d'information moyen croissant de 0 a 1 (" + std::to_string (plusProbable.information) + moyennes + ")");

    // Cases imposees : accord tenu, accord hors du mode, boucle ou non.
    auto d = demande ("eolien", { "i", "i", "iv", "V7", "i" }, 0.5, 1);
    auto r = progression (base, d);
    verifier (ecrite (r) == "i i iv V7 i" && r.pas[1].tenu && r.pas[1].information == 0.0 && r.pas[4].tenu && ! r.pas[0].tenu
                  && r.pas[3].information > r.pas[2].information,
              "tout impose : rien n'est tire ; un accord repete est tenu (0 bit), y compris par-dessus la reprise ; V7 hors du mode pese plus");
    d.boucle = false;
    r = progression (base, d);
    verifier (r && ! r.pas[4].tenu && r.pas[4].information > 0.0, "sans boucle, le i final est un nouvel accord");
    d = demande ("eolien", { "?", "?", "?", "?" }, 1.0, 5);
    d.emprunts = { "V" };
    bool emprunt = false;
    for (d.graine = 1; d.graine <= 40 && ! emprunt; ++d.graine)
        for (const auto& pas : progression (base, d).pas)
            emprunt = emprunt || pas.chiffrage == "V";
    verifier (emprunt, "un emprunt declare peut etre tire");
    d = demande ("eolien", { "?", "?", "?" }, 0.5, 9);
    d.departTonique = false;
    d.boucle = false;
    verifier (static_cast<bool> (progression (base, d)), "depart libre, sans boucle");
    d = demande ("ionien", { "?" }, 0.0, 1);
    verifier (ecrite (progression (base, d)) == "I", "une seule case");

    // Profil sans table : tirage a egalite, dit dans le rapport, etiquettes de fonction presentes.
    d = demande ("ionien", { "?", "?", "?", "?" }, 0.5, 3);
    d.profil = "classique-savante";
    r = progression (base, d);
    verifier (r && r.pas[1].uniforme && r.pas[1].ordre == -1 && ! r.remarques.empty() && r.remarques.back().find ("pas encore de table") != std::string::npos
                  && ! r.pas[0].fonctions.empty() && r.pas[0].fonctions[0] == "T" && std::abs (r.pas[1].information - logarithme2 (6.0)) < 1e-12,
              "profil sans table : egalite entre les six autres accords (log2 6 bits), remarque, etiquettes");
    verifier (progression (base, demande ("eolien", { "?", "?" }, 0.5, 1)).pas[0].fonctions.empty(), "rock-pop-folk : pas d'etiquettes de fonction");
}

// Toutes les boucles de trois accords en majeur, depart sur I : 6 x 5 = 30. Leur probabilite se lit
// dans le rapport d'une demande tout imposee, qui ne tire rien. Le generateur doit rendre la plus
// probable a Surprise 0, tirer chacune en proportion de P^b, et toutes a egalite a Surprise 1.
void enumeration (const Base& base)
{
    const char* accords[] = { "ii", "iii", "IV", "V", "vi", "vii°" };
    std::vector<std::string> boucles;
    std::vector<double> bits;
    for (const char* a : accords)
        for (const char* b : accords)
            if (std::string (a) != b)
            {
                const auto r = progression (base, demande ("ionien", { "I", a, b }, 0.5, 1));
                boucles.push_back (ecrite (r));
                bits.push_back (r.information);
            }
    size_t meilleure = 0;
    for (size_t i = 1; i < bits.size(); ++i)
        if (bits[i] < bits[meilleure])
            meilleure = i;
    verifier (boucles.size() == 30 && ecrite (progression (base, demande ("ionien", { "?", "?", "?" }, 0.0, 1))) == boucles[meilleure],
              "enumeration : Surprise 0 rend la plus probable des 30 boucles (" + boucles[meilleure] + ")");
    verifier (ecrite (progression (base, demande ("ionien", { "?", "?", "?" }, 1e-310, 1))) == boucles[meilleure],
              "un reglage Surprise minuscule se comporte comme 0");

    const int tirages = 2000;
    for (double surprise : { 0.5, 0.8, 1.0 })
    {
        const double b = (1.0 - surprise) / surprise;
        std::vector<double> attendu;
        double total = 0.0;
        for (double v : bits)
        {
            attendu.push_back (exponentielle (-b * v * ln2));
            total += attendu.back();
        }
        std::vector<int> vues (boucles.size(), 0);
        bool connues = true;
        for (std::uint64_t graine = 1; graine <= static_cast<std::uint64_t> (tirages); ++graine)
        {
            const auto tiree = ecrite (progression (base, demande ("ionien", { "?", "?", "?" }, surprise, graine)));
            bool trouvee = false;
            for (size_t i = 0; i < boucles.size() && ! trouvee; ++i)
                if (boucles[i] == tiree)
                {
                    ++vues[i];
                    trouvee = true;
                }
            connues = connues && trouvee;
        }
        // Ecart de chaque frequence a P^b / Z, en ecarts types : sous 4,5 partout (30 boucles, 3 reglages).
        double pire = 0.0;
        for (size_t i = 0; i < boucles.size(); ++i)
        {
            const double p = attendu[i] / total;
            const double ecartType = std::sqrt (p * (1.0 - p) / tirages);
            pire = std::max (pire, std::abs (static_cast<double> (vues[i]) / tirages - p) / ecartType);
        }
        verifier (connues && pire < 4.5, "enumeration : a Surprise " + std::to_string (surprise) + ", chaque boucle est tiree en proportion de P^b (pire ecart "
                                             + std::to_string (pire) + " ecarts types)");
    }
}

// Progressions gardees : elles ne changent que si les tables, le modele ou le hasard changent, et
// alors c'est voulu et ecrit. Les memes sur toutes les machines (calcul reproductible).
void gardees (const Base& base)
{
    struct Gardee
    {
        const char* mode;
        std::vector<std::string> cases;
        int sons;
        double surprise;
        std::uint64_t graine;
        const char* attendue;
        double information;
    };
    const Gardee gardees[] = {
        { "eolien", { "?", "?", "?", "?" }, 3, 0, 1, "i iv i iv", 2.8276802 },
        { "fx-mineur-plus", { "?", "?", "?", "?" }, 3, 0.75, 1, "i iv V iv", 8.0733685 },
        { "ionien", { "?", "?", "?", "?", "?", "?", "?", "?" }, 3, 0.6, 20261201, "I IV I V I vi IV V", 9.7280538 },
        { "fx-mineur-plus", { "?", "?", "?", "?", "?", "?", "?", "V7" }, 4, 0.5, 3, "i VI7 V7 i VI7 V7 i V7", 7.7634476 },
        { "phrygien", { "?", "?", "?", "?" }, 3, 1, 2, "i iv II v°", 21.4574454 },
        { "dorien", { "i", "?", "?", "IV" }, 4, 0.3, 7, "i IV i IV", 3.5737413 },
        { "union-pentatonique", { "?", "?", "?", "?" }, 3, 0.5, 4, "I IV I IV", 1.7248135 },
    };
    for (const auto& g : gardees)
    {
        auto d = demande (g.mode, g.cases, g.surprise, g.graine);
        d.sons = g.sons;
        const auto r = progression (base, d);
        verifier (ecrite (r) == g.attendue && std::abs (r.information - g.information) < 5e-7,
                  std::string ("progression gardee, ") + g.mode + ", surprise " + std::to_string (g.surprise) + " : " + ecrite (r)
                      + " (" + std::to_string (r.information) + " bits), attendu " + g.attendue);
    }
    verifier (logarithme (0.3) == -0x1.34378fcbda721p+0 && exponentielle (1.0) == 0x1.5bf0a8b14576ap+1 && logarithme2 (3.0) == 0x1.95c01a39fbd69p+0,
              "calcul reproductible : trois valeurs gardees au bit pres");
}
// Etape AD (regles progression-cadence et progression-repetition).
void cadencesEtReprises (const Base& base)
{
    // Valeurs par defaut de la demande : le generateur d'avant (aucune cadence, aucune reprise).
    {
        Demande d;
        d.profil = "rock-pop-folk";
        d.mode = "ionien";
        d.cases.assign (8, "?");
        d.graine = 7;
        Demande e = d;
        e.cadence = 0.0;
        e.repetition = 0.0;
        verifier (ecrite (progression (base, d)) == ecrite (progression (base, e)), "AD : demande sans cadence ni reprise = generateur d'avant");
    }
    // Reprises : jamais au debut d'une phrase, jamais sur une case imposee, deterministes, et au moins deux accords
    // nouveaux ; le meme accord reste interdit entre deux accords nouveaux voisins.
    {
        int reprises = 0;
        bool debutPhrase = false, imposee = false, voisins = false, determinisme = true, unSeul = false;
        for (std::uint64_t g = 1; g <= 200; ++g)
        {
            Demande d;
            d.profil = "rock-pop-folk";
            d.mode = "ionien";
            d.cases = { "?", "?", "?", "?", "?", "IV", "?", "?" };
            d.graine = g;
            d.cadence = 1.0;
            d.repetition = -1.0;
            const auto p = progression (base, d);
            if (! p)
                continue;
            determinisme = determinisme && ecrite (p) == ecrite (progression (base, d));
            std::set<std::string> accords;
            for (size_t i = 0; i < p.pas.size(); ++i)
            {
                accords.insert (p.pas[i].chiffrage);
                if (i == 0 || p.pas[i].chiffrage != p.pas[i - 1].chiffrage)
                    continue;
                ++reprises;
                debutPhrase = debutPhrase || i == 4;
                imposee = imposee || d.cases[i] != "?" || d.cases[i - 1] != "?";
                voisins = voisins || ! p.pas[i].tenu;
            }
            unSeul = unSeul || accords.size() < 2;
        }
        verifier (reprises > 50, "AD : le pop rock reprend des accords (" + std::to_string (reprises) + " reprises sur 200 tirages)");
        verifier (! debutPhrase, "AD : aucune reprise au debut d'une phrase");
        verifier (! imposee, "AD : aucune reprise sur ou depuis une case imposee");
        verifier (! voisins, "AD : une reprise est toujours marquee tenue");
        verifier (! unSeul, "AD : au moins deux accords");
        verifier (determinisme, "AD : reprises deterministes");
    }
    // Un style sans duree mesuree ne reprend rien.
    {
        bool reprise = false;
        for (std::uint64_t g = 1; g <= 50; ++g)
        {
            Demande d;
            d.profil = "style-jazz";
            d.mode = "ionien";
            d.cases.assign (4, "?");
            d.graine = g;
            d.cadence = 1.0;
            d.repetition = -1.0;
            const auto p = progression (base, d);
            for (size_t i = 1; i < p.pas.size(); ++i)
                reprise = reprise || p.pas[i].tenu;
        }
        verifier (! reprise, "AD : le jazz (sans duree dans son corpus) ne reprend aucun accord");
    }
    // Catalogue avec reprises : parts decroissantes, somme <= 1, aucune progression deux fois, la queue hors de la tete.
    {
        Demande d;
        d.profil = "rock-pop-folk";
        d.mode = "ionien";
        d.cases.assign (8, "?");
        d.cadence = 1.0;
        d.repetition = -1.0;
        const auto c = catalogue (base, d, 300);
        verifier (static_cast<bool> (c), "AD : catalogue avec reprises (" + c.erreur + ")");
        bool decroissant = true, avecReprise = false;
        std::set<std::vector<std::string>> vues;
        double somme = 0.0;
        for (size_t i = 0; i < c.progressions.size(); ++i)
        {
            somme += c.progressions[i].part;
            decroissant = decroissant && (i == 0 || c.progressions[i].part <= c.progressions[i - 1].part * (1.0 + 1e-12));
            vues.insert (c.progressions[i].cases);
            for (size_t k = 1; k < c.progressions[i].cases.size(); ++k)
                avecReprise = avecReprise || c.progressions[i].cases[k] == c.progressions[i].cases[k - 1];
        }
        verifier (decroissant && somme <= 1.0 + 1e-9 && vues.size() == c.progressions.size(), "AD : catalogue melange ordonne, sans doublon");
        verifier (avecReprise, "AD : le catalogue du pop rock liste des reprises");
        d.graine = 3;
        const auto q = tirerQueue (base, d, c);
        verifier (q && (! q.queue || ! vues.count (q.progression.cases)), "AD : la queue tire hors de la tete");
    }
    // Cadence : sur 8 cases (deux phrases), la case 4 (fin de la premiere phrase) finit plus souvent sur V qu'avant.
    {
        int avant = 0, apres = 0;
        for (std::uint64_t g = 1; g <= 200; ++g)
            for (int etape = 0; etape < 2; ++etape)
            {
                Demande d;
                d.profil = "style-jazz";
                d.mode = "ionien";
                d.cases.assign (8, "?");
                d.graine = g;
                d.cadence = etape;
                const auto p = progression (base, d);
                if (p && p.pas[3].chiffrage.rfind ("V", 0) == 0 && p.pas[3].chiffrage.rfind ("VI", 0) != 0)
                    (etape == 0 ? avant : apres) += 1;
            }
        verifier (apres > avant + 20, "AD : demi-cadence a la fin de la premiere phrase (" + std::to_string (avant) + " -> " + std::to_string (apres) + " sur 200)");
        // Progression jouee une fois : elle finit sur la tonique.
        int tonique = 0;
        for (std::uint64_t g = 1; g <= 100; ++g)
        {
            Demande d;
            d.profil = "rock-pop-folk";
            d.mode = "ionien";
            d.cases.assign (4, "?");
            d.boucle = false;
            d.graine = g;
            d.cadence = 1.0;
            const auto p = progression (base, d);
            tonique += p && p.pas.back().chiffrage == "I" ? 1 : 0;
        }
        verifier (tonique >= 60, "AD : une progression jouee une fois finit sur I (" + std::to_string (tonique) + " sur 100)");
    }
    // Bornes de la demande.
    {
        Demande d;
        d.profil = "rock-pop-folk";
        d.mode = "ionien";
        d.cases.assign (4, "?");
        d.cadence = 3.0;
        verifier (progression (base, d).erreur.find ("cadence") != std::string::npos, "AD : cadence hors bornes refusee");
        d.cadence = 1.0;
        d.repetition = 0.95;
        verifier (progression (base, d).erreur.find ("repetition") != std::string::npos, "AD : repetition hors bornes refusee");
    }
}
}

void essaisProgression (const std::filesystem::path& exemples, const std::filesystem::path& savoir)
{
    petitModele (chargerBase (exemples / "tables"));
    const auto base = chargerBase (savoir);
    if (! base.valide())
        return; // deja signale par les tests de la base
    vraiModele (base);
    fonctions (base);
    profils (base, exemples);
    refus (base);
    contraintes (base);
    enumeration (base);
    gardees (base);
    cadencesEtReprises (base);
}
