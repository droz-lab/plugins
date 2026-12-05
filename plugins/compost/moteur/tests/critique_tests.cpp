// Tests du critique d'une composition entiere et de ses reparations (etape AJ ; regles critique-piece,
// critique-reparation ; test "critique").
#include "essais.h"

#include "compost/critique.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>

using namespace compost;

namespace
{
Composition faire (const Base& base, const std::string& json)
{
    const auto lu = lireRecette (base, json);
    return lu ? composer (base, *lu.valeur) : Composition {};
}

std::string lire (const std::filesystem::path& p)
{
    std::ifstream f (p, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
}

void essaisCritique (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    const Base base = chargerBase (savoir);
    if (! base.valide())
    {
        verifier (false, "critique : base illisible");
        return;
    }
    // Les regles de l'etape sont dans la base, avec leur niveau.
    for (const char* id : { "critique-piece", "critique-reparation", "critique-voyants", "mcp-critiquer" })
        verifier (base.trouver (id) != nullptr, std::string ("critique : regle ") + id + " dans la base");

    // 1. Une suite qui force des paralleles en texture independante : les verdicts de la realisation deviennent des
    //    remarques "accords", avec leur regle, sans licence.
    const std::string paralleles = R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100,
      "graine": 3, "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1, "depart_tonique": true, "boucle": false },
      "sections": [ { "nom": "A", "mesures": 4, "progression": ["I", "ii", "iii", "IV"] } ],
      "voix": { "nombre": 3, "texture": "independantes", "tessitures": [["sol3", "sol5"]] } })";
    const auto c = faire (base, paralleles);
    verifier (static_cast<bool> (c), "critique : la recette des paralleles se compose");
    if (! c)
        return;
    const auto r = critiquerPiece (base, c);
    int verdictsNonLicence = 0;
    for (const auto& v : c.realisation.verdicts)
        verdictsNonLicence += v.gravite != Gravite::licence ? 1 : 0;
    int accords = 0;
    for (const auto& x : r)
    {
        accords += x.role == "accords" ? 1 : 0;
        verifier (x.gravite != Gravite::licence, "critique : aucune licence parmi les remarques");
        verifier (x.case_ >= 0 && x.case_ < static_cast<int> (c.accords.size()), "critique : la case d'une remarque est dans la piece");
        verifier (! x.texte.empty() && ! x.regle.empty(), "critique : une remarque nomme sa regle et ce qu'elle constate");
    }
    verifier (accords == verdictsNonLicence, "critique : chaque verdict de la conduite (hors licence) est une remarque Accords");
    verifier (bilanDe (r).total() == static_cast<int> (r.size()), "critique : le bilan compte toutes les remarques");

    // 2. La notice : niveau en clair et source pour une regle connue ; identifiant seul pour une inconnue.
    {
        const auto n = noticeDe (base, "critique-doublure");
        verifier (n.lettre == "C" && n.niveau == "convention" && ! n.source.empty(), "critique : notice de critique-doublure (C, source)");
        const auto i = noticeDe (base, "critique-piece");
        verifier (i.lettre == "I" && i.niveau == "imaginaire perso", "critique : notice d'une regle I");
        const auto x = noticeDe (base, "regle-qui-n-existe-pas");
        verifier (x.lettre.empty() && x.titre == "regle-qui-n-existe-pas", "critique : notice d'une regle absente");
    }

    // 3. Reparations : "laisser" toujours en dernier, la conseillee dans la liste, aucune reparation gardee qui ajoute une
    //    erreur ou ne retire rien ; memes reparations a la seconde demande (sans hasard).
    {
        int conseillee = -1;
        const auto p = reparer (base, c, conseillee);
        verifier (! p.empty() && p.back().id == "laisser", "critique : laisser en dernier");
        verifier (conseillee >= 0 && conseillee < static_cast<int> (p.size()), "critique : une reparation conseillee");
        verifier (conseillee < 0 || conseillee >= static_cast<int> (p.size()) || p[static_cast<size_t> (conseillee)].id != "texture-en-bloc",
                  "critique : la conduite en bloc n'est jamais conseillee");
        verifier (bilanDe (r).erreurs > 0, "critique : la recette des paralleles a une erreur de conduite");
        if (conseillee < 0 || conseillee >= static_cast<int> (p.size()))
            return;
        for (size_t i = 0; i + 1 < p.size(); ++i)
            verifier (p[i].apres.total() < p[i].avant.total() && p[i].apres.erreurs <= p[i].avant.erreurs,
                      "critique : " + p[i].id + " retire une remarque sans ajouter d'erreur");
        if (bilanDe (r).erreurs > 0)
            verifier (std::any_of (p.begin(), p.end(), [] (const Reparation& x) { return x.id == "texture-en-bloc" || x.id == "autre-graine"; }),
                      "critique : des erreurs de conduite ont une reparation");
        int encore = -1;
        const auto q = reparer (base, c, encore);
        bool memes = q.size() == p.size() && encore == conseillee;
        for (size_t i = 0; memes && i < p.size(); ++i)
            memes = p[i].id == q[i].id && p[i].apres == q[i].apres && p[i].changements == q[i].changements;
        verifier (memes, "critique : memes reparations a la seconde demande");
        // La reparation conseillee, appliquee a la recette, donne bien le bilan annonce.
        const auto& choisie = p[static_cast<size_t> (conseillee)];
        if (choisie.id == "texture-en-bloc" || choisie.id == "autre-graine")
        {
            Recette rr = c.lue;
            if (choisie.id == "texture-en-bloc")
                rr.ecriture.texture = Texture::fusion;
            else
                rr.graine = std::stoull (choisie.changements.front().second);
            const auto d = composer (base, rr);
            verifier (static_cast<bool> (d) && bilanDe (critiquerPiece (base, d)) == choisie.apres,
                      "critique : la reparation conseillee tient son bilan");
        }
    }

    // 4. Une piece avec melodie (p-eolien-quatre-roles) : des remarques Melodie (avis melodie contre accords ou contre la
    //    basse) et leur date dans la piece ; ordre accords, basse, melodie.
    {
        const auto chemin = savoir / ".." / "recettes" / "ecoute" / "p-eolien-quatre-roles.json";
        const auto m = faire (base, lire (chemin));
        verifier (static_cast<bool> (m), "critique : p-eolien-quatre-roles se compose");
        const auto rm = critiquerPiece (base, m);
        int avis = 0;
        for (const auto& a : m.avis)
            avis += a.gravite != Gravite::licence ? 1 : 0;
        int melodie = 0;
        for (const auto& x : rm)
            melodie += x.role == "melodie" && x.regle.rfind ("critique-", 0) == 0 ? 1 : 0;
        verifier (melodie == avis, "critique : chaque avis melodie contre accords est une remarque Melodie");
        const auto rang = [] (const std::string& role) { return role == "accords" ? 0 : role == "basse" ? 1 : 2; };
        bool ordonnees = true;
        for (size_t i = 1; i < rm.size(); ++i)
            ordonnees = ordonnees && rang (rm[i - 1].role) <= rang (rm[i].role);
        verifier (ordonnees, "critique : remarques rangees accords, basse, melodie");
        for (const auto& x : rm)
            if (x.role == "melodie" && x.date >= 0.0)
                verifier (x.date < static_cast<double> (m.accords.size()) * 4.0 + 1e-9, "critique : date d'une remarque dans la piece");
    }

    // 5. Une recette avec "tension" (etape AE : composer regle les roles de la partie une fois) : chaque reparation qui
    //    s'ecrit dans la recette, appliquee a la recette LUE et recomposee, donne le bilan annonce.
    {
        auto json = lire (savoir / ".." / "recettes" / "ecoute" / "p-eolien-quatre-roles.json");
        const auto pos = json.find ("\"tonique\"");
        json.insert (pos, "\"tension\": true, ");
        const auto lu = lireRecette (base, json);
        verifier (static_cast<bool> (lu) && lu.valeur->tension, "critique : recette avec tension lue");
        if (lu)
        {
            const auto m = composer (base, *lu.valeur);
            int k = -1;
            const auto p = reparer (base, m, k, 4);
            bool tiennent = ! p.empty();
            for (const auto& x : p)
            {
                if (x.changements.empty())
                    continue;
                Recette rr = *lu.valeur;
                for (const auto& [chemin, valeur] : x.changements)
                {
                    if (chemin == "graine")
                        rr.graine = std::stoull (valeur);
                    else if (chemin == "voix.elastiques")
                        rr.voixElastiques = true;
                    else if (chemin == "voix.nombre")
                        rr.voix = 0;
                    else if (chemin == "voix.tessitures")
                        rr.tessitures.clear();
                    else if (chemin == "voix.texture")
                        rr.ecriture.texture = Texture::fusion;
                }
                const auto d = composer (base, rr);
                tiennent = tiennent && static_cast<bool> (d) && bilanDe (critiquerPiece (base, d)) == x.apres;
            }
            verifier (tiennent, "critique : avec tension, chaque reparation tient son bilan depuis la recette lue");
        }
    }

    // 6. Une composition echouee : ni remarque ni reparation.
    {
        Composition vide;
        vide.erreur = "rien";
        int k = 7;
        verifier (critiquerPiece (base, vide).empty() && reparer (base, vide, k).empty() && k == -1,
                  "critique : composition echouee, rien a dire");
    }
}
