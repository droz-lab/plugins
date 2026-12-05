// Tests des grooves et de la grille rythmique commune (etape AH ; regles groove-gabarits, accents-grille-commune,
// melodie-caisse-claire ; test "groove").
#include "essais.h"

#include "compost/groove.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
#include <string>

using namespace compost;

namespace
{
bool proche (double a, double b) { return std::abs (a - b) < 1.0e-9; }

std::string recette (const std::string& harmonie, const std::string& roles, const std::string& racine = "")
{
    return std::string (R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 11,
      "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true)")
           + harmonie + R"( },
      "sections": [ { "nom": "A", "mesures": 4, "progression": [ "I", "vi", "IV", "V" ] } ],
      "voix": { "nombre": 4, "texture": "independantes" }, )"
           + racine + "\"roles\": " + roles + " }";
}

Composition faire (const Base& base, const std::string& json)
{
    const auto lu = lireRecette (base, json);
    return lu ? composer (base, *lu.valeur) : Composition {};
}

bool dans (const std::vector<double>& v, double x)
{
    return std::any_of (v.begin(), v.end(), [x] (double y) { return std::abs (x - y) < 1.0e-6; });
}
}

void essaisGroove (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    // Les gabarits (regle groove-gabarits).
    verifier (pasDuGroove (0.25) == 1 && pasDuGroove (4.0) == 0 && pasDuGroove (1.0 / 3.0) == -1, "groove-gabarits : pas de double croche");
    verifier (proche (placerGroove (0.25, Groove::mpc66), 1.0 / 3.0), "groove-gabarits : MPC 66 %, triolet parfait (Linn)");
    verifier (proche (placerGroove (0.75, Groove::mpc54), 0.77), "groove-gabarits : MPC 54 %, la seconde double croche a 54 % de la croche");
    verifier (proche (placerGroove (0.5, Groove::mpc71), 0.5) && proche (placerGroove (1.0, Groove::mpc71), 1.0),
              "groove-gabarits : MPC, les croches ne bougent pas");
    verifier (proche (placerGroove (1.0, Groove::enArriere), 1.03) && proche (placerGroove (3.0, Groove::enAvant), 2.98)
                  && proche (placerGroove (2.0, Groove::enArriere), 2.0),
              "groove-gabarits : en arriere / en avant, les temps 2 et 4 seulement");
    verifier (forceGroove (0.0, Groove::accents) > forceGroove (2.0, Groove::accents)
                  && forceGroove (2.0, Groove::accents) > forceGroove (1.0, Groove::accents)
                  && forceGroove (1.0, Groove::accents) > forceGroove (0.5, Groove::accents)
                  && forceGroove (0.5, Groove::accents) > forceGroove (0.25, Groove::accents),
              "groove-gabarits : accents metriques, 1 > 3 > 2 et 4 > contretemps > doubles");
    verifier (grooveSelonMesure (Groove::enArriere, 3.0) == Groove::aucun && grooveSelonMesure (Groove::accents, 3.0) == Groove::aucun
                  && grooveSelonMesure (Groove::mpc58, 3.0) == Groove::mpc58 && grooveSelonMesure (Groove::enAvant, 4.0) == Groove::enAvant,
              "groove-gabarits : les gabarits de la mesure seulement en 4/4");
    {
        // Attaque hors grille (ternaire) et fin sur la grille : la fin suit l'attaque suivante, sans chevauchement.
        std::vector<NoteRythmee> t { { 2.0 / 3.0, 1.0, 0, 60, 85 }, { 1.0, 1.5, 0, 60, 85 } };
        grooverDates (t, Groove::enAvant);
        verifier (proche (t[1].debut, 0.98) && t[0].fin <= t[1].debut + 1.0e-12, "groove-gabarits : jamais de chevauchement en ternaire");
        LigneRole s;
        s.notes = { { 0.0, 0.9, 0, 72, 85 }, { 1.0, 2.0, 0, 72, 85 } };
        s.raisons = { "a", "b" };
        calerMelodie (s, { 0.0, 0.75 }, {}, 4.0, 16.0);
        verifier (proche (s.notes[1].debut, 0.75) && s.notes[0].fin <= 0.75 + 1.0e-12, "accents-grille-commune : la note d'avant s'arrete avant l'attaque avancee");
    }
    verifier (proche (placerGroove (0.25, Groove::aucun), 0.25) && forceGroove (0.25, Groove::aucun) == 1.0, "groove-gabarits : aucun");
    for (int i = 0; i < nbGrooves; ++i)
    {
        Groove g = Groove::aucun;
        verifier (lireGroove (nomGroove (static_cast<Groove> (i)), g) && static_cast<int> (g) == i, "groove-gabarits : nom relu");
        // Jamais deux doubles croches qui se croisent.
        for (int p = 0; p < 16; ++p)
            verifier (placerGroove ((p + 1) * 0.25, static_cast<Groove> (i)) > placerGroove (p * 0.25, static_cast<Groove> (i)),
                      "groove-gabarits : l'ordre des doubles croches est garde");
    }
    {
        std::vector<NoteRythmee> v { { 0.0, 0.25, 0, 60, 85 }, { 0.25, 0.5, 0, 62, 85 }, { 1.0 / 3.0, 2.0 / 3.0, 0, 64, 85 } };
        auto w = v;
        grooverDates (w, Groove::mpc66);
        verifier (proche (w[0].fin, 1.0 / 3.0) && proche (w[1].debut, 1.0 / 3.0) && proche (w[1].fin, 0.5),
                  "groove-gabarits : la note liee le reste");
        verifier (w[2] == v[2], "groove-gabarits : hors grille, rien ne bouge");
        auto x = v;
        grooverDates (x, Groove::aucun);
        grooverForces (x, Groove::aucun);
        verifier (x == v, "groove-gabarits : aucun, notes identiques");
        auto y = v;
        grooverForces (y, Groove::accents);
        verifier (y[0].force > v[0].force && y[1].force < v[1].force, "groove-gabarits : forces des accents");
    }

    // La melodie calee (fonction seule).
    {
        LigneRole l;
        l.notes = { { 0.0, 1.0, 0, 72, 85 }, { 1.0, 1.5, 0, 74, 85 }, { 1.5, 2.0, 0, 76, 85 }, { 2.0, 3.25, 0, 77, 85 }, { 3.5, 4.0, 0, 79, 85 } };
        l.raisons = { "a", "b", "c", "d", "e" };
        // Grille : kick 0, 2, 2.75 ; caisse 1, 3 (evitees).
        auto x = l;
        const int n = calerMelodie (x, { 0.0, 1.0, 2.0, 2.75, 3.0 }, { 1.0, 3.0 }, 4.0, 16.0);
        verifier (n >= 1, "melodie-caisse-claire : au moins une attaque calee");
        verifier (! dans ({ x.notes[1].debut }, 1.0), "melodie-caisse-claire : la note du temps 2 quitte la caisse claire");
        verifier (proche (x.notes[1].debut, 0.5) && proche (x.notes[0].fin, 0.5), "melodie-caisse-claire : au contretemps d'avant, la note d'avant suit");
        verifier (proche (x.notes[4].debut, 3.5), "accents-grille-commune : hors fenetre, rien ne bouge");
        verifier (x.raisons == l.raisons, "accents-grille-commune : les raisons gardent leur rang");
        for (size_t i = 0; i + 1 < x.notes.size(); ++i)
            verifier (x.notes[i].debut < x.notes[i + 1].debut && x.notes[i].fin > x.notes[i].debut, "accents-grille-commune : l'ordre est garde");
        // Derniere note de la phrase sur la caisse claire : elle reste (les couches se rejoignent).
        LigneRole f;
        f.notes = { { 0.0, 1.0, 0, 72, 85 }, { 3.0, 4.0, 0, 74, 85 } };
        f.raisons = { "a", "b" };
        calerMelodie (f, { 0.0, 2.0 }, { 1.0, 3.0 }, 4.0, 4.0);
        verifier (proche (f.notes[1].debut, 3.0), "melodie-caisse-claire : la fin de phrase peut doubler la caisse claire");
        // Une attaque a une double croche d'un kick y va ; jamais hors de sa case.
        LigneRole g;
        g.notes = { { 0.0, 0.5, 0, 72, 85 }, { 2.5, 3.0, 0, 74, 85 }, { 3.75, 4.0, 0, 76, 85 }, { 4.0, 5.0, 0, 77, 85 } };
        g.raisons = { "a", "b", "c", "d" };
        calerMelodie (g, { 0.0, 2.75, 4.0 }, {}, 4.0, 16.0);
        verifier (proche (g.notes[1].debut, 2.75) && proche (g.notes[0].fin, 0.5), "accents-grille-commune : a l'accent le plus proche");
        verifier (proche (g.notes[2].debut, 3.75), "accents-grille-commune : jamais dans la case suivante");
    }

    const Base base = chargerBase (savoir);
    verifier (base.valide(), "groove : base chargee");
    if (! base.valide())
        return;

    // Recette : sans groove ni accents, l'export d'avant ; avec, la composition reste droite sauf la melodie calee.
    {
        const std::string roles = R"({ "basse": { "jeu": "croches" }, "melodie": { "densite": "croches" }, "batterie": { "style": "rock", "densite": 2 } })";
        const auto ref = faire (base, recette (R"(, "motif": "motif-croches")", roles));
        const auto aucun = faire (base, recette (R"(, "motif": "motif-croches", "accents": "motif")", roles, R"("groove": "aucun", )"));
        const auto mpc = faire (base, recette (R"(, "motif": "motif-croches")", roles, R"("groove": "mpc-58", )"));
        verifier (ref && aucun && mpc, "groove-gabarits : recettes lues");
        if (ref && aucun && mpc)
        {
            verifier (exporterMidi (base, ref) == exporterMidi (base, aucun), "groove-gabarits : aucun, l'export d'avant a l'octet");
            verifier (exporterMidi (base, ref) != exporterMidi (base, mpc), "groove-gabarits : MPC 58 %, l'export change");
            verifier (exporterMusicXml (base, ref) == exporterMusicXml (base, mpc) && ref.melodie.notes == mpc.melodie.notes,
                      "groove-gabarits : la composition et la partition restent droites");
        }
        verifier (! lireRecette (base, recette ("", roles, R"("groove": "dilla", )")), "groove-gabarits : groove inconnu refuse");
    }
    // Accords sur les accents de la batterie.
    {
        const std::string roles = R"({ "batterie": { "style": "rock", "densite": 1 } })";
        const auto ac = faire (base, recette (R"(, "accents": "batterie")", roles));
        verifier (static_cast<bool> (ac), "accents-grille-commune : accords sur la batterie, recette lue");
        if (ac)
        {
            const auto m = motifDesAccords (base, ac);
            const auto acc = accentsBatterie (ac.batterie);
            std::vector<double> premiere;
            for (double d : acc)
                if (d < 4.0)
                    premiere.push_back (d);
            verifier (m.frappes.size() == premiere.size() && ! premiere.empty(), "accents-grille-commune : une frappe par accent de la premiere mesure");
            const auto at = attaquesAccords (m, 4, 4.0);
            verifier (std::all_of (at.begin(), at.end(), [&] (double d) { return dans (acc, d); }),
                      "accents-grille-commune : chaque attaque d'accord tombe sur un accent de la batterie");
            verifier (exporterMidi (base, ac) != exporterMidi (base, faire (base, recette ("", roles))), "accents-grille-commune : l'export des accords change");
        }
        verifier (! lireRecette (base, recette (R"(, "accents": "batterie")", R"({ "basse": { "jeu": "tenue" } })")),
                  "accents-grille-commune : sans batterie, refuse");
        verifier (! lireRecette (base, recette ("", R"({ "melodie": { "accents": "batterie" } })")),
                  "accents-grille-commune : melodie sur la batterie sans batterie, refuse");
    }
    // La melodie sur la batterie rock (backbeat) : plus d'attaques sur les accents, moins sur la caisse claire.
    {
        const auto avec = [&] (const char* a) {
            return faire (base, recette ("", std::string (R"({ "melodie": { "densite": "croches", "accents": ")") + a
                                                 + R"(" }, "batterie": { "style": "rock", "densite": 2 } })"));
        };
        const auto libre = avec ("libre"), bat = avec ("batterie"), acc = avec ("accords");
        verifier (libre && bat && acc, "melodie-caisse-claire : recettes lues");
        if (libre && bat && acc)
        {
            verifier (backbeat (libre.batterie), "melodie-caisse-claire : le rock a un backbeat");
            const auto caisse = caisseClaire (bat.batterie);
            const auto surCaisse = [&] (const Composition& c) {
                return std::count_if (c.melodie.notes.begin(), c.melodie.notes.end(), [&] (const NoteRythmee& n) { return dans (caisse, n.debut); });
            };
            verifier (surCaisse (bat) < surCaisse (libre), "melodie-caisse-claire : la melodie double moins la caisse claire");
            verifier (bat.melodie.notes.size() == libre.melodie.notes.size() && bat.melodie.raisons.size() == bat.melodie.notes.size(),
                      "accents-grille-commune : aucune note perdue");
            const auto sansDefaut = faire (base, recette ("", R"({ "melodie": { "densite": "croches" }, "batterie": { "style": "rock", "densite": 2 } })"));
            verifier (sansDefaut && sansDefaut.melodie.notes == libre.melodie.notes, "accents-grille-commune : libre = la melodie d'avant");
        }
    }
}
