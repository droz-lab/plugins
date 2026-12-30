// Tests de la voix FX / Transitions (etape CF de la chaine 8 ; regles fx-passage, fx-montee, fx-impact, fx-retombee,
// fx-egal, fx-frappes ; test "fx"), et de sa suite (etape DB de la chaine 9 ; regles fx-echo, fx-coupure, fx-descente,
// fx-balayage).
#include "essais.h"

#include "compost/fx.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

using namespace compost;

namespace
{
int compter (const LigneRole& l, int hauteur, double a = -1.0e9, double b = 1.0e9)
{
    int n = 0;
    for (const auto& x : l.notes)
        if (x.hauteur == hauteur && x.debut >= a - 1.0e-9 && x.debut < b - 1.0e-9)
            ++n;
    return n;
}

const NoteRythmee* premiere (const LigneRole& l, int hauteur)
{
    for (const auto& x : l.notes)
        if (x.hauteur == hauteur)
            return &x;
    return nullptr;
}

// La forme electro de la base : intro, montee, drop, break, montee, drop, outro ; 8 mesures chacune, 4/4.
ContexteFx electro()
{
    ContexteFx c;
    double t = 0.0;
    for (const char* p : { "intro", "montee", "drop", "break", "montee", "drop", "outro" })
    {
        SectionFx s;
        s.debut = t;
        s.fin = t + 32.0;
        s.partie = p;
        c.sections.push_back (s);
        t += 32.0;
    }
    return c;
}

std::string recette (const std::string& fx, const std::string& sections)
{
    return R"({ "recette": 1, "tonique": "la", "mode": "eolien", "style": "rock-pop-folk", "tempo": 128, "graine": 3,
      "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": false },
      "sections": )" + sections + R"(, "voix": { "nombre": 4, "texture": "independantes" },
      "roles": { "basse": { "jeu": "tenue" }, "fx": )" + fx + " } }";
}
} // namespace

void essaisFx (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    // Passages (regle fx-passage).
    verifier (passageFx (energieFx ("couplet", -1), energieFx ("refrain", -1)) == PassageFx::montee, "fx : couplet -> refrain monte");
    verifier (passageFx (energieFx ("montee", -1), energieFx ("drop", -1)) == PassageFx::montee, "fx : montee -> drop monte");
    verifier (passageFx (energieFx ("drop", -1), energieFx ("break", -1)) == PassageFx::retombee, "fx : drop -> break retombe");
    verifier (passageFx (energieFx ("boucle", -1), energieFx ("boucle", -1)) == PassageFx::egal, "fx : une boucle est egale a elle-meme");

    // La forme electro en Transitions, montee 4 mesures.
    {
        ReglagesFx r;
        const auto f = composerFx (electro(), r);
        verifier (static_cast<bool> (f), "fx : la forme electro se compose");
        // intro -> montee, montee -> drop (x2), break -> montee : 4 montees ; drop -> break, drop -> outro : 2 retombees.
        verifier (f.montees == 4 && f.retombees == 2 && f.impacts == 4, "fx : 4 montees, 2 retombees, 4 impacts sur la forme electro ("
                                                                         + std::to_string (f.montees) + ", " + std::to_string (f.retombees) + ", "
                                                                         + std::to_string (f.impacts) + ")");
        // Impact sur le premier temps de chaque drop (64 et 160) ; coup inverse qui finit pile dessus.
        verifier (compter (f.ligne, noteImpact, 64.0, 64.5) == 1 && compter (f.ligne, noteImpact, 160.0, 160.5) == 1, "fx : un impact au premier temps de chaque drop");
        bool inverseFinit = false;
        for (const auto& x : f.ligne.notes)
            if (x.hauteur == noteInverse && std::abs (x.fin - 64.0) < 1.0e-9 && std::abs (x.debut - 60.0) < 1.0e-9)
                inverseFinit = true;
        verifier (inverseFinit, "fx : le coup inverse dure la derniere mesure et finit sur le drop");
        // Une partie "montee" est une montee entiere : le bruit montant dure ses 8 mesures.
        bool bruitEntier = false;
        for (const auto& x : f.ligne.notes)
            if (x.hauteur == noteBruitMontant && std::abs (x.debut - 32.0) < 1.0e-9 && std::abs (x.fin - 64.0) < 1.0e-9)
                bruitEntier = true;
        verifier (bruitEntier, "fx : la partie montee porte un bruit montant de bout en bout");
        // Montee ordinaire (intro -> montee) : 4 mesures, les dernieres de l'intro.
        bool bruitIntro = false;
        for (const auto& x : f.ligne.notes)
            if (x.hauteur == noteBruitMontant && std::abs (x.debut - 16.0) < 1.0e-9 && std::abs (x.fin - 32.0) < 1.0e-9)
                bruitIntro = true;
        verifier (bruitIntro, "fx : montee de 4 mesures a la fin de l'intro");
        // Retombee : bruit descendant 2 mesures au debut du break (96).
        verifier (compter (f.ligne, noteBruitDescendant, 96.0, 96.5) == 1, "fx : bruit descendant a l'entree du break");
        // Pas de roulement ni de montee tenue en Transitions.
        verifier (compter (f.ligne, noteRoulement) == 0 && compter (f.ligne, noteMontee) == 0, "fx : ni roulement ni montee tenue en Transitions");
        // Courbe : 0 avant la montee, monte, 127 juste avant le drop, 0 sur l'impact ; redescend au break.
        const auto* rp = f.rampes.data();
        const int nb = static_cast<int> (f.rampes.size());
        verifier (niveauFx (rp, nb, 8.0) == 0.0, "fx : courbe a 0 hors montee");
        verifier (niveauFx (rp, nb, 63.99) > 0.99, "fx : courbe au sommet juste avant le drop");
        verifier (niveauFx (rp, nb, 64.0) == 0.0, "fx : courbe a 0 sur l'impact");
        verifier (niveauFx (rp, nb, 40.0) < niveauFx (rp, nb, 56.0), "fx : la courbe monte pendant la montee");
        verifier (std::abs (niveauFx (rp, nb, 96.0) - 0.5) < 1.0e-9 && niveauFx (rp, nb, 103.9) < 0.01, "fx : la courbe retombe sur deux mesures au break, de mi-course");
        const auto m = messagesFx (f.rampes, 224.0);
        bool monotone = true;
        for (size_t i = 1; i < m.size(); ++i)
            if (m[i].date > 32.0 && m[i].date < 64.0 && m[i].valeur < m[i - 1].valeur)
                monotone = false;
        verifier (! m.empty() && m.front().date == 0.0 && monotone, "fx : messages de la courbe, montants pendant la montee");
        // Tri et bornes.
        bool trie = true, bornes = true;
        for (size_t i = 0; i < f.ligne.notes.size(); ++i)
        {
            const auto& x = f.ligne.notes[i];
            if (i > 0 && x.debut < f.ligne.notes[i - 1].debut)
                trie = false;
            if (x.hauteur < noteImpact || x.hauteur > noteBruitDescendant || x.fin <= x.debut || x.debut < 0.0 || x.fin > 224.0 + 1.0e-9)
                bornes = false;
        }
        verifier (trie && bornes && f.ligne.notes.size() == f.ligne.raisons.size(), "fx : frappes triees, dans la piece, 36 a 41, une raison chacune");
        // Deterministe.
        verifier (composerFx (electro(), r).ligne.notes == f.ligne.notes, "fx : meme forme, memes frappes");
    }

    // Plein : roulement qui double, montee tenue, crash de bruit apres l'impact.
    {
        ReglagesFx r;
        r.jeu = JeuFx::plein;
        r.montee = 4;
        ContexteFx c;
        c.sections.push_back ({ 0.0, 32.0, "couplet", -1.0 });
        c.sections.push_back ({ 32.0, 64.0, "refrain", -1.0 });
        const auto f = composerFx (c, r);
        // Fenetre 16 noires [16, 32) : 4 noires, 8 croches, 16 doubles, 32 triples.
        verifier (compter (f.ligne, noteRoulement, 16.0, 20.0) == 4 && compter (f.ligne, noteRoulement, 20.0, 24.0) == 8
                      && compter (f.ligne, noteRoulement, 24.0, 28.0) == 16 && compter (f.ligne, noteRoulement, 28.0, 32.0) == 32,
                  "fx : roulement en noires, croches, doubles, triples");
        const auto* a = premiere (f.ligne, noteRoulement);
        int derniere = 0;
        for (const auto& x : f.ligne.notes)
            if (x.hauteur == noteRoulement)
                derniere = x.force;
        verifier (a != nullptr && a->force < derniere, "fx : le roulement monte en force");
        verifier (compter (f.ligne, noteMontee, 16.0, 16.5) == 1 && compter (f.ligne, noteBruitDescendant, 32.0, 32.5) == 1,
                  "fx : montee tenue et crash de bruit apres l'impact");
    }

    // Discret : coup inverse et impact seulement ; rien a une retombee.
    {
        ReglagesFx r;
        r.jeu = JeuFx::discret;
        const auto f = composerFx (electro(), r);
        bool seuls = true;
        for (const auto& x : f.ligne.notes)
            if (x.hauteur != noteImpact && x.hauteur != noteInverse)
                seuls = false;
        verifier (seuls && f.rampes.empty() && compter (f.ligne, noteImpact) == 4, "fx : Discret, coups inverses et impacts seuls, sans courbe");
    }

    // Une boucle seule (le plugin, forme Boucle) : passage egal, un coup inverse discret en Transitions, rien en Discret.
    {
        ContexteFx c;
        c.sections.push_back ({ 0.0, 16.0, "boucle", -1.0 });
        c.precedente = c.suivante = "boucle";
        ReglagesFx r;
        const auto f = composerFx (c, r);
        verifier (f.ligne.notes.size() == 1 && f.ligne.notes[0].hauteur == noteInverse && f.ligne.notes[0].force == 72,
                  "fx : une boucle seule, un coup inverse discret");
        r.jeu = JeuFx::discret;
        verifier (composerFx (c, r).ligne.notes.empty(), "fx : une boucle seule en Discret, rien");
        // Fin du morceau : rien apres la derniere partie.
        ContexteFx fin;
        fin.sections.push_back ({ 0.0, 16.0, "refrain", -1.0 });
        fin.precedente = "couplet";
        r.jeu = JeuFx::transitions;
        const auto g = composerFx (fin, r);
        verifier (g.montees == 0 && g.impacts == 1, "fx : derniere partie, l'impact d'entree seulement");
    }

    // Montee plus longue que la partie : bornee a la partie.
    {
        ContexteFx c;
        c.sections.push_back ({ 0.0, 8.0, "couplet", -1.0 });
        c.sections.push_back ({ 8.0, 24.0, "refrain", -1.0 });
        ReglagesFx r;
        r.montee = 8;
        const auto f = composerFx (c, r);
        const auto* b = premiere (f.ligne, noteBruitMontant);
        verifier (b != nullptr && b->debut >= 0.0 && std::abs (b->fin - 8.0) < 1.0e-9, "fx : montee bornee a sa partie");
    }

    // La recette : roles.fx, export canal 8 avec sa courbe, rapport ; refus des valeurs hors bornes.
    const Base base = chargerBase (savoir);
    const std::string sections = R"([ { "nom": "Couplet", "partie": "couplet", "mesures": 4, "progression": [ "i", "VI", "III", "VII" ] },
                                      { "nom": "Refrain", "partie": "refrain", "mesures": 4, "progression": [ "i", "VI", "III", "VII" ] } ])";
    {
        const auto lu = lireRecette (base, recette (R"({ "jeu": "plein", "montee": 2, "cc": 74 })", sections));
        verifier (static_cast<bool> (lu), "fx : recette avec roles.fx lisible" + (lu ? std::string() : " (" + lu.erreur + ")"));
        if (lu)
        {
            const auto c = composer (base, *lu.valeur);
            verifier (static_cast<bool> (c) && ! c.fx.notes.empty() && ! c.rampesFx.empty(), "fx : la composition porte les frappes et la courbe");
            verifier (compter (c.fx, noteImpact, 16.0, 16.5) == 1, "fx : impact a l'entree du refrain (mesure 5)");
            const auto midi = exporterMidi (base, c);
            bool note8 = false, cc8 = false;
            for (size_t i = 0; i + 2 < midi.size(); ++i)
            {
                if (midi[i] == 0x97 && midi[i + 1] == noteImpact && midi[i + 2] > 0)
                    note8 = true;
                if (midi[i] == 0xB7 && midi[i + 1] == 74)
                    cc8 = true;
            }
            verifier (note8 && cc8, "fx : l'export joue les frappes et la courbe au canal 8");
            const auto t = rapport (base, c);
            verifier (t.find ("FX / Transitions") != std::string::npos && t.find ("Impact (36)") != std::string::npos, "fx : le rapport les decrit");
        }
        for (const char* faux : { R"({ "jeu": "fort" })", R"({ "montee": 3 })", R"({ "cc": 40 })", R"({ "volume": 1 })" })
            verifier (! lireRecette (base, recette (faux, sections)), std::string ("fx : recette refusee : ") + faux);
        const auto sans = lireRecette (base, recette (R"({ "cc": 0 })", sections));
        if (sans)
        {
            const auto c = composer (base, *sans.valeur);
            const auto midi = exporterMidi (base, c);
            bool cc8 = false;
            for (size_t i = 0; i + 2 < midi.size(); ++i)
                if (midi[i] == 0xB7)
                    cc8 = true;
            verifier (! cc8, "fx : cc 0, pas de courbe a l'export");
        }
    }

    // ---- Etape DB (chaine 9) : echo, coupure, descente de 808, balayage. Chacun en option, coupe par defaut. ----
    // Tout coupe : les frappes et la courbe de l'etape CF, a la note pres, dans les trois jeux.
    {
        bool memes = true, aucune = true;
        for (int j = 0; j < 3; ++j)
        {
            ReglagesFx r;
            r.jeu = static_cast<JeuFx> (j);
            const auto f = composerFx (electro(), r);
            for (const auto& x : f.ligne.notes)
                aucune = aucune && x.hauteur <= noteBruitDescendant;
            memes = memes && f.coupures.empty() && f.echos == 0 && f.descentes == 0 && f.balayages == 0;
        }
        verifier (memes && aucune && ! ReglagesFx {}.echo && ! ReglagesFx {}.coupure && ! ReglagesFx {}.descente && ! ReglagesFx {}.balayage,
                  "fx DB : options coupees par defaut, aucune frappe 42 a 45, aucune coupure");
        verifier (nbFrappesFx == 10 && std::string (nomFrappeFx (noteEcho)) == "Echo" && std::string (nomFrappeFx (noteCoupure)) == "Coupure"
                      && std::string (nomFrappeFx (noteDescente)) == "Descente" && std::string (nomFrappeFx (noteBalayage)) == "Balayage"
                      && nomFrappeFx (46) == nullptr && std::string (nomFrappeFx (noteImpact)) == "Impact",
                  "fx DB : dix frappes nommees (36 a 45)");
    }
    // Une option ne change rien aux autres frappes ni, sauf le balayage, a la courbe.
    {
        ReglagesFx r;
        r.jeu = JeuFx::plein;
        const auto avant = composerFx (electro(), r);
        bool ok = true;
        for (int k = 0; k < 4; ++k)
        {
            auto r2 = r;
            (k == 0 ? r2.echo : k == 1 ? r2.coupure : k == 2 ? r2.descente : r2.balayage) = true;
            auto f = composerFx (electro(), r2);
            std::vector<NoteRythmee> reste;
            for (const auto& x : f.ligne.notes)
                if (x.hauteur <= noteBruitDescendant)
                    reste.push_back (x);
            ok = ok && reste == avant.ligne.notes && f.ligne.raisons.size() == f.ligne.notes.size() && (k == 3 || f.rampes == avant.rampes);
        }
        verifier (ok, "fx DB : une option allumee laisse les frappes 36 a 41 et la courbe telles quelles");
    }
    // Echo (regle fx-echo) : une frappe 42 par partie, sur le 3e temps de sa derniere mesure (4/4), tenue jusqu'au bout.
    {
        ReglagesFx r;
        r.echo = true;
        const auto c = electro();
        const auto f = composerFx (c, r);
        bool places = true;
        for (const auto& s : c.sections)
        {
            int n = 0;
            for (const auto& x : f.ligne.notes)
                if (x.hauteur == noteEcho && std::abs (x.debut - (s.fin - 2.0)) < 1.0e-9 && std::abs (x.fin - s.fin) < 1.0e-9)
                    ++n;
            places = places && n == 1;
        }
        verifier (places && compter (f.ligne, noteEcho) == 7 && f.echos == 7, "fx DB : echo sur le 3e temps de la derniere mesure de chaque partie");
        verifier (std::abs (tempsEchoFx (4.0) - 2.0) < 1.0e-9 && std::abs (tempsEchoFx (3.0)) < 1.0e-9 && std::abs (tempsEchoFx (6.0) - 3.0) < 1.0e-9
                      && std::abs (tempsEchoFx (5.0) - 2.0) < 1.0e-9 && std::abs (tempsEchoFx (2.0)) < 1.0e-9,
                  "fx DB : temps de l'echo selon la mesure (4/4 : 3e temps ; 3/4 : 1er ; 12/8 : 3e temps pointe)");
        ContexteFx trois;
        trois.mesure = 3.0;
        trois.sections.push_back ({ 0.0, 12.0, "couplet", -1.0 });
        const auto g = composerFx (trois, r);
        const auto* e = premiere (g.ligne, noteEcho);
        verifier (e != nullptr && std::abs (e->debut - 9.0) < 1.0e-9 && std::abs (e->fin - 12.0) < 1.0e-9, "fx DB : echo en 3/4, premier temps de la derniere mesure");
    }
    // Coupure (regle fx-coupure) : la derniere mesure avant une partie plus forte, frappe 43 tenue ; rien ailleurs.
    {
        ReglagesFx r;
        r.coupure = true;
        const auto f = composerFx (electro(), r);
        // electro : intro -> montee, montee -> drop, break -> montee, montee -> drop : quatre montees.
        bool ok = f.coupures.size() == 4 && f.montees == 4 && compter (f.ligne, noteCoupure) == 4;
        for (const auto& cp : f.coupures)
        {
            bool frappe = false;
            for (const auto& x : f.ligne.notes)
                frappe = frappe || (x.hauteur == noteCoupure && std::abs (x.debut - cp.debut) < 1.0e-9 && std::abs (x.fin - cp.fin) < 1.0e-9);
            ok = ok && frappe && std::abs (cp.fin - cp.debut - 4.0) < 1.0e-9 && std::abs (std::fmod (cp.fin, 32.0)) < 1.0e-9;
        }
        verifier (ok, "fx DB : coupure d'une mesure avant chaque partie plus forte, frappe 43 tenue");
        ContexteFx court;
        court.sections.push_back ({ 0.0, 4.0, "couplet", -1.0 });
        court.sections.push_back ({ 4.0, 20.0, "refrain", -1.0 });
        verifier (composerFx (court, r).coupures.empty(), "fx DB : pas de coupure dans une partie d'une seule mesure (elle se tairait entiere)");
        ContexteFx egal;
        egal.sections.push_back ({ 0.0, 32.0, "boucle", -1.0 });
        egal.precedente = egal.suivante = "boucle";
        verifier (composerFx (egal, r).coupures.empty() && compter (composerFx (egal, r).ligne, noteCoupure) == 0, "fx DB : pas de coupure entre parties egales");
        // couperLigne : une note attaquee dans la coupure tombe, une note qui deborde s'arrete a son debut.
        LigneRole l;
        const auto note = [&l] (double d, double fn, int h)
        {
            NoteRythmee n;
            n.debut = d;
            n.fin = fn;
            n.hauteur = h;
            l.notes.push_back (n);
            l.raisons.push_back ("r" + std::to_string (h));
        };
        note (0.0, 4.0, 60);
        note (10.0, 14.0, 61); // deborde : s'arrete a 12
        note (12.0, 13.0, 62); // dedans : tombe
        note (15.5, 17.0, 63); // dedans : tombe
        note (16.0, 18.0, 64); // a la fin de la coupure : joue
        note (8.0, 30.0, 65);  // traverse : s'arrete a 12
        auto intacte = l;
        couperLigne (intacte, {});
        couperLigne (l, { { 12.0, 16.0 } });
        verifier (intacte.notes.size() == 6 && l.notes.size() == 4 && l.raisons.size() == 4 && l.notes[1].hauteur == 61
                      && std::abs (l.notes[1].fin - 12.0) < 1.0e-9 && l.notes[2].hauteur == 64 && l.raisons[2] == "r64"
                      && l.notes[3].hauteur == 65 && std::abs (l.notes[3].fin - 12.0) < 1.0e-9,
                  "fx DB : couperLigne (attaque dans la coupure : tombe ; debordement : arrete ; sans coupure : intacte)");
    }
    // Descente (regle fx-descente) : frappe 44 au premier temps de chaque partie plus forte, une mesure.
    {
        ReglagesFx r;
        r.jeu = JeuFx::discret;
        r.descente = true;
        const auto f = composerFx (electro(), r);
        bool ok = f.descentes == 4 && f.impacts == 4 && compter (f.ligne, noteDescente) == 4;
        for (const auto& x : f.ligne.notes)
            if (x.hauteur == noteDescente)
                ok = ok && std::abs (std::fmod (x.debut, 32.0)) < 1.0e-9 && std::abs (x.fin - x.debut - 4.0) < 1.0e-9
                     && compter (f.ligne, noteImpact, x.debut, x.debut + 0.1) == 1;
        verifier (ok, "fx DB : descente sur chaque impact (jeu Discret compris), tenue une mesure");
    }
    // Balayage (regle fx-balayage) : parties de 16 mesures ou plus, 8 mesures toutes les 8, hors de la montee ; la
    // courbe monte 4 mesures et redescend 4 ; aucun impact de plus.
    {
        ReglagesFx r;
        r.balayage = true;
        verifier (composerFx (electro(), r).balayages == 0 && compter (composerFx (electro(), r).ligne, noteBalayage) == 0,
                  "fx DB : pas de balayage dans des parties de 8 mesures");
        ContexteFx c;
        c.sections.push_back ({ 0.0, 64.0, "couplet", -1.0 });    // 16 mesures, puis plus fort : montee de 4 mesures
        c.sections.push_back ({ 64.0, 192.0, "refrain", -1.0 });  // 32 mesures, fin du morceau
        const auto sans = composerFx (c, ReglagesFx {});
        const auto f = composerFx (c, r);
        // Couplet : la tranche 0 a 32 ; la tranche 32 a 64 touche la montee (48 a 64) : pas de balayage. Refrain : quatre.
        bool ok = f.balayages == 5 && compter (f.ligne, noteBalayage) == 5 && f.impacts == sans.impacts;
        for (const double b0 : { 0.0, 64.0, 96.0, 128.0, 160.0 })
        {
            bool frappe = false;
            for (const auto& x : f.ligne.notes)
                frappe = frappe || (x.hauteur == noteBalayage && std::abs (x.debut - b0) < 1.0e-9 && std::abs (x.fin - b0 - 32.0) < 1.0e-9);
            const auto* rp = f.rampes.data();
            const int nb = static_cast<int> (f.rampes.size());
            const double n0 = niveauFx (rp, nb, b0 + (b0 == 64.0 ? 9.0 : 0.0)); // au refrain, l'impact et la retombee sont passes a 9 noires
            ok = ok && frappe && niveauFx (rp, nb, b0 + 16.0) > 0.999 && niveauFx (rp, nb, b0 + 31.9) < 0.01 && n0 < 0.35
                 && niveauFx (rp, nb, b0 + 8.0) < niveauFx (rp, nb, b0 + 12.0) && niveauFx (rp, nb, b0 + 20.0) > niveauFx (rp, nb, b0 + 24.0);
        }
        verifier (ok, "fx DB : balayage de 8 mesures toutes les 8, hors de la montee, courbe en aller-retour, sans impact");
        // 15 mesures : pas de balayage ; 16 mesures sans montee : deux.
        ContexteFx quinze;
        quinze.sections.push_back ({ 0.0, 60.0, "couplet", -1.0 });
        ContexteFx seize;
        seize.sections.push_back ({ 0.0, 64.0, "couplet", -1.0 });
        verifier (composerFx (quinze, r).balayages == 0 && composerFx (seize, r).balayages == 2, "fx DB : balayage a partir de 16 mesures");
        const auto messages = messagesFx (f.rampes, 192.0);
        int sommets = 0;
        for (const auto& m : messages)
            sommets += m.valeur == 127 ? 1 : 0;
        verifier (sommets >= 5, "fx DB : la courbe du balayage atteint 127 a chaque sommet");
    }
    // Les quatre ensemble, en Plein : au plus 256 frappes par partie (le plugin en garde 512), deterministe.
    {
        ReglagesFx r;
        r.jeu = JeuFx::plein;
        r.montee = 8;
        r.echo = r.coupure = r.descente = r.balayage = true;
        ContexteFx c;
        double t = 0.0;
        for (const char* p : { "intro", "couplet", "refrain", "break", "montee", "drop" })
        {
            c.sections.push_back ({ t, t + 128.0, p, -1.0 }); // 32 mesures : le plus long cycle du plugin
            t += 128.0;
        }
        c.precedente = "drop";
        c.suivante = "intro";
        const auto f = composerFx (c, r);
        int pire = 0;
        for (const auto& s : c.sections)
        {
            int n = 0;
            for (const auto& x : f.ligne.notes)
                n += x.debut >= s.debut - 1.0e-9 && x.debut < s.fin - 1.0e-9 ? 1 : 0;
            pire = std::max (pire, n);
        }
        verifier (pire <= 256 && static_cast<bool> (f) && composerFx (c, r).ligne.notes == f.ligne.notes && composerFx (c, r).rampes == f.rampes
                      && composerFx (c, r).coupures == f.coupures,
                  "fx DB : les quatre options en Plein, au plus 256 frappes par partie de 32 mesures, deterministe (" + std::to_string (pire) + ")");
    }
    // La recette : les quatre options lues ; la coupure fait taire basse et accords, pas la batterie ; rapport.
    {
        const std::string longues = R"([ { "nom": "Couplet", "partie": "couplet", "mesures": 4, "progression": [ "i", "VI", "III", "VII" ] },
                                          { "nom": "Refrain", "partie": "refrain", "mesures": 4, "progression": [ "i", "VI", "III", "VII" ] } ])";
        const auto avec = [&] (const std::string& fx)
        {
            std::string r = recette (fx, longues);
            const std::string cle = R"("basse": { "jeu": "tenue" },)";
            const auto p = r.find (cle);
            if (p != std::string::npos)
                r.replace (p, cle.size(), R"("basse": { "jeu": "croches" }, "batterie": { "patron": "batterie-rock" },)");
            return r;
        };
        const auto luSans = lireRecette (base, avec (R"({ "jeu": "transitions" })"));
        const auto lu = lireRecette (base, avec (R"({ "jeu": "transitions", "echo": true, "coupure": true, "descente": true, "balayage": true })"));
        verifier (static_cast<bool> (lu) && static_cast<bool> (luSans), "fx DB : recette avec les quatre options lisible" + (lu ? std::string() : " (" + lu.erreur + ")"));
        if (lu && luSans)
        {
            const auto& rf = lu.valeur->roles.reglagesFx;
            const auto& rs = luSans.valeur->roles.reglagesFx;
            verifier (rf.echo && rf.coupure && rf.descente && rf.balayage && ! rs.echo && ! rs.coupure && ! rs.descente && ! rs.balayage,
                      "fx DB : options lues, absentes = coupees");
            const auto c = composer (base, *lu.valeur);
            const auto s = composer (base, *luSans.valeur);
            verifier (static_cast<bool> (c) && static_cast<bool> (s) && c.coupuresFx.size() == 1 && s.coupuresFx.empty()
                          && std::abs (c.coupuresFx[0].debut - 12.0) < 1.0e-9 && std::abs (c.coupuresFx[0].fin - 16.0) < 1.0e-9,
                      "fx DB : la composition porte la coupure (mesure 4, avant le refrain)");
            const auto dans = [] (const LigneRole& l) { int n = 0; for (const auto& x : l.notes) n += x.fin > 12.0 + 1.0e-9 && x.debut < 16.0 - 1.0e-9 ? 1 : 0; return n; };
            verifier (dans (s.basse) > 0 && dans (c.basse) == 0 && dans (c.batterie) > 0 && c.batterie.notes == s.batterie.notes
                          && c.basse.notes.size() < s.basse.notes.size(),
                      "fx DB : pendant la coupure la basse se tait, la batterie joue comme avant");
            verifier (compter (c.fx, noteEcho) == 2 && compter (c.fx, noteCoupure) == 1 && compter (c.fx, noteDescente) == 1 && compter (c.fx, noteBalayage) == 0,
                      "fx DB : frappes 42 (deux parties), 43 et 44 (un refrain), pas de 45 (parties de 4 mesures)");
            // A l'export : aucune note des canaux 1 (basse) et 2 (accords) ne sonne dans la coupure ; les canaux 8 et 10 oui.
            const auto sonneDans = [&] (const std::vector<std::uint8_t>& midi, int canal)
            {
                // Lecture simple des pistes : temps absolu en tics, notes du canal qui sonnent entre 12 et 16 noires.
                const auto mot = [&] (size_t i, int n) { std::uint32_t v = 0; for (int k = 0; k < n; ++k) v = (v << 8) | midi[i + static_cast<size_t> (k)]; return v; };
                const double tpn = static_cast<double> (mot (12, 2));
                int n = 0;
                size_t i = 14;
                while (i + 8 <= midi.size())
                {
                    const size_t fin = i + 8 + mot (i + 4, 4);
                    size_t p = i + 8;
                    std::uint32_t t = 0;
                    std::uint8_t statut = 0;
                    std::vector<std::pair<int, std::uint32_t>> ouvertes;
                    while (p < fin)
                    {
                        std::uint32_t d = 0;
                        while (midi[p] & 0x80)
                            d = (d << 7) | (midi[p++] & 0x7F);
                        d = (d << 7) | midi[p++];
                        t += d;
                        if (midi[p] == 0xFF)
                        {
                            const size_t l = midi[p + 2];
                            p += 3 + l;
                            continue;
                        }
                        if (midi[p] == 0xF0)
                        {
                            ++p;
                            std::uint32_t l = 0;
                            while (midi[p] & 0x80)
                                l = (l << 7) | (midi[p++] & 0x7F);
                            l = (l << 7) | midi[p++];
                            p += l;
                            continue;
                        }
                        if (midi[p] & 0x80)
                            statut = midi[p++];
                        const int type = statut & 0xF0, ca = (statut & 0x0F) + 1;
                        const int a = midi[p++];
                        const int b = type == 0xC0 || type == 0xD0 ? 0 : midi[p++];
                        const double noires = t / tpn;
                        if (ca != canal)
                            continue;
                        if (type == 0x90 && b > 0)
                        {
                            ouvertes.push_back ({ a, t });
                            if (noires >= 12.0 - 1.0e-6 && noires < 16.0 - 1.0e-6)
                                ++n;
                        }
                        else if (type == 0x80 || (type == 0x90 && b == 0))
                        {
                            for (auto it = ouvertes.begin(); it != ouvertes.end(); ++it)
                                if (it->first == a)
                                {
                                    if (it->second / tpn < 12.0 - 1.0e-6 && noires > 12.0 + 1.0e-6)
                                        ++n; // attaquee avant, sonne encore dans la coupure
                                    ouvertes.erase (it);
                                    break;
                                }
                        }
                    }
                    i = fin;
                }
                return n;
            };
            const auto midi = exporterMidi (base, c);
            const auto midiSans = exporterMidi (base, s);
            verifier (! midi.empty() && sonneDans (midiSans, 1) > 0 && sonneDans (midiSans, 2) > 0 && sonneDans (midi, 1) == 0 && sonneDans (midi, 2) == 0
                          && sonneDans (midi, 10) > 0 && sonneDans (midi, 10) == sonneDans (midiSans, 10) && sonneDans (midi, 8) > 0,
                      "fx DB : a l'export, basse et accords muets dans la coupure, batterie et FX presents ("
                          + std::to_string (sonneDans (midi, 1)) + " " + std::to_string (sonneDans (midi, 2)) + " " + std::to_string (sonneDans (midi, 10)) + ")");
            const auto t = rapport (base, c);
            const auto ts = rapport (base, s);
            verifier (t.find ("options : echo, coupure, descente, balayage") != std::string::npos && t.find ("Echo (42)") != std::string::npos
                          && t.find ("Coupure (43)") != std::string::npos && t.find ("Descente (44)") != std::string::npos
                          && t.find ("1 mesure(s) coupee(s)") != std::string::npos && ts.find ("options :") == std::string::npos,
                      "fx DB : le rapport dit les options et les frappes 42 a 44 ; sans option, pas de ligne en plus");
        }
        for (const char* faux : { R"({ "echo": 1 })", R"({ "coupure": "oui" })", R"({ "balayages": true })" })
            verifier (! lireRecette (base, recette (faux, longues)), std::string ("fx DB : recette refusee : ") + faux);
    }
}
