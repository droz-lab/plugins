// Tests du catalogue des progressions (regles catalogue-k-meilleures, catalogue-queue et catalogue-rang).
#include "essais.h"

#include "compost/calcul.h"
#include "compost/progression.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
using namespace compost;

Demande demande (const char* mode, int cases, int sons = 3, bool boucle = true)
{
    Demande d;
    d.profil = "rock-pop-folk";
    d.mode = mode;
    d.sons = sons;
    d.cases.assign (static_cast<size_t> (cases), "?");
    d.boucle = boucle;
    return d;
}

std::string texte (const std::vector<std::string>& cases)
{
    std::string t;
    for (const auto& c : cases)
        t += (t.empty() ? "" : " ") + c;
    return t;
}

// Classee de la plus probable a la moins, parts positives, information = -log2 (part), toutes differentes.
bool bienForme (const Catalogue& cat)
{
    std::set<std::vector<std::string>> vues;
    double masse = 0.0;
    for (size_t i = 0; i < cat.progressions.size(); ++i)
    {
        const auto& e = cat.progressions[i];
        if (! (e.part > 0.0) || std::abs (e.information + logarithme2 (e.part)) > 1e-9)
            return false;
        if (i > 0 && cat.progressions[i - 1].part < e.part)
            return false;
        if (! vues.insert (e.cases).second)
            return false;
        masse += e.part;
    }
    return cat && ! cat.progressions.empty() && std::abs (masse - cat.masse) < 1e-12 && cat.masse <= 1.0 + 1e-9;
}

const char* const majeurs[] = { "I", "ii", "iii", "IV", "V", "vi", "vii°" };

// Reference : l'enumeration complete. Chaque progression entierement imposee pese 2^-information (le poids du
// generateur a Surprise 0,5) ; la liste du catalogue doit etre le tri de toutes, avec les memes parts.
void contreEnumeration (const Base& base, bool boucle)
{
    const std::string quoi = boucle ? "en boucle" : "jouee une fois";
    std::map<std::string, double> poids;
    double somme = 0.0;
    for (const char* a : majeurs)
        for (const char* b : majeurs)
            for (const char* c : majeurs)
            {
                const std::vector<std::string> cases { "I", a, b, c };
                if (cases[0] == cases[1] || cases[1] == cases[2] || cases[2] == cases[3] || (boucle && cases[3] == cases[0]))
                    continue;
                Demande d = demande ("ionien", 4, 3, boucle);
                d.cases = cases;
                const auto r = progression (base, d);
                verifier (static_cast<bool> (r), "catalogue : progression imposee " + texte (cases) + " " + r.erreur);
                const double w = std::exp2 (-r.information);
                poids[texte (cases)] = w;
                somme += w;
            }
    std::vector<double> triees;
    for (const auto& [t, w] : poids)
        triees.push_back (w / somme);
    std::sort (triees.begin(), triees.end(), std::greater<>());

    const auto cat = catalogue (base, demande ("ionien", 4, 3, boucle), 500);
    const size_t attendu = boucle ? 186 : 216;
    double pire = 0.0;
    bool memes = cat.progressions.size() == triees.size();
    for (size_t i = 0; memes && i < triees.size(); ++i)
    {
        const auto& e = cat.progressions[i];
        const auto trouve = poids.find (texte (e.cases));
        memes = trouve != poids.end();
        if (memes)
            pire = std::max ({ pire, std::abs (e.part - triees[i]), std::abs (e.part - trouve->second / somme) });
    }
    verifier (bienForme (cat) && poids.size() == attendu && cat.permises == static_cast<double> (attendu) && cat.complet()
                  && memes && pire < 1e-12 && std::abs (cat.masse - 1.0) < 1e-9,
              "catalogue : 4 cases en triades " + quoi + " = tri de l'enumeration complete (" + std::to_string (poids.size())
                  + " progressions, " + std::to_string (cat.progressions.size()) + " listees, ecart " + std::to_string (pire) + ") "
                  + cat.erreur);

    // Les K premieres sont le debut de la liste complete.
    const auto dix = catalogue (base, demande ("ionien", 4, 3, boucle), 10);
    bool debut = dix.progressions.size() == 10 && ! dix.complet();
    for (size_t i = 0; debut && i < 10; ++i)
        debut = dix.progressions[i].cases == cat.progressions[i].cases && dix.progressions[i].part == cat.progressions[i].part;
    verifier (debut && bienForme (dix) && dix.permises == static_cast<double> (attendu),
              "catalogue : K = 10 donne les dix premieres de la liste complete, " + quoi);
}

bool memeListe (const Catalogue& a, const Catalogue& b)
{
    if (a.progressions.size() != b.progressions.size() || a.masse != b.masse || a.permises != b.permises)
        return false;
    for (size_t i = 0; i < a.progressions.size(); ++i)
        if (a.progressions[i].cases != b.progressions[i].cases || a.progressions[i].part != b.progressions[i].part)
            return false;
    return true;
}

void longue (const Base& base)
{
    // 8 cases en quatre sons, K = 500 : le cas du cadrage. 14 accords en ionien, depart sur I ou I7 : 2 x 58 266 481
    // progressions permises (coloriages d'un cycle de 8, premiere case fixee).
    for (const char* mode : { "ionien", "fx-mineur-plus" })
    {
        const auto debut = std::chrono::steady_clock::now();
        const auto cat = catalogue (base, demande (mode, 8, 4), 500);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds> (std::chrono::steady_clock::now() - debut).count();
        std::cout << "  catalogue " << mode << ", 8 cases, quatre sons, K = 500 : " << ms << " ms, masse "
                  << cat.masse << ", " << cat.permises << " permises\n";
        verifier (bienForme (cat) && cat.progressions.size() == 500 && ! cat.complet() && cat.masse > 0.0 && cat.masse < 1.0
                      && ms < 2000,
                  std::string ("catalogue : 8 cases, quatre sons, ") + mode + ", K = 500 en " + std::to_string (ms) + " ms " + cat.erreur);
        // Valeurs relevees sur Linux le 2026-12-02 : la meme liste et le meme tirage partout (Windows a chaque PR).
        if (std::string (mode) == "fx-mineur-plus")
        {
            auto d1 = demande (mode, 8, 4);
            d1.graine = 1;
            const auto q = tirerQueue (base, d1, cat);
            const std::vector<std::string> dernier { "i7", "i", "i7", "i", "i7", "i", "v", "i" };
            const std::vector<std::string> tire { "i", "v7", "iv7", "VI", "III", "VII", "i", "VII" };
            verifier (cat.progressions.size() == 500 && cat.masse == 0x1.101b09a75a29fp-1
                          && cat.progressions[0].part == 0x1.3641fba4a644p-5 && cat.progressions[499].part == 0x1.7cb170df05b1dp-13
                          && cat.progressions[499].cases == dernier && q.progression.cases == tire && q.essais == 3
                          && q.progression.part == 0x1.17526fe03eafcp-17,
                      "catalogue : fx-mineur-plus, 8 cases, quatre sons : liste et tirage releves sur Linux redonnes a l'identique");
        }
        if (std::string (mode) == "ionien")
            verifier (cat.permises == 116532962.0, "catalogue : 8 cases en quatre sons, ionien : 116 532 962 permises, compte "
                                                       + std::to_string (cat.permises));

        // Meme demande, meme liste ; la graine et Surprise n'y changent rien.
        auto autre = demande (mode, 8, 4);
        autre.graine = 4242;
        autre.surprise = 0.9;
        verifier (memeListe (cat, catalogue (base, demande (mode, 8, 4), 500)) && memeListe (cat, catalogue (base, autre, 500)),
                  std::string ("catalogue : meme demande, meme liste (graine et Surprise sans effet), ") + mode);

        // La queue : hors de la liste, deterministe, une autre graine donne un autre tirage.
        std::set<std::vector<std::string>> tete;
        for (const auto& e : cat.progressions)
            tete.insert (e.cases);
        auto d1 = demande (mode, 8, 4), d2 = d1;
        d1.graine = 1;
        d2.graine = 2;
        const auto q1 = tirerQueue (base, d1, cat), q1bis = tirerQueue (base, d1, cat), q2 = tirerQueue (base, d2, cat);
        const double plusPetite = cat.progressions.back().part;
        verifier (q1 && q1.queue && q1.essais >= 1 && q1.essais <= essaisQueue && ! tete.count (q1.progression.cases)
                      && q1.progression.part <= plusPetite && q1.progression.cases.size() == 8
                      && q1bis.progression.cases == q1.progression.cases && q1bis.essais == q1.essais
                      && q2.queue && q2.progression.cases != q1.progression.cases,
                  std::string ("catalogue : tirage dans la queue hors de la liste, meme graine meme tirage, ") + mode + " "
                      + q1.erreur + q2.erreur);
    }
}

void queueVide (const Base& base)
{
    const auto d = demande ("ionien", 4);
    const auto cat = catalogue (base, d, 500);
    const auto q = tirerQueue (base, d, cat);
    verifier (q && ! q.queue && q.essais == 0 && q.progression.cases == cat.progressions.back().cases,
              "catalogue : queue vide (liste complete), la derniere de la liste");

    // La tete couvre presque tout : essais epuises, la derniere de la liste. Cycle de 3 en triades ionien : 30
    // progressions ; K = 29 laisse la moins probable, que le rejet trouve rarement mais pas jamais : seulement des
    // proprietes qui tiennent dans les deux cas.
    const auto d3 = demande ("ionien", 3);
    const auto c29 = catalogue (base, d3, 29);
    const auto q3 = tirerQueue (base, d3, c29);
    verifier (c29.permises == 30.0 && c29.progressions.size() == 29 && q3
                  && (q3.queue ? q3.essais <= essaisQueue : (q3.essais == essaisQueue && q3.progression.cases == c29.progressions.back().cases)),
              "catalogue : queue d'une seule progression, rejet borne a " + std::to_string (essaisQueue) + " essais");
}

// Pour chaque K, la liste est le debut de la liste complete, meme quand des progressions ont la meme probabilite (deux
// rotations d'une boucle) : l'egalite se tranche par l'ordre des accords, pas par l'arrondi.
void debuts (const Base& base)
{
    for (bool tonique : { true, false })
    {
        auto d = demande ("ionien", 4);
        d.departTonique = tonique;
        const auto tout = catalogue (base, d, 2000); // 186 progressions depart sur la tonique, 1302 depart libre
        bool ok = bienForme (tout) && tout.complet();
        int egalites = 0;
        for (size_t i = 1; i < tout.progressions.size(); ++i)
        {
            const auto& a = tout.progressions[i - 1];
            const auto& b = tout.progressions[i];
            egalites += a.part == b.part ? 1 : 0;
        }
        for (int k = 1; ok && k <= std::min (static_cast<int> (tout.progressions.size()), 250); ++k)
        {
            const auto cat = catalogue (base, d, k);
            ok = cat.progressions.size() == static_cast<size_t> (k);
            for (int i = 0; ok && i < k; ++i)
                ok = cat.progressions[static_cast<size_t> (i)].cases == tout.progressions[static_cast<size_t> (i)].cases
                     && cat.progressions[static_cast<size_t> (i)].part == tout.progressions[static_cast<size_t> (i)].part;
        }
        verifier (ok && egalites > 0, std::string ("catalogue : chaque K donne le debut de la liste complete, rotations a egalite exacte, depart ")
                                          + (tonique ? "sur la tonique" : "libre") + " (" + std::to_string (egalites) + " egalites)");
    }
    // Une seule progression permise : part 1, pas d'information negative.
    Demande une = demande ("ionien", 2);
    une.cases = { "I", "V" };
    const auto c1 = catalogue (base, une, 5);
    verifier (c1.progressions.size() == 1 && c1.progressions[0].part <= 1.0 && c1.progressions[0].information >= 0.0
                  && c1.masse <= 1.0 && std::abs (c1.masse - 1.0) < 1e-12,
              "catalogue : une seule progression permise, part 1 au plus");
    // Une demande trop longue pour K est refusee avant de remplir la memoire.
    auto longue = demande ("ionien", 128);
    const auto trop = catalogue (base, longue, catalogueMaximum);
    verifier (! trop && trop.erreur.find ("cases") != std::string::npos, "catalogue : 128 cases a K = 10 000 refuse (garde de memoire)");
    const auto assez = catalogue (base, longue, 500);
    verifier (bienForme (assez) && assez.progressions.size() == 500, "catalogue : 128 cases a K = 500 " + assez.erreur);
}

void contraintes (const Base& base)
{
    // Cases imposees : chaque progression les garde ; une case tenue (meme accord que la voisine) reste tenue.
    auto d = demande ("eolien", 6);
    d.cases = { "i", "?", "?", "VII", "VII", "?" };
    const auto cat = catalogue (base, d, 50);
    bool gardees = bienForme (cat);
    for (const auto& e : cat.progressions)
        gardees = gardees && e.cases.size() == 6 && e.cases[0] == "i" && e.cases[3] == "VII" && e.cases[4] == "VII"
                  && e.cases[1] != e.cases[0] && e.cases[2] != e.cases[1] && e.cases[2] != "VII" && e.cases[5] != "VII" && e.cases[5] != "i";
    verifier (gardees, "catalogue : cases imposees respectees, voisins differents en boucle " + cat.erreur);

    // Emprunts : ils entrent dans le catalogue.
    auto emprunts = demande ("ionien", 4);
    emprunts.emprunts = { "bVII", "iv" };
    const auto ce = catalogue (base, emprunts, 500);
    bool vu = false;
    for (const auto& e : ce.progressions)
        vu = vu || std::find (e.cases.begin(), e.cases.end(), "bVII") != e.cases.end();
    verifier (bienForme (ce) && vu && ce.permises == 456.0,
              "catalogue : emprunts dans la liste, 456 progressions de 4 cases sur 9 accords (" + std::to_string (ce.permises) + ") " + ce.erreur);

    // Refus.
    verifier (! catalogue (base, demande ("ionien", 4), 0) && ! catalogue (base, demande ("ionien", 4), catalogueMaximum + 1),
              "catalogue : K hors de 1 a 10 000 refuse");
    auto inconnu = demande ("ionien", 4);
    inconnu.mode = "nulle-part";
    const auto ci = catalogue (base, inconnu, 10);
    verifier (! ci && ci.erreur.find ("mode") != std::string::npos, "catalogue : mode inconnu, le champ est nomme");
    verifier (! tirerQueue (base, inconnu, ci), "catalogue : pas de tirage dans la queue d'une liste refusee");
}
}

// Le rang (regle catalogue-rang) : sans tirage, le segment qui contient x ; avec tirage, toujours dans la fenetre.
void rang (const Base& base)
{
    // Liste complete (4 cases en triades) : chaque x tombe dans son segment, 0 donne la plus commune, 1 la derniere.
    const auto d = demande ("eolien", 4);
    const auto cat = catalogue (base, d, 500);
    bool exacts = cat.complet();
    double cumul = 0.0;
    for (size_t i = 0; i < cat.progressions.size() && exacts; ++i)
    {
        const double milieu = cumul + cat.progressions[i].part / 2.0;
        cumul += cat.progressions[i].part;
        const auto c = choisirAuRang (base, d, cat, milieu, false);
        exacts = c && c.indice == static_cast<int> (i) && c.progression.cases == cat.progressions[i].cases && c.position == milieu;
    }
    const auto zero = choisirAuRang (base, d, cat, 0.0, false), un = choisirAuRang (base, d, cat, 1.0, false);
    verifier (exacts && zero.indice == 0 && un.indice == static_cast<int> (cat.progressions.size()) - 1,
              "catalogue-rang : sans tirage, la progression dont le segment contient la position");

    // Avec tirage : la position tiree reste dans la fenetre, et la progression rendue a un segment qui la touche.
    // Liste tronquee (8 cases en quatre sons, masse d'environ 50 %) : pres du bout Rare, la queue.
    auto longue = demande ("ionien", 8, 4);
    const auto tete = catalogue (base, longue, 500);
    std::vector<double> debuts;
    double c = 0.0;
    for (const auto& e : tete.progressions)
    {
        debuts.push_back (c);
        c += e.part;
    }
    int hors = 0, queues = 0, differentes = 0;
    for (const double x : { 0.0, 0.1, 0.3, 0.5, 0.97 })
    {
        std::set<std::vector<std::string>> vues;
        for (std::uint64_t g = 1; g <= 60; ++g)
        {
            longue.graine = g;
            const auto ch = choisirAuRang (base, longue, tete, x, true);
            const double bas = std::max (0.0, x - fenetreRang), haut = std::min (1.0, x + fenetreRang);
            bool dedans = ch && ch.position >= bas && ch.position <= haut;
            if (ch && ch.indice >= 0)
            {
                const auto i = static_cast<size_t> (ch.indice);
                dedans = dedans && debuts[i] <= haut && debuts[i] + tete.progressions[i].part >= bas
                         && ch.progression.cases == tete.progressions[i].cases;
            }
            else if (ch)
            {
                ++queues;
                dedans = dedans && haut > tete.masse;
                for (const auto& e : tete.progressions)
                    dedans = dedans && e.cases != ch.progression.cases;
            }
            hors += dedans ? 0 : 1;
            vues.insert (ch.progression.cases);
        }
        differentes += vues.size() > 1 ? 1 : 0;
    }
    verifier (hors == 0 && queues > 0 && differentes == 5,
              "catalogue-rang : Nouvelle reste dans la fenetre du rang (" + std::to_string (hors) + " hors, "
                  + std::to_string (queues) + " dans la queue)");

    // Meme demande, meme graine : meme choix. Graine differente : la cle change.
    longue.graine = 7;
    const auto a = choisirAuRang (base, longue, tete, 0.3, true), b = choisirAuRang (base, longue, tete, 0.3, true);
    verifier (a && a.position == b.position && a.progression.cases == b.progression.cases, "catalogue-rang : tirage reproductible");
    verifier (choisirAuRang (base, longue, tete, std::nan (""), false).position == 0.5
                  && ! choisirAuRang (base, longue, Catalogue {}, 0.5, false),
              "catalogue-rang : position illisible ramenee au milieu, liste vide refusee");
}

void essaisCatalogue (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);
    if (! base.valide())
        return; // essaisSavoir le signale deja
    contreEnumeration (base, true);
    contreEnumeration (base, false);
    queueVide (base);
    contraintes (base);
    debuts (base);
    longue (base);
    rang (base);
}
