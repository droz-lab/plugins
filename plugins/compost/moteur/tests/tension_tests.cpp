// Tests de la courbe de tension et des profils des parties (etape AE ; regles tension-* et forme-profil, test "tension").
#include "essais.h"

#include "compost/recette.h"
#include "compost/savoir.h"
#include "compost/tension.h"

#include <algorithm>
#include <cmath>
#include <string>

using namespace compost;

namespace
{
const char* recetteDeBase = R"({
  "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 3, "mesure": "4/4",
  "harmonie": { "sons": 3, "accords_par_mesure": 1 },
  "sections": [ { "nom": "A", "mesures": 8, "progression": ["I", "vi", "IV", "V", "I", "ii", "V7", "I"] } ],
  "roles": { "basse": { "jeu": "pulsee" }, "melodie": { "densite": "noires" }, "batterie": { "style": "rock", "densite": 2 } }
})";

std::string avec (const std::string& json, const std::string& quoi, const std::string& par)
{
    auto s = json;
    if (const auto p = s.find (quoi); p != std::string::npos)
        s.replace (p, quoi.size(), par);
    return s;
}

double moyenneForce (const LigneRole& l)
{
    double s = 0.0;
    for (const auto& n : l.notes)
        s += n.force;
    return l.notes.empty() ? 0.0 : s / l.notes.size();
}
}

void essaisTension (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const auto base = chargerBase (savoir);
    if (! base.valide())
        return;
    const auto* s = base.systeme ("12-tet");
    const auto* ionien = base.mode ("ionien");
    const auto accord = [&] (const char* c) { return *lireAccord (*s, ionien->degres, c).valeur; };

    // tension-harmonique : les valeurs calculees par Henry 2017 (I -> V 5, I -> IV 5, I -> vi 7), I -> I 0 ; un accord
    // emprunte (bVII) plus loin que ceux du mode.
    verifier (distanceLerdahl (*s, ionien->gamme, accord ("I"), accord ("V")) == 5, "tension-harmonique : I -> V = 5");
    verifier (distanceLerdahl (*s, ionien->gamme, accord ("I"), accord ("IV")) == 5, "tension-harmonique : I -> IV = 5");
    verifier (distanceLerdahl (*s, ionien->gamme, accord ("I"), accord ("vi")) == 7, "tension-harmonique : I -> vi = 7");
    verifier (distanceLerdahl (*s, ionien->gamme, accord ("I"), accord ("I")) == 0, "tension-harmonique : I -> I = 0");
    verifier (distanceLerdahl (*s, ionien->gamme, accord ("I"), accord ("bVII")) > distanceLerdahl (*s, ionien->gamme, accord ("I"), accord ("vi")),
              "tension-harmonique : bVII plus loin que vi");
    // En mineur (eolien), le V majeur (sensible haussee) reste dans la region du mode : 5 + 1 (la sensible au niveau
    // diatonique), pas un changement de region.
    if (const auto* eolien = base.mode ("eolien"))
    {
        const auto i = lireAccord (*s, eolien->degres, "i"), v = lireAccordReference (*s, "V");
        verifier (i && v && distanceLerdahl (*s, eolien->gamme, *i.valeur, *v.valeur) == 6, "tension-harmonique : i -> V en mineur = 6");
    }

    // Sans "tension" : rien ne change (memes notes, memes forces, pas de courbe).
    const auto lu = lireRecette (base, recetteDeBase);
    verifier (lu.valeur.has_value(), "tension : recette de base lue (" + lu.erreur + ")");
    if (! lu)
        return;
    const auto avant = composer (base, *lu.valeur);
    verifier (avant && avant.tension.empty(), "tension : sans le champ, pas de courbe");

    // Avec : une courbe par case, de 0 a 1 ; V et V7 plus tendus que I dans la meme phrase.
    const auto lt = lireRecette (base, avec (recetteDeBase, "\"graine\": 3,", "\"graine\": 3, \"tension\": true,"));
    verifier (lt.valeur.has_value() && lt.valeur->tension && lt.valeur->sections[0].partie == "boucle",
              "tension : champ lu, partie boucle par defaut (" + lt.erreur + ")");
    if (! lt)
        return;
    const auto c = composer (base, *lt.valeur);
    verifier (c && c.tension.size() == c.accords.size(), "tension-courbe : une valeur par case");
    bool bornee = true;
    for (double t : c.tension)
        bornee = bornee && t >= 0.0 && t <= 1.0;
    verifier (bornee, "tension-courbe : de 0 a 1");
    verifier (c.tension.size() == 8 && c.tension[3] > c.tension[0] && c.tension[6] > c.tension[7], "tension-courbe : V plus tendu que I, V7 que I final");
    // Deterministe.
    const auto c2 = composer (base, *lt.valeur);
    verifier (c2.tension == c.tension && c2.melodie.notes == c.melodie.notes, "tension : meme recette, meme resultat");
    // Les roles lisent la courbe : la meme melodie (boucle : registre et densite inchanges), des forces qui varient.
    verifier (c.melodie.notes.size() == avant.melodie.notes.size(), "tension-roles : boucle, la melodie garde ses notes");
    bool varie = false;
    for (size_t i = 1; i < c.basse.notes.size(); ++i)
        varie = varie || c.basse.notes[i].force != c.basse.notes[0].force;
    verifier (varie, "tension-roles : la basse suit la courbe (forces qui varient)");

    // forme-profil : refrain plus fort et plus aigu que le couplet ; intro plus nue (batterie eclaircie).
    const auto partie = [&] (const char* p) {
        const auto r = lireRecette (base, avec (avec (recetteDeBase, "\"graine\": 3,", "\"graine\": 3, \"tension\": true,"), "\"nom\": \"A\",",
                                                std::string ("\"nom\": \"A\", \"partie\": \"") + p + "\","));
        return r ? composer (base, *r.valeur) : Composition {};
    };
    const auto couplet = partie ("couplet"), refrain = partie ("refrain"), intro = partie ("intro");
    verifier (couplet && refrain && intro, "forme-profil : intro, couplet et refrain composes");
    if (couplet && refrain && intro)
    {
        verifier (moyenneForce (refrain.basse) > moyenneForce (couplet.basse) + 5.0 && moyenneForce (couplet.basse) > moyenneForce (intro.basse) + 5.0,
                  "forme-profil : basse plus forte au refrain qu'au couplet, au couplet qu'a l'intro");
        verifier (intro.batterie.notes.size() < couplet.batterie.notes.size(), "forme-profil : intro, batterie eclaircie");
        double hr = 0.0, hc = 0.0;
        for (const auto& n : refrain.melodie.notes)
            hr += n.hauteur;
        for (const auto& n : couplet.melodie.notes)
            hc += n.hauteur;
        verifier (! refrain.melodie.notes.empty() && hr / refrain.melodie.notes.size() > hc / couplet.melodie.notes.size(),
                  "forme-profil : melodie du refrain plus aigue");
    }
    // Energie donnee : elle prime sur le profil ; hors bornes ou partie inconnue : refus qui nomme le champ.
    verifier (profilSelon ("couplet", 0.9).energie == 0.9 && profilSelon ("couplet", 0.9).densite > profilPartie ("couplet").densite
                  && profilSelon ("couplet", -1.0).energie == profilPartie ("couplet").energie,
              "forme-profil : energie donnee, densite qui suit");
    const auto horsBornes = lireRecette (base, avec (recetteDeBase, "\"nom\": \"A\",", "\"nom\": \"A\", \"energie\": 1.5,"));
    verifier (! horsBornes && horsBornes.erreur.find ("sections[0].energie") != std::string::npos, "forme-profil : energie hors bornes refusee");
    const auto inconnue = lireRecette (base, avec (recetteDeBase, "\"nom\": \"A\",", "\"nom\": \"A\", \"partie\": \"chorus\","));
    verifier (! inconnue && inconnue.erreur.find ("sections[0].partie") != std::string::npos, "forme-profil : partie inconnue refusee");
    // Une section nommee comme une partie la prend.
    const auto nommee = lireRecette (base, avec (recetteDeBase, "\"nom\": \"A\",", "\"nom\": \"refrain\","));
    verifier (nommee && nommee.valeur->sections[0].partie == "refrain", "forme-profil : section nommee refrain = partie refrain");
    // Tous les profils : des parties connues, valeurs dans leurs bornes.
    bool profils = profilsParties().size() == partiesConnues().size();
    for (const auto& p : profilsParties())
    {
        bool connue = false;
        for (const auto& [id, nom] : partiesConnues())
            connue = connue || id == p.partie;
        profils = profils && connue && p.energie >= 0.0 && p.energie <= 1.0 && p.densite >= 0.0 && p.densite <= 1.0 && p.cadence > 0.0
                  && p.cadence <= 2.0 && std::abs (p.registre) <= 12;
    }
    verifier (profils, "forme-profil : un profil par partie connue, dans les bornes");
    // Eclaircir et densite de la melodie.
    verifier (densiteSelon (DensiteMelodie::croches, 0.3) == DensiteMelodie::noires && densiteSelon (DensiteMelodie::noires, 0.9) == DensiteMelodie::croches
                  && densiteSelon (DensiteMelodie::rondes, 0.1) == DensiteMelodie::rondes && densiteSelon (DensiteMelodie::blanches, 0.6) == DensiteMelodie::blanches,
              "tension-roles : densite de la melodie, un cran");
    verifier (std::abs (nuance (0.5) - 1.0) < 1.0e-12 && nuancer (85, 1.0) >= 110 && nuancer (85, 1.0) <= 111 && nuancer (120, 1.0) == 127 && nuancer (1, 0.0) == 1, "tension-roles : nuance bornee");
}
