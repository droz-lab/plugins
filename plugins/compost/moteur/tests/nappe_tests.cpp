// Tests de la nappe (etape AN de la chaine 6 ; regles nappe-disposition, nappe-conduite, nappe-motif, nappe-registre ;
// test "nappe").
#include "essais.h"

#include "compost/lignes.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

using namespace compost;

namespace
{
std::string recette (const std::string& nappe, const std::string& autres = "", const std::string& racine = "",
                     const std::string& progression = R"("I", "vi", "IV", "V", "I", "vi", "ii", "V")")
{
    return std::string (R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 120, "graine": 7,
      "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true },
      "sections": [ { "nom": "A", "mesures": 8, "progression": [ )")
           + progression + R"( ] } ],
      "voix": { "nombre": 4, "texture": "independantes" }, )"
           + racine + "\"roles\": { " + autres + "\"nappe\": " + nappe + " } }";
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

int classe (int h) { return ((h % 12) + 12) % 12; }

// Les notes qui sonnent a la date t (debut <= t < fin), triees.
std::vector<int> sonnent (const LigneRole& l, double t)
{
    std::vector<int> h;
    for (const auto& n : l.notes)
        if (n.debut <= t + 1.0e-9 && t < n.fin - 1.0e-9)
            h.push_back (n.hauteur);
    std::sort (h.begin(), h.end());
    return h;
}
}

void essaisNappe (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const Base base = chargerBase (savoir);
    verifier (base.valide(), "nappe : base chargee");
    if (! base.valide())
        return;
    for (const char* id : { "nappe-disposition", "nappe-conduite", "nappe-motif", "nappe-registre" })
        verifier (base.trouver (id) != nullptr, std::string ("nappe : regle ") + id + " dans la base");

    // Recette : lecture et erreurs.
    {
        std::string e;
        verifier (! faire (base, recette (R"({ "voix": 7 })"), &e) && e.find ("roles.nappe.voix") != std::string::npos,
                  "nappe : 7 voix refusees, le message nomme le champ (" + e + ")");
        e.clear();
        verifier (! faire (base, recette (R"({ "ouverture": "fermee" })"), &e) && e.find ("roles.nappe.ouverture") != std::string::npos,
                  "nappe : ouverture inconnue refusee (" + e + ")");
        e.clear();
        verifier (! faire (base, recette (R"({ "couleur": 1 })"), &e) && e.find ("roles.nappe") != std::string::npos,
                  "nappe : champ inconnu refuse (" + e + ")");
    }

    // Chaque case : n voix, toutes des sons de l'accord, tous les sons presents, aucun unisson, registre tenu.
    for (int voix = voixNappeMin; voix <= voixNappeMax; ++voix)
        for (const char* ouverture : { "serree", "ouverte", "large" })
            for (const char* place : { "autour", "dessus" })
            {
                const std::string nom = std::string ("nappe ") + std::to_string (voix) + " voix " + ouverture + " " + place;
                std::string e;
                const auto c = faire (base, recette ("{ \"voix\": " + std::to_string (voix) + ", \"ouverture\": \"" + ouverture
                                                     + "\", \"place\": \"" + place + "\" }"),
                                      &e);
                verifier (static_cast<bool> (c), nom + " : composee (" + e + ")");
                if (! c)
                    continue;
                ReglagesNappe rn = c.recette.roles.reglagesNappe;
                const auto disp = dispositionsNappe (base, c, rn);
                verifier (disp.size() == c.accords.size(), nom + " : une disposition par accord");
                const int bas = std::string (place) == "dessus" ? 55 : 43, haut = bas + 45;
                bool justes = true, complets = true, unissons = false, registre = true, compte = true;
                for (size_t k = 0; k < disp.size(); ++k)
                {
                    const auto& d = disp[k];
                    compte = compte && static_cast<int> (d.size()) == voix;
                    std::set<int> sonsAccord, sonsNappe;
                    for (int h : c.realisation.hauteurs[k])
                        sonsAccord.insert (classe (h));
                    for (size_t i = 0; i < d.size(); ++i)
                    {
                        sonsNappe.insert (classe (d[i]));
                        if (i > 0 && d[i] <= d[i - 1])
                            unissons = true;
                        registre = registre && d[i] >= bas && d[i] <= haut;
                    }
                    for (int s : sonsNappe)
                        justes = justes && sonsAccord.count (s) > 0;
                    // Tous les sons de la triade (la realisation a 4 voix peut omettre la quinte : la nappe la garde).
                    complets = complets && sonsNappe.size() >= 3;
                }
                verifier (compte, nom + " : n voix par accord");
                verifier (justes, nom + " : seulement des sons de l'accord");
                verifier (complets, nom + " : les trois sons de la triade");
                verifier (! unissons, nom + " : voix triees, aucun unisson");
                verifier (registre, nom + " : dans le registre");
            }

    // Ouverture : l'ecart moyen (voix du haut - voix du bas) croit de Serree a Large.
    {
        double ecarts[3] {};
        const char* noms[] = { "serree", "ouverte", "large" };
        for (int o = 0; o < 3; ++o)
        {
            const auto c = faire (base, recette (std::string ("{ \"ouverture\": \"") + noms[o] + "\" }"));
            const auto disp = dispositionsNappe (base, c, c.recette.roles.reglagesNappe);
            for (const auto& d : disp)
                ecarts[o] += d.back() - d.front();
            ecarts[o] /= std::max<size_t> (1, disp.size());
        }
        verifier (ecarts[0] <= 12.0 + 1.0e-9, "nappe-disposition : serree tient dans une octave a 4 voix sur des triades");
        verifier (ecarts[1] > ecarts[0] + 3.0 && ecarts[2] > ecarts[1] + 3.0, "nappe-disposition : ouverte plus large que serree, large plus que ouverte (" + std::to_string (ecarts[0]) + ", " + std::to_string (ecarts[1]) + ", " + std::to_string (ecarts[2]) + ")");
    }

    // Conduite douce : deplacement par voix et par changement, au plus 3 demi-tons en moyenne en serree, et au plus celui
    // des accords realises (memes accords, conduite de la base) en ouverte.
    {
        const auto c = faire (base, recette (R"({ "ouverture": "serree" })"));
        const auto disp = dispositionsNappe (base, c, c.recette.roles.reglagesNappe);
        double total = 0.0;
        int changements = 0;
        for (size_t k = 0; k < disp.size(); ++k)
        {
            const auto& a = disp[k];
            const auto& b = disp[(k + 1) % disp.size()];
            for (size_t v = 0; v < a.size(); ++v)
                total += std::abs (a[v] - b[v]);
            changements += static_cast<int> (a.size());
        }
        verifier (changements > 0 && total / changements <= 3.0, "nappe-conduite : en serree, 3 demi-tons au plus par voix et par changement en moyenne");
    }

    // Motif Tenue : une note commune a deux accords voisins n'est pas rejouee ; les notes couvrent toute la piece sans trou.
    {
        const auto c = faire (base, recette (R"({ "ouverture": "serree", "motif": "tenue" })"));
        verifier (static_cast<bool> (c), "nappe-motif : tenue composee");
        const auto& l = c.nappe;
        const double npc = 4.0;
        bool plein = true;
        for (int k = 0; k < 8; ++k)
            plein = plein && static_cast<int> (sonnent (l, k * npc + 0.5).size()) == 4;
        verifier (plein, "nappe-motif : tenue, quatre notes sonnent dans chaque case");
        int longues = 0;
        for (const auto& n : l.notes)
            if (n.fin - n.debut > npc + 1.0e-9)
                ++longues;
        verifier (longues > 0, "nappe-motif : tenue, au moins une note commune liee sur deux accords (I vi : do et mi)");
        bool aucuneRejouee = true;
        for (size_t i = 0; i < l.notes.size(); ++i)
            for (size_t j = 0; j < l.notes.size(); ++j)
                if (l.notes[i].voix == l.notes[j].voix && l.notes[i].hauteur == l.notes[j].hauteur
                    && std::abs (l.notes[i].fin - l.notes[j].debut) < 1.0e-9)
                    aucuneRejouee = false;
        verifier (aucuneRejouee, "nappe-motif : tenue, jamais la meme hauteur rejouee a la suite dans une voix");
        verifier (! l.remarques.empty() && l.remarques[0].find ("notes communes tenues") != std::string::npos, "nappe : la remarque compte les notes tenues");
        bool force = true;
        for (const auto& n : l.notes)
            force = force && n.force == forceNappe;
        verifier (force, "nappe-motif : force de la nappe");
    }

    // Motif Accord : une attaque de chaque voix par accord, avec une respiration ; Mesure : par mesure (accords de 2 mesures).
    {
        const auto c = faire (base, recette (R"({ "motif": "accord" })"));
        verifier (c.nappe.notes.size() == 8u * 4u, "nappe-motif : par accord, 4 voix x 8 accords");
        bool respire = true;
        for (const auto& n : c.nappe.notes)
            respire = respire && std::abs ((n.fin - n.debut) - (4.0 - respirationNappe)) < 1.0e-9;
        verifier (respire, "nappe-motif : par accord, chaque note s'arrete une respiration avant le suivant");
        const std::string deux = std::string (R"({ "recette": 1, "tonique": "la", "mode": "eolien", "style": "rock-pop-folk", "tempo": 100, "graine": 3,
          "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true },
          "sections": [ { "nom": "A", "mesures": 4, "progression": [ "i", "VI", "III", "VII" ] } ],
          "voix": { "nombre": 4, "texture": "independantes" }, "roles": { "nappe": { "motif": "mesure" } } })");
        const auto d = faire (base, deux);
        verifier (static_cast<bool> (d) && d.nappe.notes.size() == 4u * 4u, "nappe-motif : par mesure, une attaque par voix et par mesure");
    }

    // Pour le plugin : une mesure plus courte que la case (accords de plusieurs mesures) et les cases qui continuent un
    // accord (accords de plusieurs cases).
    {
        const auto c = faire (base, recette ("{}", "", "", R"("i", "i", "VI", "VI", "III", "III", "VII", "VII")"));
        ReglagesNappe rn;
        rn.motif = MotifNappe::mesure;
        rn.mesure = 2.0; // deux "mesures" par case de 4 noires
        const auto m = composerNappe (base, c, rn);
        verifier (m && m.notes.size() == 8u * 4u * 2u, "nappe-motif : par mesure, une attaque par voix a chaque barre (mesure de 2 noires) : " + std::to_string (m.notes.size()));
        rn.motif = MotifNappe::accord;
        rn.mesure = 0.0;
        rn.suite = { 0, 1, 0, 1, 0, 1, 0, 1 };
        const auto a = composerNappe (base, c, rn);
        bool longues = true;
        for (const auto& x : a.notes)
            longues = longues && std::abs ((x.fin - x.debut) - (8.0 - respirationNappe)) < 1.0e-9;
        verifier (a && a.notes.size() == 4u * 4u && longues, "nappe-motif : par accord, un accord de deux cases n'est attaque qu'une fois : " + std::to_string (a.notes.size()));
    }

    // Sorties separees : une piste par voix de la nappe, l'en-tete du fichier compte toutes les pistes.
    {
        const auto c = faire (base, recette (R"({ "voix": 4 })", R"("basse": {}, )", R"("export": { "sorties": "voix-separees" }, )"));
        const auto midi = exporterMidi (base, c);
        int pistes = 0;
        for (size_t i = 0; i + 4 <= midi.size(); ++i)
            pistes += midi[i] == 'M' && midi[i + 1] == 'T' && midi[i + 2] == 'r' && midi[i + 3] == 'k' ? 1 : 0;
        const int annoncees = midi.size() > 11 ? (midi[10] << 8) | midi[11] : -1;
        verifier (c && pistes > 5 && pistes == annoncees, "nappe : sorties separees, l'en-tete annonce toutes les pistes : " + std::to_string (annoncees) + " / " + std::to_string (pistes) + " " + c.erreur);
    }

    // Deterministe, et canal 5 a l'export (avec les autres roles).
    {
        const auto json = recette (R"({ "voix": 5, "ouverture": "large" })", R"("basse": { "jeu": "tenue" }, "melodie": {}, )");
        const auto a = faire (base, json), b = faire (base, json);
        verifier (a && b && a.nappe.notes == b.nappe.notes, "nappe : meme recette, meme nappe");
        const auto t = tableSorties (a);
        bool canal5 = false;
        for (const auto& s : t)
            canal5 = canal5 || (s.role == "nappe" && s.canal == 4);
        verifier (canal5, "nappe : sortie Nappe au canal 5 (export-sorties)");
        const auto midi = exporterMidi (base, a);
        int notes5 = 0;
        for (size_t i = 0; i + 2 < midi.size(); ++i)
            if (midi[i] == 0x94 && midi[i + 1] < 128 && midi[i + 2] > 0 && midi[i + 2] < 128)
                ++notes5;
        verifier (notes5 >= 5, "nappe : notes au canal 5 dans le fichier MIDI");
        const auto texte = rapport (base, a);
        verifier (texte.find ("Nappe :") != std::string::npos, "nappe : le rapport la decrit");
    }

    // Une recette sans nappe ne change pas (rien de plus dans la composition).
    {
        const auto c = faire (base, recette ("{}").replace (recette ("{}").find ("\"nappe\": {}"), 11, "\"melodie\": {}"));
        verifier (static_cast<bool> (c) && c.nappe.notes.empty(), "nappe : absente, aucune note");
    }
}
