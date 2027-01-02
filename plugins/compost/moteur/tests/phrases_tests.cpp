// Tests des phrases ecrites (regle phrase-lecture ; savoir/motifs/phrases.json ; test "phrases").
#include "essais.h"

#include "compost/lignes.h"
#include "compost/motifs.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <vector>

using namespace compost;

namespace
{
Composition faire (const Base& base, const std::string& roles, const std::string& mode = "phrygien",
                   const std::string& progression = R"("i", "i", "i", "i")", const std::string& mesure = "4/4", std::string* erreur = nullptr)
{
    const auto lu = lireRecette (base, R"({ "recette": 1, "tonique": "la", "mode": ")" + mode + R"(", "style": "electro", "tempo": 160, "graine": 7,
      "mesure": ")" + mesure + R"(", "harmonie": { "sons": 3, "accords_par_mesure": 1, "boucle": true },
      "sections": [ { "nom": "A", "mesures": 4, "progression": [ )" + progression + R"( ] } ],
      "voix": { "nombre": 4, "texture": "fusion" }, "roles": { )" + roles + " } }");
    Composition c;
    if (! lu)
        c.erreur = lu.erreur.empty() ? "recette illisible" : lu.erreur;
    else
        c = composer (base, *lu.valeur);
    if (erreur != nullptr)
        *erreur = c.erreur;
    return c;
}

const LigneRole& ligne (const Composition& c, const std::string& role)
{
    return role == "basse" ? c.basse : role == "arpege" ? c.arpege : role == "melodie" ? c.melodie : c.contrechant;
}

bool a (const LigneRole& l, double debut, double fin, int classe, int force)
{
    return std::any_of (l.notes.begin(), l.notes.end(), [&] (const NoteRythmee& n) {
        return std::abs (n.debut - debut) < 1.0e-9 && std::abs (n.fin - fin) < 1.0e-9 && n.hauteur % 12 == classe && n.force == force;
    });
}
}

void essaisPhrases (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const Base base = chargerBase (savoir);
    verifier (base.valide() && base.phrases.size() >= 24, "phrases : la base se charge, avec ses phrases");
    if (! base.valide() || base.phrases.empty())
        return;

    // 1. Chaque phrase : sa notice, puis, jouee en boucle sur quatre mesures d'un seul accord, des notes du mode, dans un
    // registre tenable, sans deux fois la meme hauteur a la fois, et autant de tours que prevu.
    const std::set<int> phrygien { 9, 10, 0, 2, 4, 5, 7 };
    for (const auto& f : base.phrases)
    {
        const auto* n = base.trouver (f.id);
        verifier (n != nullptr && n->test == "phrases" && ! n->signe.empty() && base.phraseDeNumero (f.numero) == &f, "phrases : " + f.id + " a sa notice et son numero");
        const auto c = faire (base, "\"" + f.role + R"(": { "ecrite": ")" + f.id + "\" }");
        const auto& l = ligne (c, f.role);
        verifier (static_cast<bool> (c) && l.notes.size() == f.notes.size() * static_cast<size_t> (4 / f.mesures), "phrases : " + f.id + " joue tous ses tours " + c.erreur);
        bool mode = true, seule = true, registre = true;
        int bas = 127, haut = 0;
        for (size_t i = 0; i < l.notes.size(); ++i)
        {
            bas = std::min (bas, l.notes[i].hauteur);
            haut = std::max (haut, l.notes[i].hauteur);
            mode = mode && phrygien.count (l.notes[i].hauteur % 12) == 1;
            registre = registre && l.notes[i].fin <= 16.0 + 1.0e-9;
            for (size_t j = i + 1; j < l.notes.size(); ++j)
                seule = seule && (l.notes[j].hauteur != l.notes[i].hauteur || l.notes[j].debut >= l.notes[i].fin - 1.0e-9);
        }
        verifier (mode && seule && registre, "phrases : " + f.id + " reste dans le mode, sans doublon, sans depasser la fin");
        verifier (haut - bas <= 24 && bas >= (f.role == "basse" ? 28 : 40) && haut <= (f.role == "basse" ? 55 : 84), "phrases : " + f.id + " dans son registre");
        // 2. Le kick porte chaque temps en psy et en tekno : la basse n'y attaque pas et n'y tient pas.
        if (f.role == "basse")
        {
            bool libre = true;
            for (const auto& note : l.notes)
            {
                const double temps = std::floor (note.debut + 1.0e-9);
                libre = libre && note.debut - temps > 0.2 && note.fin <= temps + 1.0 + 1.0e-9;
            }
            verifier (libre, "phrases : " + f.id + " laisse le kick seul sur le temps");
        }
    }

    // 3. Lecture exacte d'une phrase : dates, tenue, accent, note douce, glisse (chevauchement), octave.
    {
        const auto c = faire (base, R"("arpege": { "ecrite": "phrase-tekno-acide-tournante" }, "basse": { "ecrite": "phrase-groovy-basse-trous" })");
        verifier (a (c.arpege, 0.0, 0.25, 9, forceAccent) && a (c.arpege, 0.25, 0.5, 9, forceAttaque), "phrases : accent puis attaque");
        verifier (a (c.arpege, 0.75, 1.125, 9, forceAttaque), "phrases : le glisse chevauche la note suivante de la moitie de sa duree");
        verifier (a (c.arpege, 1.5, 1.75, 10, forceAccent), "phrases : le deuxieme degre du phrygien est un demi-ton au-dessus");
        verifier (a (c.basse, 1.25, 1.5, 9, forceDouce), "phrases : note douce");
        verifier (a (c.basse, 7.25, 7.5, 7, forceAttaque), "phrases : la septieme d'en dessous, deuxieme mesure");
        const auto cc = faire (base, R"("basse": { "ecrite": "phrase-tekno-basse-trois-notes" })");
        verifier (a (cc.basse, 0.5, 1.0, 9, forceAccent) && a (cc.basse, 8.5, 9.0, 0, forceAccent), "phrases : tenue d'une croche, tierce a la troisieme mesure");
    }
    // 4. Les degres suivent l'accord : sur V majeur, la tierce est celle de l'accord, pas celle du mode.
    {
        const auto c = faire (base, R"("arpege": { "ecrite": "phrase-groovy-sequence-sauts" })", "eolien", R"("i", "V", "iv", "i")");
        verifier (a (c.arpege, 1.25, 1.5, 0, forceAttaque), "phrases : tierce mineure sur i");
        verifier (static_cast<bool> (c) && a (c.arpege, 4.0 + 2.5, 4.0 + 2.75, 8, forceAttaque), "phrases : tierce majeure sur V " + c.erreur);
    }
    // 5. Hors 4 temps, le role reprend son jeu calcule ; une phrase d'un autre role est refusee avec le nom du champ.
    {
        const std::string trois = R"("i", "i", "i", "i")";
        const auto ecrite = faire (base, R"("arpege": { "ecrite": "phrase-tekno-pompe" })", "phrygien", trois, "3/4");
        const auto calculee = faire (base, R"("arpege": {})", "phrygien", trois, "3/4");
        verifier (static_cast<bool> (ecrite) && ecrite.arpege.notes.size() == calculee.arpege.notes.size(), "phrases : en 3/4, le jeu calcule " + ecrite.erreur);
        std::string e;
        faire (base, R"("basse": { "ecrite": "phrase-tekno-pompe" })", "phrygien", trois, "4/4", &e);
        verifier (e.find ("roles.basse.ecrite") != std::string::npos, "phrases : une phrase d'un autre role est refusee (" + e + ")");
    }
}
