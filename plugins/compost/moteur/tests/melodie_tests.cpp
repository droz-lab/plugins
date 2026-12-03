// Tests de la melodie liee aux accords (paliers/PALIER-3.md, etape O ; regles melodie-* de savoir/regles/lignes.json).
// Les verifications refont les definitions a part (types de notes etrangeres d'Open Music Theory, temps forts,
// cadences) : elles ne reprennent pas le code du moteur.
#include "essais.h"

#include "compost/accords.h"
#include "compost/lignes.h"
#include "compost/recette.h"

#include <algorithm>
#include <cmath>
#include <fstream>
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

std::string avecRoles (std::string json, const std::string& roles)
{
    const auto fin = json.rfind ('}');
    return json.substr (0, fin) + ", \"roles\": " + roles + " }";
}

int cl (int h) { return ((h % 12) + 12) % 12; }

struct Harmonie
{
    int tonique = 0;
    std::set<int> gamme;
    std::vector<std::set<int>> sons;
    std::vector<int> fondamentale;
};

Harmonie harmonieDe (const Base& base, const Composition& c)
{
    Harmonie h;
    const Mode* mode = base.mode (c.recette.mode);
    const Systeme* s = base.systeme (mode->systeme);
    const auto ton = s->lireNote (c.recette.tonique);
    h.tonique = s->classeNote (*ton);
    for (const auto& d : mode->degres)
        h.gamme.insert (cl (s->classeRelative (d) + h.tonique));
    for (const auto& a : c.accords)
    {
        std::set<int> e;
        for (int k : classesAccord (*s, a))
            e.insert (cl (k + h.tonique));
        h.sons.push_back (e);
        Accord droit = a;
        droit.renversement = 0;
        h.fondamentale.push_back (cl (classesAccord (*s, droit)[0] + h.tonique));
    }
    return h;
}

bool commence (const std::string& s, const char* p) { return s.rfind (p, 0) == 0; }

// Verifie toutes les proprietes d'une melodie composee. "quoi" nomme le cas dans les messages.
void verifierMelodie (const Base& base, const Composition& c, const std::string& quoi)
{
    const auto& m = c.melodie;
    const auto& r = c.recette;
    const auto& rm = r.roles.reglagesMelodie;
    verifier (! m.notes.empty() && m.notes.size() == m.raisons.size(), quoi + " : notes et raisons");
    if (m.notes.empty())
        return;
    const auto h = harmonieDe (base, c);
    const double npc = static_cast<double> (r.temps) / r.accordsParMesure;
    const int lo = (rm.registre.bas + rm.registre.haut - rm.ambitus) / 2;
    int mini = 999, maxi = -1;
    bool ok = true;
    std::string pourquoi;
    const auto faute = [&] (size_t i, const std::string& t)
    {
        if (ok)
            pourquoi = "note " + std::to_string (i) + " (" + std::to_string (m.notes[i].hauteur) + ", t " + std::to_string (m.notes[i].debut)
                       + ") : " + t + " ; " + m.raisons[i];
        ok = false;
    };
    for (size_t i = 0; i < m.notes.size(); ++i)
    {
        const auto& n = m.notes[i];
        mini = std::min (mini, n.hauteur);
        maxi = std::max (maxi, n.hauteur);
        if (! commence (m.raisons[i], "melodie-"))
            faute (i, "raison sans regle");
        if (! (n.fin > n.debut))
            faute (i, "duree nulle");
        if (i + 1 < m.notes.size() && n.fin > m.notes[i + 1].debut + 1e-9)
            faute (i, "chevauchement");
        if (i > 0 && std::abs (n.hauteur - m.notes[i - 1].hauteur) > 12)
            faute (i, "intervalle de plus d'une octave");
        const size_t k = static_cast<size_t> (std::floor (n.debut / npc + 1e-9));
        const double dansMesure = n.debut - std::floor (n.debut / r.temps + 1e-9) * r.temps;
        const bool fort = std::abs (n.debut - static_cast<double> (k) * npc) < 1e-9 || std::abs (dansMesure) < 1e-9
                          || (r.temps == 4 && std::abs (dansMesure - 2.0) < 1e-9);
        const bool son = h.sons[k].count (cl (n.hauteur)) > 0;
        const int avant = i > 0 ? m.notes[i - 1].hauteur : -1;
        const int apres = i + 1 < m.notes.size() ? m.notes[i + 1].hauteur : -1;
        if (! son && ! h.gamme.count (cl (n.hauteur)))
            faute (i, "chromatisme");
        if (fort && ! son)
        {
            // Appoggiature (Open Music Theory) : abordee par saut, quittee par degre conjoint dans l'autre sens.
            const bool appog = m.raisons[i].find ("appoggiature") != std::string::npos && avant >= 0 && apres >= 0
                               && std::abs (n.hauteur - avant) >= 3 && std::abs (apres - n.hauteur) <= 2
                               && (n.hauteur - avant) * (apres - n.hauteur) < 0 && h.sons[k].count (cl (apres));
            if (! appog)
                faute (i, "temps fort hors de l'accord");
        }
        if (! fort && ! son)
        {
            const bool passage = avant >= 0 && apres >= 0 && std::abs (n.hauteur - avant) <= 2 && std::abs (apres - n.hauteur) <= 2
                                 && (n.hauteur - avant) * (apres - n.hauteur) > 0;
            const bool broderie = avant >= 0 && apres == avant && std::abs (n.hauteur - avant) <= 2 && n.hauteur != avant;
            // Retard : la note tenue sur le temps fort suivant, son de l'accord d'avant, resolue par degre conjoint.
            const size_t kf = std::min (c.accords.size() - 1, static_cast<size_t> (std::floor (n.fin / npc - 1e-9)));
            const bool retard = m.raisons[i].find ("retard") != std::string::npos && kf != k && h.sons[k].count (cl (n.hauteur))
                                && apres >= 0 && std::abs (apres - n.hauteur) <= 2;
            const bool retardSurSon = m.raisons[i].find ("retard") != std::string::npos && h.sons[k].count (cl (n.hauteur));
            if (! passage && ! broderie && ! retard && ! retardSurSon)
                faute (i, "note etrangere d'aucun type");
        }
        // Un retard tenu sur le temps fort : hors de l'accord du temps fort, resolu par degre conjoint.
        if (m.raisons[i].find ("retard") != std::string::npos)
        {
            const size_t kf = std::min (c.accords.size() - 1, static_cast<size_t> (std::floor ((n.fin - 1e-9) / npc)));
            if (kf == k || h.sons[kf].count (cl (n.hauteur)) || apres < 0 || std::abs (apres - n.hauteur) > 2 || apres == n.hauteur)
                faute (i, "retard mal forme");
        }
    }
    verifier (ok, quoi + " : " + pourquoi);
    verifier (mini >= lo && maxi <= lo + rm.ambitus && maxi - mini <= rm.ambitus, quoi + " : ambitus et registre");

    // Fin de chaque section : la derniere note, longue (jusqu'au bout de la section), sur la tonique si l'accord la
    // contient (regle melodie-cadence), sauf contrainte relachee (remarque du rapport).
    bool relache = false;
    for (const auto& rq : m.remarques)
        relache = relache || rq.find ("cadence relachee") != std::string::npos || rq.find ("saut relache") != std::string::npos;
    double finSection = 0.0;
    for (const auto& s : r.sections)
    {
        finSection += s.mesures * r.temps;
        size_t der = 0;
        for (size_t i = 0; i < m.notes.size(); ++i)
            if (m.notes[i].debut < finSection - 1e-9)
                der = i;
        const auto& n = m.notes[der];
        const size_t k = static_cast<size_t> (std::floor (n.debut / npc + 1e-9));
        verifier (std::abs (n.fin - finSection) < 1e-9 && n.fin - n.debut >= std::min (npc, 1.0) - 1e-9, quoi + " : fin de section longue");
        if (! relache && h.sons[k].count (h.tonique))
            verifier (cl (n.hauteur) == h.tonique, quoi + " : fin de section sur la tonique");
        if (! relache && ! h.sons[k].count (h.tonique) && h.fondamentale[k] == cl (h.tonique + 7))
        {
            const int d = cl (n.hauteur - h.tonique);
            verifier (d == 1 || d == 2 || d == 10 || d == 11, quoi + " : demi-cadence, degre 2 ou 7 sur V");
        }
    }

    // Retour apres un saut, sur le squelette : apres une quarte ou plus, pas de mouvement dans le meme sens.
    if (! relache)
    {
        std::vector<int> sq;
        for (size_t i = 0; i < m.notes.size(); ++i)
            if (commence (m.raisons[i], "melodie-squelette") || commence (m.raisons[i], "melodie-cadence")
                || commence (m.raisons[i], "melodie-repetition"))
                sq.push_back (m.notes[i].hauteur);
        bool retour = true;
        for (size_t i = 2; i < sq.size(); ++i)
            if (std::abs (sq[i - 1] - sq[i - 2]) >= 5 && sq[i] != sq[i - 1] && (sq[i - 1] - sq[i - 2]) * (sq[i] - sq[i - 1]) > 0)
                retour = false;
        verifier (retour, quoi + " : retour apres un saut (squelette)");
    }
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
}

void essaisMelodie (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const Base base = chargerBase (savoir);
    if (! base.valide())
        return;
    const auto recettes = savoir / ".." / "recettes";

    // Les recettes d'ecoute de l'etape O, puis les recettes de base avec une melodie, toutes densites, plusieurs graines,
    // avec et sans basse posee, en 4/4, 3/4 et deux accords par mesure.
    std::vector<std::pair<std::string, std::string>> cas;
    for (const char* nom : { "o-pop", "o-jazz", "o-fx-mineur-plus" })
        cas.push_back ({ nom, lire (recettes / "ecoute" / (std::string (nom) + ".json")) });
    // Deux accords par mesure, en 4/4 et en 2/4, ornements frequents.
    for (const char* mesure : { "4/4", "2/4" })
    {
        std::string j = lire (recettes / "ecoute" / "o-pop.json");
        const auto remplacer = [&] (const std::string& a, const std::string& b) { j.replace (j.find (a), a.size(), b); };
        remplacer ("\"accords_par_mesure\": 1", "\"accords_par_mesure\": 2");
        remplacer ("\"mesure\": \"4/4\"", std::string ("\"mesure\": \"") + mesure + "\"");
        remplacer ("\"densite\": \"croches\"", "\"densite\": \"croches\", \"ornements\": 0.8");
        cas.push_back ({ std::string ("o-pop deux accords par mesure ") + mesure, j });
    }
    for (const char* nom : { "rock-pop-folk", "jazz-funk-hiphop", "classique-savante", "electro", "perso" })
    {
        std::string base0 = lire (recettes / (std::string (nom) + ".json"));
        int z = 0;
        for (const char* densite : { "blanches", "noires", "croches" })
            for (const char* basse : { "", "\"basse\": { \"jeu\": \"marchante\" }, " })
                for (const char* mesure : { "", "3/4" })
                {
                    std::string j = base0;
                    if (*mesure && j.find ("\"mesure\"") != std::string::npos)
                        continue; // la recette a deja sa mesure
                    if (*mesure)
                        j = j.substr (0, j.rfind ('}')) + ", \"mesure\": \"3/4\" }";
                    j = avecRoles (j, std::string ("{ ") + basse + "\"melodie\": { \"densite\": \"" + densite + "\", \"ornements\": 0.6 } }");
                    const auto p = j.find ("\"graine\": ");
                    if (p != std::string::npos)
                        j = j.substr (0, p) + "\"graine\": " + std::to_string (1000 + 37 * z++) + ", \"_" + j.substr (p + 1);
                    cas.push_back ({ std::string (nom) + " " + densite + (*basse ? " basse" : "") + (*mesure ? " 3/4" : ""), j });
                }
    }
    int composees = 0, appoggiatures = 0, retards = 0, passages = 0, broderies = 0;
    for (auto& [nom, json] : cas)
    {
        // "_graine" n'est pas un champ : on retire la marque laissee par le remplacement ci-dessus.
        if (const auto p = json.find (", \"_graine\": "); p != std::string::npos)
            json.erase (p, json.find_first_of (",}", p + 2) - p);
        std::string erreur;
        const auto c = composerTexte (base, json, erreur);
        verifier (erreur.empty(), "melodie " + nom + " : " + erreur);
        if (! erreur.empty())
            continue;
        ++composees;
        verifierMelodie (base, c, "melodie " + nom);
        for (const auto& rs : c.melodie.raisons)
        {
            appoggiatures += rs.find ("appoggiature") != std::string::npos;
            retards += rs.find ("retard") != std::string::npos;
            passages += rs.find ("note de passage") != std::string::npos;
            broderies += rs.find ("broderie") != std::string::npos;
        }
        // Meme graine, meme melodie.
        const auto c2 = composerTexte (base, json, erreur);
        verifier (c2.melodie.notes == c.melodie.notes && c2.melodie.raisons == c.melodie.raisons, "melodie " + nom + " : meme graine, meme melodie");
        // Exports : piste Melodie canal 4, partie P4 en cle de sol.
        const auto midi = exporterMidi (base, c);
        verifier (std::search (midi.begin(), midi.end(), std::begin ("Melodie"), std::begin ("Melodie") + 7) != midi.end()
                      && std::find (midi.begin(), midi.end(), std::uint8_t (0x93)) != midi.end(),
                  "melodie " + nom + " : piste MIDI Melodie, canal 4");
        const auto xml = exporterMusicXml (base, c);
        verifier (xml.find ("<part id=\"P4\">") != std::string::npos && xml.find ("<part-name>Melodie</part-name>") != std::string::npos,
                  "melodie " + nom + " : partie MusicXML P4");
        const auto rap = rapport (base, c);
        verifier (rap.find ("Melodie : densite") != std::string::npos && rap.find ("melodie-squelette") != std::string::npos,
                  "melodie " + nom + " : rapport");
    }
    verifier (composees == static_cast<int> (cas.size()), "melodie : toutes les recettes composees");
    verifier (appoggiatures > 0 && retards > 0 && passages > 0 && broderies > 0,
              "melodie : chaque type d'ornement apparait (" + std::to_string (appoggiatures) + " appoggiatures, " + std::to_string (retards)
                  + " retards, " + std::to_string (passages) + " passages, " + std::to_string (broderies) + " broderies)");

    // Graines differentes, melodies differentes (au moins une fois sur cinq).
    {
        const std::string j = lire (recettes / "ecoute" / "o-pop.json");
        std::string erreur;
        const auto c0 = composerTexte (base, j, erreur);
        int differentes = 0;
        for (int g = 1; g <= 5; ++g)
        {
            std::string jg = j;
            const auto p = jg.find ("\"graine\": 20261203");
            jg.replace (p, 18, "\"graine\": " + std::to_string (g));
            const auto cg = composerTexte (base, jg, erreur);
            differentes += cg.melodie.notes != c0.melodie.notes;
        }
        verifier (differentes >= 1, "melodie : la graine change la melodie");
    }

    // Reprise aa' (regle melodie-repetition) : dans o-pop, la phrase 2 (mesures 5 a 8) reprend le rythme des mesures 1
    // a 3 et les notes du squelette de la premiere moitie de la phrase 1.
    {
        std::string erreur;
        const auto c = composerTexte (base, lire (recettes / "ecoute" / "o-pop.json"), erreur);
        std::vector<double> r1, r2;
        std::vector<int> s1, s2;
        for (size_t i = 0; i < c.melodie.notes.size(); ++i)
        {
            const auto& n = c.melodie.notes[i];
            const bool sq = c.melodie.raisons[i].find ("melodie-squelette") == 0 || c.melodie.raisons[i].find ("melodie-repetition") == 0;
            if (n.debut < 12.0 - 1e-9) r1.push_back (n.debut);
            else if (n.debut >= 16.0 - 1e-9 && n.debut < 28.0 - 1e-9) r2.push_back (n.debut - 16.0);
            if (sq && n.debut < 8.0 - 1e-9) s1.push_back (n.hauteur);
            if (sq && n.debut >= 16.0 - 1e-9 && n.debut < 24.0 - 1e-9) s2.push_back (n.hauteur);
        }
        verifier (r1 == r2 && ! r1.empty(), "melodie-repetition : meme rythme dans la phrase 2");
        verifier (s1 == s2 && ! s1.empty(), "melodie-repetition : memes notes de squelette en tete de la phrase 2");
    }

    // Critique basse contre melodie (regle melodie-critique) : octaves paralleles entre deux temps forts comptees ; une
    // note de temps faible qui fait une octave avec la basse en partant d'un temps fort ne compte pas.
    {
        std::string erreur;
        auto c = composerTexte (base, avecRoles (lire (recettes / "rock-pop-folk.json"), R"({ "melodie": {} })"), erreur);
        verifier (erreur.empty(), "melodie-critique : composition");
        if (erreur.empty())
        {
            const double npc = static_cast<double> (c.recette.temps) / c.recette.accordsParMesure;
            const int b0 = c.realisation.hauteurs[0][0], b1 = c.realisation.hauteurs[1][0];
            LigneRole l;
            l.notes = { { 0.0, npc, 0, b0 + 24, 85 }, { npc, 2 * npc, 0, b1 + 24, 85 } };
            l.raisons = { "melodie-squelette : a", "melodie-squelette : b" };
            const auto v = critiquerMelodie (base, c, l);
            const bool octaves = b0 != b1 && std::any_of (v.begin(), v.end(), [] (const Verdict& x) {
                return x.regle == "melodie-critique" && x.texte.find ("octaves paralleles") != std::string::npos; });
            verifier (octaves && v.size() == 1, "melodie-critique : octaves paralleles entre temps forts comptees");
            // Temps fort -> temps faible : rien n'est compte.
            LigneRole f;
            f.notes = { { 0.0, npc / 2, 0, b0 + 24, 85 }, { npc / 2, npc, 0, b0 + 31, 85 } };
            f.raisons = { "melodie-squelette : a", "melodie-ornement : b" };
            verifier (critiquerMelodie (base, c, f).empty(), "melodie-critique : une note de temps faible apres le temps fort ne compte pas");
            // En texture fusion, la meme faute est une licence.
            c.recette.ecriture.texture = Texture::fusion;
            const auto vf = critiquerMelodie (base, c, l);
            verifier (! vf.empty() && vf[0].gravite == Gravite::licence, "melodie-critique : licence en texture fusion");
        }
    }

    // Une recette sans melodie ne change pas : le chemin d'avant (les fichiers de reference le verifient aussi).
    {
        std::string erreur;
        const auto c = composerTexte (base, lire (recettes / "rock-pop-folk.json"), erreur);
        verifier (c.melodie.notes.empty() && ! c.recette.roles.melodie, "melodie : absente sans roles.melodie");
    }
}
