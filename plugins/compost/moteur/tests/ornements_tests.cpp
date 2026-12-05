// Tests des ornements d'accords (etape AF ; regle accords-ornements, test "ornements").
#include "essais.h"

#include "compost/ornements.h"
#include "compost/recette.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>

using namespace compost;

namespace
{
// Do majeur, une mesure par accord, voix de la basse vers le haut : I vi IV V I ii V I (triades en position serree).
const std::vector<int> doMajeur { 0, 2, 4, 5, 7, 9, 11 };
const std::vector<std::vector<int>> grille { { 48, 60, 64, 67 }, { 45, 60, 64, 69 }, { 41, 60, 65, 69 }, { 43, 59, 62, 67 },
                                             { 48, 60, 64, 67 }, { 50, 62, 65, 69 }, { 43, 59, 62, 67 }, { 48, 60, 64, 67 } };

struct Jeu
{
    MotifCompile motif;
    std::vector<AccordRythme> accords;
    std::vector<NoteRythmee> notes;
};

Jeu jeu (bool croches)
{
    Jeu j;
    if (croches)
        for (int k = 0; k < 8; ++k)
            j.motif.frappes.push_back ({ k / 8.0, (k + 1) / 8.0, voixToutes, forceAttaque });
    else
        j.motif.frappes.push_back ({ 0.0, 1.0, voixToutes, forceAttaque });
    for (size_t k = 0; k < grille.size(); ++k)
        j.accords.push_back ({ &j.motif, grille[k], 4.0 * static_cast<double> (k), 4.0 });
    j.notes = rythmerAccords (j.accords, false);
    return j;
}

bool dans (const std::vector<int>& g, int h) { return std::find (g.begin(), g.end(), ((h % 12) + 12) % 12) != g.end(); }

std::set<int> accordsOrnes (const AccordsOrnes& o)
{
    std::set<int> s;
    for (const auto& x : o.ornements)
        s.insert (x.accord);
    return s;
}
}

void essaisOrnements (const std::filesystem::path&, const std::filesystem::path& savoir)
{
    for (const bool croches : { false, true })
    {
        auto j = jeu (croches);
        // La refaire apres un deplacement de "j" : les accords pointent sur son motif.
        for (auto& a : j.accords)
            a.motif = &j.motif;
        const std::string ou = croches ? " (croches)" : " (plaque)";
        ReglagesOrnements r;
        r.graine = 7;

        // Quantite 0 : les notes telles quelles.
        verifier (orner (j.notes, j.accords, doMajeur, r).notes == j.notes, "ornements : quantite 0, rien ne change" + ou);

        // Appoggiature : sur chaque accord orne, la voix du haut attaque un degre au-dessus (un ou deux demi-tons, dans la
        // gamme) au debut de l'accord, puis la note de l'accord (resolution descendante par degre).
        r.type = TypeOrnement::appoggiature;
        r.quantite = 1.0;
        const auto ap = orner (j.notes, j.accords, doMajeur, r);
        verifier (ap.ornements.size() == grille.size(), "ornements-appoggiature : chaque accord en porte une a 100 %" + ou);
        for (const auto& o : ap.ornements)
        {
            const auto& a = j.accords[static_cast<size_t> (o.accord)];
            const int haut = a.hauteurs.back();
            verifier (o.reelle == haut && o.hauteur - haut >= 1 && o.hauteur - haut <= 2 && dans (doMajeur, o.hauteur),
                      "ornements-appoggiature : un degre au-dessus de la voix du haut" + ou);
            bool attaque = false, resolue = false;
            for (const auto& n : ap.notes)
            {
                attaque = attaque || (std::abs (n.debut - a.debut) < 1.0e-9 && n.hauteur == o.hauteur);
                resolue = resolue || (n.debut > a.debut + 1.0e-9 && n.debut < a.debut + a.duree && n.hauteur == haut);
                verifier (! (n.hauteur == haut && std::abs (n.debut - a.debut) < 1.0e-9), "ornements-appoggiature : la note reelle n'attaque pas avec elle" + ou);
            }
            verifier (attaque && resolue, "ornements-appoggiature : attaque au changement, resolue dans l'accord" + ou);
        }
        // Deterministe ; plus de quantite garde les accords d'avant.
        r.quantite = 0.3;
        const auto a30 = orner (j.notes, j.accords, doMajeur, r);
        verifier (a30.notes == orner (j.notes, j.accords, doMajeur, r).notes, "ornements : deterministes" + ou);
        r.quantite = 0.6;
        const auto a60 = orner (j.notes, j.accords, doMajeur, r);
        const auto s30 = accordsOrnes (a30), s60 = accordsOrnes (a60);
        verifier (std::includes (s60.begin(), s60.end(), s30.begin(), s30.end()) && s60.size() >= s30.size(),
                  "ornements : plus de quantite garde les accords ornes d'avant" + ou);
        r.graine = 8;
        verifier (accordsOrnes (orner (j.notes, j.accords, doMajeur, r)) != s60 || s60.size() == grille.size(),
                  "ornements : une autre graine, d'autres accords" + ou);
        r.graine = 7;

        // Note ajoutee : la neuvieme ou la sixte majeure d'une triade majeure ou mineure, dans la gamme, jamais doublee,
        // entre la basse et la voix du haut ; jamais sur la triade diminuee.
        r.type = TypeOrnement::ajoutee;
        r.quantite = 1.0;
        const auto aj = orner (j.notes, j.accords, doMajeur, r);
        verifier (! aj.ornements.empty(), "ornements-ajoutee : posees" + ou);
        for (const auto& o : aj.ornements)
        {
            const auto& a = j.accords[static_cast<size_t> (o.accord)];
            int qualite = -1;
            const int racine = fondamentaleTriade (a.hauteurs, qualite);
            const int c = ((o.hauteur - racine) % 12 + 12) % 12;
            verifier (qualite == 0 || qualite == 1, "ornements-ajoutee : triade majeure ou mineure" + ou);
            verifier ((c == 2 || c == 9) && dans (doMajeur, o.hauteur), "ornements-ajoutee : neuvieme ou sixte, dans la gamme" + ou);
            verifier (std::find (a.hauteurs.begin(), a.hauteurs.end(), o.hauteur) == a.hauteurs.end() && o.hauteur > a.hauteurs.front()
                          && o.hauteur < a.hauteurs.back(),
                      "ornements-ajoutee : ni doublee, ni sous la basse, ni au-dessus du haut" + ou);
        }
        int notesAjoutees = 0, dessusAvant = 0;
        for (const auto& n : aj.notes)
            notesAjoutees += n.voix == aj.voixAjoutee ? 1 : 0;
        for (const auto& n : j.notes)
            dessusAvant += n.voix == 3 ? 1 : 0;
        verifier (notesAjoutees > 0 && notesAjoutees <= dessusAvant, "ornements-ajoutee : la note suit les frappes de la voix du haut" + ou);
        verifier (aj.notes.size() == j.notes.size() + static_cast<size_t> (notesAjoutees), "ornements-ajoutee : les autres notes ne changent pas" + ou);

        // Anticipation : la note du haut de l'accord suivant, une croche avant lui ; la voix du haut d'avant s'arrete.
        r.type = TypeOrnement::anticipation;
        const auto an = orner (j.notes, j.accords, doMajeur, r);
        verifier (! an.ornements.empty(), "ornements-anticipation : posees" + ou);
        for (const auto& o : an.ornements)
        {
            const auto& a = j.accords[static_cast<size_t> (o.accord)];
            verifier (o.accord > 0 && std::abs (o.debut - (a.debut - 0.5)) < 1.0e-9 && std::abs (o.fin - a.debut) < 1.0e-9
                          && o.hauteur == a.hauteurs.back(),
                      "ornements-anticipation : la note du haut suivante, une croche avant" + ou);
            const auto& p = j.accords[static_cast<size_t> (o.accord - 1)];
            verifier (std::find (p.hauteurs.begin(), p.hauteurs.end(), o.hauteur) == p.hauteurs.end(),
                      "ornements-anticipation : une note qui n'est pas deja la" + ou);
            for (const auto& n : an.notes)
                if (n.voix == 3 && n.hauteur != o.hauteur)
                    verifier (! (n.debut < a.debut - 1.0e-9 && n.fin > o.debut + 1.0e-9),
                              "ornements-anticipation : la voix du haut d'avant s'arrete" + ou);
        }

        // Les trois : chaque type peut sortir, un seul par accord.
        r.type = TypeOrnement::melange;
        r.quantite = 1.0;
        std::set<int> types;
        for (std::uint64_t g = 1; g <= 12; ++g)
        {
            r.graine = g;
            const auto m = orner (j.notes, j.accords, doMajeur, r);
            for (const auto& o : m.ornements)
                types.insert (static_cast<int> (o.type));
            verifier (accordsOrnes (m).size() == m.ornements.size(), "ornements : un seul ornement par accord" + ou);
            bool chevauche = false;
            for (size_t x = 0; x < m.notes.size(); ++x)
                for (size_t y = x + 1; y < m.notes.size(); ++y)
                    chevauche = chevauche || (m.notes[x].hauteur == m.notes[y].hauteur && m.notes[y].debut < m.notes[x].fin - 1.0e-9
                                              && m.notes[x].debut < m.notes[y].fin - 1.0e-9);
            verifier (! chevauche, "ornements : une hauteur, une note a la fois" + ou);
            // Plus de quantite garde les accords ornes d'avant, aussi dans le melange.
            auto moins = r;
            moins.quantite = 0.4;
            const auto sm = accordsOrnes (orner (j.notes, j.accords, doMajeur, moins)), sp = accordsOrnes (m);
            verifier (std::includes (sp.begin(), sp.end(), sm.begin(), sm.end()), "ornements : melange, plus de quantite garde ceux d'avant" + ou);
        }
        verifier (types.size() == 3, "ornements : les trois types sortent du melange" + ou);
    }

    int q = -1;
    verifier (fondamentaleTriade ({ 45, 57, 64, 72 }, q) == 9 && q == 1, "ornements : la mineur reconnu");
    verifier (fondamentaleTriade ({ 47, 62, 65, 71 }, q) == 11 && q == 2, "ornements : si diminue reconnu");
    verifier (fondamentaleTriade ({ 48, 64, 67, 70 }, q) == -1, "ornements : un accord de septieme n'est pas une triade");

    // Recette : harmonie.ornements, type et quantite bornes ; l'export change avec, pas sans.
    const auto base = chargerBase (savoir);
    if (! base.valide())
        return;
    const std::string json = R"({ "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 3,
      "mesure": "4/4", "harmonie": { "sons": 3, "accords_par_mesure": 1ORN },
      "sections": [ { "nom": "A", "mesures": 8, "progression": ["I", "vi", "IV", "V", "I", "ii", "V", "I"] } ] })";
    const auto avec = [&] (const std::string& orn)
    {
        auto s = json;
        s.replace (s.find ("ORN"), 3, orn);
        return lireRecette (base, s);
    };
    const auto sans = avec ("");
    const auto lu = avec (R"(, "ornements": { "type": "appoggiature", "quantite": 0.5 })");
    verifier (sans && lu && lu.valeur->ornements.type == TypeOrnement::appoggiature && std::abs (lu.valeur->ornements.quantite - 0.5) < 1.0e-12,
              "ornements : recette lue (" + lu.erreur + ")");
    verifier (! avec (R"(, "ornements": { "type": "trille", "quantite": 0.5 })"), "ornements : type inconnu refuse");
    verifier (! avec (R"(, "ornements": { "type": "ajoutee", "quantite": 1.5 })"), "ornements : quantite hors de 0 a 1 refusee");
    if (sans && lu)
    {
        const auto cs = composer (base, *sans.valeur), cl = composer (base, *lu.valeur);
        auto zero = *lu.valeur;
        zero.ornements.quantite = 0.0;
        verifier (exporterMidi (base, composer (base, zero)) == exporterMidi (base, cs), "ornements : quantite 0, l'export d'avant a l'octet");
        verifier (exporterMidi (base, cl) != exporterMidi (base, cs), "ornements : l'export porte les ornements");
    }
}
