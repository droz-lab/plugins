// Tests du contrechant (etape AO de la chaine 6 ; regles contrechant-rythme, contrechant-mouvement,
// contrechant-notes-guides, contrechant-registre, contrechant-critique ; test "contrechant").
#include "essais.h"

#include "compost/critique.h"
#include "compost/lignes.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace compost;

namespace
{
std::string recette (const std::string& contrechant, const std::string& m = R"("melodie": { "densite": "croches" }, )",
                     const std::string& racine = "")
{
    return std::string (R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 120, "graine": 7,
      "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true },
      "sections": [ { "nom": "A", "mesures": 8, "progression": [ "I", "vi", "IV", "V", "I", "vi", "ii", "V" ] } ],
      "voix": { "nombre": 4, "texture": "independantes" }, )")
           + racine + "\"roles\": { \"basse\": { \"jeu\": \"tenue\" }, " + m + "\"contrechant\": " + contrechant + " } }";
}

Composition faire (const Base& base, const std::string& json, std::string* erreur = nullptr)
{
    const auto lu = lireRecette (base, json);
    if (! lu)
    {
        if (erreur != nullptr)
            *erreur = lu.erreur;
        Composition vide;
        vide.erreur = lu.erreur.empty() ? "recette illisible" : lu.erreur;
        return vide;
    }
    auto c = composer (base, *lu.valeur);
    if (! c && erreur != nullptr)
        *erreur = c.erreur;
    return c;
}

int sonneA (const LigneRole& l, double t)
{
    int h = -1;
    for (const auto& n : l.notes)
        if (n.debut <= t + 1.0e-9 && t < n.fin - 1.0e-9)
            h = n.hauteur;
    return h;
}

bool attaqueDans (const LigneRole& l, double a, double b)
{
    for (const auto& n : l.notes)
        if (n.debut >= a - 1.0e-9 && n.debut < b - 1.0e-9)
            return true;
    return false;
}
}

void essaisContrechant (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const Base base = chargerBase (savoir);
    verifier (base.valide(), "contrechant : base chargee");
    if (! base.valide())
        return;
    for (const char* id : { "contrechant-rythme", "contrechant-mouvement", "contrechant-notes-guides", "contrechant-registre",
                            "contrechant-critique" })
        verifier (base.trouver (id) != nullptr, std::string ("contrechant : regle ") + id + " dans la base");

    // Recette : lecture et erreurs.
    {
        std::string e;
        verifier (! faire (base, recette (R"({ "jeu": "fugue" })"), &e) && e.find ("roles.contrechant.jeu") != std::string::npos,
                  "contrechant : jeu inconnu refuse, le message nomme le champ (" + e + ")");
        e.clear();
        verifier (! faire (base, recette (R"({ "contraire": 2 })"), &e) && e.find ("roles.contrechant.contraire") != std::string::npos,
                  "contrechant : contraire hors de 0 a 1 refuse (" + e + ")");
        e.clear();
        verifier (! faire (base, recette (R"({ "couleur": 1 })"), &e) && e.find ("roles.contrechant") != std::string::npos,
                  "contrechant : champ inconnu refuse (" + e + ")");
        const auto c = faire (base, recette ("{}"), &e);
        verifier (static_cast<bool> (c) && ! c.contrechant.notes.empty(), "contrechant : {} donne une ligne (" + e + ")");
        const auto seul = faire (base, R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 120,
          "graine": 7, "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true },
          "sections": [ { "nom": "A", "mesures": 4, "progression": [ "I", "vi", "IV", "V" ] } ], "roles": { "contrechant": {} } })", &e);
        verifier (static_cast<bool> (seul) && seul.contrechant.notes.size() >= 4, "contrechant : sans melodie, une ligne de notes guides (" + e + ")");
    }

    for (const char* place : { "dessous", "dessus" })
        for (const char* jeu : { "longues", "complementaire", "reponse" })
        {
            const std::string nom = std::string ("contrechant ") + jeu + " " + place + " : ";
            std::string e;
            const auto c = faire (base, recette (std::string (R"({ "jeu": ")") + jeu + R"(", "place": ")" + place + R"(" })"), &e);
            verifier (static_cast<bool> (c), nom + "compose (" + e + ")");
            if (! c)
                continue;
            const auto& l = c.contrechant;
            verifier (! l.notes.empty() && l.notes.size() == l.raisons.size(), nom + "des notes, une raison chacune");
            // Monophonique, dans l'ordre, au-dessus de la basse.
            bool ordre = true, auDessusBasse = true, croise = false, raisons = true;
            for (size_t i = 0; i < l.notes.size(); ++i)
            {
                const auto& n = l.notes[i];
                if (i > 0 && n.debut < l.notes[i - 1].fin - 1.0e-9)
                    ordre = false;
                const int b = sonneA (c.basse, n.debut);
                if (b >= 0 && n.hauteur <= b)
                    auDessusBasse = false;
                const int m = sonneA (c.melodie, n.debut);
                if (m >= 0 && (std::string (place) == "dessous" ? n.hauteur > m : n.hauteur < m))
                    croise = true;
                if (l.raisons[i].rfind ("contrechant-", 0) != 0)
                    raisons = false;
            }
            verifier (ordre, nom + "une note a la fois");
            verifier (auDessusBasse, nom + "toujours au-dessus de la basse");
            verifier (! croise, nom + "jamais de l'autre cote de la melodie a une attaque");
            verifier (raisons, nom + "chaque raison nomme une regle contrechant-*");
            // Aucune quinte ni octave parallele (erreur) contre la melodie ou la basse.
            int erreurs = 0;
            for (const auto& v : l.verdicts)
                erreurs += v.gravite == Gravite::erreur ? 1 : 0;
            verifier (erreurs == 0, nom + "aucune erreur du critique (" + std::to_string (erreurs) + ")");
            // Le jeu.
            if (std::string (jeu) == "longues")
            {
                bool parCase = true;
                for (const auto& n : l.notes)
                    if (std::abs (n.debut / 4.0 - std::round (n.debut / 4.0)) > 1.0e-6)
                        parCase = false;
                verifier (parCase, nom + "une attaque seulement aux changements d'accord");
            }
            if (std::string (jeu) == "complementaire")
            {
                // Chaque attaque hors d'un debut de case tombe sur un temps ou la melodie n'attaque pas.
                bool comp = true;
                for (const auto& n : l.notes)
                    if (std::abs (n.debut / 4.0 - std::round (n.debut / 4.0)) > 1.0e-6 && attaqueDans (c.melodie, n.debut, n.debut + 1.0))
                        comp = false;
                verifier (comp, nom + "il ne bouge que quand la melodie tient");
            }
            if (std::string (jeu) == "reponse")
            {
                // Il ne joue jamais sur une attaque de la melodie (sauf repli sur les notes longues, dit en remarque).
                bool replie = false;
                for (const auto& r : l.remarques)
                    replie = replie || r.find ("notes longues a la place") != std::string::npos;
                bool rep = true;
                for (const auto& n : l.notes)
                    for (const auto& m : c.melodie.notes)
                        if (std::abs (m.debut - n.debut) < 1.0e-9)
                            rep = false;
                verifier (replie || rep, nom + "il repond dans les silences et notes longues de la melodie");
            }
        }

    // Notes guides : en Longues, la plupart des notes sont la tierce ou la septieme de l'accord.
    {
        const auto c = faire (base, recette (R"({ "jeu": "longues" })"));
        int guides = 0;
        for (const auto& r : c.contrechant.raisons)
            guides += r.find ("tierce") != std::string::npos || r.find ("septieme") != std::string::npos ? 1 : 0;
        verifier (c && guides * 2 >= static_cast<int> (c.contrechant.notes.size()),
                  "contrechant : en Longues, au moins la moitie des notes sont des notes guides (" + std::to_string (guides) + "/"
                      + std::to_string (c.contrechant.notes.size()) + ")");
    }

    // Mouvement contraire : avec contraire 1, plus de contraires que de directs ; contraire 0 en donne moins ou autant.
    {
        const auto fort = faire (base, recette (R"({ "jeu": "complementaire", "contraire": 1 })", R"("melodie": { "densite": "noires" }, )"));
        const auto nul = faire (base, recette (R"({ "jeu": "complementaire", "contraire": 0 })", R"("melodie": { "densite": "noires" }, )"));
        const auto compte = [] (const LigneRole& l, const char* quoi) {
            int n = 0;
            for (const auto& r : l.raisons)
                n += r.find (quoi) != std::string::npos ? 1 : 0;
            return n;
        };
        verifier (fort && nul && compte (fort.contrechant, "contraire") >= compte (fort.contrechant, "direct"),
                  "contrechant : contraire 1, plus de mouvements contraires que directs");
        verifier (fort && nul && compte (fort.contrechant, "contraire") >= compte (nul.contrechant, "contraire"),
                  "contrechant : contraire 1 donne au moins autant de contraires que contraire 0");
    }

    // Deterministe ; export canal 6 ; rapport ; critique de la piece.
    {
        const auto a = faire (base, recette ("{}")), b = faire (base, recette ("{}"));
        verifier (a && b && a.contrechant.notes == b.contrechant.notes, "contrechant : meme recette, meme ligne");
        const auto midi = exporterMidi (base, a);
        bool canal6 = false;
        for (size_t i = 0; i + 2 < midi.size(); ++i)
            if (midi[i] == 0x95 && midi[i + 2] > 0)
                canal6 = true;
        verifier (! midi.empty() && canal6, "contrechant : l'export joue des notes au canal 6");
        const auto t = rapport (base, a);
        verifier (t.find ("Contrechant :") != std::string::npos && t.find ("contrechant-critique") != std::string::npos,
                  "contrechant : le rapport le decrit et dit sa critique");
        const auto sorties = tableSorties (a);
        bool trouve = false;
        for (const auto& s : sorties)
            trouve = trouve || (s.role == "contrechant" && s.canal == 5);
        verifier (trouve, "contrechant : table des sorties, piste Contrechant au canal 6");
    }

    // Le critique voit une faute posee a la main : une ligne parallele a la melodie a l'octave.
    {
        auto c = faire (base, recette (R"({ "jeu": "longues" })"));
        if (c)
        {
            LigneRole faux;
            for (const auto& m : c.melodie.notes)
                faux.notes.push_back ({ m.debut, m.fin, 0, m.hauteur - 12, 70 });
            const auto v = critiquerContrechant (base, c, faux);
            bool octaves = false;
            for (const auto& x : v)
                octaves = octaves || (x.regle == "contrechant-critique" && x.texte.find ("octave") != std::string::npos);
            verifier (octaves, "contrechant : le critique signale une ligne a l'octave de la melodie");
            c.contrechant = faux;
            c.contrechant.verdicts = v;
            bool vu = false;
            for (const auto& r : critiquerPiece (base, c))
                vu = vu || r.role == "contrechant";
            verifier (vu, "contrechant : critiquerPiece rend ses remarques (role contrechant)");
        }
    }
}
