// Tests de la voix FX / Transitions (etape CF de la chaine 8 ; regles fx-passage, fx-montee, fx-impact, fx-retombee,
// fx-egal, fx-frappes ; test "fx").
#include "essais.h"

#include "compost/fx.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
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
}
