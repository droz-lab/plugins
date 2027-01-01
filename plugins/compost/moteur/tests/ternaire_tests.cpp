// Tests du ternaire, du swing et des reglages de jeu de la batterie (etape AG ; regles rythme-ternaire,
// batterie-fantomes, batterie-ouverture ; test "ternaire").
#include "essais.h"

#include "compost/batterie.h"
#include "compost/recette.h"
#include "compost/savoir.h"
#include "compost/ternaire.h"

#include <algorithm>
#include <cmath>
#include <string>

using namespace compost;

namespace
{
bool proche (double a, double b) { return std::abs (a - b) < 1.0e-9; }

std::string recette (const std::string& roles, bool ternaire)
{
    return std::string (R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 7,
      "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true, "motif": "motif-croches" },
      "sections": [ { "nom": "A", "mesures": 4, "progression": [ "I", "IV", "V", "I" ] } ],
      "voix": { "nombre": 4, "texture": "independantes" }, )")
           + (ternaire ? "\"ternaire\": true, " : "") + "\"roles\": " + roles + " }";
}

Composition faire (const Base& base, const std::string& json)
{
    const auto lu = lireRecette (base, json);
    return lu ? composer (base, *lu.valeur) : Composition {};
}
}

void essaisTernaire (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    // Le calcul commun.
    verifier (proche (placerTernaire (0.5, 1.0), 2.0 / 3.0), "rythme-ternaire : la seconde croche au tiers de temps qui suit");
    verifier (proche (placerTernaire (2.5, 1.0), 2.0 + 2.0 / 3.0), "rythme-ternaire : dans chaque temps");
    verifier (proche (placerTernaire (0.25, 1.0), 1.0 / 3.0) && proche (placerTernaire (0.75, 1.0), 5.0 / 6.0),
              "rythme-ternaire : doubles croches lineaires par morceaux");
    verifier (proche (placerTernaire (3.0, 1.0), 3.0) && proche (placerTernaire (0.0, 0.7), 0.0), "rythme-ternaire : les temps ne bougent pas");
    verifier (proche (placerTernaire (0.5, 0.5), 0.5 + 1.0 / 12.0), "rythme-ternaire : swing a moitie");
    verifier (proche (placerTernaire (1.5, 0.0), 1.5), "rythme-ternaire : swing 0, droit");
    {
        std::vector<NoteRythmee> v { { 0.0, 0.5, 0, 60, 85 }, { 0.5, 1.0, 0, 62, 85 }, { 1.0 / 3.0, 2.0 / 3.0, 0, 64, 85 }, { 1.0, 3.0, 0, 65, 85 } };
        auto w = v;
        ternariser (w, 1.0);
        verifier (proche (w[0].fin, 2.0 / 3.0) && proche (w[1].debut, 2.0 / 3.0) && proche (w[1].fin, 1.0),
                  "rythme-ternaire : longue-courte, la note liee le reste");
        verifier (proche (w[2].debut, 1.0 / 3.0) && proche (w[2].fin, 2.0 / 3.0), "rythme-ternaire : un triolet ne bouge pas");
        verifier (proche (w[3].debut, 1.0) && proche (w[3].fin, 3.0), "rythme-ternaire : les valeurs longues ne bougent pas");
        // Une note longue de shuffle (0 a 2/3) garde sa fin au tiers : elle ne mord pas sur la courte qui suit.
        std::vector<NoteRythmee> sh { { 0.0, 2.0 / 3.0, 0, 40, 85 }, { 2.0 / 3.0, 1.0, 0, 40, 70 } };
        ternariser (sh, 1.0);
        verifier (proche (sh[0].fin, 2.0 / 3.0) && proche (sh[1].debut, 2.0 / 3.0), "rythme-ternaire : une fin sur la grille des triolets ne bouge pas");
        // Une note raccourcie (gate) suit l'attaque : 0,5 a 0,7 -> 2/3 a 0,8.
        std::vector<NoteRythmee> g { { 0.5, 0.7, 0, 60, 85 } };
        ternariser (g, 1.0);
        verifier (proche (g[0].debut, 2.0 / 3.0) && proche (g[0].fin, 0.8), "rythme-ternaire : une note raccourcie suit l'attaque");
        auto x = v;
        ternariser (x, 0.0);
        verifier (x == v, "rythme-ternaire : swing 0, notes identiques");
        auto y = w;
        ternariser (y, 1.0);
        verifier (y[1] == w[1], "rythme-ternaire : jamais applique deux fois a une croche deplacee");
    }

    const Base base = chargerBase (savoir);
    verifier (base.valide(), "ternaire : base chargee");
    if (! base.valide())
        return;

    // La recette : "ternaire" absent ou faux = l'export d'avant, a l'octet ; vrai = des contretemps aux deux tiers.
    {
        const std::string roles = R"({ "basse": { "jeu": "croches" }, "batterie": { "style": "rock", "basse_kick": "libre" } })";
        const auto droit = faire (base, recette (roles, false));
        const auto tern = faire (base, recette (roles, true));
        verifier (droit && tern, "rythme-ternaire : les deux recettes se composent");
        if (droit && tern)
        {
            verifier (droit.basse.notes == tern.basse.notes && droit.batterie.notes == tern.batterie.notes,
                      "rythme-ternaire : la composition reste ecrite droit");
            const auto a = exporterMidi (base, droit);
            const auto b = exporterMidi (base, tern);
            verifier (! a.empty() && ! b.empty() && a != b, "rythme-ternaire : l'export MIDI change en ternaire");
            verifier (exporterMusicXml (base, droit) == exporterMusicXml (base, tern), "rythme-ternaire : la partition reste ecrite droit");
            const auto s = swingDesRoles (base, tern.recette);
            verifier (s.accords == 1.0 && s.basse == 1.0 && s.batterie == 1.0, "rythme-ternaire : swing 1 pour tous les roles");
        }
    }
    // Le swing de la batterie : la batterie seule, et la basse calee sur le kick avec elle.
    {
        const auto libre = faire (base, recette (R"({ "basse": { "jeu": "croches" }, "batterie": { "style": "rock", "basse_kick": "libre", "swing": 0.5 } })", false));
        const auto suit = faire (base, recette (R"({ "basse": { "jeu": "croches" }, "batterie": { "style": "rock", "basse_kick": "suit", "swing": 0.5 } })", false));
        verifier (libre && suit, "rythme-ternaire : swing de la batterie, recettes lues");
        if (libre && suit)
        {
            const auto s1 = swingDesRoles (base, libre.recette);
            const auto s2 = swingDesRoles (base, suit.recette);
            verifier (s1.batterie == 0.5 && s1.basse == 0.0 && s1.accords == 0.0, "rythme-ternaire : swing de la batterie seule");
            verifier (s2.basse == 0.5, "rythme-ternaire : la basse calee sur le kick prend le swing de la batterie");
        }
        verifier (! lireRecette (base, recette (R"({ "batterie": { "style": "rock", "swing": 1.5 } })", false)),
                  "rythme-ternaire : swing hors de 0 a 1 refuse");
    }
    // Force des fantomes : 0,35 = la batterie d'avant ; 0 : muettes ; 1 : a la force d'une attaque.
    {
        const auto ref = faire (base, recette (R"({ "batterie": { "style": "funk" } })", false));
        const auto meme = faire (base, recette (R"({ "batterie": { "style": "funk", "fantomes": 0.35 } })", false));
        const auto zero = faire (base, recette (R"({ "batterie": { "style": "funk", "fantomes": 0 } })", false));
        const auto plein = faire (base, recette (R"({ "batterie": { "style": "funk", "fantomes": 1 } })", false));
        verifier (ref && meme && zero && plein, "batterie-fantomes : recettes lues");
        if (ref && meme && zero && plein)
        {
            const auto nb = [] (const Composition& c, int f) {
                return std::count_if (c.batterie.notes.begin(), c.batterie.notes.end(), [f] (const NoteRythmee& n) { return n.force == f; });
            };
            verifier (meme.batterie.notes == ref.batterie.notes, "batterie-fantomes : 35 %, la batterie d'avant");
            verifier (nb (ref, forceFantome) > 0 && nb (zero, forceFantome) == 0
                          && zero.batterie.notes.size() + static_cast<size_t> (nb (ref, forceFantome)) == ref.batterie.notes.size(),
                      "batterie-fantomes : 0 %, seuls les fantomes se taisent");
            verifier (nb (plein, forceFantome) == 0 && plein.batterie.notes.size() == ref.batterie.notes.size(),
                      "batterie-fantomes : 100 %, a la force d'une attaque");
            verifier (zero.batterie.raisons.size() == zero.batterie.notes.size(), "batterie-fantomes : une raison par note");
        }
    }
    // Ouverture du charley : le "et" du 4 d'abord, puis le 2, le 3, le 1 ; jamais deux ouverts ensemble.
    {
        const auto ouverts = [&] (const std::string& batterie) {
            std::vector<double> d;
            const auto c = faire (base, recette (R"({ "batterie": )" + batterie + " }", false));
            for (const auto& n : c.batterie.notes)
                if (n.hauteur == 46 && n.debut < 4.0)
                    d.push_back (n.debut);
            return d;
        };
        verifier (ouverts (R"({ "style": "rock", "densite": 1 })").empty(), "batterie-ouverture : 0 %, aucun charley ouvert (rock simple)");
        verifier (ouverts (R"({ "style": "rock", "densite": 1, "ouverture": 0.25 })") == std::vector<double> { 3.5 },
                  "batterie-ouverture : 25 %, le et du 4");
        verifier (ouverts (R"({ "style": "rock", "densite": 1, "ouverture": 0.5 })") == std::vector<double> { 1.5, 3.5 },
                  "batterie-ouverture : 50 %, le et du 2 et du 4");
        verifier (ouverts (R"({ "style": "rock", "densite": 1, "ouverture": 1 })") == std::vector<double> { 0.5, 1.5, 2.5, 3.5 },
                  "batterie-ouverture : 100 %, tous les contretemps");
        const auto house = ouverts (R"({ "style": "house", "densite": 2, "ouverture": 1 })");
        verifier (house.size() == 4, "batterie-ouverture : la house garde un ouvert par contretemps, sans doublon");
    }
    // Les jeux de basse de l'etape AG : quelques dates.
    {
        const auto jeu = [&] (const char* j) {
            std::vector<double> d;
            const auto c = faire (base, recette (std::string (R"({ "basse": { "jeu": ")") + j + R"(" } })", false));
            for (const auto& n : c.basse.notes)
                if (n.debut < 1.0 - 1.0e-9)
                    d.push_back (n.debut);
            return d;
        };
        verifier (jeu ("psytrance") == std::vector<double> { 0.25, 0.5, 0.75 }, "basse-jeu-dessins : psytrance, trois doubles croches apres le kick");
        verifier (jeu ("deux-doubles") == std::vector<double> { 0.5, 0.75 }, "basse-jeu-dessins : deux doubles, la fin du temps seulement");
        verifier (jeu ("galop") == std::vector<double> { 0.0, 0.5, 0.75 }, "basse-jeu-dessins : galop, croche et deux doubles croches");
        verifier (jeu ("roulante").size() == 4, "basse-jeu-dessins : roulante, quatre doubles croches par temps");
        verifier (jeu ("bossa") == std::vector<double> { 0.0 }, "basse-jeu-dessins : bossa, noire pointee au 1");
    }
}
