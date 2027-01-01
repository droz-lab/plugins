// Tests des lignes liees aux accords : basse et arpege (paliers/PALIER-3.md, etape M ; regles basse-*, arpege-*,
// export-roles de savoir/regles/lignes.json).
#include "essais.h"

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

// Ajoute une section "roles" a une recette JSON (avant la derniere accolade).
std::string avecRoles (std::string json, const std::string& roles)
{
    const auto fin = json.rfind ('}');
    return json.substr (0, fin) + ", \"roles\": " + roles + " }";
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

int classe (int h) { return ((h % 12) + 12) % 12; }

// La somme des durees de chaque mesure d'une partie MusicXML (notes sans <chord/>, silences compris).
std::vector<int> dureesDesMesures (const std::string& x, const std::string& partie)
{
    std::vector<int> o;
    const auto debut = x.find ("<part id=\"" + partie + "\">");
    if (debut == std::string::npos)
        return o;
    const auto fin = x.find ("</part>", debut);
    size_t p = debut;
    while (true)
    {
        const auto m = x.find ("<measure ", p);
        if (m == std::string::npos || m > fin)
            break;
        const auto mf = x.find ("</measure>", m);
        int somme = 0;
        size_t q = m;
        while (true)
        {
            const auto n = x.find ("<note>", q);
            if (n == std::string::npos || n > mf)
                break;
            const auto nf = x.find ("</note>", n);
            const auto note = x.substr (n, nf - n);
            const auto d = note.find ("<duration>");
            if (note.find ("<chord/>") == std::string::npos && d != std::string::npos)
                somme += std::stoi (note.substr (d + 10));
            q = nf;
        }
        o.push_back (somme);
        p = mf;
    }
    return o;
}

// Pour chaque piste d'un fichier MIDI : son nom et les canaux de ses debuts de note (lecture des evenements).
std::vector<std::pair<std::string, std::set<int>>> canauxParPiste (const std::vector<std::uint8_t>& m)
{
    std::vector<std::pair<std::string, std::set<int>>> o;
    size_t p = 14;
    while (p + 8 <= m.size())
    {
        const size_t longueur = (size_t (m[p + 4]) << 24) | (size_t (m[p + 5]) << 16) | (size_t (m[p + 6]) << 8) | m[p + 7];
        size_t i = p + 8;
        const size_t fin = std::min (m.size(), i + longueur);
        std::pair<std::string, std::set<int>> piste;
        while (i < fin)
        {
            while (i < fin && (m[i] & 0x80) != 0) ++i; // temps delta
            ++i;
            if (i >= fin) break;
            const int statut = m[i];
            if (statut == 0xFF)
            {
                const int type = m[i + 1];
                const size_t l = m[i + 2]; // noms et metas courts : une longueur d'un octet
                if (type == 0x03)
                    piste.first.assign (reinterpret_cast<const char*> (&m[i + 3]), l);
                i += 3 + l;
            }
            else
            {
                if ((statut & 0xF0) == 0x90)
                    piste.second.insert (statut & 0x0F);
                i += 3;
            }
        }
        o.push_back (piste);
        p += 8 + longueur;
    }
    return o;
}

const char* jeux[] = { "motif", "tenue", "pulsee", "fondamentale-quinte", "octaves", "marchante",
                      // Etape YB : la pedale (tonique), le tumbao (rien au premier temps) et le shuffle (bati sur la
                      // fondamentale) ne commencent pas une case par la voix grave : exemptes de ce controle.
                      "croches", "contretemps", "pedale", "fondamentale-quinte-octave", "arpege-1-3-5", "poussee", "reggae", "tumbao",
                      "funk", "shuffle",
                      // Etape AG : la psytrance laisse la premiere double croche au kick (exemptee).
                      "roulante", "psytrance", "pointee", "galop", "slap", "dub", "drum-and-bass", "hip-hop", "bossa", "afrobeat", "deux-doubles" };
bool sansCibleEnTete (const std::string& jeu) { return jeu == "pedale" || jeu == "tumbao" || jeu == "shuffle" || jeu == "psytrance" || jeu == "deux-doubles"; }
}

void essaisLignes (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const Base base = chargerBase (savoir);
    verifier (base.valide(), "lignes : base chargee");
    if (! base.valide())
        return;
    const auto recettes = savoir / ".." / "recettes";

    // Lecture de la section "roles" : refus qui nomment le champ.
    {
        const std::string r0 = lire (recettes / "rock-pop-folk.json");
        const auto refus = [&] (const std::string& roles, const std::string& champ)
        {
            const auto r = lireRecette (base, avecRoles (r0, roles));
            verifier (! r && r.erreur.find (champ) != std::string::npos, "recette-roles : refus " + roles + " -> " + r.erreur);
        };
        refus (R"({ "basse": { "jeu": "zouk" } })", "roles.basse.jeu");
        refus (R"({ "basse": { "registre": ["mi1", "re2"] } })", "roles.basse.registre");
        refus (R"({ "basse": { "inconnu": 1 } })", "roles.basse.inconnu");
        refus (R"({ "arpege": { "vitesse": "1/12" } })", "roles.arpege.vitesse");
        refus (R"({ "arpege": { "gate": 3 } })", "roles.arpege.gate");
        refus (R"({ "arpege": { "octaves": 5 } })", "roles.arpege.octaves");
        refus (R"({ "melodie": { "densite": "doubles" } })", "roles.melodie.densite");
        refus (R"({ "melodie": { "ambitus": 30 } })", "roles.melodie.ambitus");
        refus (R"({ "melodie": { "ornements": 2 } })", "roles.melodie.ornements");
        refus (R"({ "melodie": { "registre": ["do4", "fa4"] } })", "roles.melodie.registre");
        refus (R"({})", "roles");
        const auto ok = lireRecette (base, avecRoles (r0, R"({ "basse": { "jeu": "marchante", "approche": "corpus", "registre": ["mi1", "sol3"] },
                                                            "arpege": { "ordre": "alberti", "vitesse": "1/8t", "octaves": 2, "gate": 1.2, "redemarrage": "proche", "voix": "toutes" } })"));
        verifier (static_cast<bool> (ok) && ok.valeur->roles.basse && ok.valeur->roles.arpege
                      && ok.valeur->roles.reglagesBasse.jeu == JeuBasse::marchante
                      && ok.valeur->roles.reglagesBasse.registre == Tessiture { 28, 55 }
                      && std::abs (ok.valeur->roles.reglagesArpege.pas - 1.0 / 3.0) < 1.0e-12
                      && ok.valeur->roles.reglagesArpege.ordre == OrdreArpege::alberti && ok.valeur->roles.reglagesArpege.voix == 0,
                  "recette-roles : lue : " + ok.erreur);
    }

    // basse-cible et basse-registre : sur toutes les recettes de reference et tous les jeux, la premiere note de chaque
    // case a la classe de la voix grave realisee, et toutes les notes sont dans le registre.
    for (const char* nom : { "classique-savante", "rock-pop-folk", "jazz-funk-hiphop", "electro", "perso" })
        for (const char* jeu : jeux)
            for (const char* approche : { "aucune", "corpus" })
            {
                std::string erreur;
                const std::string quoi = std::string ("basse-cible : ") + nom + ", " + jeu + ", " + approche;
                const auto c = composerTexte (base, avecRoles (lire (recettes / (std::string (nom) + ".json")),
                                                               std::string (R"({ "basse": { "jeu": ")") + jeu + R"(", "approche": ")" + approche + R"(" } })"),
                                              erreur);
                verifier (static_cast<bool> (c), quoi + " : composee : " + erreur);
                if (! c)
                    continue;
                const double npc = static_cast<double> (c.recette.temps) / c.recette.accordsParMesure;
                bool cibles = true, registre = true, raisons = c.basse.raisons.size() == c.basse.notes.size();
                for (size_t k = 0; k < c.accords.size(); ++k)
                {
                    const NoteRythmee* premiere = nullptr;
                    for (const auto& n : c.basse.notes)
                        if (n.debut >= k * npc - 1.0e-9 && n.debut < (k + 1) * npc - 1.0e-9)
                        {
                            premiere = &n;
                            break;
                        }
                    cibles = cibles && premiere != nullptr && classe (premiere->hauteur) == classe (c.realisation.hauteurs[k][0]);
                }
                for (const auto& n : c.basse.notes)
                    registre = registre && n.hauteur >= 28 && n.hauteur <= 55 && n.fin > n.debut;
                for (const auto& r : c.basse.raisons)
                    raisons = raisons && r.rfind ("basse-", 0) == 0;
                verifier (cibles || sansCibleEnTete (jeu), quoi + " : premiere note de chaque case = classe de la voix grave");
                verifier (registre, quoi + " : notes dans mi1-sol3");
                verifier (raisons, quoi + " : une raison par note, une regle basse-*");
                // La critique : la basse posee est re-critiquee (verdicts qui la touchent seulement).
                bool touche = true;
                for (const auto& v : c.basse.verdicts)
                    touche = touche && (v.voix == 0 || v.autre == 0);
                verifier (touche, quoi + " : verdicts de la basse posee");
            }

    // basse-chemin, basse-approche : marchante sur une boucle ii V I en do majeur, chaque type d'approche.
    const std::string iiVI = R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 120, "graine": 7,
        "harmonie": { "sons": 4 }, "sections": [{ "mesures": 6, "progression": ["ii", "V", "I"] }] })";
    for (const char* approche : { "diatonique", "chromatique", "quinte", "corpus" })
    {
        std::string erreur;
        const std::string quoi = std::string ("basse-approche ") + approche;
        const auto c = composerTexte (base, avecRoles (iiVI, std::string (R"({ "basse": { "jeu": "marchante", "approche": ")") + approche + R"(" } })"), erreur);
        verifier (static_cast<bool> (c), quoi + " : composee : " + erreur);
        if (! c)
            continue;
        const auto cibles = ciblesBasse (c, c.recette.roles.reglagesBasse);
        bool quatre = c.basse.notes.size() == 4 * c.accords.size(), approches = true, registre = true, repetition = true;
        const std::set<int> gamme { 0, 2, 4, 5, 7, 9, 11 };
        for (size_t k = 0; quatre && k < c.accords.size(); ++k)
        {
            for (int b = 0; b < 4; ++b)
            {
                const auto& n = c.basse.notes[4 * k + static_cast<size_t> (b)];
                quatre = quatre && std::abs (n.debut - (4.0 * k + b)) < 1.0e-9 && std::abs (n.fin - (4.0 * k + b + 1)) < 1.0e-9;
                registre = registre && n.hauteur >= 28 && n.hauteur <= 55;
                if (b > 0 && b < 3)
                    repetition = repetition && n.hauteur != c.basse.notes[4 * k + static_cast<size_t> (b) - 1].hauteur;
            }
            const int a = c.basse.notes[4 * k + 3].hauteur, t = cibles[(k + 1) % c.accords.size()];
            const int e = a - t;
            const std::string ap = approche;
            if (ap == "diatonique")
                approches = approches && (std::abs (e) == 1 || std::abs (e) == 2) && gamme.count (classe (a)) == 1;
            else if (ap == "chromatique")
                approches = approches && std::abs (e) == 1;
            else if (ap == "quinte")
                approches = approches && (e == -5 || e == 7);
            else
                approches = approches && (e == 1 || e == -1 || e == -2 || e == -5 || e == 0 || e == 7 || e == 2);
            approches = approches && c.basse.raisons[4 * k + 3].rfind ("basse-approche", 0) == 0;
        }
        verifier (quatre, quoi + " : quatre noires par mesure");
        verifier (approches, quoi + " : la note avant chaque changement est une approche permise");
        verifier (registre, quoi + " : rien sous mi1 ni au-dessus de sol3");
        verifier (repetition, quoi + " : le chemin ne repete pas la note d'avant");
        // Decoupage : memes notes, qu'on calcule la piece d'un coup ou par morceaux.
        const auto& rb = c.recette.roles.reglagesBasse;
        auto a = ligneDeBasse (base, c, rb, 0, 2), b = ligneDeBasse (base, c, rb, 2, 5), d = ligneDeBasse (base, c, rb, 5, -1);
        std::vector<NoteRythmee> morceaux = a.notes;
        morceaux.insert (morceaux.end(), b.notes.begin(), b.notes.end());
        morceaux.insert (morceaux.end(), d.notes.begin(), d.notes.end());
        verifier (morceaux == c.basse.notes, quoi + " : memes notes quel que soit le decoupage");
    }

    // Marchante sans repetition : ni dans la case, ni sur la barre (derniere note de la case = cible suivante), avec
    // un ou deux accords par mesure et chaque approche, "aucune" comprise.
    for (const char* parMesure : { "1", "2" })
        for (const char* approche : { "aucune", "diatonique", "chromatique", "quinte", "corpus" })
        {
            std::string erreur;
            const std::string quoi = std::string ("basse-chemin sans repetition, ") + parMesure + " accord(s) par mesure, " + approche;
            const auto c = composerTexte (base, std::string (R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 120,
                "graine": 11, "harmonie": { "accords_par_mesure": )") + parMesure + R"( }, "sections": [{ "mesures": 4, "progression": ["I", "ii", "iii", "IV"] }],
                "roles": { "basse": { "jeu": "marchante", "approche": ")" + approche + R"(" } } })", erreur);
            verifier (static_cast<bool> (c), quoi + " : composee : " + erreur);
            if (! c)
                continue;
            bool ok = true;
            // Seule exception : l'approche "note repetee" du corpus FiloBass (0, 7,26 %), qui repete la cible suivante.
            for (size_t i = 1; i < c.basse.notes.size(); ++i)
                ok = ok && (c.basse.notes[i].hauteur != c.basse.notes[i - 1].hauteur
                            || c.basse.raisons[i - 1].find ("note repetee") != std::string::npos);
            verifier (ok, quoi);
        }

    // Jeux simples sur la meme boucle : pulsee = la cible a chaque temps ; fondamentale-quinte = cible et quinte ;
    // octaves = croches a l'octave.
    {
        std::string erreur;
        const auto p = composerTexte (base, avecRoles (iiVI, R"({ "basse": { "jeu": "pulsee" } })"), erreur);
        const auto cp = ciblesBasse (p, p.recette.roles.reglagesBasse);
        bool ok = static_cast<bool> (p) && p.basse.notes.size() == 4 * p.accords.size();
        for (size_t i = 0; ok && i < p.basse.notes.size(); ++i)
            ok = p.basse.notes[i].hauteur == cp[i / 4];
        verifier (ok, "basse-jeu pulsee : la cible a chaque temps : " + erreur);
        const auto f = composerTexte (base, avecRoles (iiVI, R"({ "basse": { "jeu": "fondamentale-quinte" } })"), erreur);
        ok = static_cast<bool> (f) && f.basse.notes.size() == 4 * f.accords.size();
        for (size_t i = 0; ok && i < f.basse.notes.size(); ++i)
            ok = i % 2 == 0 ? f.basse.notes[i].hauteur == cp[i / 4]
                            : (classe (f.basse.notes[i].hauteur - cp[i / 4]) == 7 || classe (cp[i / 4] - f.basse.notes[i].hauteur) == 7);
        verifier (ok, "basse-jeu fondamentale-quinte : cible puis quinte (ou fondamentale) : " + erreur);
        const auto o = composerTexte (base, avecRoles (iiVI, R"({ "basse": { "jeu": "octaves" } })"), erreur);
        ok = static_cast<bool> (o) && o.basse.notes.size() == 8 * o.accords.size();
        for (size_t i = 0; ok && i + 1 < o.basse.notes.size(); i += 2)
            ok = o.basse.notes[i + 1].hauteur - o.basse.notes[i].hauteur == 12 && std::abs (o.basse.notes[i].fin - o.basse.notes[i].debut - 0.5) < 1.0e-9;
        verifier (ok, "basse-jeu octaves : croches a l'octave : " + erreur);
    }

    // arpege-ordre, arpege-alberti : la suite d'indices de chaque ordre, sur trois et quatre notes.
    {
        const auto attendu = [&] (OrdreArpege o, int n, std::vector<int> s)
        {
            verifier (ordreArpege (o, n) == s, std::string ("arpege-ordre ") + nomOrdre (o) + " sur " + std::to_string (n) + " notes");
        };
        attendu (OrdreArpege::montant, 3, { 0, 1, 2 });
        attendu (OrdreArpege::montant, 4, { 0, 1, 2, 3 });
        attendu (OrdreArpege::descendant, 3, { 2, 1, 0 });
        attendu (OrdreArpege::descendant, 4, { 3, 2, 1, 0 });
        attendu (OrdreArpege::montantDescendant, 3, { 0, 1, 2, 1 });
        attendu (OrdreArpege::montantDescendant, 4, { 0, 1, 2, 3, 2, 1 });
        attendu (OrdreArpege::montantDescendantRepete, 3, { 0, 1, 2, 2, 1, 0 });
        attendu (OrdreArpege::montantDescendantRepete, 4, { 0, 1, 2, 3, 3, 2, 1, 0 });
        attendu (OrdreArpege::convergent, 3, { 2, 0, 1 });
        attendu (OrdreArpege::convergent, 4, { 3, 0, 2, 1 });
        attendu (OrdreArpege::divergent, 3, { 1, 0, 2 });
        attendu (OrdreArpege::divergent, 4, { 2, 1, 3, 0 });
        attendu (OrdreArpege::divergent, 6, { 3, 2, 4, 1, 5, 0 }); // Logic, Outside-In var. 3 : 4 3 5 2 6 1
        attendu (OrdreArpege::pivotGrave, 3, { 0, 1, 0, 2 });
        attendu (OrdreArpege::pivotGrave, 4, { 0, 1, 0, 2, 0, 3 });
        attendu (OrdreArpege::pivotAigu, 3, { 2, 0, 2, 1 });
        attendu (OrdreArpege::pivotAigu, 4, { 3, 0, 3, 1, 3, 2 });
        attendu (OrdreArpege::alberti, 3, { 0, 2, 1, 2 });
        attendu (OrdreArpege::alberti, 4, { 0, 3, 1, 3 });
        // Melange seme : une permutation par tour, la meme pour la meme graine.
        bool permutation = true, change = false;
        for (std::uint32_t tour = 0; tour < 16; ++tour)
        {
            auto s = ordreArpege (OrdreArpege::melange, 4, 42, 0, 3, tour);
            change = change || s != ordreArpege (OrdreArpege::melange, 4, 42, 0, 3, 0);
            permutation = permutation && s == ordreArpege (OrdreArpege::melange, 4, 42, 0, 3, tour);
            std::sort (s.begin(), s.end());
            permutation = permutation && s == std::vector<int> { 0, 1, 2, 3 };
        }
        verifier (permutation && change, "arpege-ordre melange : chaque note une fois par tour, meme graine meme suite, rebattu");
    }

    // arpege-parametres : chaque note de l'arpege est une note de l'accord realise de sa case (transposee d'octaves),
    // les pas tombent sur la grille, la basse est laissee a son role.
    for (const char* nom : { "rock-pop-folk", "jazz-funk-hiphop", "electro" })
    {
        std::string erreur;
        const std::string quoi = std::string ("arpege-parametres : ") + nom;
        const auto c = composerTexte (base, avecRoles (lire (recettes / (std::string (nom) + ".json")),
                                                       R"({ "basse": { "jeu": "tenue" }, "arpege": { "ordre": "montant-descendant", "vitesse": "1/16", "octaves": 2, "gate": 0.5 } })"),
                                      erreur);
        verifier (static_cast<bool> (c), quoi + " : composee : " + erreur);
        if (! c)
            continue;
        const double npc = static_cast<double> (c.recette.temps) / c.recette.accordsParMesure;
        bool dansAccord = true, grille = true, gate = true;
        for (const auto& n : c.arpege.notes)
        {
            const auto k = static_cast<size_t> (std::floor (n.debut / npc + 1.0e-9));
            const auto& h = c.realisation.hauteurs[k];
            bool trouve = false;
            for (size_t v = 1; v < h.size(); ++v)
                trouve = trouve || n.hauteur == h[v] || n.hauteur == h[v] + 12;
            dansAccord = dansAccord && trouve;
            grille = grille && std::abs (n.debut / 0.25 - std::round (n.debut / 0.25)) < 1.0e-9;
            gate = gate && std::abs ((n.fin - n.debut) - 0.125) < 1.0e-9;
        }
        verifier (dansAccord, quoi + " : notes de l'accord sans la basse, ou leur octave");
        verifier (grille && gate, quoi + " : pas de double croche, gate 0,5");
        verifier (c.arpege.notes.size() == static_cast<size_t> (std::lround (c.accords.size() * npc / 0.25)), quoi + " : un pas par double croche");
    }
    // Redemarrage et octaves : en continu, la position court d'une case a l'autre ; en "accord", elle repart.
    {
        std::string erreur;
        const auto rec = [&] (const char* rd)
        {
            return composerTexte (base, avecRoles (iiVI, std::string (R"({ "arpege": { "ordre": "montant", "vitesse": "1/8t", "redemarrage": ")") + rd + R"(" } })"), erreur);
        };
        const auto a = rec ("accord"), co = rec ("continu"), pr = rec ("proche"), me = rec ("mesure");
        verifier (a && co && pr && me, "arpege-parametres : redemarrages composes : " + erreur);
        if (a && co)
        {
            // 12 pas de triolet par case (4 noires) ; 4 notes : en "accord" chaque case repart sur la plus grave.
            bool repart = true;
            for (size_t k = 0; k < a.accords.size(); ++k)
                repart = repart && a.arpege.notes[12 * k].hauteur == *std::min_element (a.realisation.hauteurs[k].begin(), a.realisation.hauteurs[k].end());
            verifier (a.arpege.notes.size() == 12 * a.accords.size() && repart, "arpege-parametres : triolets, redemarrage a chaque accord");
            verifier (co.arpege.notes.size() == a.arpege.notes.size(), "arpege-parametres : continu, meme nombre de pas");
            verifier (std::abs (a.arpege.notes[1].debut - 1.0 / 3.0) < 1.0e-9, "arpege-parametres : pas de croche en triolet");
        }
        if (a && me)
        {
            bool memes = me.arpege.notes.size() == a.arpege.notes.size();
            for (size_t i = 0; memes && i < a.arpege.notes.size(); ++i)
                memes = me.arpege.notes[i].hauteur == a.arpege.notes[i].hauteur && std::abs (me.arpege.notes[i].debut - a.arpege.notes[i].debut) < 1.0e-9
                        && std::abs (me.arpege.notes[i].fin - a.arpege.notes[i].fin) < 1.0e-9;
            verifier (memes, "arpege-parametres : un accord par mesure, mesure = accord");
        }
        if (pr)
        {
            // "proche" : chaque case repart sur la note de l'accord la plus proche de la derniere jouee.
            bool proche = true;
            for (size_t k = 1; k < pr.accords.size(); ++k)
            {
                const int derniere = pr.arpege.notes[12 * k - 1].hauteur, premiere = pr.arpege.notes[12 * k].hauteur;
                for (int h : pr.realisation.hauteurs[k])
                    proche = proche && std::abs (premiere - derniere) <= std::abs (h - derniere);
            }
            verifier (proche, "arpege-enchainement : depart au plus proche de la derniere note");
        }
        // "continu" : la position court sur la piece. Pas d'une noire pointee (1,5), montant sur quatre notes : la
        // case 1 commence au pas 3 de la piece, donc sur la plus aigue ; en "accord", sur la plus grave.
        const auto rec2 = [&] (const char* rd)
        {
            return composerTexte (base, avecRoles (iiVI, std::string (R"({ "arpege": { "ordre": "montant", "vitesse": "1/4.", "redemarrage": ")") + rd + R"(" } })"), erreur);
        };
        const auto co2 = rec2 ("continu"), a2 = rec2 ("accord");
        if (co2 && a2)
        {
            const auto& h1 = co2.realisation.hauteurs[1];
            const auto premiereDe = [] (const Composition& c, double t)
            {
                for (const auto& n : c.arpege.notes)
                    if (n.debut >= t - 1.0e-9)
                        return n.hauteur;
                return -1;
            };
            verifier (premiereDe (co2, 4.0) == *std::max_element (h1.begin(), h1.end()) && std::abs (premiereDe (co2, 4.0) - 0) >= 0
                          && premiereDe (a2, 4.0) == *std::min_element (h1.begin(), h1.end()),
                      "arpege-parametres : continu, la position court d'une case a l'autre");
        }
        else
            verifier (false, "arpege-parametres : 1/4. compose : " + erreur);
        verifier (! lireRecette (base, avecRoles (iiVI, R"({ "arpege": { "vitesse": "1/32." } })")), "arpege-parametres : 1/32 pointee refusee");
    }

    // export-roles : pistes MIDI, parties MusicXML, mesures pleines, determinisme, et rien ne change sans "roles".
    {
        std::string erreur;
        const std::string roles = R"({ "basse": { "jeu": "marchante", "approche": "corpus" }, "arpege": { "ordre": "alberti", "vitesse": "1/8t" } })";
        for (const char* nom : { "rock-pop-folk", "classique-savante", "perso", "jazz-funk-hiphop" })
        {
            const std::string quoi = std::string ("export-roles : ") + nom;
            const auto c = composerTexte (base, avecRoles (lire (recettes / (std::string (nom) + ".json")), roles), erreur);
            verifier (static_cast<bool> (c), quoi + " : composee : " + erreur);
            if (! c)
                continue;
            const auto midi = exporterMidi (base, c);
            const std::string m (midi.begin(), midi.end());
            verifier (! midi.empty() && m.find ("Basse") != std::string::npos && m.find ("Arpege") != std::string::npos
                          && (m.find ("Accords") != std::string::npos || m.find ("Voix 2") != std::string::npos),
                      quoi + " : pistes Basse, Accords, Arpege");
            bool canaux = true;
            int vues = 0;
            for (const auto& [piste, can] : canauxParPiste (midi))
            {
                const int attendu = piste == "Basse" ? 0 : piste == "Arpege" ? 2 : (piste.empty() ? -1 : 1);
                if (attendu < 0 || can.empty()) // la carte de tempo n'a pas de notes
                    continue;
                ++vues;
                canaux = canaux && can == std::set<int> { attendu };
            }
            verifier (canaux && vues >= 3, quoi + " : canaux 1 (basse), 2 (accords), 3 (arpege), piste par piste");
            const auto x = exporterMusicXml (base, c);
            verifier (! x.empty() && x.find ("<part-name>Basse</part-name>") != std::string::npos
                          && x.find ("<part-name>Arpege</part-name>") != std::string::npos,
                      quoi + " : parties MusicXML");
            const int mesure = c.recette.temps * 24;
            const auto b = dureesDesMesures (x, "P2"), a = dureesDesMesures (x, "P3");
            const size_t mesures = (c.accords.size() + static_cast<size_t> (c.recette.accordsParMesure) - 1) / static_cast<size_t> (c.recette.accordsParMesure);
            verifier (b.size() == mesures && a.size() == mesures
                          && std::all_of (b.begin(), b.end(), [&] (int d) { return d == mesure; })
                          && std::all_of (a.begin(), a.end(), [&] (int d) { return d == mesure; }),
                      quoi + " : chaque mesure des parties Basse et Arpege est pleine");
            const auto c2 = composerTexte (base, avecRoles (lire (recettes / (std::string (nom) + ".json")), roles), erreur);
            verifier (exporterMidi (base, c2) == midi && exporterMusicXml (base, c2) == x && rapport (base, c2) == rapport (base, c),
                      quoi + " : meme recette, memes fichiers");
            const auto t = rapport (base, c);
            verifier (t.find ("Basse : jeu marchante") != std::string::npos && t.find ("Arpege : ordre alberti") != std::string::npos
                          && t.find ("basse-approche") != std::string::npos,
                      quoi + " : le rapport donne la raison de chaque note de basse");
        }
        // Deux voix et une basse posee : la portee du bas de la partie d'accords recoit des silences.
        const auto deux = composerTexte (base, avecRoles (R"({ "recette": 1, "tonique": "la", "mode": "eolien", "style": "rock-pop-folk", "tempo": 90,
            "graine": 3, "sections": [{ "mesures": 2, "progression": ["i", "VI"] }], "voix": { "nombre": 2 } })", R"({ "basse": { "jeu": "pulsee" } })"), erreur);
        const auto x2 = exporterMusicXml (base, deux);
        verifier (static_cast<bool> (deux) && x2.find ("<rest/>") != std::string::npos && dureesDesMesures (x2, "P2").size() == 2,
                  "export-roles : deux voix, basse posee : " + erreur);
    }

    // Etape YB : les jeux dessines (regle basse-jeu-dessins), sur I IV V I en do majeur, une mesure par accord, 4/4.
    {
        const std::string i4 = R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 120, "graine": 7,
            "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true },
            "sections": [{ "mesures": 4, "progression": ["I", "IV", "V", "I"] }], "voix": { "texture": "independantes" } })";
        std::string erreur;
        const auto jouer = [&] (const char* jeu)
        {
            return composerTexte (base, avecRoles (i4, std::string (R"({ "basse": { "jeu": ")") + jeu + R"(" } })"), erreur);
        };
        const auto offsets = [] (const LigneRole& l, int mesure)
        {
            std::vector<double> o;
            for (const auto& n : l.notes)
                if (n.debut >= mesure * 4.0 - 1.0e-9 && n.debut < mesure * 4.0 + 4.0 - 1.0e-9)
                    o.push_back (n.debut - mesure * 4.0);
            return o;
        };
        const auto proches = [] (const std::vector<double>& a, const std::vector<double>& b)
        {
            if (a.size() != b.size())
                return false;
            for (size_t i = 0; i < a.size(); ++i)
                if (std::abs (a[i] - b[i]) > 1.0e-9)
                    return false;
            return true;
        };
        const auto cr = jouer ("croches");
        verifier (cr && proches (offsets (cr.basse, 1), { 0, 0.5, 1, 1.5, 2, 2.5, 3, 3.5 }), "basse-jeu-dessins : croches, 8 par mesure");
        const auto ct = jouer ("contretemps");
        verifier (ct && proches (offsets (ct.basse, 2), { 0.5, 1.5, 2.5, 3.5 }), "basse-jeu-dessins : contretemps, rien sur les temps");
        const auto pe = jouer ("pedale");
        verifier (pe && pe.basse.notes.size() == 1 && classe (pe.basse.notes[0].hauteur) == 0 && std::abs (pe.basse.notes[0].fin - 16.0) < 1.0e-9,
                  "basse-jeu-dessins : pedale, do tenu sous les quatre accords, une seule attaque");
        const auto q = jouer ("fondamentale-quinte-octave");
        bool q158 = q && q.basse.notes.size() == 16;
        for (size_t m = 0; q158 && m < 4; ++m)
            q158 = q.basse.notes[4 * m + 2].hauteur == q.basse.notes[4 * m].hauteur + 12
                   && q.basse.notes[4 * m + 1].hauteur == q.basse.notes[4 * m + 3].hauteur;
        verifier (q158, "basse-jeu-dessins : 1-5-8-5, l'octave au troisieme temps, la quinte autour");
        const auto a = jouer ("arpege-1-3-5");
        verifier (a && a.basse.notes.size() == 16 && classe (a.basse.notes[5].hauteur) == 9 && classe (a.basse.notes[6].hauteur) == 0,
                  "basse-jeu-dessins : 1-3-5 sur IV (fa) : la puis do");
        const auto po = jouer ("poussee");
        verifier (po && proches (offsets (po.basse, 1), { 0, 2, 3.5 }), "basse-jeu-dessins : poussee, 1, 3 et le et du 4");
        const auto rg = jouer ("reggae");
        verifier (rg && proches (offsets (rg.basse, 0), { 0.5, 1.5, 2.5, 3.5 }), "basse-jeu-dessins : reggae, rien sur le 1");
        const auto tb = jouer ("tumbao");
        bool tumbao = tb && proches (offsets (tb.basse, 0), { 1.5, 3 });
        if (tumbao)
            for (const auto& n : tb.basse.notes)
                if (std::abs (n.debut - 3.0) < 1.0e-9)
                    tumbao = classe (n.hauteur) == 5 && n.force > forceAttaque; // la cible de IV, anticipee et accentuee
        verifier (tumbao, "basse-jeu-dessins : tumbao, contretemps du tresillo, fa anticipe au 4 sous I");
        const auto fk = jouer ("funk");
        int fantomes = 0;
        if (fk)
            for (const auto& n : fk.basse.notes)
                fantomes += n.force == forceFantome && n.debut < 4.0 ? 1 : 0;
        verifier (fk && offsets (fk.basse, 0).size() == 5 && fk.basse.notes[0].force == forceAccent && fantomes == 2,
                  "basse-jeu-dessins : funk, le 1 accentue, deux fantomes");
        const auto sh = jouer ("shuffle");
        std::vector<int> cl;
        if (sh)
            for (const auto& n : sh.basse.notes)
                if (n.debut < 4.0)
                    cl.push_back (classe (n.hauteur));
        verifier (sh && proches (offsets (sh.basse, 0), { 0, 2.0 / 3, 1, 1 + 2.0 / 3, 2, 2 + 2.0 / 3, 3, 3 + 2.0 / 3 })
                      && cl == std::vector<int> { 0, 4, 7, 9, 10, 9, 7, 4 },
                  "basse-jeu-dessins : shuffle sur do, do mi sol la sib la sol mi, longue-courte");
        // Deux accords par mesure : le dessin suit la mesure (la seconde case joue les temps 3 et 4).
        {
            std::string j2 = avecRoles (i4, R"({ "basse": { "jeu": "poussee" } })");
            const auto pos = j2.find (R"("accords_par_mesure": 1)");
            j2.replace (pos, 23, R"("accords_par_mesure": 2)");
            const auto p2 = composerTexte (base, j2, erreur);
            verifier (p2 && proches (offsets (p2.basse, 0), { 0, 2, 3.5 }), "basse-jeu-dessins : poussee, deux accords par mesure, le et du 4 reste");
        }
        // Chaque jeu dessine s'exporte : mesures pleines en MusicXML, meme recette memes notes.
        for (const char* jeu : { "croches", "contretemps", "pedale", "fondamentale-quinte-octave", "arpege-1-3-5", "poussee", "reggae",
                                 "tumbao", "funk", "shuffle", "roulante", "psytrance", "pointee", "galop", "slap", "dub", "drum-and-bass",
                                 "hip-hop", "bossa", "afrobeat", "deux-doubles" })
        {
            const auto c = jouer (jeu);
            const auto x = c ? exporterMusicXml (base, c) : std::string();
            const auto b = dureesDesMesures (x, "P2");
            verifier (c && b.size() == 4 && std::all_of (b.begin(), b.end(), [] (int d) { return d == 4 * 24; }),
                      std::string ("basse-jeu-dessins : ") + jeu + ", mesures pleines en MusicXML");
            verifier (c && jouer (jeu).basse.notes == c.basse.notes, std::string ("basse-jeu-dessins : ") + jeu + ", deterministe");
        }
    }
}
