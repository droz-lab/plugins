// Tests de proprietes (RapidCheck) : ce qui doit rester vrai pour n'importe quelle gamme,
// n'importe quel accord et n'importe quelle tonique. La graine est fixee dans CMake :
// le meme passage redonne les memes cas.
// Usage : compost_moteur_proprietes <dossier savoir>
#include "compost/accords.h"
#include "compost/savoir.h"

#include <rapidcheck.h>

#include <algorithm>

#include <iostream>
#include <set>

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

    ok &= rc::check ("accord : changer de tonique transpose tout, les noms montent de tierce en tierce", [&] {
        auto a = accordAuHasard (s);
        const Degre tonique { *rc::gen::inRange (0, s.nominaux()), *rc::gen::inRange (-1, 2) };
        const auto classes = classesAccord (s, a);
        const auto notes = notesAccord (s, tonique, a);
        RC_ASSERT (classes.size() == notes.size());
        for (size_t k = 0; k < notes.size(); ++k)
            RC_ASSERT (s.classeNote (notes[k]) == s.classe (classes[k] + s.pasNote (tonique)));

        a.renversement = 0;
        const auto fondamental = notesAccord (s, tonique, a);
        for (size_t k = 1; k < fondamental.size(); ++k)
            RC_ASSERT (fondamental[k].nominal == (fondamental[k - 1].nominal + s.saut) % s.nominaux());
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

    std::cout << (ok ? "proprietes : tout passe\n" : "proprietes : ECHEC\n");
    return ok ? 0 : 1;
}
