// Tests du moteur de Cosmogony (C++ pur). Lances par ctest sous le nom cosmogony_moteur.
#include <string>
#include "Moteur.h"
#include "Harmonie.h"
#include "GrilleEdition.h"
#include "Musiciens.h"

#include <cmath>
#include <cstdio>

namespace
{
int echecs = 0;

void verifier (bool ok, const char* nom)
{
    std::printf ("  %s  %s\n", ok ? "OK   " : "ECHEC", nom);
    if (! ok)
        ++echecs;
}

/** Joue de debut a fin par blocs de 0.1 noire ; renvoie la derniere sortie qui a vu un impact. */
cosmo::Sortie jouer (cosmo::Moteur& m, double& pos, double jusqua, bool lecture = true, double mesure = 4.0)
{
    cosmo::Sortie vue;
    while (pos < jusqua - 1e-9)
    {
        const double fin = std::min (jusqua, pos + 0.1);
        const auto s = m.avancer (pos, fin, mesure, lecture, 120.0);
        if (s.impact) vue.impact = true, vue.positionImpact = s.positionImpact;
        if (s.tonaliteChangee) vue.tonaliteChangee = true;
        if (s.snapshotRappele >= 0) vue.snapshotRappele = s.snapshotRappele;
        pos = fin;
    }
    return vue;
}
} // namespace

int main()
{
    using namespace cosmo;
    std::printf ("Moteur de Cosmogony\n");

    { // Tonalite quantifiee a la mesure
        Moteur m; double pos = 0.0;
        Reglages r; m.regler (r);
        jouer (m, pos, 1.0);
        r.tonique = 2; m.regler (r);
        jouer (m, pos, 3.9);
        verifier (m.toniqueCourante() == 9 && m.tonaliteEnAttente(), "tonalite armee, pas encore tombee avant la mesure");
        jouer (m, pos, 4.2);
        verifier (m.toniqueCourante() == 2 && ! m.tonaliteEnAttente(), "tonalite tombee sur la mesure 2");
    }
    { // Immediat, et transport arrete
        Moteur m; double pos = 0.0;
        Reglages r; r.quantif = 0; m.regler (r);
        r.mode = 0; m.regler (r);
        jouer (m, pos, 0.1);
        verifier (m.modeCourant() == 0, "quantification immediate");
        Moteur m2; double p2 = 0.3; Reglages r2; m2.regler (r2);
        r2.transposition = 5; m2.regler (r2);
        jouer (m2, p2, 0.4, false);
        verifier (m2.transpositionCourante() == 5, "transport arrete : l'ordre tombe tout de suite");
    }
    { // Drop : montee de 2 mesures, respiration d'un temps, impact sur la mesure
        Moteur m; double pos = 0.0;
        Reglages r; r.montee = 2; r.respiration = 2; m.regler (r);
        jouer (m, pos, 1.5);
        m.declencherDrop();
        jouer (m, pos, 2.0);
        verifier (m.phaseDrop() == b::PhaseDrop::aucun, "drop : attend la mesure suivante");
        jouer (m, pos, 4.3);
        verifier (m.phaseDrop() == b::PhaseDrop::montee, "drop : montee partie a la mesure 2");
        const float eDebut = m.energieEffective();
        jouer (m, pos, 10.5);
        verifier (m.energieEffective() > eDebut, "drop : l'energie monte pendant la montee");
        jouer (m, pos, 11.2);
        verifier (m.phaseDrop() == b::PhaseDrop::respiration, "drop : respiration un temps avant l'impact");
        verifier (m.energieEffective() < 0.3f, "drop : le vide pendant la respiration");
        const auto s = jouer (m, pos, 12.2);
        verifier (s.impact && std::abs (s.positionImpact - 12.0) < 1e-9, "drop : impact pile sur la mesure 4 (noire 12)");
        verifier (m.phaseDrop() == b::PhaseDrop::impact && m.energieEffective() > 0.5f, "drop : energie poussee a l'impact");
        jouer (m, pos, 16.2);
        verifier (m.phaseDrop() == b::PhaseDrop::aucun, "drop : fini une mesure apres l'impact");
    }
    { // Snapshot rappele a l'impact
        Moteur m; double pos = 0.0;
        Reglages r; r.energie = 0.8f; r.montee = 1; m.regler (r);
        m.verrouillerBus (0, true, 0.2f);
        m.sauverSnapshot (3, false, 0);
        r.energie = 0.3f; m.regler (r);
        m.verrouillerBus (0, false, 0.0f);
        jouer (m, pos, 0.5);
        m.declencherDrop();
        m.armerSnapshot (3);
        jouer (m, pos, 4.5);
        verifier (m.snapshotEnAttente() == 3, "snapshot arme pendant le drop : attend l'impact");
        const auto s = jouer (m, pos, 8.1);
        verifier (s.impact && s.snapshotRappele == 3 && m.snapshotActuel() == 3, "snapshot rappele sur l'impact");
        b::Etat e; m.remplir (e);
        verifier (m.verrou (0) && std::abs (e.energieBus[0] - 0.2f) < 1e-6f, "snapshot : verrou de bus retrouve");
        jouer (m, pos, 13.0);
        verifier (std::abs (m.energieEffective() - 0.8f) < 1e-6f, "snapshot : energie retrouvee");
        r.energie = 0.4f; m.regler (r);
        verifier (std::abs (m.energieEffective() - 0.4f) < 1e-6f, "un geste sur l'energie reprend la main");
    }
    { // Snapshot qui glisse sur 2 mesures
        Moteur m; double pos = 0.0;
        Reglages r; r.energie = 1.0f; m.regler (r);
        m.sauverSnapshot (0, true, 2);
        r.energie = 0.0f; r.tonique = 0; r.quantif = 0; m.regler (r);
        jouer (m, pos, 0.5);
        m.armerSnapshot (0);
        jouer (m, pos, 4.5);
        const float milieu = m.energieEffective();
        verifier (milieu > 0.4f && milieu < 0.6f, "snapshot glisse : a mi-chemin apres une mesure");
        verifier (m.toniqueCourante() == 9, "snapshot avec tonalite : tonique retrouvee");
        jouer (m, pos, 9.0);
        verifier (std::abs (m.energieEffective() - 1.0f) < 1e-6f, "snapshot glisse : arrive au bout");
    }
    { // Determinisme et boucle de l'hote
        Moteur a, c; double pa = 0.0, pc = 0.0; Reglages r; a.regler (r); c.regler (r);
        a.declencherDrop(); c.declencherDrop();
        jouer (a, pa, 9.0); jouer (c, pc, 9.0);
        b::Etat ea, ec; a.remplir (ea); c.remplir (ec);
        verifier (ea.energie == ec.energie && ea.drop == ec.drop && ea.mesureImpact == ec.mesureImpact, "deux rendus identiques");
        a.avancer (9.0, 0.5, 4.0, true, 120.0); // retour au debut
        verifier (std::isfinite (a.energieEffective()), "saut en arriere sans plantage");
        Moteur v; Reglages vide; v.regler (vide); v.armerSnapshot (5);
        verifier (v.snapshotEnAttente() == -1, "case vide : rien n'est arme");
    }
    { // Harmonie : reconnaitre en degres, rejouer en notes
        namespace h = cosmo::harmonie;
        b::Accord a;
        const auto pc = [] (std::initializer_list<int> n) { uint16_t c = 0; for (int x : n) c |= (uint16_t) (1u << (x % 12)); return c; };
        verifier (h::reconnaitre (pc ({ 0, 4, 7 }), 0, 9, 1, 0, a) && a.degre == 3 && a.alteration == 0 && a.qualite == 0, "do majeur en la mineur = III");
        verifier (h::reconnaitre (pc ({ 4, 8, 11 }), 4, 9, 1, 0, a) && a.degre == 5 && a.qualite == h::majeur, "mi majeur en la mineur = V (emprunte)");
        verifier (h::reconnaitre (pc ({ 2 }), 2, 9, 1, 0, a) && a.degre == 4 && a.qualite == 0, "une note (re) en la mineur = iv de la gamme");
        verifier (h::reconnaitre (pc ({ 5, 9, 0 }), 9, 0, 0, 0, a) && a.degre == 4, "renversement (la en basse) : fa majeur = IV");
        verifier (h::reconnaitre (pc ({ 10, 2, 5 }), 10, 0, 0, 0, a) && a.degre == 7 && a.alteration == -1, "si bemol en do majeur = bVII");
        b::Accord i7; i7.degre = 1; i7.ajouts = 1;
        int n[5] {};
        verifier (h::notes (i7, 0, 0, 0, 48, n) == 4 && n[0] == 48 && n[1] == 52 && n[2] == 55 && n[3] == 59, "I7 en do majeur = do mi sol si");
        verifier (h::notes (i7, 0, 0, 2, 48, n) == 4 && n[0] == 50, "transposition +2 : tout monte");
        verifier (h::depuisChiffrage ("bVII", 1, a) && a.degre == 7 && a.alteration == -1, "chiffrage bVII en mineur");
        verifier (h::depuisChiffrage ("V7", 1, a) && a.degre == 5 && a.qualite == h::majeur && (a.ajouts & 1), "chiffrage V7 en mineur (dominante)");
        verifier (h::depuisChiffrage ("iv", 1, a) && a.degre == 4 && a.qualite == 0, "chiffrage iv en mineur = de la gamme");
        verifier (h::depuisChiffrage ("V7/ii", 0, a) && a.degre == 6 && a.qualite == h::majeur, "chiffrage V7/ii en majeur = VI majeur");
        verifier (h::depuisChiffrage ("vii\xc2\xb0", 0, a) && a.degre == 7 && a.qualite == 0, "chiffrage vii° en majeur");
        verifier (h::depuisChiffrage ("I64", 0, a) && a.degre == 1 && a.ajouts == 0, "chiffrage I64 : renversement ignore");
        char nom[16];
        b::Accord v; v.degre = 5; v.qualite = h::majeur; v.ajouts = 1;
        h::nom (v, 1, nom, sizeof (nom));
        verifier (std::string (nom) == "V7", "nom : V7");
        b::Accord ii; ii.degre = 2;
        h::nom (ii, 1, nom, sizeof (nom));
        verifier (std::string (nom) == "ii°", "nom : ii° en mineur");
    }
    { // 25/12 : octave de l'accord, comptee depuis la tonique (le V au-dessus ou en dessous), et lue dans les noms
        namespace h = cosmo::harmonie;
        int n5[5] {};
        b::Accord v; v.degre = 5;
        // La mineur (tonique 9), mode mineur (1), base 48 : la tonique est a 57, le V juste au-dessus (64)
        h::notes (v, 9, 1, 0, 48, n5);
        verifier (n5[0] == 64, "octave 0 : le V juste au-dessus de la tonique");
        v.octave = -1;
        h::notes (v, 9, 1, 0, 48, n5);
        verifier (n5[0] == 52, "octave -1 : le V sous la tonique");
        b::Accord i1; i1.degre = 1;
        h::notes (i1, 9, 1, 0, 48, n5);
        verifier (n5[0] == 57, "le I reste sur la tonique");
        char nv[24];
        h::nom (v, 1, nv, sizeof (nv));
        b::Accord relu;
        verifier (std::string (nv) == "v 8vb" && h::depuisChiffrage (nv, 1, relu) && relu.degre == 5 && relu.octave == -1,
                  "nom v 8vb ecrit puis relu avec son octave");
    }
    { // Grilles : le pas qui joue, fin de grille, changement de grille a la fin
        Moteur m; double pos = 0.0; Reglages r; r.quantif = 3; m.regler (r);
        std::array<Grille, nbGrilles> g {};
        g[0].nb = 2; g[0].pas[0].degre = 1; g[0].pas[1].degre = 5; // 2 mesures
        g[0].pas[0].duree = g[0].pas[1].duree = 48;
        g[1].nb = 1; g[1].pas[0].degre = 6; g[1].pas[0].duree = 96;
        m.chargerGrilles (g);
        jouer (m, pos, 1.0);
        verifier (m.pasQuiJoue() == 0, "grille : pas 1 au debut");
        jouer (m, pos, 5.0);
        verifier (m.pasQuiJoue() == 1, "grille : pas 2 a la mesure 2");
        {
            // 25/12 : la grille part de son premier pas, avec le vrai pas qui joue (avant : tournee, Orbiter sautait de degre)
            b::Etat e1; m.remplir (e1);
            verifier (e1.nbPas == 2 && e1.grille[0].degre == 1 && e1.grille[1].degre == 5 && e1.pasCourant == 1,
                      "grille publiee depuis le pas 1, pas qui joue = 2");
        }
        jouer (m, pos, 9.0);
        verifier (m.pasQuiJoue() == 0, "grille : elle boucle");
        m.armerGrille (1);
        jouer (m, pos, 15.0);
        verifier (m.grilleQuiJoue() == 0 && m.grilleEnAttente() == 1, "grille armee : attend la fin de la grille en cours");
        const auto s = m.avancer (pos, 16.5, 4.0, true, 120.0); pos = 16.5;
        verifier (m.grilleQuiJoue() == 1 && s.pasChange && std::abs (s.positionPas - 16.0) < 1e-9, "nouvelle grille pile a la fin de l'autre");
        b::Etat e; m.remplir (e);
        verifier (e.nbPas == 1 && e.grille[0].degre == 6, "grille publiee par Boson");
        m.armerPartie (1, "fin");
        jouer (m, pos, 23.0);
        verifier (m.partieArmeeEnAttente(), "fin de grille : rien avant la fin des 2 mesures");
        jouer (m, pos, 24.5);
        verifier (! m.partieArmeeEnAttente(), "fin de grille : la partie tombe a la fin de la grille");
    }
    { // Edition au temps : une case = une mesure (48 ticks)
        namespace ed = cosmo::edition;
        Grille g = ed::neuve();
        verifier (g.nb == 4 && ed::mesures (g) == 4 && ed::vide (g), "grille neuve : 4 mesures vides");
        b::Accord I; I.degre = 1;
        b::Accord V; V.degre = 5;
        ed::poser (g, 0, 96, I);
        verifier (g.nb == 3 && g.pas[0].duree == 96 && ed::mesures (g) == 4, "accord de 2 mesures : un seul pas sur 2 cases");
        ed::poser (g, 96, 144, I);
        verifier (g.nb == 3 && g.pas[1].degre == 1, "meme accord pose apres : rejoue, pas fusionne");
        ed::tenir (g, 96, 144);
        verifier (g.nb == 2 && g.pas[0].duree == 144, "tenu : la case prolonge l'accord d'avant");
        ed::rejouer (g, 96, 144);
        verifier (g.nb == 3 && g.pas[0].duree == 96 && g.pas[1].duree == 48 && g.pas[1].degre == 1, "rejoue : l'accord repart sur la mesure 3");
        ed::diviser (g, 3, 3);
        ed::poser (g, 144 + 16, 144 + 32, V);
        verifier (ed::division (g, 3) == 3 && ed::mesures (g) == 4, "mesure 4 divisee en 3, V au milieu");
        ed::diviser (g, 3, 1);
        verifier (ed::division (g, 3) == 1, "mesure 4 remise en une case");
        ed::insererMesure (g, 99);
        verifier (ed::mesures (g) == 5, "+ : une mesure de plus a la fin");
        for (int k = 0; k < 300; ++k) ed::insererMesure (g, 99);
        verifier (g.nb <= maxPasGrille && ed::mesures (g) > 200, "la grille grandit sans deborder");
        while (ed::mesures (g) > 4) ed::supprimerMesure (g, ed::mesures (g) - 1);
        verifier (ed::mesures (g) == 4 && g.pas[0].duree == 96, "mesures retirees, le debut ne bouge pas");
        Moteur m; double pos = 0.0; Reglages r; m.regler (r);
        std::array<Grille, nbGrilles> gs {}; for (auto& x : gs) x = ed::neuve(); gs[0] = g;
        m.chargerGrilles (gs);
        jouer (m, pos, 7.0);
        verifier (m.pasQuiJoue() == 0, "accord de 2 mesures : toujours le pas 1 a la mesure 2");
        jouer (m, pos, 9.0);
        verifier (m.pasQuiJoue() == 1, "mesure 3 : l'accord rejoue");
    }
    { // Parties et journal
        Moteur m; double pos = 0.0; Reglages r; m.regler (r);
        jouer (m, pos, 1.0);
        m.armerPartie (2, "Nuit");
        verifier (m.partieArmeeEnAttente() && m.partieCourante().type == 0, "partie armee, pas encore tombee");
        jouer (m, pos, 4.5);
        verifier (! m.partieArmeeEnAttente() && m.partieCourante().type == 2 && std::string (m.partieCourante().nom) == "Nuit",
                  "partie tombee sur la mesure 2");
        b::Etat e; m.remplir (e);
        verifier (e.partie == b::TypePartie::couplet && std::string (e.nomPartie) == "Nuit", "partie publiee par Boson");
        m.armerPartie (4, "Envol");
        m.declencherDrop();
        jouer (m, pos, 9.0);
        verifier (m.partieCourante().type == 2, "partie armee pendant un drop : attend l'impact");
        jouer (m, pos, 25.0);
        verifier (m.partieCourante().type == 4, "partie tombee sur l'impact");
        m.renommerPartie ("Envol 2");
        int nbPartie = 0, nbImpact = 0, nbMontee = 0;
        for (int i = 0; i < m.nbJournal(); ++i)
        {
            const auto& j = m.entreeJournal (i);
            nbPartie += j.quoi == Entree::Quoi::partie;
            nbImpact += j.quoi == Entree::Quoi::impact;
            nbMontee += j.quoi == Entree::Quoi::montee;
        }
        verifier (nbPartie == 3 && nbImpact == 1 && nbMontee == 1, "journal : parties, montee et impact notes");
        verifier (m.entreeJournal (0).mesure == 2.0, "journal : la partie est notee mesure 2");
        for (int i = 0; i < 300; ++i)
            m.renommerPartie (i % 2 ? "a" : "b");
        verifier (m.nbJournal() == tailleJournal && m.entreeJournal (tailleJournal - 1).nom[0] == 'a', "journal plein : les plus anciennes s'effacent");
        m.viderJournal();
        verifier (m.nbJournal() == 0, "journal vide");
    }

    // Oreilles : propositions apres 8 s d'un ecart qui dure, ignorer, mix subtil borne a 10 %
    {
        namespace ec = droz::boson::ecoute;
        std::array<ec::VueMusicien, ec::maxMusiciens> vues {};
        auto& m = vues[0].m;
        m.silence = 0;
        m.energie = 0.95f;
        m.attaquesParTemps = 4.0f;
        m.jeuDeduit = ec::Jeu::harmonique;
        m.certitudeChroma = 1.0f;
        const int la[] = { 9, 0, 4 }; // la mineur : la, do, mi + un peu de si, re, sol
        for (int n : la) m.chroma[(size_t) n] = 1.0f;
        m.chroma[2] = m.chroma[7] = m.chroma[11] = 0.4f;
        cosmo::Musiciens mu;
        cosmo::Musiciens::Courant c; // la mineur, densite et energie 50 %
        c.tonique = 2; c.mineur = false; // re majeur
        for (int i = 0; i < 20; ++i)
            mu.analyser (vues, 1, c, 0.2);
        verifier (mu.proposition (cosmo::Musiciens::tonalite) == cosmo::Musiciens::aucune, "oreille : pas de proposition avant 8 s");
        for (int i = 0; i < 40; ++i)
            mu.analyser (vues, 1, c, 0.2);
        verifier (mu.proposition (cosmo::Musiciens::tonalite) == 9 + 12, "oreille : propose la mineur apres 8 s");
        verifier (mu.proposition (cosmo::Musiciens::densite) >= 80, "oreille : propose plus de densite (doubles croches)");
        verifier (mu.proposition (cosmo::Musiciens::energie) >= 75, "oreille : propose plus d'energie");
        verifier (mu.decalageEnergie() > 0.05f && mu.decalageEnergie() <= 0.1f, "oreille : mix subtil pousse, 10 % au plus");
        mu.ignorer (cosmo::Musiciens::tonalite);
        for (int i = 0; i < 100; ++i)
            mu.analyser (vues, 1, c, 0.2);
        verifier (mu.proposition (cosmo::Musiciens::tonalite) == cosmo::Musiciens::aucune, "oreille : ignoree, se tait une minute");
        c.tonique = 9; c.mineur = true;
        for (int i = 0; i < 300; ++i)
            mu.analyser (vues, 1, c, 0.2);
        verifier (mu.proposition (cosmo::Musiciens::tonalite) == cosmo::Musiciens::aucune, "oreille : deja en la mineur, rien a proposer");
        m.silence = 1;
        for (int i = 0; i < 10; ++i)
            mu.analyser (vues, 1, c, 0.2);
        verifier (mu.actifs() == 0 && mu.decalageEnergie() == 0.0f && mu.proposition (cosmo::Musiciens::energie) == cosmo::Musiciens::aucune,
                  "oreille : musicien silencieux, rien ne bouge");
        verifier (cosmo::Musiciens::gammeMineure (1) && ! cosmo::Musiciens::gammeMineure (0) && cosmo::Musiciens::gammeMineure (2),
                  "oreille : couleur des gammes (eolien, ionien, dorien)");
    }

    std::printf ("%s\n", echecs == 0 ? "cosmogony moteur : tout passe" : "cosmogony moteur : ECHEC");
    return echecs == 0 ? 0 : 1;
}
