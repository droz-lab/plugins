// Tests des messages de controle (etape AK ; regles messages-courbes, messages-ducking, messages-sortie ; test "messages").
#include "essais.h"

#include "compost/messages.h"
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
bool proche (double a, double b, double e = 1.0e-9) { return std::abs (a - b) < e; }

std::string recette (const std::string& roles, const std::string& messages, const std::string& racine = "")
{
    return std::string (R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 120, "graine": 7,
      "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true },
      "sections": [ { "nom": "A", "mesures": 4, "progression": [ "I", "vi", "IV", "V" ] } ],
      "voix": { "nombre": 4, "texture": "independantes" }, )")
           + racine + "\"roles\": " + roles + (messages.empty() ? std::string() : ", \"messages\": " + messages) + " }";
}

Composition faire (const Base& base, const std::string& json, std::string* erreur = nullptr)
{
    const auto lu = lireRecette (base, json);
    if (! lu)
    {
        if (erreur != nullptr)
            *erreur = lu.erreur;
        return Composition {};
    }
    return composer (base, *lu.valeur);
}

// Un evenement lu dans un fichier MIDI de format 1 (un octet de statut a chaque evenement, comme l'export l'ecrit).
struct EvMidi
{
    int piste = 0;
    std::uint32_t tick = 0;
    std::uint8_t statut = 0, a = 0, b = 0;
};

std::vector<EvMidi> lireMidi (const std::vector<std::uint8_t>& o)
{
    std::vector<EvMidi> ev;
    size_t i = 14;
    int piste = 0;
    const auto vlq = [&] (size_t& j) {
        std::uint32_t v = 0;
        while (j < o.size())
        {
            const auto x = o[j++];
            v = (v << 7) | (x & 0x7Fu);
            if ((x & 0x80u) == 0)
                break;
        }
        return v;
    };
    while (i + 8 <= o.size())
    {
        const std::uint32_t l = (std::uint32_t (o[i + 4]) << 24) | (std::uint32_t (o[i + 5]) << 16) | (std::uint32_t (o[i + 6]) << 8) | o[i + 7];
        size_t j = i + 8;
        const size_t fin = std::min (o.size(), j + l);
        std::uint32_t tick = 0;
        while (j < fin)
        {
            tick += vlq (j);
            const auto s = o[j++];
            if (s == 0xFF)
            {
                ++j;
                j += vlq (j);
                continue;
            }
            EvMidi e { piste, tick, s, 0, 0 };
            const int hi = s >> 4;
            e.a = o[j++];
            if (hi != 0xC && hi != 0xD)
                e.b = o[j++];
            ev.push_back (e);
        }
        i = fin;
        ++piste;
    }
    return ev;
}
}

void essaisMessages (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    // Noms, numeros (regle messages-courbes).
    for (int i = 0; i < nbCourbes; ++i)
    {
        Courbe c = Courbe::aucune;
        verifier (lireCourbe (nomCourbe (static_cast<Courbe> (i)), c) && c == static_cast<Courbe> (i), "messages-courbes : nom relu");
    }
    Courbe x = Courbe::aucune;
    verifier (! lireCourbe ("sinus", x), "messages-courbes : nom inconnu refuse");
    verifier (numeroPermis (1) && numeroPermis (11) && numeroPermis (74) && numeroPermis (119) && ! numeroPermis (0) && ! numeroPermis (32)
                  && ! numeroPermis (63) && ! numeroPermis (120),
              "messages-courbes : numeros permis (pas de LSB ni de message de mode)");
    for (const int n : numerosProposes)
        verifier (numeroPermis (n), "messages-courbes : les numeros proposes sont permis");

    // Formes des courbes, sur un cycle de 4 mesures de 4/4, une case par mesure.
    ContexteMessages c;
    c.cycle = 16.0;
    c.noiresParCase = 4.0;
    c.mesure = 4.0;
    c.cases = 4;
    const double tension[] = { 0.0, 1.0, 0.5, 0.25 };
    c.tension = tension;
    verifier (proche (niveauCourbe (Courbe::aucune, c, 3.0), 1.0), "messages-courbes : aucune, le CC reste en haut");
    verifier (proche (niveauCourbe (Courbe::montee, c, 0.0), 0.0) && proche (niveauCourbe (Courbe::montee, c, 8.0), 0.5)
                  && proche (niveauCourbe (Courbe::montee, c, 16.0), 0.0),
              "messages-courbes : montee sur le cycle, retour en bas au tour suivant");
    verifier (proche (niveauCourbe (Courbe::vague, c, 0.0), 0.0) && proche (niveauCourbe (Courbe::vague, c, 2.0), 1.0)
                  && proche (niveauCourbe (Courbe::vague, c, 5.0), 0.5),
              "messages-courbes : vague d'une mesure, en bas au temps fort, en haut au milieu");
    verifier (proche (niveauCourbe (Courbe::tension, c, 4.0), 1.0) && proche (niveauCourbe (Courbe::tension, c, 2.0), 0.5)
                  && proche (niveauCourbe (Courbe::tension, c, 14.0), 0.125),
              "messages-courbes : tension en rampe d'une case a la suivante, la derniere rejoint la premiere");
    {
        ContexteMessages sans = c;
        sans.tension = nullptr;
        verifier (proche (niveauCourbe (Courbe::tension, sans, 5.0), 0.5), "messages-courbes : sans courbe de tension, 0,5");
    }
    c.casesParPhrase = 4;
    verifier (proche (niveauCourbe (Courbe::arche, c, 0.0), 0.0) && proche (niveauCourbe (Courbe::arche, c, 16.0 * 2.0 / 3.0), 1.0)
                  && niveauCourbe (Courbe::arche, c, 15.9) < 0.01 && niveauCourbe (Courbe::arche, c, 8.0) > niveauCourbe (Courbe::arche, c, 4.0),
              "messages-courbes : arche, sommet aux deux tiers de la phrase");
    bool bornes = true;
    for (int i = 0; i < nbCourbes; ++i)
        for (double d = -3.0; d < 40.0; d += 0.37)
        {
            const double v = niveauCourbe (static_cast<Courbe> (i), c, d);
            bornes = bornes && v >= 0.0 && v <= 1.0 && std::isfinite (v);
        }
    verifier (bornes, "messages-courbes : niveau toujours de 0 a 1, date hors du cycle comprise");

    // Ducking (regle messages-ducking) : kicks sur les quatre temps.
    std::vector<double> kicks;
    for (int k = 0; k < 16; ++k)
        kicks.push_back (k);
    c.kicks = kicks.data();
    c.nbKicks = static_cast<int> (kicks.size());
    verifier (proche (gainDucking (c, 0.0, 0.6), 0.4) && proche (gainDucking (c, 5.0, 0.6), 0.4), "messages-ducking : au kick, 1 - profondeur");
    verifier (proche (gainDucking (c, 0.25, 1.0), 0.75) && proche (gainDucking (c, 0.5, 1.0), 1.0) && proche (gainDucking (c, 0.75, 1.0), 1.0),
              "messages-ducking : retour en une croche, quadratique");
    verifier (proche (gainDucking (c, 0.3, 0.0), 1.0), "messages-ducking : profondeur 0, rien");
    {
        // Kicks en croches : le retour est raccourci a l'ecart.
        std::vector<double> rapides;
        for (int k = 0; k < 32; ++k)
            rapides.push_back (k * 0.5);
        ContexteMessages r = c;
        r.kicks = rapides.data();
        r.nbKicks = 32;
        std::vector<double> double_croches;
        for (int k = 0; k < 64; ++k)
            double_croches.push_back (k * 0.25);
        ContexteMessages d = c;
        d.kicks = double_croches.data();
        d.nbKicks = 64;
        verifier (proche (gainDucking (r, 0.49, 1.0), 1.0 - (0.01 / 0.5) * (0.01 / 0.5)) && proche (gainDucking (d, 0.125, 1.0), 0.75),
                  "messages-ducking : retour raccourci au kick suivant");
        // Avant le premier kick du cycle : le dernier du tour d'avant.
        const double un[] = { 2.0 };
        ContexteMessages u = c;
        u.kicks = un;
        u.nbKicks = 1;
        verifier (proche (gainDucking (u, 0.0, 1.0), 1.0) && proche (gainDucking (u, 2.0, 1.0), 0.0) && proche (gainDucking (u, 18.25, 1.0), 0.75),
                  "messages-ducking : un kick par cycle, le tour suivant le reprend");
    }

    // Messages d'un cycle (regle messages-sortie) : grille fixe, seulement quand la valeur change.
    {
        ReglagesMessages r;
        verifier (messagesDuCycle (r, c).empty(), "messages-sortie : rien quand le role ne sort rien");
        r.ducking = 0.5;
        const auto m = messagesDuCycle (r, c);
        bool grille = ! m.empty() && proche (m.front().date, 0.0);
        bool changent = true;
        for (size_t i = 0; i < m.size(); ++i)
        {
            grille = grille && proche (std::fmod (m[i].date, pasMessages), 0.0, 1.0e-9) && m[i].date < c.cycle;
            changent = changent && (i == 0 || m[i].valeur != m[i - 1].valeur);
        }
        verifier (grille && changent, "messages-sortie : un message a 0, puis sur la grille, seulement quand la valeur change");
        int auKick = 0;
        for (const double k : kicks)
            for (const auto& e : m)
                auKick += proche (e.date, k) && e.valeur == 64 ? 1 : 0;
        verifier (auKick == 16, "messages-sortie : chaque kick fait descendre le CC (127 x 0,5 = 64)");
        verifier (messagesDuCycle (r, c).size() == m.size(), "messages-sortie : meme entree, meme sortie");
        // Au plus 16 messages par noire (grille d'un 32e de noire, moins les valeurs repetees).
        verifier (static_cast<double> (m.size()) <= c.cycle / pasMessages, "messages-sortie : au plus un message par point de grille");
    }

    // Kicks d'une ligne de batterie.
    {
        LigneRole b;
        b.notes = { { 0.0, 0.1, 0, 36, 100 }, { 0.0, 0.1, 0, 42, 70 }, { 1.0, 1.1, 0, 35, 100 }, { 1.01, 1.1, 0, 36, 100 },
                    { 2.0, 2.1, 0, 38, 100 }, { 17.0, 17.1, 0, 36, 100 } };
        const auto k = datesDesKicks (b, 16.0);
        verifier (k.size() == 2 && proche (k[0], 0.0) && proche (k[1], 1.0),
                  "messages-ducking : kicks 35 et 36, ramenes dans le cycle, sans doublon a moins d'un 32e");
    }

    // Recette et export (regle messages-sortie).
    const Base base = chargerBase (savoir);
    const std::string roles = R"({ "basse": { "jeu": "pulsee" }, "batterie": { "style": "house", "densite": 1 } })";
    {
        const auto ref = faire (base, recette (roles, ""));
        const auto vide = faire (base, recette (roles, R"({ "accords": { "courbe": "aucune", "ducking": 0 } })"));
        verifier (ref && vide && exporterMidi (base, ref) == exporterMidi (base, vide), "messages-sortie : rien d'actif, l'export d'avant a l'octet");
        verifier (rapport (base, ref) == rapport (base, vide), "messages-sortie : rien d'actif, le rapport d'avant");

        const auto avec = faire (base, recette (roles, R"({ "accords": { "ducking": 0.6, "cc": 11 }, "basse": { "courbe": "montee" } })"));
        verifier (static_cast<bool> (avec), "messages-sortie : recette lue");
        const auto midi = exporterMidi (base, avec);
        const auto ev = lireMidi (midi);
        std::vector<std::uint32_t> kicksMidi;
        int ccAccords = 0, ccBasse = 0, autres = 0;
        std::vector<EvMidi> accords;
        for (const auto& e : ev)
        {
            if (e.statut == 0x99 && (e.a == 36 || e.a == 35) && e.b > 0)
                kicksMidi.push_back (e.tick);
            if ((e.statut & 0xF0) == 0xB0)
            {
                if (e.statut == 0xB1 && e.a == 11)
                {
                    ++ccAccords;
                    accords.push_back (e);
                }
                else if (e.statut == 0xB0 && e.a == 1)
                    ++ccBasse;
                else
                    ++autres;
            }
        }
        verifier (ccAccords > 0 && ccBasse > 0 && autres == 0, "messages-sortie : CC 11 sur le canal des accords, CC 1 sur la basse, rien d'autre");
        int baissent = 0;
        for (const auto k : kicksMidi)
            for (const auto& e : accords)
                baissent += e.tick == k && e.b == 51 ? 1 : 0; // 127 x 0,4
        verifier (! kicksMidi.empty() && baissent == static_cast<int> (kicksMidi.size()),
                  "messages-ducking : a chaque kick de l'export, le CC des accords descend a 51");
        verifier (exporterMidi (base, avec) == midi, "messages-sortie : meme recette, meme fichier");
        verifier (rapport (base, avec).find ("accords (canal 2) : CC 11, courbe aucune, ducking 60 %") != std::string::npos,
                  "messages-sortie : le rapport les nomme");
    }
    // Erreurs de lecture.
    {
        std::string e;
        faire (base, recette (R"({ "basse": { "jeu": "pulsee" } })", R"({ "accords": { "ducking": 0.5 } })"), &e);
        verifier (e.find ("messages.accords.ducking") != std::string::npos, "messages-ducking : sans batterie, refuse");
        e.clear();
        faire (base, recette (roles, R"({ "melodie": { "courbe": "arche" } })"), &e);
        verifier (e.find ("messages.melodie") != std::string::npos, "messages-sortie : role non pose, refuse");
        e.clear();
        faire (base, recette (roles, R"({ "accords": { "cc": 40, "courbe": "vague" } })"), &e);
        verifier (e.find ("messages.accords.cc") != std::string::npos, "messages-courbes : CC 40 refuse");
        e.clear();
        faire (base, recette (roles, R"({ "accords": { "courbe": "spirale" } })"), &e);
        verifier (e.find ("messages.accords.courbe") != std::string::npos, "messages-courbes : courbe inconnue refusee");
        e.clear();
        faire (base, recette (roles, R"({ "batterie": { "courbe": "vague" } })"), &e);
        verifier (e.find ("messages.batterie") != std::string::npos, "messages-sortie : la batterie n'a pas de messages");
    }
}
