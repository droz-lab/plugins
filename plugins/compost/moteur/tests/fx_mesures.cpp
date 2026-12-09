// Mesures des FX / Transitions (chaine 8, etape CF ; regle 17 de paliers/CHAINE-6.md : un test de MESURE). Chaque forme
// de la base (savoir/formes/formes.json), chaque partie de 8 mesures de 4/4, est composee avec les trois jeux (montee de 4
// mesures). AVANT (moteur 0.36.0, Compost 0.1.49) : pas de voix FX, aucun passage n'est marque. APRES : la voix FX.
// Mesures, passage par passage (d'une partie a la suivante, la forme en boucle) :
// - passages de chaque sorte (montee, retombee, egal ; regle fx-passage) ;
// - montees marquees : un coup inverse qui finit pile sur le premier temps de la partie suivante ;
// - entrees fortes marquees : un impact sur ce premier temps ;
// - retombees marquees : un bruit descendant sur le premier temps de la partie plus faible ;
// - courbe : part des montees ou le CC monte sans jamais redescendre, et part des impacts ou il est revenu a 0 ;
// - frappes par partie (au plus) et frappes ensemble (au plus) ; le plugin en garde 256 par partie (notesFxMax) ;
// - deterministe : la meme forme recomposee donne les memes frappes.
// Usage : compost_moteur_fx_mesures <savoir> <sortie.md ou -> [--verifier]. Avec --verifier (echec = code 1) : au moins 8
// formes ; en Transitions et Plein, montees, impacts et retombees marques a 100 %, courbe juste a 100 % ; en Discret,
// montees et impacts a 100 %, aucune retombee marquee ; au plus 256 frappes par partie ; deterministe.
#include "compost/formes.h"
#include "compost/fx.h"
#include "compost/savoir.h"
#include "compost/version.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace
{
using namespace compost;

struct Compte
{
    int formes = 0, montees = 0, retombees = 0, egaux = 0;
    int monteesMarquees = 0, impacts = 0, retombeesMarquees = 0;
    int courbeMonte = 0, courbeZero = 0;
    int frappesMax = 0, ensembleMax = 0;
    bool deterministe = true;
};

bool frappeA (const LigneRole& l, int hauteur, double debut, double fin = -1.0)
{
    for (const auto& n : l.notes)
        if (n.hauteur == hauteur && std::abs (n.debut - debut) < 1.0e-6 && (fin < 0.0 || std::abs (n.fin - fin) < 1.0e-6))
            return true;
    return false;
}

bool finitA (const LigneRole& l, int hauteur, double fin)
{
    for (const auto& n : l.notes)
        if (n.hauteur == hauteur && std::abs (n.fin - fin) < 1.0e-6)
            return true;
    return false;
}
} // namespace

int main (int argc, char** argv)
{
    if (argc < 3)
    {
        std::fprintf (stderr, "usage : compost_moteur_fx_mesures <savoir> <sortie.md ou -> [--verifier]\n");
        return 2;
    }
    const bool verifier = argc > 3 && std::string (argv[3]) == "--verifier";
    const Base base = chargerBase (argv[1]);
    const auto formes = formesClassees (base);
    const char* noms[] { "Discret", "Transitions", "Plein" };
    Compte c[3];
    for (int j = 0; j < 3; ++j)
    {
        ReglagesFx r;
        r.jeu = static_cast<JeuFx> (j);
        r.montee = 4;
        for (const auto* f : formes)
        {
            if (f == nullptr || f->parties.empty())
                continue;
            ++c[j].formes;
            ContexteFx cx;
            double t = 0.0;
            for (const auto& p : f->parties)
            {
                cx.sections.push_back ({ t, t + 32.0, p, -1.0 });
                t += 32.0;
            }
            cx.precedente = f->parties.back();
            cx.suivante = f->parties.front();
            const auto res = composerFx (cx, r);
            c[j].deterministe = c[j].deterministe && composerFx (cx, r).ligne.notes == res.ligne.notes;
            const int n = static_cast<int> (cx.sections.size());
            const auto* rp = res.rampes.data();
            const int nb = static_cast<int> (res.rampes.size());
            for (int s = 0; s < n; ++s)
            {
                const auto& a = cx.sections[static_cast<size_t> (s)];
                const auto& b = cx.sections[static_cast<size_t> ((s + 1) % n)];
                const double bord = a.fin; // la forme en boucle : la derniere partie mene a la premiere (date t, ou 0)
                const auto p = passageFx (energieFx (a.partie, -1.0), energieFx (b.partie, -1.0));
                const double entree = s + 1 < n ? b.debut : 0.0;
                if (p == PassageFx::montee)
                {
                    ++c[j].montees;
                    c[j].monteesMarquees += finitA (res.ligne, noteInverse, bord) ? 1 : 0;
                    c[j].impacts += frappeA (res.ligne, noteImpact, entree) ? 1 : 0;
                    if (j > 0)
                    {
                        bool monte = true;
                        int avant = -1;
                        for (double x = a.debut; x < bord - 1.0e-9; x += pasMessages)
                        {
                            const int v = static_cast<int> (std::lround (127.0 * niveauFx (rp, nb, x)));
                            if (x >= bord - 4.0 * 4.0 - 1.0e-9 && v < avant)
                                monte = false;
                            if (x >= bord - 4.0 * 4.0 - 1.0e-9)
                                avant = v;
                        }
                        c[j].courbeMonte += monte && avant >= 120 ? 1 : 0;
                        c[j].courbeZero += niveauFx (rp, nb, entree) < 1.0e-9 ? 1 : 0;
                    }
                }
                else if (p == PassageFx::retombee)
                {
                    ++c[j].retombees;
                    c[j].retombeesMarquees += frappeA (res.ligne, noteBruitDescendant, entree) ? 1 : 0;
                }
                else
                    ++c[j].egaux;
                int frappes = 0;
                for (const auto& x : res.ligne.notes)
                    frappes += x.debut >= a.debut - 1.0e-9 && x.debut < a.fin - 1.0e-9 ? 1 : 0;
                c[j].frappesMax = std::max (c[j].frappesMax, frappes);
            }
            for (const auto& x : res.ligne.notes)
            {
                int ensemble = 0;
                for (const auto& y : res.ligne.notes)
                    ensemble += y.debut <= x.debut + 1.0e-9 && x.debut < y.fin - 1.0e-9 ? 1 : 0;
                c[j].ensembleMax = std::max (c[j].ensembleMax, ensemble);
            }
        }
    }
    const auto pc = [] (int a, int b) { return b > 0 ? std::to_string (static_cast<int> (std::lround (100.0 * a / b))) + " %" : std::string ("-"); };
    std::string md = "# Mesures de l'etape CF : FX / Transitions (moteur " + std::string (versionMoteur) + ")\n\n";
    md += "Toutes les formes de la base (" + std::to_string (c[0].formes) + "), parties de 8 mesures de 4/4, forme en boucle, montee de 4 mesures. "
          "Avant (0.1.49) : pas de voix FX.\n\n";
    md += "| Mesure | Avant | Discret | Transitions | Plein |\n|---|---|---|---|---|\n";
    md += "| Passages : montees / retombees / egaux | " + std::to_string (c[1].montees) + " / " + std::to_string (c[1].retombees) + " / "
          + std::to_string (c[1].egaux) + " | idem | idem | idem |\n";
    const auto ligne = [&] (const std::string& quoi, auto f, const std::string& avant = "0 %") {
        md += "| " + quoi + " | " + avant;
        for (int j = 0; j < 3; ++j)
            md += " | " + f (c[j]);
        md += " |\n";
    };
    ligne ("Montees marquees (coup inverse qui finit sur le temps fort suivant)", [&] (const Compte& x) { return pc (x.monteesMarquees, x.montees); });
    ligne ("Entrees plus fortes marquees (impact sur le premier temps)", [&] (const Compte& x) { return pc (x.impacts, x.montees); });
    ligne ("Retombees marquees (bruit descendant sur le premier temps)", [&] (const Compte& x) { return pc (x.retombeesMarquees, x.retombees); });
    ligne ("Courbe qui monte jusqu'au sommet pendant la montee", [&] (const Compte& x) { return x.courbeMonte == 0 && &x == &c[0] ? std::string ("-") : pc (x.courbeMonte, x.montees); });
    ligne ("Courbe revenue a 0 sur l'impact", [&] (const Compte& x) { return &x == &c[0] ? std::string ("-") : pc (x.courbeZero, x.montees); });
    ligne ("Frappes par partie (au plus)", [&] (const Compte& x) { return std::to_string (x.frappesMax); }, "0");
    ligne ("Frappes ensemble (au plus)", [&] (const Compte& x) { return std::to_string (x.ensembleMax); }, "0");
    ligne ("Deterministe", [&] (const Compte& x) { return std::string (x.deterministe ? "oui" : "NON"); }, "-");
    md += "\nEn Discret, la courbe n'est pas posee (aucune rampe) : "-".\n";
    if (std::string (argv[2]) == "-")
        std::fputs (md.c_str(), stdout);
    else
        std::ofstream (argv[2], std::ios::binary) << md;
    if (! verifier)
        return 0;
    bool ok = c[0].formes >= 8;
    for (int j = 0; j < 3; ++j)
    {
        const auto& x = c[j];
        ok = ok && x.montees > 0 && x.monteesMarquees == x.montees && x.impacts == x.montees && x.deterministe && x.frappesMax <= 256;
        if (j == 0)
            ok = ok && x.retombeesMarquees == 0;
        else
            ok = ok && x.retombeesMarquees == x.retombees && x.courbeMonte == x.montees && x.courbeZero == x.montees;
    }
    if (! ok)
        std::fputs (("compost_moteur_fx_mesures : ECHEC\n" + md).c_str(), stderr);
    return ok ? 0 : 1;
}
