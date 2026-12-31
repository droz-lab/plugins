// Mesures de la suite des FX (chaine 9, etape DB ; regle 17 de paliers/CHAINE-6.md : un test de MESURE). Quatre effets en
// option (regles fx-echo, fx-coupure, fx-descente, fx-balayage). AVANT (moteur 0.37.0, Compost 0.1.50) : les options
// n'existent pas ; c'est aussi ce que joue l'APRES options coupees (le defaut). APRES : chaque option allumee seule.
// Chaque forme de la base (savoir/formes/formes.json), forme en boucle, 4/4, montee de 4 mesures :
// - echo : part des parties qui ont une frappe 42 sur le 3e temps de leur derniere mesure, tenue jusqu'au bout ;
// - coupure : part des montees (passage vers une partie plus forte) precedees d'une mesure coupee, frappe 43 tenue ;
// - descente : part des entrees plus fortes qui ont une frappe 44 d'une mesure sur leur premier temps ;
// - balayage (parties de 16 mesures) : part des tranches de 8 mesures hors de la montee qui ont une frappe 45 tenue 8
//   mesures, et part de celles ou la courbe monte jusqu'au sommet au milieu puis redescend ; impacts ajoutes ;
// - les frappes 36 a 41 et (hors balayage) la courbe restent celles d'avant, option par option, dans les trois jeux ;
// - frappes et rampes par partie au plus, les quatre options allumees, parties de 8, 16 et 32 mesures (32 : le plus
//   long cycle du plugin) ; le plugin garde 512 frappes (notesFxMax) et 16 rampes (rampesFxMax) par partie ;
// - deterministe.
// Puis les recettes d'ecoute recettes/ecoute/db-fx/ (03 sans coupure, 04 avec) : notes de la basse et de l'arpege et
// frappes de batterie qui sonnent dans les mesures coupees.
// Usage : compost_moteur_fx_suite_mesures <savoir> <recettes> <sortie.md ou -> [--verifier]. Avec --verifier (echec =
// code 1) : au moins 8 formes ; avant tout a 0 ; apres tout a 100 % ; aucun impact ajoute ; frappes 36 a 41 et courbe
// inchangees ; au plus 256 frappes et 16 rampes par partie ; deterministe ; dans la recette 04, aucune note de basse ni
// d'arpege dans les mesures coupees (il y en a dans la 03), batterie identique.
#include "compost/formes.h"
#include "compost/fx.h"
#include "compost/recette.h"
#include "compost/savoir.h"
#include "compost/version.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
using namespace compost;

constexpr double mes = 4.0;

ContexteFx contexte (const Forme& f, int mesures)
{
    ContexteFx cx;
    double t = 0.0;
    for (const auto& p : f.parties)
    {
        cx.sections.push_back ({ t, t + mesures * mes, p, -1.0 });
        t += mesures * mes;
    }
    cx.precedente = f.parties.back();
    cx.suivante = f.parties.front();
    return cx;
}

bool frappeA (const LigneRole& l, int hauteur, double debut, double fin)
{
    for (const auto& n : l.notes)
        if (n.hauteur == hauteur && std::abs (n.debut - debut) < 1.0e-6 && std::abs (n.fin - fin) < 1.0e-6)
            return true;
    return false;
}

int compter (const LigneRole& l, int hauteur)
{
    int n = 0;
    for (const auto& x : l.notes)
        n += x.hauteur == hauteur ? 1 : 0;
    return n;
}

struct Compte
{
    int parties = 0, echos = 0;
    int montees = 0, coupures = 0, descentes = 0;
    int tranches = 0, balayages = 0, courbes = 0, impactsAjoutes = 0;
    int frappes42a45 = 0;
};

std::string lire (const std::string& chemin)
{
    std::ifstream f (chemin, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
} // namespace

int main (int argc, char** argv)
{
    if (argc < 4)
    {
        std::fprintf (stderr, "usage : compost_moteur_fx_suite_mesures <savoir> <recettes> <sortie.md ou -> [--verifier]\n");
        return 2;
    }
    const bool verifier = argc > 4 && std::string (argv[4]) == "--verifier";
    const Base base = chargerBase (argv[1]);
    const auto formes = formesClassees (base);
    int nbFormes = 0;
    Compte c[2]; // 0 : avant (options coupees), 1 : apres (l'option allumee seule)
    bool inchange = true, deterministe = true;
    int frappesMax[3][3] {}, rampesMax[3] {}; // [jeu][8, 16, 32 mesures]
    for (const auto* f : formes)
    {
        if (f == nullptr || f->parties.empty())
            continue;
        ++nbFormes;
        for (int apres = 0; apres < 2; ++apres)
        {
            ReglagesFx r; // Transitions, montee 4
            r.echo = r.coupure = r.descente = apres == 1;
            const auto cx = contexte (*f, 8);
            const auto res = composerFx (cx, r);
            const int n = static_cast<int> (cx.sections.size());
            for (int s = 0; s < n; ++s)
            {
                const auto& a = cx.sections[static_cast<size_t> (s)];
                const auto& b = cx.sections[static_cast<size_t> ((s + 1) % n)];
                ++c[apres].parties;
                c[apres].echos += frappeA (res.ligne, noteEcho, a.fin - mes + 2.0, a.fin) ? 1 : 0;
                if (passageFx (energieFx (a.partie, -1.0), energieFx (b.partie, -1.0)) == PassageFx::montee)
                {
                    ++c[apres].montees;
                    bool coupee = false;
                    for (const auto& cp : res.coupures)
                        coupee = coupee || (std::abs (cp.debut - (a.fin - mes)) < 1.0e-6 && std::abs (cp.fin - a.fin) < 1.0e-6);
                    c[apres].coupures += coupee && frappeA (res.ligne, noteCoupure, a.fin - mes, a.fin) ? 1 : 0;
                    const double entree = s + 1 < n ? b.debut : 0.0;
                    c[apres].descentes += frappeA (res.ligne, noteDescente, entree, entree + mes) ? 1 : 0;
                }
            }
            c[apres].frappes42a45 += compter (res.ligne, noteEcho) + compter (res.ligne, noteCoupure) + compter (res.ligne, noteDescente);

            // Balayage : parties de 16 mesures.
            ReglagesFx rb;
            rb.balayage = apres == 1;
            const auto cx16 = contexte (*f, 16);
            const auto sans = composerFx (cx16, ReglagesFx {});
            const auto bal = composerFx (cx16, rb);
            c[apres].impactsAjoutes += std::abs (bal.impacts - sans.impacts) + std::abs (compter (bal.ligne, noteImpact) - compter (sans.ligne, noteImpact));
            c[apres].frappes42a45 += compter (bal.ligne, noteBalayage);
            const auto* rp = bal.rampes.data();
            const int nb = static_cast<int> (bal.rampes.size());
            for (int s = 0; s < n; ++s)
            {
                const auto& a = cx16.sections[static_cast<size_t> (s)];
                const auto& b = cx16.sections[static_cast<size_t> ((s + 1) % n)];
                const bool monte = passageFx (energieFx (a.partie, -1.0), energieFx (b.partie, -1.0)) == PassageFx::montee;
                // La montee : 4 mesures, ou la partie "montee" entiere (regle fx-montee).
                const double debutMontee = ! monte ? a.fin : (a.partie == "montee" ? a.debut : a.fin - 4.0 * mes);
                for (double b0 = a.debut; b0 + 8.0 * mes <= debutMontee + 1.0e-9; b0 += 8.0 * mes)
                {
                    ++c[apres].tranches;
                    c[apres].balayages += frappeA (bal.ligne, noteBalayage, b0, b0 + 8.0 * mes) ? 1 : 0;
                    // La courbe : au sommet au milieu, plus haute a 3 mesures qu'a 2, plus basse a 6 qu'a 5, revenue pres de 0.
                    const bool juste = niveauFx (rp, nb, b0 + 4.0 * mes) > 0.999 && niveauFx (rp, nb, b0 + 3.0 * mes) > niveauFx (rp, nb, b0 + 2.0 * mes)
                                       && niveauFx (rp, nb, b0 + 6.0 * mes) < niveauFx (rp, nb, b0 + 5.0 * mes) && niveauFx (rp, nb, b0 + 8.0 * mes - 0.05) < 0.01;
                    c[apres].courbes += juste ? 1 : 0;
                }
            }
        }
        // Les frappes 36 a 41 et la courbe d'avant, option par option, dans les trois jeux ; le pire des comptes.
        for (int j = 0; j < 3; ++j)
        {
            ReglagesFx r0;
            r0.jeu = static_cast<JeuFx> (j);
            for (int k = 0; k < 3; ++k)
            {
                const int mesures = 8 << k;
                const auto cx = contexte (*f, mesures);
                const auto avant = composerFx (cx, r0);
                for (int o = 0; o < 4; ++o)
                {
                    auto r1 = r0;
                    (o == 0 ? r1.echo : o == 1 ? r1.coupure : o == 2 ? r1.descente : r1.balayage) = true;
                    const auto res = composerFx (cx, r1);
                    std::vector<NoteRythmee> reste;
                    for (const auto& x : res.ligne.notes)
                        if (x.hauteur <= noteBruitDescendant)
                            reste.push_back (x);
                    inchange = inchange && reste == avant.ligne.notes && (o == 3 || res.rampes == avant.rampes);
                }
                auto tout = r0;
                tout.montee = 8;
                tout.echo = tout.coupure = tout.descente = tout.balayage = true;
                const auto res = composerFx (cx, tout);
                const auto encore = composerFx (cx, tout);
                deterministe = deterministe && encore.ligne.notes == res.ligne.notes && encore.rampes == res.rampes && encore.coupures == res.coupures;
                for (const auto& s : cx.sections)
                {
                    int frappes = 0, rampes = 0;
                    for (const auto& x : res.ligne.notes)
                        frappes += x.debut >= s.debut - 1.0e-9 && x.debut < s.fin - 1.0e-9 ? 1 : 0;
                    for (const auto& x : res.rampes)
                        rampes += x.debut >= s.debut - 1.0e-9 && x.debut < s.fin - 1.0e-9 ? 1 : 0;
                    frappesMax[j][k] = std::max (frappesMax[j][k], frappes);
                    rampesMax[k] = std::max (rampesMax[k], rampes);
                }
            }
        }
    }

    // Les recettes d'ecoute : la coupure sur les lignes.
    int tonsSans = -1, tonsAvec = -1, batterieSans = -1, batterieAvec = -1, coupees = 0;
    std::string erreurRecette;
    {
        const std::string dossier = std::string (argv[2]) + "/ecoute/db-fx/";
        const auto sans = lireRecette (base, lire (dossier + "03-pop-sans-coupure.json"));
        const auto avec = lireRecette (base, lire (dossier + "04-pop-coupure.json"));
        if (! sans || ! avec)
            erreurRecette = "recettes db-fx 03 / 04 illisibles : " + (sans ? avec.erreur : sans.erreur);
        else
        {
            const auto cs = composer (base, *sans.valeur);
            const auto ca = composer (base, *avec.valeur);
            if (! cs || ! ca)
                erreurRecette = "recettes db-fx 03 / 04 : " + (cs ? ca.erreur : cs.erreur);
            else
            {
                coupees = static_cast<int> (ca.coupuresFx.size());
                const auto dans = [&ca] (const LigneRole& l)
                {
                    int n = 0;
                    for (const auto& x : l.notes)
                        for (const auto& cp : ca.coupuresFx)
                            n += x.fin > cp.debut + 1.0e-6 && x.debut < cp.fin - 1.0e-6 ? 1 : 0;
                    return n;
                };
                tonsSans = dans (cs.basse) + dans (cs.arpege);
                tonsAvec = dans (ca.basse) + dans (ca.arpege);
                batterieSans = dans (cs.batterie);
                batterieAvec = dans (ca.batterie);
            }
        }
    }

    const auto pc = [] (int a, int b) { return b > 0 ? std::to_string (static_cast<int> (std::lround (100.0 * a / b))) + " %" : std::string ("-"); };
    std::string md = "# Mesures de l'etape DB : suite des FX (moteur " + std::string (versionMoteur) + ")\n\n";
    md += "Echo, coupure, descente de 808, balayage : quatre options de la voix FX, coupees par defaut. Toutes les formes de la base ("
          + std::to_string (nbFormes) + "), forme en boucle, 4/4, jeu Transitions, montee de 4 mesures. Avant (0.1.50, moteur 0.37.0) : les "
          "options n'existent pas ; c'est aussi ce que joue la 0.1.51 options coupees. Apres : l'option allumee.\n\n";
    md += "| Mesure | Avant (options coupees) | Apres (option allumee) |\n|---|---|---|\n";
    const auto ligne = [&] (const std::string& quoi, const std::string& a, const std::string& b) { md += "| " + quoi + " | " + a + " | " + b + " |\n"; };
    ligne ("Echo : parties de 8 mesures (" + std::to_string (c[1].parties) + ") avec la frappe 42 sur le 3e temps de la derniere mesure",
           pc (c[0].echos, c[0].parties), pc (c[1].echos, c[1].parties));
    ligne ("Coupure : passages vers une partie plus forte (" + std::to_string (c[1].montees) + ") precedes d'une mesure coupee, frappe 43 tenue",
           pc (c[0].coupures, c[0].montees), pc (c[1].coupures, c[1].montees));
    ligne ("Descente : entrees plus fortes (" + std::to_string (c[1].montees) + ") avec la frappe 44 d'une mesure sur le premier temps",
           pc (c[0].descentes, c[0].montees), pc (c[1].descentes, c[1].montees));
    ligne ("Balayage : tranches de 8 mesures hors montee, parties de 16 mesures (" + std::to_string (c[1].tranches) + "), avec la frappe 45 tenue 8 mesures",
           pc (c[0].balayages, c[0].tranches), pc (c[1].balayages, c[1].tranches));
    ligne ("Balayage : courbe au sommet au milieu de la tranche, puis revenue a 0", pc (c[0].courbes, c[0].tranches), pc (c[1].courbes, c[1].tranches));
    ligne ("Balayage : impacts ajoutes", std::to_string (c[0].impactsAjoutes), std::to_string (c[1].impactsAjoutes));
    ligne ("Frappes 42 a 45 en tout", std::to_string (c[0].frappes42a45), std::to_string (c[1].frappes42a45));
    md += "\nLes quatre options ensemble, montee de 8 mesures, par jeu (Discret / Transitions / Plein) :\n\n";
    md += "| Mesure | Parties de 8 mesures | 16 mesures | 32 mesures |\n|---|---|---|---|\n";
    md += "| Frappes par partie (au plus) ; le plugin en garde 512";
    for (int k = 0; k < 3; ++k)
        md += " | " + std::to_string (frappesMax[0][k]) + " / " + std::to_string (frappesMax[1][k]) + " / " + std::to_string (frappesMax[2][k]);
    md += " |\n| Rampes de la courbe par partie (au plus) ; le plugin en garde 16";
    for (int k = 0; k < 3; ++k)
        md += " | " + std::to_string (rampesMax[k]);
    md += " |\n\n";
    md += "- Frappes 36 a 41 et courbe (hors balayage) identiques a l'avant quand une option s'allume, trois jeux, parties de 8, 16 et 32 mesures : "
          + std::string (inchange ? "oui" : "NON") + ".\n";
    md += "- Deterministe (la meme forme recomposee donne les memes frappes, rampes et coupures) : " + std::string (deterministe ? "oui" : "NON") + ".\n\n";
    md += "Recettes d'ecoute `recettes/ecoute/db-fx/` (couplet-refrain deux fois, " + std::to_string (coupees) + " mesures coupees) :\n\n";
    md += "| Dans les mesures coupees | 03 sans coupure | 04 avec coupure |\n|---|---|---|\n";
    md += "| Notes de la basse et de l'arpege qui sonnent | " + std::to_string (tonsSans) + " | " + std::to_string (tonsAvec) + " |\n";
    md += "| Frappes de batterie | " + std::to_string (batterieSans) + " | " + std::to_string (batterieAvec) + " |\n";
    md += "\nLes accords se taisent de meme a l'export MIDI et dans le plugin (tests \"fx DB\" du moteur et `etapeDB` du plugin).\n";
    if (! erreurRecette.empty())
        md += "\n" + erreurRecette + "\n";
    if (std::string (argv[3]) == "-")
        std::fputs (md.c_str(), stdout);
    else
        std::ofstream (argv[3], std::ios::binary) << md;
    if (! verifier)
        return 0;
    int pire = 0, pireRampes = 0;
    for (int j = 0; j < 3; ++j)
        for (int k = 0; k < 3; ++k)
            pire = std::max (pire, frappesMax[j][k]);
    for (int k = 0; k < 3; ++k)
        pireRampes = std::max (pireRampes, rampesMax[k]);
    const auto& a = c[0];
    const auto& b = c[1];
    const bool ok = nbFormes >= 8 && a.echos == 0 && a.coupures == 0 && a.descentes == 0 && a.balayages == 0 && a.frappes42a45 == 0
                    && b.parties > 0 && b.echos == b.parties && b.montees > 0 && b.coupures == b.montees && b.descentes == b.montees
                    && b.tranches > 0 && b.balayages == b.tranches && b.courbes == b.tranches && a.impactsAjoutes == 0 && b.impactsAjoutes == 0
                    && inchange && deterministe && pire <= 256 && pireRampes <= 16
                    && erreurRecette.empty() && coupees == 2 && tonsSans > 0 && tonsAvec == 0 && batterieSans > 0 && batterieAvec == batterieSans;
    if (! ok)
        std::fputs (("compost_moteur_fx_suite_mesures : ECHEC\n" + md).c_str(), stderr);
    return ok ? 0 : 1;
}
