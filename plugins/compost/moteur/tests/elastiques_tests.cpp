// Tests des voix elastiques, du critique "melodie contre accords" et des sorties combinables (paliers/PALIER-4.md,
// etape S ; regles voix-elastiques, voix-basse-libre, critique-*, export-sorties). Les verifications refont les
// definitions a part (intervalles, voix haute, canaux) : elles ne reprennent pas le code du moteur.
#include "essais.h"

#include "compost/accords.h"
#include "compost/lignes.h"
#include "compost/recette.h"

#include <choc/audio/choc_MIDIFile.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace
{
using namespace compost;

std::string lire (const std::filesystem::path& p)
{
    std::ifstream f (p, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

// Remplace la section "voix" d'une recette d'ecoute (une ligne) par une autre.
std::string avecVoix (std::string json, const std::string& voix)
{
    const auto debut = json.find ("\"voix\": {");
    const auto fin = json.find ('}', debut);
    if (debut == std::string::npos || fin == std::string::npos)
        return json;
    return json.substr (0, debut) + "\"voix\": " + voix + json.substr (fin + 1);
}

std::string avecExport (std::string json, const std::string& e)
{
    const auto fin = json.rfind ('}');
    return json.substr (0, fin) + ", \"export\": " + e + " }";
}

Composition composerTexte (const Base& base, const std::string& json, std::string& erreur)
{
    const auto r = lireRecette (base, json);
    if (! r)
    {
        erreur = r.erreur;
        return {};
    }
    auto c = composer (base, *r.valeur);
    erreur = c.erreur;
    return c;
}

int cl (int h) { return ((h % 12) + 12) % 12; }

bool contient (const std::string& texte, const std::string& morceau) { return texte.find (morceau) != std::string::npos; }

// Classes absolues des sons de l'accord de la case k, et sa basse (renversement) et sa fondamentale.
struct Sons
{
    std::vector<int> classes;
    int basse = 0, fondamentale = 0;
};
Sons sonsDe (const Base& base, const Composition& c, size_t k)
{
    Sons s;
    const Mode* mode = base.mode (c.recette.mode);
    const Systeme* sy = base.systeme (mode->systeme);
    const int ton = sy->classeNote (*sy->lireNote (c.recette.tonique));
    for (int x : classesAccord (*sy, c.accords[k]))
        s.classes.push_back (cl (x + ton));
    s.basse = s.classes.front();
    Accord droit = c.accords[k];
    droit.renversement = 0;
    s.fondamentale = cl (classesAccord (*sy, droit).front() + ton);
    return s;
}

// Relit un MIDI : par piste, son canal unique (-1 si plusieurs), et si deux notes de meme hauteur se chevauchent dans
// un meme canal.
struct Lu
{
    std::vector<int> canaux;  // par piste de notes
    std::vector<int> attaques; // par piste de notes
    std::vector<int> polyphonie; // par piste : nombre maximal de notes qui sonnent ensemble
    bool chevauchement = false;
    bool lu = false;
};
Lu relire (const std::vector<std::uint8_t>& octets)
{
    Lu l;
    choc::midi::File f;
    try
    {
        f.load (octets.data(), octets.size());
    }
    catch (...)
    {
        return l;
    }
    l.lu = true;
    std::map<std::pair<int, int>, int> ouvertes;
    for (size_t p = 1; p < f.tracks.size(); ++p)
    {
        int canal = -2, attaques = 0, sonnent = 0, poly = 0;
        for (const auto& e : f.tracks[p].events)
        {
            const auto& m = e.message;
            if (! m.isNoteOn() && ! m.isNoteOff())
                continue;
            const int ch = m.getChannel0to15();
            canal = canal == -2 ? ch : (canal == ch ? canal : -1);
            auto& n = ouvertes[{ ch, m.getNoteNumber() }];
            if (m.isNoteOn())
            {
                if (n > 0)
                    l.chevauchement = true;
                ++n;
                ++attaques;
                poly = std::max (poly, ++sonnent);
            }
            else if (n > 0)
            {
                --n;
                --sonnent;
            }
        }
        l.canaux.push_back (canal);
        l.attaques.push_back (attaques);
        l.polyphonie.push_back (poly);
    }
    return l;
}
}

void essaisElastiques (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const Base base = chargerBase (savoir);
    if (! base.valide())
        return;
    const auto ecoute = savoir / ".." / "recettes" / "ecoute";
    const std::string pop = lire (ecoute / "o-pop.json");      // basse fondamentale-quinte et melodie, 4 voix imposees
    const std::string jazz = lire (ecoute / "o-jazz.json");    // basse marchante et melodie, voix auto
    std::string erreur;

    // 1. Sans le champ, ou avec "elastiques": false : les memes fichiers qu'avant.
    {
        const auto a = composerTexte (base, jazz, erreur);
        const auto b = composerTexte (base, avecVoix (jazz, R"({ "nombre": "auto", "elastiques": false })"), erreur);
        verifier (a && b && exporterMidi (base, a) == exporterMidi (base, b) && exporterMusicXml (base, a) == exporterMusicXml (base, b),
                  "elastiques : false donne les fichiers d'avant");
        verifier (! a.basseLibre && premiereVoixAccords (a) == 1, "elastiques : sans eux, la basse posee prend la voix grave");
    }

    // 2. Basse jouee a part et melodie (regles voix-elastiques, voix-basse-libre).
    for (const auto& [nom, json] : { std::pair { "o-pop", pop }, std::pair { "o-jazz", jazz } })
    {
        const std::string quoi = std::string ("elastiques (") + nom + ")";
        const auto c = composerTexte (base, avecVoix (json, R"({ "elastiques": true })"), erreur);
        verifier (static_cast<bool> (c), quoi + " : composee : " + erreur);
        if (! c)
            continue;
        verifier (c.basseLibre && premiereVoixAccords (c) == 0, quoi + " : basse libre, toutes les voix sont d'accord");
        verifier (c.realisation.voix == 3, quoi + " : trois voix d'accord (" + std::to_string (c.realisation.voix) + ")");
        const auto& rm = c.recette.roles.reglagesMelodie;
        const int plafond = std::max (60, (rm.registre.bas + rm.registre.haut - rm.ambitus) / 2);
        bool registre = true, sons = true, cible = true;
        for (size_t k = 0; k < c.realisation.hauteurs.size(); ++k)
        {
            const auto s = sonsDe (base, c, k);
            std::set<int> la;
            for (int h : c.realisation.hauteurs[k])
            {
                registre = registre && h >= 48 && h <= plafond;
                la.insert (cl (h));
            }
            // Tous les sons, sauf au plus un : la quinte, ou la fondamentale d'un accord d'au moins quatre sons.
            int manquent = 0;
            for (int x : s.classes)
                if (! la.count (x))
                {
                    ++manquent;
                    const bool quinte = x == cl (s.fondamentale + 7) || x == cl (s.fondamentale + 6) || x == cl (s.fondamentale + 8);
                    sons = sons && (quinte || (x == s.fondamentale && s.classes.size() >= 4 && s.basse == s.fondamentale));
                }
            sons = sons && manquent <= 1;
            for (int x : la)
                sons = sons && std::find (s.classes.begin(), s.classes.end(), x) != s.classes.end();
        }
        // La basse jouee : le premier temps de chaque case a la classe de la basse de l'accord (son renversement).
        const double npc = static_cast<double> (c.recette.temps) / c.recette.accordsParMesure;
        for (const auto& n : c.basse.notes)
        {
            const double t = n.debut / npc;
            if (std::abs (t - std::round (t)) < 1e-9)
                cible = cible && cl (n.hauteur) == sonsDe (base, c, static_cast<size_t> (std::lround (t))).basse;
        }
        verifier (registre, quoi + " : voix d'accord entre do3 et le bas de la fenetre de la melodie");
        verifier (sons, quoi + " : chaque accord a ses sons (quinte, ou fondamentale d'un accord de quatre sons, omise au plus)");
        verifier (cible, quoi + " : la basse joue la basse de l'accord au premier temps de chaque case");
        bool aucuneErreur = true;
        for (const auto& v : c.realisation.verdicts)
            aucuneErreur = aucuneErreur && ! (v.regle == "voix-sons" || v.regle == "voix-basse");
        verifier (aucuneErreur, quoi + " : ni voix-sons ni voix-basse dans les verdicts");
        bool remarque = false;
        for (const auto& r : c.realisation.remarques)
            remarque = remarque || contient (r, "voix elastiques : 3 voix d'accord");
        verifier (remarque, quoi + " : la remarque dit le nombre de voix et sa raison");
        verifier (! exporterMidi (base, c).empty() && ! exporterMusicXml (base, c).empty(), quoi + " : exports");
        verifier (contient (rapport (base, c), "la basse de l'accord (voix elastiques)"), quoi + " : raison de la cible au rapport");
        // Moins d'avis qu'en voix imposees (le but du reglage).
        const auto sans = composerTexte (base, avecVoix (json, R"({ "nombre": 4 })"), erreur);
        // Etape AC : la melodie se place deja au-dessus des accords, a quatre voix aussi : pas plus d'avis (avant : moins).
        verifier (sans && c.avis.size() <= sans.avis.size(), quoi + " : pas plus d'avis du critique qu'a quatre voix imposees");
        // Meme recette, memes fichiers.
        const auto c2 = composerTexte (base, avecVoix (json, R"({ "elastiques": true })"), erreur);
        verifier (exporterMidi (base, c) == exporterMidi (base, c2) && rapport (base, c) == rapport (base, c2), quoi + " : deterministe");
    }

    // 3. Melodie seule : trois voix sous elle, la voix grave porte la basse de l'accord.
    {
        std::string j = pop;
        const auto debut = j.find ("\"basse\":");
        const auto fin = j.find ("},", debut);
        j.erase (debut, fin + 2 - debut);
        const auto c = composerTexte (base, avecVoix (j, R"({ "elastiques": true })"), erreur);
        verifier (c && ! c.basseLibre && c.realisation.voix == 3, "elastiques, melodie seule : trois voix : " + erreur);
        bool basse = true;
        for (size_t k = 0; c && k < c.realisation.hauteurs.size(); ++k)
            basse = basse && cl (c.realisation.hauteurs[k][0]) == sonsDe (base, c, k).basse;
        verifier (basse, "elastiques, melodie seule : la voix grave porte la basse de l'accord");
    }

    // 4. Basse qui suit le motif et melodie : la voix grave reste celle de la basse, trois voix d'accord au-dessus.
    {
        std::string j = pop;
        const auto p = j.find ("\"fondamentale-quinte\"");
        j.replace (p, std::string ("\"fondamentale-quinte\"").size(), "\"motif\"");
        const auto c = composerTexte (base, avecVoix (j, R"({ "elastiques": true })"), erreur);
        verifier (c && ! c.basseLibre && c.realisation.voix == 4 && premiereVoixAccords (c) == 1,
                  "elastiques, basse qui suit le motif : quatre voix dont la grave : " + erreur);
    }

    // 5. Nombre de voix impose : rien ne change, une remarque le dit.
    {
        const auto a = composerTexte (base, pop, erreur);
        const auto b = composerTexte (base, avecVoix (pop, R"({ "nombre": 4, "texture": "independantes", "elastiques": true })"), erreur);
        bool dit = false;
        for (const auto& r : b.realisation.remarques)
            dit = dit || contient (r, "imposes, gardes tels quels");
        verifier (a && b && a.realisation.hauteurs == b.realisation.hauteurs && dit, "elastiques : nombre impose garde, remarque");
    }

    // 6. Voicing sans fondamentale : accords de septieme, basse marchante jouee a part (regle voix-basse-libre).
    {
        const auto c = composerTexte (base, R"({ "recette": 1, "tonique": "fa", "mode": "ionien", "style": "style-jazz", "graine": 7, "tempo": 120,
            "harmonie": { "sons": 4 }, "sections": [{ "mesures": 4, "progression": ["ii7", "V7", "iii7", "vi7"] }],
            "voix": { "elastiques": true }, "roles": { "basse": { "jeu": "marchante" }, "melodie": {} } })", erreur);
        verifier (static_cast<bool> (c), "elastiques, septiemes : composee : " + erreur);
        bool ok = c && c.realisation.voix == 3;
        for (size_t k = 0; ok && k < c.realisation.hauteurs.size(); ++k)
        {
            const auto s = sonsDe (base, c, k);
            std::set<int> la;
            for (int h : c.realisation.hauteurs[k])
                la.insert (cl (h));
            ok = s.classes.size() == 4 && la.size() == 3 && la.count (cl (s.fondamentale + 4)) + la.count (cl (s.fondamentale + 3)) == 1;
        }
        verifier (ok, "elastiques, septiemes : trois voix, la tierce toujours la, un son omis");
    }

    // 7. Critique "melodie contre accords" (regles critique-*) : chaque avis se verifie a part.
    {
        const auto c = composerTexte (base, pop, erreur);
        verifier (c && ! c.avis.empty(), "critique : des avis sur o-pop a quatre voix");
        const std::set<std::string> regles { "critique-doublure", "critique-croisement", "critique-seconde", "critique-densite" };
        bool bons = true, croisement = false;
        const double npc = static_cast<double> (c.recette.temps) / c.recette.accordsParMesure;
        for (const auto& a : c.avis)
        {
            bons = bons && regles.count (a.regle) && a.gravite == Gravite::avertissement;
            bool note = false;
            for (const auto& n : c.melodie.notes)
                note = note || (std::abs (n.debut - a.date) < 1e-9 && n.hauteur == a.melodie);
            bons = bons && note && a.case_ == static_cast<int> (std::floor (a.date / npc + 1e-9));
            const auto& h = c.realisation.hauteurs[static_cast<size_t> (a.case_)];
            const int haut = *std::max_element (h.begin() + 1, h.end()); // la voix grave est celle de la basse
            if (a.regle == "critique-croisement")
            {
                croisement = true;
                bons = bons && a.melodie < haut && a.accord == haut;
            }
            if (a.regle == "critique-doublure")
                bons = bons && a.accord == haut && (a.melodie == haut || a.melodie == haut + 12);
            if (a.regle == "critique-seconde")
                bons = bons && (a.melodie - a.accord == 1 || a.melodie - a.accord == 13)
                       && std::find (h.begin() + 1, h.end(), a.accord) != h.end();
        }
        verifier (bons, "critique : chaque avis tient (note de melodie, case, intervalle, voix haute)");
        // Etape AC : la melodie ne croise plus les accords d'elle-meme (regle melodie-registre) ; le critique doit encore
        // voir un croisement pose a la main : la voix haute de la premiere case montee au-dessus de la premiere note.
        verifier (! croisement, "critique : o-pop a quatre voix, la melodie ne croise plus la voix haute (etape AC)");
        {
            Composition e = c;
            const auto& n0 = c.melodie.notes.front();
            auto& h0 = e.realisation.hauteurs[0];
            *std::max_element (h0.begin() + 1, h0.end()) = n0.hauteur + 2;
            bool vu = false;
            for (const auto& a : critiquerMelodieAccords (base, e))
                vu = vu || (a.regle == "critique-croisement" && a.date == n0.debut && a.accord == n0.hauteur + 2);
            verifier (vu, "critique : une voix d'accord posee au-dessus de la melodie, un avis de croisement");
        }
        const auto texte = rapport (base, c);
        verifier (contient (texte, "Melodie contre accords : ") && contient (texte, "Propositions :"), "critique : section du rapport");

        // Densite : une case serree sous la melodie.
        Composition d = c;
        const auto& n0 = c.melodie.notes.front();
        auto& h0 = d.realisation.hauteurs[0];
        h0 = { 40, n0.hauteur - 2, n0.hauteur - 4, n0.hauteur - 5, n0.hauteur - 7, n0.hauteur - 9 };
        d.basse.notes.clear();
        bool densite = false;
        for (const auto& a : critiquerMelodieAccords (base, d))
            densite = densite || (a.regle == "critique-densite" && a.date == n0.debut);
        verifier (densite, "critique : six notes serrees attaquees ensemble, un avis de densite");

        // Propositions (regle critique-propositions) : voix elastiques en fait moins, "laisser" en dernier.
        const auto p = proposer (base, c);
        bool elastiques = false;
        for (const auto& x : p)
            elastiques = elastiques || (x.id == "voix-elastiques" && x.apres <= x.avant && x.avant == static_cast<int> (c.avis.size()));
        verifier (! p.empty() && p.back().id == "laisser" && p.back().apres == p.back().avant, "propositions : laisser en dernier");
        verifier (elastiques, "propositions : voix elastiques, pas plus d'avis apres");
        verifier (critiquerMelodieAccords (base, composerTexte (base, lire (savoir / ".." / "recettes" / "electro.json"), erreur)).empty(),
                  "critique : rien sans melodie");
    }

    // 8. Sorties combinables (regle export-sorties).
    {
        const auto quatre = lire (ecoute / "p-eolien-quatre-roles.json");
        const auto a = composerTexte (base, quatre, erreur);
        const auto b = composerTexte (base, avecExport (quatre, R"({ "sorties": "roles" })"), erreur);
        verifier (a && b && exporterMidi (base, a) == exporterMidi (base, b), "sorties : roles = la table d'avant");

        const auto u = composerTexte (base, avecExport (quatre, R"({ "sorties": "un-canal" })"), erreur);
        const auto lu = relire (exporterMidi (base, u));
        verifier (lu.lu && lu.canaux == std::vector<int> { 0 } && ! lu.chevauchement, "sorties : un canal, une piste, aucun chevauchement");
        verifier (tableSorties (u).size() == 1, "sorties : un canal, une ligne de table");

        const auto s = composerTexte (base, avecExport (avecVoix (quatre, R"({ "elastiques": true })"), R"({ "sorties": "voix-separees" })"), erreur);
        const auto t = tableSorties (s);
        const auto ls = relire (exporterMidi (base, s));
        std::vector<int> attendus;
        for (const auto& x : t)
            attendus.push_back (x.canal);
        std::set<int> distincts (attendus.begin(), attendus.end());
        verifier (s && ls.lu && ls.canaux == attendus && distincts.size() == attendus.size() && ! distincts.count (9)
                      && static_cast<int> (t.size()) == 3 + s.realisation.voix,
                  "sorties : voix separees, un canal par voix, le 10 saute");
        verifier (! ls.chevauchement && std::all_of (ls.polyphonie.begin(), ls.polyphonie.end(), [] (int x) { return x <= 1; }),
                  "sorties : voix separees, chaque piste monophonique");

        // Motif d'accords et basse libre : les voix d'accord gardent le rythme des voix du haut (la plus grave n'est
        // pas jouee comme la basse du motif). o-jazz : motif charleston.
        const auto j = composerTexte (base, avecExport (avecVoix (jazz, R"({ "elastiques": true })"), R"({ "sorties": "voix-separees" })"), erreur);
        const auto lj = relire (exporterMidi (base, j));
        const auto tj = tableSorties (j);
        std::vector<int> accords;
        for (size_t i = 0; i < tj.size() && i < lj.attaques.size(); ++i)
            if (tj[i].role == "accords")
                accords.push_back (lj.attaques[i]);
        verifier (j && accords.size() == 3 && accords[0] == accords[1] && accords[1] == accords[2],
                  "sorties : motif et basse libre, les trois voix d'accord ont le meme rythme");

        // Trop de canaux en voix separees (une realisation fabriquee a 15 voix) : table vide, composer le refuse
        // en nommant export.sorties.
        Composition trop = s;
        trop.realisation.voix = 15;
        verifier (tableSorties (trop).empty() && exporterMidi (base, trop).empty(), "sorties : plus de 15 canaux, table vide");

        // Sans roles, les sorties sont refusees ; une valeur inconnue aussi.
        const auto refus = lireRecette (base, avecExport (lire (savoir / ".." / "recettes" / "electro.json"), R"({ "sorties": "un-canal" })"));
        verifier (! refus && contient (refus.erreur, "export.sorties"), "sorties : refusees sans roles, le message nomme le champ");
        verifier (! lireRecette (base, avecExport (quatre, R"({ "sorties": "tout" })")), "sorties : valeur inconnue refusee");
    }
}
