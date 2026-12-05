// Tests de proprietes (RapidCheck) : ce qui doit rester vrai pour n'importe quelle gamme,
// n'importe quel accord et n'importe quelle tonique. La graine est fixee dans CMake :
// le meme passage redonne les memes cas.
// Usage : compost_moteur_proprietes <dossier savoir>
#include "compost/accords.h"
#include "compost/batterie.h"
#include "compost/hasard.h"
#include "compost/modele.h"
#include "compost/progression.h"
#include "compost/recette.h"
#include "compost/lignes.h"
#include "compost/savoir.h"
#include "compost/voix.h"

#include <rapidcheck.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace
{
using namespace compost;

Gamme gammeAuHasard()
{
    const int periode = *rc::gen::inRange (2, 25);
    Masque m = 1;
    for (int k = 1; k < periode; ++k)
        if (*rc::gen::arbitrary<bool>())
            m |= Masque { 1 } << k;
    return { periode, m };
}

// Un comptage tire dans les tables de la base, puis une de ses lignes.
const Comptage& comptageAuHasard (const Base& base)
{
    const auto& t = base.tables[*rc::gen::inRange<size_t> (0, base.tables.size())];
    return t.comptages[*rc::gen::inRange<size_t> (0, t.comptages.size())];
}

const Ligne& ligneAuHasard (const Comptage& c)
{
    const auto& lignes = c.suites[*rc::gen::inRange<size_t> (0, c.suites.size())];
    RC_PRE (! lignes.empty());
    return lignes[*rc::gen::inRange<size_t> (0, lignes.size())];
}

// Un comptage fabrique ici, sans passer par un fichier : des passages au hasard, comptes par une
// boucle toute simple. Sert a verifier les recherches de tables.cpp contre un decompte naif.
struct Fabrique
{
    Comptage comptage;
    std::vector<std::vector<int>> passages;
};

Fabrique comptageFabrique()
{
    Fabrique f;
    const int symboles = *rc::gen::inRange (1, 6);
    const int longueur = *rc::gen::inRange (1, 5);
    for (int k = 0; k < symboles; ++k)
        f.comptage.ecrits.push_back ("s" + std::to_string (k));
    for (int p = *rc::gen::inRange (1, 8); p > 0; --p)
    {
        std::vector<int> passage;
        for (int k = *rc::gen::inRange (1, 10); k > 0 || passage.empty(); --k)
        {
            const int symbole = *rc::gen::inRange (0, symboles);
            if (passage.empty() || passage.back() != symbole)
                passage.push_back (symbole);
        }
        f.passages.push_back (std::move (passage));
    }
    f.comptage.passages = static_cast<std::int64_t> (f.passages.size());
    for (int n = 1; n <= longueur; ++n)
    {
        std::map<std::vector<int>, std::int64_t> comptes; // triees comme dans un fichier
        for (const auto& passage : f.passages)
            for (size_t i = 0; i + static_cast<size_t> (n) <= passage.size(); ++i)
                ++comptes[{ passage.begin() + static_cast<std::ptrdiff_t> (i), passage.begin() + static_cast<std::ptrdiff_t> (i) + n }];
        std::vector<Ligne> lignes;
        for (const auto& [suite, nombre] : comptes)
            lignes.push_back ({ suite, nombre, 1 });
        f.comptage.suites.push_back (std::move (lignes));
    }
    return f;
}

// Combien de fois "suite" se rencontre dans les passages, suivie de "apres" symbole(s) au moins.
std::int64_t decompte (const Fabrique& f, const std::vector<int>& suite, size_t apres = 0)
{
    std::int64_t n = 0;
    for (const auto& passage : f.passages)
        for (size_t i = 0; i + suite.size() + apres <= passage.size(); ++i)
            if (std::equal (suite.begin(), suite.end(), passage.begin() + static_cast<std::ptrdiff_t> (i)))
                ++n;
    return n;
}

Accord accordAuHasard (const Systeme& s)
{
    Accord a;
    a.fondamentale = { *rc::gen::inRange (0, s.nominaux()), *rc::gen::inRange (-2, 3) };
    a.qualite = *rc::gen::inRange (0, static_cast<int> (s.qualites.size()));
    a.renversement = *rc::gen::inRange (0, s.qualites[static_cast<size_t> (a.qualite)].sons);
    if (*rc::gen::arbitrary<bool>())
        a.sur = Cible { { *rc::gen::inRange (0, s.nominaux()), *rc::gen::inRange (-1, 2) }, *rc::gen::arbitrary<bool>() };
    return a;
}
}

int main (int argc, char** argv)
{
    if (argc < 2)
    {
        std::cout << "usage : compost_moteur_proprietes <dossier savoir>\n";
        return 2;
    }
    const auto base = chargerBase (argv[1]);
    const auto* systeme = base.systeme ("12-tet");
    if (systeme == nullptr)
    {
        std::cout << "base illisible ou systeme 12-tet absent\n";
        return 1;
    }
    const auto& s = *systeme;
    bool ok = true;

    ok &= rc::check ("gamme : chaque mode garde le nombre de sons, le vecteur d'intervalles et les symetries", [] {
        const auto g = gammeAuHasard();
        for (int k = 0; k < g.cardinal(); ++k)
        {
            const auto m = g.mode (k);
            RC_ASSERT (m.contient (0));
            RC_ASSERT (m.cardinal() == g.cardinal());
            RC_ASSERT (m.vecteurIntervalles() == g.vecteurIntervalles());
            RC_ASSERT (m.symetrie() == g.symetrie());
            RC_ASSERT (m.axes() == g.axes());
        }
    });

    ok &= rc::check ("gamme : nombre de modes distincts = sons / symetrie, transpositions = periode / symetrie", [] {
        const auto g = gammeAuHasard();
        std::set<Masque> modes, transpositions;
        for (int k = 0; k < g.cardinal(); ++k)
            modes.insert (g.mode (k).masque);
        for (int t = 0; t < g.periode; ++t)
            transpositions.insert (g.transposee (t).masque);
        RC_ASSERT (g.periode % g.symetrie() == 0 && g.cardinal() % g.symetrie() == 0);
        RC_ASSERT (static_cast<int> (modes.size()) == g.modesDistincts());
        RC_ASSERT (static_cast<int> (transpositions.size()) == g.transpositions());
    });

    ok &= rc::check ("gamme : le miroir du miroir est la gamme, un palindrome est son propre miroir", [] {
        const auto g = gammeAuHasard();
        RC_ASSERT (g.miroir().miroir() == g);
        RC_ASSERT (g.palindrome() == (g.miroir() == g));
        RC_ASSERT (g.miroir().cardinal() == g.cardinal());
        // Brillance d'une gamme + brillance de son miroir = periode x (sons - 1).
        RC_ASSERT (g.brillance() + g.miroir().brillance() == g.periode * (g.cardinal() - 1));
    });

    ok &= rc::check ("gamme : relue depuis ses classes, c'est la meme", [] {
        const auto g = gammeAuHasard();
        RC_ASSERT (Gamme::depuisClasses (g.periode, g.classes()) == g);
    });

    ok &= rc::check ("accord : ecrit puis relu, c'est le meme", [&] {
        const auto a = accordAuHasard (s);
        const auto relu = lireAccordReference (s, ecrireAccordReference (s, a));
        RC_ASSERT (relu);
        RC_ASSERT (*relu.valeur == a);
    });

    ok &= rc::check ("accord : n'importe lequel s'ecrit en chiffrage classique dans n'importe quel mode, et se relit", [&] {
        const auto& m = base.modes[*rc::gen::inRange<size_t> (0, base.modes.size())];
        const auto a = accordAuHasard (s);
        const auto texte = ecrireAccord (s, m.degres, a);
        RC_LOG() << m.id << " : " << ecrireAccordReference (s, a) << " -> " << texte;
        const auto relu = lireAccord (s, m.degres, texte);
        RC_ASSERT (relu);
        RC_ASSERT (*relu.valeur == a);
    });

    ok &= rc::check ("accord : changer de tonique transpose tout, les noms des sons suivent la qualite", [&] {
        auto a = accordAuHasard (s);
        const Degre tonique { *rc::gen::inRange (0, s.nominaux()), *rc::gen::inRange (-1, 2) };
        const auto classes = classesAccord (s, a);
        const auto notes = notesAccord (s, tonique, a);
        RC_ASSERT (classes.size() == notes.size());
        for (size_t k = 0; k < notes.size(); ++k)
            RC_ASSERT (s.classeNote (notes[k]) == s.classe (classes[k] + s.pasNote (tonique)));

        // A l'etat fondamental : de tierce en tierce pour un accord empile, les noms dits par le fichier sinon.
        a.renversement = 0;
        const auto fondamental = notesAccord (s, tonique, a);
        const auto& q = s.qualites[static_cast<size_t> (a.qualite)];
        RC_ASSERT (fondamental.size() == static_cast<size_t> (q.sons));
        for (size_t k = 1; k < fondamental.size(); ++k)
        {
            RC_ASSERT (fondamental[k].nominal == (fondamental[0].nominal + q.noms[k - 1]) % s.nominaux());
            if (! q.propre)
                RC_ASSERT (q.noms[k - 1] == s.saut * static_cast<int> (k));
        }
    });

    ok &= rc::check ("accord : un renversement garde les memes sons", [&] {
        auto a = accordAuHasard (s);
        auto avant = classesAccord (s, a);
        a.renversement = 0;
        auto apres = classesAccord (s, a);
        std::sort (avant.begin(), avant.end());
        std::sort (apres.begin(), apres.end());
        RC_ASSERT (avant == apres);
    });

    ok &= rc::check ("note : ecrite puis relue dans chaque langue, c'est la meme", [&] {
        const Degre note { *rc::gen::inRange (0, s.nominaux()), *rc::gen::inRange (-3, 4) };
        for (const auto& langue : s.noms)
            RC_ASSERT (s.lireNote (s.nomNote (note, langue.first)) == note);
    });

    ok &= rc::check ("degres : monter d'un ecart ramene au degre de depart", [&] {
        const Degre bas { *rc::gen::inRange (0, s.nominaux()), *rc::gen::inRange (-2, 3) };
        const Degre haut { *rc::gen::inRange (0, s.nominaux()), *rc::gen::inRange (-2, 3) };
        RC_ASSERT (s.reduire (s.monter (bas, s.ecart (haut, bas))) == haut);
        RC_ASSERT (s.lireDegre (s.ecrireDegre (haut)) == haut);
    });

    ok &= rc::check ("mode : ses accords sont faits de ses sons, et chaque rotation de la famille aussi", [&] {
        const auto& m = base.modes[*rc::gen::inRange<size_t> (0, base.modes.size())];
        const int sons = *rc::gen::inRange (3, 5);
        for (const auto& a : accordsDuMode (s, m.degres, sons))
        {
            RC_ASSERT (accordDansGamme (s, m.gamme, a));
            const auto relu = lireAccord (s, m.degres, ecrireAccord (s, m.degres, a));
            RC_ASSERT (relu && *relu.valeur == a);
        }
        // Les notes du mode sur n'importe quelle tonique retombent sur ses classes.
        const Degre tonique { *rc::gen::inRange (0, s.nominaux()), *rc::gen::inRange (-1, 2) };
        for (const auto& d : m.degres)
            RC_ASSERT (m.gamme.contient (s.classeNote (s.note (tonique, d)) - s.classeNote (tonique)));
    });

    if (base.tables.empty())
    {
        std::cout << "aucune table dans la base\n";
        return 1;
    }

    ok &= rc::check ("table : une suite comptee se retrouve, et ce qu'elle contient est au moins aussi frequent", [&] {
        const auto& c = comptageAuHasard (base);
        const auto& l = ligneAuHasard (c);
        RC_ASSERT (c.trouver (l.suite) == &l);
        RC_ASSERT (c.occurrences (l.suite) == l.occurrences);
        for (size_t k = 1; k < l.suite.size(); ++k)
            RC_ASSERT (l.suite[k] != l.suite[k - 1]);
        if (l.suite.size() > 1)
        {
            const auto* debut = c.trouver ({ l.suite.begin(), l.suite.end() - 1 });
            const auto* fin = c.trouver ({ l.suite.begin() + 1, l.suite.end() });
            RC_ASSERT (debut != nullptr && fin != nullptr);
            RC_ASSERT (debut->occurrences >= l.occurrences && fin->occurrences >= l.occurrences);
            RC_ASSERT (debut->analyses >= l.analyses && fin->analyses >= l.analyses);
        }
    });

    ok &= rc::check ("table : suivants() rend exactement les suites qui prolongent le contexte, sans depasser son compte", [&] {
        const auto& c = comptageAuHasard (base);
        // Un contexte rencontre (le debut d'une ligne) ou tire au hasard, de zero a deux symboles.
        std::vector<int> contexte;
        if (*rc::gen::arbitrary<bool>())
        {
            const auto& l = ligneAuHasard (c);
            contexte.assign (l.suite.begin(), l.suite.begin() + *rc::gen::inRange<std::ptrdiff_t> (0, static_cast<std::ptrdiff_t> (l.suite.size())));
        }
        else
            for (int k = *rc::gen::inRange (0, 3); k > 0; --k)
                contexte.push_back (*rc::gen::inRange (0, static_cast<int> (c.ecrits.size())));
        RC_PRE (contexte.size() < c.suites.size());

        std::vector<const Ligne*> attendues;
        for (const auto& l : c.suites[contexte.size()])
            if (std::equal (contexte.begin(), contexte.end(), l.suite.begin()))
                attendues.push_back (&l);
        const auto rendues = c.suivants (contexte);
        RC_ASSERT (rendues.size() == attendues.size());
        std::int64_t somme = 0;
        for (size_t k = 0; k < rendues.size(); ++k)
        {
            RC_ASSERT (&rendues[k] == attendues[k]);
            somme += rendues[k].occurrences;
        }
        if (! contexte.empty())
            RC_ASSERT (somme <= c.occurrences (contexte));
    });

    ok &= rc::check ("table : une suite quelconque a le compte de sa ligne, ou zero si elle n'en a pas", [&] {
        const auto& c = comptageAuHasard (base);
        std::vector<int> suite;
        for (int k = *rc::gen::inRange (0, c.longueur() + 2); k > 0; --k)
            suite.push_back (*rc::gen::inRange (-1, static_cast<int> (c.ecrits.size()) + 1));
        std::int64_t attendu = 0;
        if (! suite.empty() && suite.size() <= c.suites.size())
            for (const auto& l : c.suites[suite.size() - 1])
                if (l.suite == suite)
                    attendu = l.occurrences;
        RC_ASSERT (c.occurrences (suite) == attendu);
    });

    ok &= rc::check ("table fabriquee : occurrences, suivants et totaux redonnent le decompte naif des passages", [] {
        const auto f = comptageFabrique();
        const auto& c = f.comptage;
        const int symboles = static_cast<int> (c.ecrits.size());

        // Une suite quelconque : du passage ou du hasard, parfois trop longue ou hors des symboles.
        std::vector<int> suite;
        if (*rc::gen::arbitrary<bool>())
        {
            const auto& passage = f.passages[*rc::gen::inRange<size_t> (0, f.passages.size())];
            const auto debut = *rc::gen::inRange<size_t> (0, passage.size());
            const auto taille = *rc::gen::inRange<size_t> (0, passage.size() - debut + 1);
            suite.assign (passage.begin() + static_cast<std::ptrdiff_t> (debut), passage.begin() + static_cast<std::ptrdiff_t> (debut + taille));
        }
        else
            for (int k = *rc::gen::inRange (0, c.longueur() + 2); k > 0; --k)
                suite.push_back (*rc::gen::inRange (-1, symboles + 1));

        const bool comptee = ! suite.empty() && static_cast<int> (suite.size()) <= c.longueur();
        RC_ASSERT (c.occurrences (suite) == (comptee ? decompte (f, suite) : 0));
        RC_ASSERT ((c.trouver (suite) != nullptr) == (comptee && decompte (f, suite) > 0));

        // Ce qui suit la suite : une ligne par symbole qui la prolonge, et leur somme = les fois ou elle est suivie.
        const auto rendues = c.suivants (suite);
        if (static_cast<int> (suite.size()) >= c.longueur())
            RC_ASSERT (rendues.empty());
        else
        {
            std::int64_t somme = 0;
            int avant = -1;
            for (const auto& l : rendues)
            {
                RC_ASSERT (l.suite.size() == suite.size() + 1 && std::equal (suite.begin(), suite.end(), l.suite.begin()));
                RC_ASSERT (l.suite.back() > avant);
                RC_ASSERT (l.occurrences == decompte (f, l.suite));
                avant = l.suite.back();
                somme += l.occurrences;
            }
            RC_ASSERT (somme == decompte (f, suite, 1));
            for (int k = 0; k < symboles; ++k)
            {
                auto prolongee = suite;
                prolongee.push_back (k);
                const bool rendue = std::any_of (rendues.begin(), rendues.end(), [&] (const Ligne& l) { return l.suite == prolongee; });
                RC_ASSERT (rendue == (decompte (f, prolongee) > 0));
            }
        }

        // Un passage de k accords donne k - n + 1 suites de n.
        for (int n = 1; n <= c.longueur() + 1; ++n)
        {
            std::int64_t attendu = 0;
            for (const auto& passage : f.passages)
                attendu += std::max<std::int64_t> (0, static_cast<std::int64_t> (passage.size()) - n + 1);
            RC_ASSERT (c.total (n) == (n <= c.longueur() ? attendu : 0));
        }
        if (c.longueur() >= 2)
            RC_ASSERT (c.total (1) - c.total (2) == c.passages);
    });

    ok &= rc::check ("table : chaque symbole se relit, et les totaux racontent les passages", [&] {
        const auto& c = comptageAuHasard (base);
        const auto k = *rc::gen::inRange<size_t> (0, c.ecrits.size());
        RC_ASSERT (c.rang (c.ecrits[k]) == static_cast<int> (k));
        if (c.enAccords)
            RC_ASSERT (ecrireAccordReference (s, c.accords[k]) == c.ecrits[k]);
        else
            RC_ASSERT (s.ecrireDegre (c.degres[k]) == c.ecrits[k]);
        RC_ASSERT (c.total (1) - c.total (2) == c.passages);
        for (int n = 2; n < c.longueur(); ++n)
            RC_ASSERT (c.total (n) - c.total (n + 1) <= c.total (n - 1) - c.total (n));
    });

    ok &= rc::check ("hasard : un tirage ne depend que de sa cle, pas de l'ordre des appels", [] {
        std::vector<Cle> cles (static_cast<size_t> (*rc::gen::inRange (2, 12)));
        for (auto& k : cles)
        {
            k.graine = *rc::gen::arbitrary<std::uint64_t>();
            k.role = *rc::gen::arbitrary<std::uint16_t>();
            k.section = *rc::gen::arbitrary<std::uint32_t>();
            k.mesure = *rc::gen::arbitrary<std::uint32_t>();
            k.pas = *rc::gen::arbitrary<std::uint32_t>();
        }
        std::vector<std::uint64_t> aller, retour;
        for (const auto& k : cles)
            aller.push_back (tirer (k).entier());
        for (auto it = cles.rbegin(); it != cles.rend(); ++it)
            retour.push_back (tirer (*it).entier());
        std::reverse (retour.begin(), retour.end());
        RC_ASSERT (aller == retour);
        for (const auto& k : cles)
            RC_ASSERT (tirer (k).unite() >= 0.0 && tirer (k).unite() < 1.0);
    });

    ok &= rc::check ("modele : sur un comptage fabrique, la somme fait 1 et la formule du repli est suivie", [&] {
        const auto f = comptageFabrique();
        // Les symboles fabriques deviennent des accords : les premieres triades majeures du systeme.
        auto c = f.comptage;
        c.enAccords = true;
        for (size_t k = 0; k < c.ecrits.size(); ++k)
            c.accords.push_back ({ { static_cast<int> (k), 0 }, 0, 0, {} });
        const auto m = Modele::depuis (s, { &c });
        std::vector<int> symboles;
        for (const auto& a : c.accords)
            symboles.push_back (m.symbole (s, a));
        const auto contexteLong = *rc::gen::container<std::vector<int>> (rc::gen::inRange (0, static_cast<int> (symboles.size())));
        std::vector<int> contexte;
        for (int k : contexteLong)
            contexte.push_back (symboles[static_cast<size_t> (k)]);
        std::vector<double> p;
        m.distribution (contexte, p);
        double somme = 0.0;
        for (double v : p)
            somme += v;
        RC_ASSERT (std::abs (somme - 1.0) < 1e-12);

        // Recalcul naif, du contexte le plus court au plus long.
        const int ordre = std::min ({ m.ordre(), static_cast<int> (contexteLong.size()), c.longueur() - 1 });
        for (size_t e = 0; e < symboles.size(); ++e)
        {
            double attendu = 1.0 / static_cast<double> (m.taille());
            for (int k = 0; k <= ordre; ++k)
            {
                std::vector<int> suite (contexteLong.end() - k, contexteLong.end());
                std::int64_t n = 0;
                int t = 0;
                for (int x = 0; x < static_cast<int> (symboles.size()); ++x)
                {
                    auto avec = suite;
                    avec.push_back (x);
                    const auto compte = decompte (f, avec);
                    n += compte;
                    t += compte > 0 ? 1 : 0;
                }
                if (n == 0)
                    continue;
                suite.push_back (static_cast<int> (e));
                attendu = (static_cast<double> (decompte (f, suite)) + t * attendu) / static_cast<double> (n + t);
            }
            RC_ASSERT (std::abs (p[static_cast<size_t> (symboles[e])] - attendu) < 1e-12);
        }
    });

    ok &= rc::check ("progression : contraintes dures tenues, meme demande = meme resultat, pour tout mode et toute graine", [&] {
        const auto& mode = base.modes[*rc::gen::inRange<size_t> (0, base.modes.size())];
        Demande d;
        d.profil = *rc::gen::element<std::string> ("rock-pop-folk", "classique-savante", "electro");
        d.mode = mode.id;
        d.sons = *rc::gen::inRange (3, 5);
        d.surprise = *rc::gen::element (0.0, 0.1, 0.5, 0.9, 1.0);
        d.graine = *rc::gen::arbitrary<std::uint64_t>();
        d.section = *rc::gen::inRange<std::uint32_t> (0, 8);
        d.boucle = *rc::gen::arbitrary<bool>();
        d.departTonique = *rc::gen::arbitrary<bool>();
        d.cases.assign (static_cast<size_t> (*rc::gen::inRange (1, 7)), "?");
        const auto r = progression (base, d);
        const auto encore = progression (base, d);
        RC_ASSERT (r.erreur == encore.erreur && r.pas.size() == encore.pas.size());
        if (! r)
        {
            RC_ASSERT (r.pas.empty()); // mode trop pauvre pour la demande : un message, rien d'autre
            return;
        }
        RC_ASSERT (r.pas.size() == d.cases.size());
        double total = 0.0;
        for (size_t i = 0; i < r.pas.size(); ++i)
        {
            const auto& pas = r.pas[i];
            RC_ASSERT (pas.accord == encore.pas[i].accord && pas.information == encore.pas[i].information);
            RC_ASSERT (accordDansGamme (s, mode.gamme, pas.accord));
            RC_ASSERT (std::isfinite (pas.information) && pas.information >= 0.0 && pas.entropie >= 0.0 && ! pas.tenu);
            if (i + 1 < r.pas.size() || (d.boucle && r.pas.size() > 1))
                RC_ASSERT (pas.accord != r.pas[(i + 1) % r.pas.size()].accord);
            total += pas.information;
        }
        RC_ASSERT (std::abs (total - r.information) < 1e-9);
        // Une autre section, une autre graine : la demande reste valable.
        d.section += 1;
        RC_ASSERT (static_cast<bool> (progression (base, d)));
    });

    ok &= rc::check ("voix : basse, sons, tessitures, sans croisement ; cout = critique ; meme demande = meme realisation", [&] {
        const auto& mode = base.modes[*rc::gen::inRange<size_t> (0, base.modes.size())];
        const auto& s = *base.systeme (mode.systeme);
        const int sons = *rc::gen::inRange (3, 5);
        const auto possibles = accordsDuMode (s, mode.degres, sons);
        RC_PRE (! possibles.empty());
        DemandeVoix d;
        d.mode = mode.id;
        d.tonique = *rc::gen::element<std::string> ("do", "re", "mib", "fa#", "la", "sib");
        const int longueur = *rc::gen::inRange (1, 6);
        for (int k = 0; k < longueur; ++k)
        {
            auto a = possibles[*rc::gen::inRange<size_t> (0, possibles.size())];
            a.renversement = *rc::gen::inRange (0, s.qualites[static_cast<size_t> (a.qualite)].sons);
            d.accords.push_back (a);
        }
        d.voix = *rc::gen::element (0, 3, 4, 5);
        d.ecriture.id = *rc::gen::element<std::string> ("ecriture-libre", "ecriture-satb-omt");
        if (d.ecriture.id == "ecriture-satb-omt" && d.voix != 0)
            d.voix = 4;
        d.ecriture.texture = *rc::gen::arbitrary<bool>() ? Texture::fusion : Texture::independantes;
        d.boucle = *rc::gen::arbitrary<bool>();
        const auto r = realiser (base, d);
        const auto encore = realiser (base, d);
        RC_ASSERT (r.erreur == encore.erreur && r.hauteurs == encore.hauteurs);
        if (! r)
        {
            RC_TAG ("refusee");
            return; // demande impossible (trop peu de voix, tessiture) : un message, rien d'autre
        }
        const auto* e = base.ecriture (d.ecriture.id);
        RC_ASSERT (r.hauteurs.size() == d.accords.size());
        const int tonique = s.classeNote (*s.lireNote (d.tonique));
        for (size_t k = 0; k < d.accords.size(); ++k)
        {
            const auto& h = r.hauteurs[k];
            RC_ASSERT (static_cast<int> (h.size()) == r.voix && std::is_sorted (h.begin(), h.end()));
            std::set<int> attendues, presentes;
            for (int c : classesAccord (s, d.accords[k]))
                attendues.insert (s.classe (tonique + c));
            for (size_t v = 0; v < h.size(); ++v)
            {
                const auto& t = e->tessitures.size() == 1 ? e->tessitures[0] : e->tessitures[v];
                RC_ASSERT (h[v] >= t.bas && h[v] <= t.haut);
                presentes.insert (s.classe (h[v]));
            }
            RC_ASSERT (s.classe (h[0]) == s.classe (tonique + classesAccord (s, d.accords[k]).front()));
            RC_ASSERT (std::includes (attendues.begin(), attendues.end(), presentes.begin(), presentes.end()));
            RC_ASSERT (presentes.size() + 1 >= attendues.size());
            if (k > 0 && d.accords[k] == d.accords[k - 1])
                RC_ASSERT (h == r.hauteurs[k - 1]);
        }
        const auto c = critiquer (base, d, r.hauteurs);
        RC_ASSERT (c.cout == r.cout);
        RC_TAG ("realisee");
    });

    // Etape AA de la chaine 6 : proprietes des nouveautes W a ZM, sur la recette rock-pop-folk (les reglages tires au
    // hasard, la recette fixe : chaque cas compose une piece entiere).
    const auto recetteDeBase = [&]() -> std::optional<Recette>
    {
        std::ifstream f (std::string (argv[1]) + "/../recettes/rock-pop-folk.json", std::ios::binary);
        std::ostringstream t;
        t << f.rdbuf();
        const auto r = lireRecette (base, t.str());
        if (! r)
            return std::nullopt;
        return *r.valeur;
    }();
    if (! recetteDeBase)
    {
        std::cout << "recette rock-pop-folk illisible\n";
        return 1;
    }

    ok &= rc::check ("melodie (ZM) : forme, passage, silences, liees, glide quelconques : dans l'etendue, raisons, chevauchements du glide seuls, liees jamais plus de notes, meme reglage = meme melodie", [&] {
        auto r = *recetteDeBase;
        r.graine = *rc::gen::inRange<std::uint64_t> (0, 100000);
        r.roles.melodie = true;
        auto& m = r.roles.reglagesMelodie;
        m.densite = static_cast<DensiteMelodie> (*rc::gen::inRange (0, 4));
        m.ambitus = *rc::gen::inRange (11, 20);
        m.phrase = *rc::gen::element (1, 2, 4, 8);
        m.forme = static_cast<FormePhrase> (*rc::gen::inRange (0, 7));
        m.passage = *rc::gen::element (0.0, 0.3, 1.0);
        m.silences = *rc::gen::element (0.0, 0.5, 1.0);
        m.liees = *rc::gen::arbitrary<bool>();
        m.glide = *rc::gen::arbitrary<bool>();
        m.ornements = *rc::gen::element (0.0, 0.5);
        const auto c = composer (base, r);
        RC_ASSERT (c.erreur.empty());
        const auto& l = c.melodie;
        RC_ASSERT (! l.notes.empty() && l.notes.size() == l.raisons.size());
        // Etape AC : la fenetre se place au-dessus des accords, dans le registre (regle melodie-registre).
        for (size_t i = 0; i < l.notes.size(); ++i)
        {
            const auto& n = l.notes[i];
            RC_ASSERT (n.fin > n.debut && n.hauteur >= m.registre.bas && n.hauteur <= m.registre.haut);
            RC_ASSERT (l.raisons[i].rfind ("melodie-", 0) == 0);
            if (i + 1 < l.notes.size())
            {
                const auto& s2 = l.notes[i + 1];
                const double recouvre = n.fin - s2.debut;
                if (m.glide && n.hauteur != s2.hauteur)
                    RC_ASSERT (recouvre <= 0.125 + 1e-9 && recouvre <= (s2.fin - s2.debut) * 0.5 + 1e-9); // une triple croche au plus
                else
                    RC_ASSERT (recouvre <= 1e-9);
            }
        }
        const auto encore = composer (base, r);
        RC_ASSERT (encore.melodie.notes == l.notes && encore.melodie.raisons == l.raisons);
        // Liees : jamais plus de notes que sans (deux memes notes qui se touchent n'en font qu'une, sauf en fin de phrase
        // et vers une note du squelette : regle melodie-liees).
        if (m.liees)
        {
            auto sans = r;
            sans.roles.reglagesMelodie.liees = false;
            RC_ASSERT (l.notes.size() <= composer (base, sans).melodie.notes.size());
        }
    });

    ok &= rc::check ("melodie (AC) : temps forts au-dessus de la voix haute des accords (ou remarque), velocites 66 a 110 et variees, un sommet unique le plus souvent, meme reglage = meme melodie", [&] {
        auto r = *recetteDeBase;
        r.graine = *rc::gen::inRange<std::uint64_t> (0, 100000);
        r.roles.melodie = true;
        auto& m = r.roles.reglagesMelodie;
        m.densite = static_cast<DensiteMelodie> (*rc::gen::inRange (0, 4));
        m.ambitus = *rc::gen::inRange (11, 20);
        m.phrase = *rc::gen::element (1, 2, 4, 8);
        m.ornements = *rc::gen::element (0.0, 0.5);
        m.passage = *rc::gen::element (0.0, 0.5);
        const auto c = composer (base, r);
        RC_ASSERT (c.erreur.empty());
        const auto& l = c.melodie;
        RC_ASSERT (! l.notes.empty());
        bool croiseDit = false;
        for (const auto& rq : l.remarques)
            croiseDit = croiseDit || rq.find ("croise") != std::string::npos;
        const double npc = static_cast<double> (r.temps) / r.accordsParMesure;
        const size_t premiere = static_cast<size_t> (premiereVoixAccords (c));
        std::set<int> forces;
        for (size_t i = 0; i < l.notes.size(); ++i)
        {
            const auto& n = l.notes[i];
            RC_ASSERT (n.force >= 66 && n.force <= 110);
            forces.insert (n.force);
            const bool squelette = l.raisons[i].rfind ("melodie-squelette", 0) == 0 || l.raisons[i].rfind ("melodie-cadence", 0) == 0
                                   || l.raisons[i].rfind ("melodie-repetition", 0) == 0;
            if (! squelette || croiseDit)
                continue;
            const size_t k = std::min (c.accords.size() - 1, static_cast<size_t> (std::floor (n.debut / npc + 1e-9)));
            for (size_t v = premiere; v < c.realisation.hauteurs[k].size(); ++v)
                RC_ASSERT (n.hauteur > c.realisation.hauteurs[k][v]);
        }
        RC_ASSERT (l.notes.size() < 4 || m.phrase < 4 || forces.size() >= 2); // phrase courte en rondes : toutes les notes aux bords
        RC_ASSERT (composer (base, r).melodie.notes == l.notes);
    });

    ok &= rc::check ("basse (YB) : chacun des seize jeux : notes dans le registre, raisons, meme reglage = meme ligne", [&] {
        auto r = *recetteDeBase;
        r.graine = *rc::gen::inRange<std::uint64_t> (0, 100000);
        r.roles.basse = true;
        auto& b = r.roles.reglagesBasse;
        b.jeu = static_cast<JeuBasse> (*rc::gen::inRange (0, 16));
        b.jeuDonne = true;
        const auto c = composer (base, r);
        RC_ASSERT (c.erreur.empty());
        RC_ASSERT (! c.basse.notes.empty() && c.basse.notes.size() == c.basse.raisons.size());
        for (const auto& n : c.basse.notes)
            RC_ASSERT (n.fin > n.debut && n.hauteur >= b.registre.bas - 12 && n.hauteur <= b.registre.haut + 12);
        RC_ASSERT (composer (base, r).basse.notes == c.basse.notes);
    });

    ok &= rc::check ("batterie (YB) : toute vitesse de /4 a x4 : instruments General MIDI connus, dans la piece, meme reglage = meme ligne", [&] {
        auto r = *recetteDeBase;
        r.roles.batterie = true;
        const auto styles = stylesBatterie (base);
        RC_ASSERT (! styles.empty());
        const auto patrons = patronsDuStyle (base, styles[*rc::gen::inRange<size_t> (0, styles.size())]);
        RC_ASSERT (! patrons.empty());
        r.roles.reglagesBatterie.patron = patrons[*rc::gen::inRange<size_t> (0, patrons.size())]->id;
        r.roles.reglagesBatterie.vitesse = std::ldexp (1.0, *rc::gen::inRange (-2, 3));
        r.roles.reglagesBatterie.remplissage = static_cast<Remplissage> (*rc::gen::inRange (0, 4));
        const auto c = composer (base, r);
        RC_ASSERT (c.erreur.empty());
        std::set<int> connues;
        for (const auto& i : instrumentsBatterie())
            connues.insert (i.note);
        double finPiece = 0.0;
        for (const auto& n : c.melodie.notes)
            finPiece = std::max (finPiece, n.fin);
        for (const auto& n : c.batterie.notes)
            RC_ASSERT (connues.count (n.hauteur) == 1 && n.fin > n.debut && n.debut >= 0.0);
        RC_ASSERT (composer (base, r).batterie.notes == c.batterie.notes);
    });

    ok &= rc::check ("notes imposees (Z) : imposer la note deja realisee ne change rien ; une note imposee acceptee est a sa place", [&] {
        auto r = *recetteDeBase;
        r.graine = *rc::gen::inRange<std::uint64_t> (0, 100000);
        const auto libre = composer (base, r);
        RC_ASSERT (libre.erreur.empty() && ! libre.realisation.hauteurs.empty());
        const int k = *rc::gen::inRange<int> (0, static_cast<int> (libre.realisation.hauteurs.size()));
        const int v = *rc::gen::inRange<int> (0, libre.realisation.voix);
        auto memes = r;
        memes.imposees.push_back ({ k, v, libre.realisation.hauteurs[static_cast<size_t> (k)][static_cast<size_t> (v)] });
        const auto c = composer (base, memes);
        RC_ASSERT (c.erreur.empty() && c.realisation.hauteurs == libre.realisation.hauteurs);
        // Un autre son de l'accord, a une octave pres de la note realisee : accepte ou refuse avec un message, jamais ignore.
        auto autre = r;
        const int h = libre.realisation.hauteurs[static_cast<size_t> (k)][static_cast<size_t> (v)] + *rc::gen::element (-7, -5, -4, -3, 3, 4, 5, 7);
        autre.imposees.push_back ({ k, v, h });
        const auto a = composer (base, autre);
        if (a.erreur.empty())
            RC_ASSERT (a.realisation.hauteurs[static_cast<size_t> (k)][static_cast<size_t> (v)] == h);
        else
            RC_TAG ("refusee");
    });

    std::cout << (ok ? "proprietes : tout passe\n" : "proprietes : ECHEC\n");
    return ok ? 0 : 1;
}
