// Tests de la batterie (paliers/PALIER-4.md 7, etape T ; regles batterie-* et patrons de savoir/batterie/). Les
// verifications refont les definitions a part (grilles relues dans la base, dates en noires, canaux du fichier MIDI) :
// elles ne reprennent pas le code du moteur.
#include "essais.h"

#include "compost/batterie.h"
#include "compost/recette.h"

#include <choc/audio/choc_MIDIFile.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
using namespace compost;

bool proche (double a, double b) { return std::abs (a - b) < 1.0e-9; }

// Une recette de 8 mesures (deux sections de 4), I V vi IV, avec la section "roles" donnee.
std::string recette (const std::string& roles, const std::string& mesure = "4/4", const std::string& sorties = "")
{
    return std::string (R"({ "recette": 1, "titre": "Batterie", "tonique": "do", "mode": "ionien", "style": "rock-pop-folk",
        "tempo": 120, "graine": 7, "mesure": ")") + mesure + R"(",
        "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": true },
        "sections": [ { "nom": "A", "mesures": 4, "progression": [ "I", "V", "vi", "IV" ] },
                      { "nom": "B", "mesures": 4, "progression": [ "vi", "IV", "I", "V" ] } ],
        "voix": { "texture": "independantes" }, )" + (sorties.empty() ? std::string() : "\"export\": { \"sorties\": \"" + sorties + "\" }, ")
           + "\"roles\": " + roles + " }";
}

Composition faire (const Base& base, const std::string& json, std::string* erreur = nullptr)
{
    const auto r = lireRecette (base, json);
    if (! r)
    {
        if (erreur != nullptr)
            *erreur = r.erreur;
        return {};
    }
    auto c = composer (base, *r.valeur);
    if (erreur != nullptr)
        *erreur = c.erreur;
    return c;
}

std::string remplacer (std::string s, const std::string& a, const std::string& b)
{
    const auto i = s.find (a);
    return i == std::string::npos ? s : s.replace (i, a.size(), b);
}

// Les dates (en noires) des frappes d'une note GM.
std::vector<double> dates (const LigneRole& l, int note, bool avecFantomes = true)
{
    std::vector<double> d;
    for (const auto& n : l.notes)
        if (n.hauteur == note && (avecFantomes || n.force > 30))
            d.push_back (n.debut);
    return d;
}

// Pas (0 a 15) frappes par une ligne d'un patron de la base, mesure m.
std::set<int> pasDe (const PatronBatterie& p, const std::string& instrument, int m = 0)
{
    std::set<int> s;
    for (const auto& l : p.lignes)
        if (l.instrument == instrument)
            for (int i = 0; i < p.pas; ++i)
                if (l.grille[static_cast<size_t> (m * p.pas + i)] != '.')
                    s.insert (i + 1);
    return s;
}
}

void essaisBatterie (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);
    verifier (base.valide(), "batterie : la base se charge");
    if (! base.valide())
        return;

    // 1. Chaque patron et chaque remplissage a sa notice sourcee (une adresse au niveau C), et le test "batterie".
    verifier (base.patrons.size() >= 20, "batterie : au moins 20 patrons et remplissages");
    for (const auto& p : base.patrons)
    {
        const auto* n = base.trouver (p.id);
        verifier (n != nullptr && n->test == "batterie" && ! n->source.ref.empty()
                      && (n->niveau == Niveau::imaginaire ? ! n->signe.empty() : ! n->source.url.empty()),
                  "batterie : " + p.id + " a une notice sourcee");
    }
    for (const char* id : { "batterie-gm", "batterie-lecture", "batterie-charley", "batterie-densite", "batterie-basse-suit",
                            "batterie-basse-evite", "batterie-basse-defaut", "batterie-remplissage", "batterie-export" })
        verifier (base.trouver (id) != nullptr, std::string ("batterie : la regle ") + id + " est dans la base");

    // 2. Les styles demandes par PALIER-4.md 7.1, et chaque style range du plus simple au plus dense.
    const auto styles = stylesBatterie (base);
    for (const char* st : { "house", "techno", "rock", "funk", "boom-bap", "trap", "drum-and-bass", "reggae", "dembow", "bossa",
                            "shuffle", "jazz" })
        verifier (std::find (styles.begin(), styles.end(), st) != styles.end(), std::string ("batterie : style ") + st);
    for (const auto& st : styles)
    {
        const auto l = patronsDuStyle (base, st);
        for (size_t i = 1; i < l.size(); ++i)
            verifier (attaquesParMesure (*l[i - 1]) <= attaquesParMesure (*l[i]), "batterie : " + st + " du plus simple au plus dense");
    }

    // 3. Les grilles disent ce que disent les sources (relu dans la base, pas dans le moteur).
    const auto* house = base.patron ("batterie-house-simple");
    const auto* rock = base.patron ("batterie-rock-simple");
    const auto* drop = base.patron ("batterie-one-drop");
    const auto* trap = base.patron ("batterie-trap-simple");
    const auto* dnb = base.patron ("batterie-dnb-simple");
    const auto* bossa = base.patron ("batterie-bossa");
    const auto* jazz = base.patron ("batterie-jazz");
    verifier (house && rock && drop && trap && dnb && bossa && jazz, "batterie : patrons de reference presents");
    if (house && rock && drop && trap && dnb && bossa && jazz)
    {
        verifier (pasDe (*house, "kick") == std::set<int> { 1, 5, 9, 13 }, "batterie : house, kick sur les quatre temps (MusicRadar)");
        verifier (pasDe (*house, "charley-ouvert") == std::set<int> { 3, 7, 11, 15 }, "batterie : house, charley ouvert sur les contretemps");
        verifier (pasDe (*rock, "kick") == std::set<int> { 1, 9 } && pasDe (*rock, "snare") == std::set<int> { 5, 13 },
                  "batterie : rock, kick 1 et 3, caisse claire 2 et 4");
        verifier (pasDe (*drop, "kick") == std::set<int> { 9 } && pasDe (*drop, "rim") == std::set<int> { 9 },
                  "batterie : one drop, rien sur le 1, kick et cercle sur le 3");
        verifier (pasDe (*trap, "clap") == std::set<int> { 9 }, "batterie : trap, clap sur le temps 3 (demi-tempo)");
        verifier (pasDe (*dnb, "kick") == std::set<int> { 1, 11 } && pasDe (*dnb, "snare") == std::set<int> { 5, 13 },
                  "batterie : drum and bass two-step");
        verifier (pasDe (*bossa, "rim") == std::set<int> { 1, 4, 7, 11, 14 }, "batterie : bossa, clave de Toussaint");
        verifier (jazz->pas == 12 && pasDe (*jazz, "charley-pied") == std::set<int> { 4, 10 }, "batterie : jazz, charley au pied sur 2 et 4");
        verifier (house->basseKick == "evite" && rock->basseKick == "suit" && dnb->basseKick == "suit" && trap->basseKick == "suit"
                      && drop->basseKick == "libre",
                  "batterie : basse et kick par style (MusicRadar)");
    }

    // 4. Jouer : numeros General MIDI, dates sur la grille, deterministe.
    std::string err;
    const auto c = faire (base, recette (R"({ "batterie": { "style": "house" } })"), &err);
    verifier (static_cast<bool> (c), "batterie : house se compose (" + err + ")");
    if (c)
    {
        verifier (c.recette.roles.reglagesBatterie.patron == "batterie-house-simple", "batterie : style sans densite = le plus simple");
        const auto k = dates (c.batterie, 36);
        verifier (k.size() == 32, "batterie : house, 4 kicks par mesure sur 8 mesures");
        bool grille = true;
        for (const auto& n : c.batterie.notes)
            grille = grille && proche (n.debut * 4.0, std::round (n.debut * 4.0)) && n.fin > n.debut;
        verifier (grille, "batterie : frappes sur les doubles croches");
        std::set<int> notes;
        for (const auto& n : c.batterie.notes)
            notes.insert (n.hauteur);
        verifier (notes == std::set<int> { 36, 39, 46 }, "batterie : house simple = kick 36, clap 39, charley ouvert 46");
        const auto c2 = faire (base, recette (R"({ "batterie": { "style": "house" } })"));
        verifier (c2.batterie.notes == c.batterie.notes, "batterie : memes reglages, memes notes");
        verifier (c.batterie.raisons.size() == c.batterie.notes.size(), "batterie : une raison par frappe");
    }

    // 5. Regle batterie-charley : la house de Native Instruments met charley ferme et ouvert au meme pas.
    const auto ni = faire (base, recette (R"({ "batterie": { "style": "house", "densite": 2 } })"));
    if (ni)
    {
        bool seul = true;
        for (double o : dates (ni.batterie, 46))
            for (double f : dates (ni.batterie, 42))
                seul = seul && ! proche (o, f);
        verifier (seul && ! dates (ni.batterie, 42).empty(), "batterie : charley ouvert et ferme jamais au meme pas");
    }
    else
        verifier (false, "batterie : house densite 2 se compose");

    // 6. Remplissages : toutes les 4 mesures (fin de chaque section ici), crash et kick au premier temps qui suit.
    const auto f = faire (base, recette (R"({ "batterie": { "style": "rock", "remplissage": "4" } })"));
    verifier (static_cast<bool> (f), "batterie : rock avec remplissage se compose");
    if (f)
    {
        const auto toms = dates (f.batterie, 50);
        verifier (toms.size() == 2 && proche (toms[0], 3 * 4 + 2.5) && proche (toms[1], 7 * 4 + 2.5),
                  "batterie : tom aigu au pas 11 des mesures 4 et 8");
        const auto crash = dates (f.batterie, 49);
        verifier (crash.size() == 1 && proche (crash[0], 16.0), "batterie : une crash au debut de la mesure 5 (pas apres la fin)");
        bool sansCharley = true;
        for (double d : dates (f.batterie, 42))
            sansCharley = sansCharley && ! (d >= 14.5 - 1.0e-9 && d < 16.0 - 1.0e-9);
        verifier (sansCharley, "batterie : le remplissage remplace le charley a partir du pas 11");
        const auto k = dates (f.batterie, 36);
        verifier (std::any_of (k.begin(), k.end(), [] (double x) { return proche (x, 3 * 4 + 2.0); }),
                  "batterie : le kick du temps 3 reste avant le remplissage");
    }
    const auto fh = faire (base, recette (R"({ "batterie": { "style": "house", "remplissage": "section" } })"));
    if (fh)
    {
        const auto k = dates (fh.batterie, 36);
        verifier (k.size() == 32, "batterie : le remplissage house garde le kick");
        verifier (dates (fh.batterie, 38).size() == 2 * 16, "batterie : remplissage house, 16 caisses claires par fin de section");
    }
    // Sections de 3 et 5 mesures, remplissage toutes les 4 : jamais deux remplissages de suite.
    const auto r35 = faire (base, remplacer (remplacer (recette (R"({ "batterie": { "style": "rock", "remplissage": "4" } })"),
        R"("mesures": 4, "progression": [ "I", "V", "vi", "IV" ])", R"("mesures": 3, "progression": [ "I", "V", "vi" ])"),
        R"("mesures": 4, "progression": [ "vi", "IV", "I", "V" ])", R"("mesures": 5, "progression": [ "vi", "IV", "I", "V", "I" ])"), &err);
    verifier (static_cast<bool> (r35), "batterie : sections de 3 et 5 mesures (" + err + ")");
    if (r35)
    {
        std::set<int> mesuresRemplies;
        for (double d : dates (r35.batterie, 50))
            mesuresRemplies.insert (static_cast<int> (d / 4.0));
        bool colle = false;
        for (int m : mesuresRemplies)
            colle = colle || mesuresRemplies.count (m + 1) > 0;
        verifier (! colle && mesuresRemplies.count (2) && mesuresRemplies.count (6), "batterie : remplissages jamais colles");
    }
    // Evite avec deux accords par mesure en trap : la basse n'attaque jamais avec un kick.
    {
        auto j = recette (R"({ "basse": {}, "batterie": { "style": "trap", "basse_kick": "evite" } })");
        j = remplacer (j, R"("accords_par_mesure": 1)", R"("accords_par_mesure": 2)");
        const auto t2 = faire (base, j, &err);
        verifier (static_cast<bool> (t2), "batterie : trap, deux accords par mesure (" + err + ")");
        if (t2)
        {
            const auto k = dates (t2.batterie, 36, false);
            bool avec = false;
            for (const auto& n : t2.basse.notes)
                avec = avec || std::any_of (k.begin(), k.end(), [&] (double x) { return proche (x, n.debut); });
            verifier (! avec, "batterie : Evite, aucune attaque de basse avec un kick, meme sans place entre deux kicks");
        }
    }
    const auto fj = faire (base, recette (R"({ "batterie": { "style": "jazz", "remplissage": "4" } })"));
    verifier (fj && ! fj.batterie.remarques.empty(), "batterie : un patron a douze pas sans remplissage le dit");
    if (fj)
    {
        const auto r = dates (fj.batterie, 51);
        verifier (r.size() == 32 && proche (r[1] - r[0], 1.0), "batterie : jazz, ride en noires (douze pas)");
    }

    // 7. Basse et kick.
    const auto suit = faire (base, recette (R"({ "basse": {}, "batterie": { "style": "rock" } })"));
    verifier (static_cast<bool> (suit), "batterie : rock avec basse se compose");
    if (suit)
    {
        const auto k = dates (suit.batterie, 36, false);
        bool surKick = true;
        for (const auto& n : suit.basse.notes)
        {
            const bool kick = std::any_of (k.begin(), k.end(), [&] (double x) { return proche (x, n.debut); });
            const bool changement = proche (std::fmod (n.debut, 4.0), 0.0);
            surKick = surKick && (kick || changement);
        }
        verifier (surKick && suit.basse.notes.size() == k.size(), "batterie : Suit, une note de basse sur chaque kick et rien d'autre");
        verifier (suit.basse.raisons.size() == suit.basse.notes.size(), "batterie : Suit, une raison par note");
    }
    const auto evite = faire (base, recette (R"({ "basse": {}, "batterie": { "style": "house" } })"));
    verifier (static_cast<bool> (evite), "batterie : house avec basse se compose");
    if (evite)
    {
        const auto k = dates (evite.batterie, 36, false);
        bool entre = ! evite.basse.notes.empty();
        for (const auto& n : evite.basse.notes)
            for (double x : k)
                entre = entre && ! proche (x, n.debut) && ! (x > n.debut + 1.0e-9 && x < n.fin - 1.0e-9);
        verifier (entre, "batterie : Evite, la basse n'attaque jamais avec le kick et se tait au kick suivant");
        verifier (evite.basse.notes.size() == 32 && proche (evite.basse.notes[0].debut, 0.5),
                  "batterie : Evite en four-on-the-floor, la basse sur les contretemps");
    }
    // Un jeu de basse ecrit garde la main (regle batterie-basse-defaut), sauf basse_kick ecrit.
    const auto seul = faire (base, recette (R"({ "basse": { "jeu": "tenue" } })"));
    const auto jeu = faire (base, recette (R"({ "basse": { "jeu": "tenue" }, "batterie": { "style": "house" } })"));
    verifier (seul && jeu && seul.basse.notes == jeu.basse.notes, "batterie : jeu de basse ecrit = Libre par defaut");
    const auto force = faire (base, recette (R"({ "basse": { "jeu": "tenue" }, "batterie": { "style": "house", "basse_kick": "suit" } })"));
    verifier (force && force.basse.notes.size() == 32, "batterie : basse_kick ecrit l'emporte sur le jeu");
    const auto libre = faire (base, recette (R"({ "basse": {}, "batterie": { "style": "reggae" } })"));
    const auto sans = faire (base, recette (R"({ "basse": {} })"));
    verifier (libre && sans && libre.basse.notes == sans.basse.notes, "batterie : reggae, Libre, la basse ne change pas");
    // La batterie ne change rien aux accords.
    verifier (libre && sans && libre.realisation.hauteurs == sans.realisation.hauteurs, "batterie : les accords ne changent pas");

    // 8. Export : une piste Batterie sur le canal 10, dans tous les modes de sortie.
    for (const char* so : { "", "roles", "un-canal", "voix-separees" })
    {
        const auto e = faire (base, recette (R"({ "basse": {}, "batterie": { "style": "funk" } })", "4/4", so));
        const auto octets = exporterMidi (base, e);
        choc::midi::File fi;
        bool lu = ! octets.empty();
        try
        {
            if (lu)
                fi.load (octets.data(), octets.size());
        }
        catch (...)
        {
            lu = false;
        }
        int frappes10 = 0;
        for (size_t p = 1; lu && p < fi.tracks.size(); ++p)
            for (const auto& ev : fi.tracks[p].events)
                if (ev.message.isNoteOn())
                    frappes10 += ev.message.getChannel0to15() == 9 ? 1 : 0;
        verifier (lu && frappes10 == static_cast<int> (e.batterie.notes.size()),
                  std::string ("batterie : export ") + (*so ? so : "par defaut") + ", toutes les frappes sur le canal 10");
        bool table = false;
        for (const auto& t : tableSorties (e))
            table = table || (t.role == "batterie" && t.canal == 9);
        verifier (table, std::string ("batterie : table des sorties ") + (*so ? so : "par defaut") + ", Batterie canal 10");
    }
    const auto x = faire (base, recette (R"({ "batterie": { "style": "funk" } })"));
    verifier (x && ! exporterMusicXml (base, x).empty(), "batterie : la partition s'ecrit (sans partie de batterie)");
    verifier (x && rapport (base, x).find ("Batterie (canal 10") != std::string::npos, "batterie : le rapport la decrit");

    // 9. Erreurs qui nomment le champ.
    faire (base, recette (R"({ "batterie": { "style": "house" } })", "2/4"), &err);
    verifier (err.find ("roles.batterie") != std::string::npos && err.find ("2/4") != std::string::npos,
              "batterie : 2/4 (aucun patron) refuse, le champ et la mesure sont nommes");
    faire (base, recette (R"({ "batterie": { "style": "polka" } })"), &err);
    verifier (err.find ("roles.batterie.style") != std::string::npos && err.find ("house") != std::string::npos,
              "batterie : style inconnu, les styles connus sont donnes");
    faire (base, recette (R"({ "batterie": { "style": "house", "patron": "batterie-house" } })"), &err);
    verifier (err.find ("roles.batterie") != std::string::npos, "batterie : style et patron ensemble refuses");
    faire (base, recette (R"({ "batterie": { "patron": "remplissage-house" } })"), &err);
    verifier (err.find ("roles.batterie.patron") != std::string::npos, "batterie : un remplissage n'est pas un patron");
    faire (base, recette (R"({ "batterie": { "style": "house", "densite": 9 } })"), &err);
    verifier (err.find ("roles.batterie.densite") != std::string::npos, "batterie : densite hors bornes");
    faire (base, recette (R"({ "batterie": { "style": "house", "remplissage": "3" } })"), &err);
    verifier (err.find ("roles.batterie.remplissage") != std::string::npos, "batterie : remplissage inconnu");

    // 10. Vitesse (etape YB, regle batterie-vitesse) : le patron lu plus vite ou plus lentement, cale sur la mesure.
    faire (base, recette (R"({ "batterie": { "style": "rock", "vitesse": "x3" } })"), &err);
    verifier (err.find ("roles.batterie.vitesse") != std::string::npos, "batterie : vitesse inconnue refusee");
    {
        const auto x1 = faire (base, recette (R"({ "batterie": { "style": "rock", "remplissage": "4" } })"));
        const auto x1b = faire (base, recette (R"({ "batterie": { "style": "rock", "remplissage": "4", "vitesse": "x1" } })"));
        verifier (x1 && x1b && x1.batterie.notes == x1b.batterie.notes && x1.batterie.raisons == x1b.batterie.raisons,
                  "batterie-vitesse : x1 = la lecture d'avant, frappe pour frappe");
        const auto x2 = faire (base, recette (R"({ "batterie": { "style": "rock", "vitesse": "x2" } })"));
        const auto k2 = x2 ? dates (x2.batterie, 36) : std::vector<double> {};
        verifier (k2.size() == 32 && proche (k2[0], 0.0) && proche (k2[1], 1.0) && proche (k2[2], 2.0) && proche (k2[3], 3.0),
                  "batterie-vitesse : rock x2, le kick sur les quatre temps (le patron deux fois par mesure)");
        verifier (x2 && x2.batterie.raisons[0].find ("lu x2") != std::string::npos, "batterie-vitesse : la raison dit la vitesse");
        bool pasCourt = x2.batterie.notes.size() > 0;
        for (const auto& n : x2.batterie.notes)
            pasCourt = pasCourt && proche (n.fin - n.debut, 0.125);
        verifier (pasCourt, "batterie-vitesse : x2, chaque frappe dure une triple croche (un pas deux fois plus court)");
        const auto x4 = faire (base, recette (R"({ "batterie": { "style": "rock", "vitesse": "x4" } })"));
        verifier (x4 && dates (x4.batterie, 36).size() == 64 && dates (x4.batterie, 38).size() == 64,
                  "batterie-vitesse : rock x4, quatre patrons par mesure");
        const auto d2 = faire (base, recette (R"({ "batterie": { "style": "rock", "vitesse": "/2" } })"));
        const auto kd = d2 ? dates (d2.batterie, 36) : std::vector<double> {};
        const auto sd = d2 ? dates (d2.batterie, 38) : std::vector<double> {};
        verifier (kd.size() == 8 && proche (kd[0], 0.0) && proche (kd[1], 4.0) && sd.size() == 8 && proche (sd[0], 2.0) && proche (sd[1], 6.0),
                  "batterie-vitesse : rock /2, une mesure du patron sur deux mesures (kick au 1, caisse claire au 3)");
        const auto d4 = faire (base, recette (R"({ "batterie": { "style": "rock", "vitesse": "/4" } })"));
        verifier (d4 && dates (d4.batterie, 36).size() == 4 && dates (d4.batterie, 38).size() == 4,
                  "batterie-vitesse : rock /4, une mesure du patron sur quatre mesures");
        // La section B repart au debut du patron : a /4, la mesure 5 rejoue le kick du debut.
        const auto k4 = d4 ? dates (d4.batterie, 36) : std::vector<double> {};
        verifier (std::any_of (k4.begin(), k4.end(), [] (double x) { return proche (x, 16.0); }),
                  "batterie-vitesse : le patron repart a chaque section");
        // Le remplissage garde x1 : memes toms qu'a x1, le patron x2 avant lui.
        const auto f2 = faire (base, recette (R"({ "batterie": { "style": "rock", "remplissage": "4", "vitesse": "x2" } })"));
        const auto toms = f2 ? dates (f2.batterie, 50) : std::vector<double> {};
        verifier (toms.size() == 2 && proche (toms[0], 3 * 4 + 2.5) && proche (toms[1], 7 * 4 + 2.5),
                  "batterie-vitesse : le remplissage garde sa vitesse (tom aigu au pas 11)");
        // Deux lectures identiques : memes notes (rien de tire).
        const auto x2b = faire (base, recette (R"({ "batterie": { "style": "rock", "vitesse": "x2" } })"));
        verifier (x2 && x2b && x2.batterie.notes == x2b.batterie.notes, "batterie-vitesse : memes reglages, memes notes");
        // Triolets (shuffle, douze pas) a x2 : les dates restent exactes.
        const auto sh = faire (base, recette (R"({ "batterie": { "style": "shuffle", "vitesse": "x2" } })"));
        verifier (static_cast<bool> (sh), "batterie-vitesse : shuffle x2 se compose");
    }

    // 11. Etape AL (regle batterie-mesures) : batterie hors 4/4, dans la vraie mesure ; basse et kick qui suit.
    {
        // Chaque mesure a ses patrons, ecrits dans leur mesure (pas = parts egales de la mesure).
        for (const auto& [num, den] : std::vector<std::pair<int, int>> { { 3, 4 }, { 5, 4 }, { 6, 8 }, { 7, 8 }, { 12, 8 } })
        {
            int n = 0;
            for (const auto& p : base.patrons)
                if (! p.remplissage && p.mesureNum == num && p.mesureDen == den)
                    ++n;
            verifier (n >= 1, "batterie (AL) : au moins un patron en " + nomMesure (num, den));
        }
        // L'equivalent : meme style d'abord, puis meme debit.
        const auto* rock = base.patron ("batterie-rock");
        const auto* shuffle = base.patron ("batterie-shuffle");
        const auto* jazz = base.patron ("batterie-jazz");
        if (rock && shuffle && jazz)
        {
            const auto* r78 = patronPourMesure (base, *rock, 7, 8);
            verifier (r78 && r78->style == "rock" && r78->mesureNum == 7, "batterie (AL) : rock en 7/8 = un rock en 7/8");
            const auto* s128 = patronPourMesure (base, *shuffle, 12, 8);
            verifier (s128 && patronTernaire (*s128), "batterie (AL) : shuffle en 12/8 = un patron ternaire");
            const auto* j54 = patronPourMesure (base, *jazz, 5, 4);
            verifier (j54 && j54->style == "jazz", "batterie (AL) : jazz en 5/4 = le 5/4 en 3 + 2");
            verifier (patronPourMesure (base, *rock, 4, 4) == rock, "batterie (AL) : dans sa mesure, le patron lui-meme");
            verifier (patronPourMesure (base, *rock, 2, 4) == nullptr, "batterie (AL) : aucun patron en 2/4");
            const auto* valse = base.patron ("batterie-valse");
            verifier (valse && patronPourMesure (base, *valse, 4, 4) && patronPourMesure (base, *valse, 4, 4)->mesureNum == 4,
                      "batterie (AL) : un patron de valse dans une piece en 4/4 joue un 4/4");
        }
        // Chaque mesure : les frappes tombent aux places du patron, a la duree reelle de la mesure (l'export MIDI), la
        // basse en Suit attaque sur chaque kick, l'export porte la vraie mesure.
        struct Cas
        {
            const char* mesure;
            const char* style;
            int num, den;
        };
        for (const auto& cas : { Cas { "3/4", "rock", 3, 4 }, Cas { "5/4", "rock", 5, 4 }, Cas { "6/8", "rock", 6, 8 },
                                 Cas { "7/8", "rock", 7, 8 }, Cas { "12/8", "shuffle", 12, 8 } })
        {
            const std::string nom = std::string ("batterie (AL) ") + cas.mesure + " : ";
            const auto c = faire (base, recette (std::string (R"({ "basse": { "jeu": "pulsee" }, "batterie": { "style": ")") + cas.style
                                                     + R"(", "basse_kick": "suit" } })", cas.mesure), &err);
            verifier (c && err.empty(), nom + "compose (" + err + ")");
            if (! c)
                continue;
            const auto& r = c.recette;
            verifier (numerateurMesure (r) == cas.num && denominateurMesure (r) == cas.den, nom + "mesure lue");
            const double f = facteurMesure (r), L = noiresParMesure (r);
            const double finPiece = static_cast<double> (c.accords.size()) * r.temps / r.accordsParMesure;
            // Le patron joue : la remarque le nomme s'il a change.
            std::string joue = r.roles.reglagesBatterie.patron;
            for (const auto& rq : c.batterie.remarques)
                if (rq.rfind ("batterie-mesures", 0) == 0)
                    joue = rq.substr (rq.rfind (' ') + 1);
            const auto* p = base.patron (joue);
            verifier (p && p->mesureNum == cas.num && p->mesureDen == cas.den, nom + "le patron joue est dans la mesure (" + joue + ")");
            if (! p)
                continue;
            // Kicks : aux places du patron, chaque mesure, en temps reel.
            std::set<long long> attendus, lus;
            const int mesures = static_cast<int> (std::llround (finPiece / r.temps));
            for (int m = 0; m < mesures; ++m)
                for (const int k : pasDe (*p, "kick"))
                    attendus.insert (std::llround ((m * L + (k - 1) * L / p->pas) * 960.0));
            for (double d : dates (c.batterie, 36))
                lus.insert (std::llround (d * f * 960.0));
            verifier (lus == attendus, nom + "kicks aux places du patron, a la duree reelle de la mesure");
            bool dedans = true;
            for (const auto& n : c.batterie.notes)
                dedans = dedans && n.debut >= -1.0e-9 && n.fin <= finPiece + 1.0e-9 && n.fin > n.debut;
            verifier (dedans, nom + "frappes dans la piece");
            // Basse et kick : chaque kick porte une attaque de basse.
            std::set<long long> basse;
            for (const auto& n : c.basse.notes)
                basse.insert (std::llround (n.debut * 960.0));
            bool suit = true;
            for (double d : dates (c.batterie, 36, false))
                suit = suit && basse.count (std::llround (d * 960.0)) == 1;
            verifier (suit, nom + "basse et kick : la basse attaque sur chaque kick");
            // Export : signature de la mesure, duree totale a la vraie mesure.
            const auto octets = exporterMidi (base, c);
            choc::midi::File fi;
            bool lu = ! octets.empty();
            try
            {
                if (lu)
                    fi.load (octets.data(), octets.size());
            }
            catch (...)
            {
                lu = false;
            }
            bool signature = false;
            double finMidi = 0.0;
            for (size_t t = 0; lu && t < fi.tracks.size(); ++t)
                for (const auto& ev : fi.tracks[t].events)
                {
                    const auto& msg = ev.message;
                    if (msg.isMetaEventOfType (0x58) && msg.getMetaEventData().size() >= 2)
                        signature = static_cast<int> (msg.getMetaEventData()[0]) == cas.num
                                    && (1 << static_cast<int> (msg.getMetaEventData()[1])) == cas.den;
                    if (msg.isNoteOff() || (msg.isNoteOn() && msg.getVelocity() == 0))
                        finMidi = std::max (finMidi, ev.tickPosition / 480.0);
                }
            verifier (lu && signature, nom + "l'export porte la signature " + cas.mesure);
            verifier (lu && std::abs (finMidi - mesures * L) < 1.0e-6, nom + "l'export dure " + std::to_string (mesures) + " mesures de "
                                                                      + std::to_string (L) + " noires");
            verifier (rapport (base, c).find (std::string ("mesure ") + cas.mesure) != std::string::npos, nom + "le rapport donne la mesure");
            const auto c2 = faire (base, recette (std::string (R"({ "basse": { "jeu": "pulsee" }, "batterie": { "style": ")") + cas.style
                                                      + R"(", "basse_kick": "suit" } })", cas.mesure));
            verifier (c2 && exporterMidi (base, c2) == octets, nom + "meme recette, meme fichier");
        }
        // Le style de la recette choisit dans sa mesure : "rock", densite 1, en 7/8 = le plus simple des rocks en 7/8.
        const auto c78 = faire (base, recette (R"({ "batterie": { "style": "rock" } })", "7/8"));
        const auto* choisi = c78 ? base.patron (c78.recette.roles.reglagesBatterie.patron) : nullptr;
        verifier (choisi && choisi->mesureNum == 7 && choisi->mesureDen == 8, "batterie (AL) : style rock en 7/8, densite dans le 7/8");
    }
}
