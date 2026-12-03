// Lignes liees aux accords : basse et arpege (paliers/PALIER-3.md, etape M ; savoir/regles/lignes.json).
#include "compost/lignes.h"

#include "compost/accords.h"
#include "compost/hasard.h"
#include "compost/recette.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <map>
#include <optional>

namespace compost
{
namespace
{
constexpr double epsilon = 1.0e-9;

// Ce qu'une ligne doit savoir de l'harmonie, en classes de hauteurs absolues (0 = do).
struct Contexte
{
    const Systeme* systeme = nullptr;
    int tonique = 0;
    std::vector<int> gamme;                    // classes du mode
    std::vector<std::vector<int>> sons;        // [case] classes de l'accord, de la basse vers le haut
    std::vector<int> fondamentale, quinte;     // [case] classe de la fondamentale, de la quinte (ou de son remplacant)
    std::vector<Degre> nomsGamme;              // les notes du mode, pour nommer une hauteur
    std::vector<std::vector<Degre>> nomsSons;  // [case] les notes de l'accord
    std::string erreur;
};

int classe12 (int h) { return ((h % 12) + 12) % 12; }

bool dans (const std::vector<int>& classes, int h)
{
    return std::find (classes.begin(), classes.end(), classe12 (h)) != classes.end();
}

Contexte contexteDe (const Base& base, const Composition& c)
{
    Contexte x;
    const Mode* mode = base.mode (c.recette.mode);
    x.systeme = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (x.systeme == nullptr || x.systeme->periode != 12)
    {
        x.erreur = "les lignes demandent un systeme de douze pas par octave";
        return x;
    }
    const auto ton = x.systeme->lireNote (c.recette.tonique);
    if (! ton)
    {
        x.erreur = "tonique illisible";
        return x;
    }
    x.tonique = x.systeme->classeNote (*ton);
    for (const auto& d : mode->degres)
    {
        x.gamme.push_back (classe12 (x.systeme->classeRelative (d) + x.tonique));
        x.nomsGamme.push_back (x.systeme->note (*ton, d));
    }
    for (const auto& a : c.accords)
    {
        std::vector<int> s;
        for (int k : classesAccord (*x.systeme, a))
            s.push_back (classe12 (k + x.tonique));
        Accord droit = a;
        droit.renversement = 0;
        std::vector<int> d;
        for (int k : classesAccord (*x.systeme, droit))
            d.push_back (classe12 (k + x.tonique));
        if (d.empty())
        {
            x.erreur = "accord illisible";
            return x;
        }
        x.sons.push_back (s);
        x.nomsSons.push_back (notesAccord (*x.systeme, *ton, a));
        x.fondamentale.push_back (d[0]);
        // La quinte : le troisieme son de l'accord en etat fondamental (triade, accord de septieme, sus2, sus4), le
        // second d'un accord de deux sons (quinte a vide).
        x.quinte.push_back (d.size() >= 3 ? d[2] : (d.size() == 2 ? d[1] : d[0]));
    }
    return x;
}

double noiresParCaseDe (const Recette& r) { return static_cast<double> (r.temps) / r.accordsParMesure; }

// La hauteur de classe "cl" la plus proche de "h" dans [bas, haut] ; a egalite, la plus grave. -1 s'il n'y en a pas.
int auPlusPres (int cl, int h, int bas, int haut)
{
    int mieux = -1;
    for (int p = bas; p <= haut; ++p)
        if (classe12 (p) == cl && (mieux < 0 || std::abs (p - h) < std::abs (mieux - h)))
            mieux = p;
    return mieux;
}

// Le nom d'une hauteur pour le rapport : celui qu'elle a dans l'accord de la case "k", sinon dans le mode, sinon le
// nom naturel ou diese (sib2 dans sol mineur, pas la#2).
std::string nomHauteur (const Contexte& x, int h, size_t k = static_cast<size_t> (-1), int voisin = -1,
                        size_t kVoisin = static_cast<size_t> (-1))
{
    if (x.systeme == nullptr)
        return std::to_string (h);
    const auto chercher = [&] (const std::vector<Degre>& noms) -> std::string
    {
        for (const auto& nom : noms)
            if (x.systeme->classeNote (nom) == classe12 (h))
            {
                const int pas = x.systeme->pasNote (nom);
                const int octave = static_cast<int> (std::floor ((h - pas) / 12.0)) - 1;
                return x.systeme->nomNote (nom) + std::to_string (octave);
            }
        return {};
    };
    std::string t = k < x.nomsSons.size() ? chercher (x.nomsSons[k]) : std::string();
    if (t.empty())
        t = chercher (x.nomsGamme);
    // Une note d'approche hors de l'accord et du mode : la lettre voisine de celle de sa cible (mib vers fa, pas re#).
    if (t.empty() && voisin >= 0 && std::abs (voisin - h) <= 2 && voisin != h)
    {
        std::optional<Degre> nomVoisin;
        const auto trouver = [&] (const std::vector<Degre>& noms)
        {
            for (const auto& nom : noms)
                if (! nomVoisin && x.systeme->classeNote (nom) == classe12 (voisin))
                    nomVoisin = nom;
        };
        if (kVoisin < x.nomsSons.size())
            trouver (x.nomsSons[kVoisin]);
        trouver (x.nomsGamme);
        if (nomVoisin)
        {
            const int lettre = (((nomVoisin->nominal + (h < voisin ? -1 : 1)) % 7) + 7) % 7;
            std::vector<Degre> candidats;
            for (int alt = -2; alt <= 2; ++alt)
                if (x.systeme->classeNote (Degre { lettre, alt }) == classe12 (h))
                    candidats.push_back ({ lettre, alt });
            t = chercher (candidats);
        }
    }
    return t.empty() ? ecrireHauteur (*x.systeme, h) : t;
}

struct Choix
{
    int hauteur = -1;
    std::string raison;
};

// La note qui precede la cible "t" (regles basse-approche, basse-approche-corpus). "avant" : la note jouee juste
// avant, pour choisir le cote le plus proche (mouvement conjoint). Rien si aucune candidate ne tient dans le registre.
Choix approcher (const Contexte& x, Approche a, int t, int avant, const Tessiture& reg, const Cle& cle, size_t k, int eviter = -1)
{
    struct Candidat
    {
        int hauteur;
        double poids;
        const char* nom;
    };
    std::vector<Candidat> c;
    const auto ajouter = [&] (int h, double poids, const char* nom)
    {
        if (h >= reg.bas && h <= reg.haut && h != eviter)
            c.push_back ({ h, poids, nom });
    };
    switch (a)
    {
        case Approche::aucune:
            return {};
        case Approche::chromatique:
            ajouter (t + 1, 1.0, "chromatique dessus");
            ajouter (t - 1, 1.0, "chromatique dessous");
            break;
        case Approche::diatonique:
        {
            int dessus = -1, dessous = -1;
            for (int d = 1; d <= 2 && dessus < 0; ++d)
                if (dans (x.gamme, t + d)) dessus = t + d;
            for (int d = 1; d <= 2 && dessous < 0; ++d)
                if (dans (x.gamme, t - d)) dessous = t - d;
            if (dessus >= 0) ajouter (dessus, 1.0, "diatonique dessus");
            if (dessous >= 0) ajouter (dessous, 1.0, "diatonique dessous");
            break;
        }
        case Approche::quinte:
            ajouter (t - 5, 1.0, "par la quinte, dessous");
            ajouter (t + 7, 1.0, "par la quinte, dessus");
            break;
        case Approche::corpus:
            // FiloBass (Riley et Dixon 2023, table 4) : intervalle d'arrivee sur un changement d'accord. Le signe est
            // celui du mouvement : -1 = on descend d'un demi-ton sur la cible, l'approche est donc au-dessus.
            ajouter (t + 1, 26.75, "corpus : demi-ton dessus (-1)");
            ajouter (t - 1, 20.97, "corpus : demi-ton dessous (+1)");
            ajouter (t - 2, 11.90, "corpus : ton dessous (+2)");
            ajouter (t - 5, 9.66, "corpus : quinte dessous (+5)");
            ajouter (t, 7.26, "corpus : note repetee (0)");
            ajouter (t + 7, 4.30, "corpus : quinte dessus (-7)");
            ajouter (t + 2, 4.06, "corpus : ton dessus (-2)");
            break;
    }
    if (c.empty())
        return {};
    const Candidat* pris = &c[0];
    if (a == Approche::corpus)
    {
        double somme = 0.0;
        for (const auto& cand : c)
            somme += cand.poids;
        double u = tirer (cle).unite() * somme;
        for (const auto& cand : c)
        {
            pris = &cand;
            if (u < cand.poids)
                break;
            u -= cand.poids;
        }
    }
    else
    {
        // Le cote le plus proche de la note d'avant ; a egalite (ou sans note d'avant), le tirage.
        if (c.size() == 2)
        {
            const int d0 = std::abs (c[0].hauteur - avant), d1 = std::abs (c[1].hauteur - avant);
            if (avant < 0 || d0 == d1)
                pris = &c[tirer (cle).entier() % 2];
            else
                pris = d1 < d0 ? &c[1] : &c[0];
        }
    }
    return { pris->hauteur, "basse-approche : " + nomHauteur (x, pris->hauteur, k, t, k + 1 < x.nomsSons.size() ? k + 1 : 0) + ", " + pris->nom + " de "
                                  + nomHauteur (x, t, k + 1 < x.nomsSons.size() ? k + 1 : 0) };
}

// Une note du chemin (regle basse-chemin) : sur un temps fort un son de l'accord, sur un temps faible une note de la
// gamme, au plus pres de la droite qui va de la cible a la note d'arrivee, jamais la note d'avant.
Choix chemin (const Contexte& x, size_t k, bool fort, double ideal, int avant, int vers, const Tessiture& reg, int eviter = -1)
{
    int mieux = -1;
    double ecart = 0.0;
    for (int p = reg.bas; p <= reg.haut; ++p)
    {
        if (p == avant || p == eviter || ! dans (fort ? x.sons[k] : x.gamme, p))
            continue;
        const double e = std::abs (p - ideal);
        if (mieux < 0 || e < ecart - epsilon
            || (std::abs (e - ecart) <= epsilon && std::abs (p - vers) < std::abs (mieux - vers)))
        {
            mieux = p;
            ecart = e;
        }
    }
    if (mieux < 0)
        return {};
    return { mieux, "basse-chemin : " + nomHauteur (x, mieux, k) + (fort ? ", son de l'accord (temps fort)" : ", note de la gamme (temps faible)") };
}

void poser (LigneRole& l, double debut, double fin, int h, int force, std::string raison)
{
    if (fin > debut + epsilon && h >= 0 && h <= 127)
    {
        l.notes.push_back ({ debut, fin, 0, h, force });
        l.raisons.push_back (std::move (raison));
    }
}
}

const char* nomJeu (JeuBasse j)
{
    switch (j)
    {
        case JeuBasse::motif: return "motif";
        case JeuBasse::tenue: return "tenue";
        case JeuBasse::pulsee: return "pulsee";
        case JeuBasse::fondamentaleQuinte: return "fondamentale-quinte";
        case JeuBasse::octaves: return "octaves";
        case JeuBasse::marchante: return "marchante";
    }
    return "?";
}

const char* nomApproche (Approche a)
{
    switch (a)
    {
        case Approche::aucune: return "aucune";
        case Approche::diatonique: return "diatonique";
        case Approche::quinte: return "quinte";
        case Approche::chromatique: return "chromatique";
        case Approche::corpus: return "corpus";
    }
    return "?";
}

const char* nomOrdre (OrdreArpege o)
{
    switch (o)
    {
        case OrdreArpege::montant: return "montant";
        case OrdreArpege::descendant: return "descendant";
        case OrdreArpege::montantDescendant: return "montant-descendant";
        case OrdreArpege::montantDescendantRepete: return "montant-descendant-repete";
        case OrdreArpege::convergent: return "convergent";
        case OrdreArpege::divergent: return "divergent";
        case OrdreArpege::pivotGrave: return "pivot-grave";
        case OrdreArpege::pivotAigu: return "pivot-aigu";
        case OrdreArpege::alberti: return "alberti";
        case OrdreArpege::melange: return "melange";
    }
    return "?";
}

const char* nomRedemarrage (Redemarrage r)
{
    switch (r)
    {
        case Redemarrage::accord: return "accord";
        case Redemarrage::mesure: return "mesure";
        case Redemarrage::continu: return "continu";
        case Redemarrage::proche: return "proche";
    }
    return "?";
}

Approche approcheDe (const ReglagesBasse& r)
{
    if (r.approcheDonnee)
        return r.approche;
    return r.jeu == JeuBasse::marchante ? Approche::diatonique : Approche::aucune;
}

std::vector<int> ciblesBasse (const Composition& c, const ReglagesBasse& r)
{
    std::vector<int> cibles;
    if (r.registre.haut - r.registre.bas < 11)
        return cibles;
    const int milieu = (r.registre.bas + r.registre.haut) / 2;
    for (size_t k = 0; k < c.realisation.hauteurs.size(); ++k)
    {
        const auto& h = c.realisation.hauteurs[k];
        if (h.empty())
            return {};
        if (cibles.empty())
        {
            cibles.push_back (auPlusPres (classe12 (h[0]), milieu, r.registre.bas, r.registre.haut));
            continue;
        }
        // Au plus proche de la cible d'avant ; quand deux octaves sont a une quinte au plus (quarte montante ou quinte
        // descendante, triton), celle du cote du milieu du registre : sans cela un cycle de quintes monte jusqu'au
        // plafond (retour vers le milieu de la tessiture, von Hippel et Huron 2000, recherche/passe2-D).
        const int avant = cibles.back();
        int mieux = -1;
        for (int p = r.registre.bas; p <= r.registre.haut; ++p)
            if (classe12 (p) == classe12 (h[0]) && std::abs (p - avant) <= 7
                && (mieux < 0 || std::abs (p - milieu) < std::abs (mieux - milieu)
                    || (std::abs (p - milieu) == std::abs (mieux - milieu) && std::abs (p - avant) < std::abs (mieux - avant))))
                mieux = p;
        cibles.push_back (mieux >= 0 ? mieux : auPlusPres (classe12 (h[0]), avant, r.registre.bas, r.registre.haut));
    }
    return cibles;
}

LigneRole ligneDeBasse (const Base& base, const Composition& c, const ReglagesBasse& r, int debut, int fin)
{
    LigneRole l;
    if (! c)
    {
        l.erreur = c.erreur;
        return l;
    }
    const auto x = contexteDe (base, c);
    if (! x.erreur.empty())
    {
        l.erreur = x.erreur;
        return l;
    }
    const auto cibles = ciblesBasse (c, r);
    const int n = static_cast<int> (c.accords.size());
    if (static_cast<int> (cibles.size()) != n)
    {
        l.erreur = "champ \"roles.basse.registre\" : il faut au moins une octave entiere";
        return l;
    }
    if (fin < 0 || fin > n)
        fin = n;
    debut = std::clamp (debut, 0, fin);
    const Recette& rec = c.recette;
    const double npc = noiresParCaseDe (rec);
    const int temps = std::max (1, static_cast<int> (std::lround (npc)));
    const Approche approche = approcheDe (r);
    const Motif* motif = rec.motif.empty() ? nullptr : base.motif (rec.motif);
    const auto compile = motif != nullptr ? compiler (*motif) : MotifCompile {};
    const bool rythmeDuMotif = r.jeu == JeuBasse::motif && motif != nullptr && ! plaque (compile);

    for (int k = debut; k < fin; ++k)
    {
        const size_t ks = static_cast<size_t> (k);
        const double t0 = k * npc, t1 = t0 + npc;
        const int cible = cibles[ks];
        const bool suite = k + 1 < n || rec.boucle;
        const int prochaine = suite ? cibles[static_cast<size_t> ((k + 1) % n)] : -1;
        const auto sec = static_cast<std::uint32_t> (c.sectionDe[ks]);
        const Cle cle { rec.graine, roleBasse, sec, static_cast<std::uint32_t> (k), 0, Usage::basseApproche };
        const std::string raisonCible = "basse-cible : " + nomHauteur (x, cible, ks) + ", la voix grave de l'accord";

        // Les attaques de la case : (debut, fin, hauteur, force, raison).
        struct Attaque
        {
            double d, f;
            int h, force;
            std::string raison;
        };
        std::vector<Attaque> a;
        const double temps1 = npc / temps;
        switch (r.jeu)
        {
            case JeuBasse::motif:
                if (rythmeDuMotif)
                {
                    for (const auto& nr : rythmer (compile, { { cible } }, npc, false, 1u))
                        a.push_back ({ t0 + nr.debut, t0 + nr.fin, cible, nr.force,
                                       a.empty() ? raisonCible : "basse-jeu : motif " + rec.motif + ", " + nomHauteur (x, cible, ks) });
                    break;
                }
                [[fallthrough]];
            case JeuBasse::tenue:
                a.push_back ({ t0, t1, cible, forceAttaque, raisonCible });
                break;
            case JeuBasse::pulsee:
                for (int b = 0; b < temps; ++b)
                    a.push_back ({ t0 + b * temps1, t0 + (b + 1) * temps1, cible, forceAttaque,
                                   b == 0 ? raisonCible : "basse-jeu : pulsee, " + nomHauteur (x, cible, ks) });
                break;
            case JeuBasse::fondamentaleQuinte:
            {
                // L'autre note : la quinte de l'accord, ou la fondamentale si la cible est deja la quinte ; dessous si
                // elle tient dans le registre (basse alternee : la quinte souvent sous la fondamentale).
                const int autreClasse = classe12 (cible) == x.quinte[ks] ? x.fondamentale[ks] : x.quinte[ks];
                int autre = cible - classe12 (cible - autreClasse);
                if (autre == cible)
                    autre = cible - 12;
                if (autre < r.registre.bas)
                    autre += 12;
                if (autre > r.registre.haut)
                    autre = cible;
                for (int b = 0; b < temps; ++b)
                    a.push_back ({ t0 + b * temps1, t0 + (b + 1) * temps1, b % 2 == 0 ? cible : autre, forceAttaque,
                                   b == 0 ? raisonCible
                                          : (b % 2 == 0 ? "basse-jeu : fondamentale-quinte, " + nomHauteur (x, cible, ks)
                                                        : "basse-jeu : fondamentale-quinte, " + nomHauteur (x, autre, ks)
                                                              + (autreClasse == x.quinte[ks] ? ", quinte de l'accord" : ", fondamentale de l'accord")) });
                break;
            }
            case JeuBasse::octaves:
            {
                const int haute = cible + 12 <= r.registre.haut ? cible + 12 : cible, basse = haute == cible ? cible - 12 : cible;
                const int bas = basse >= r.registre.bas ? basse : cible;
                for (int b = 0; b < 2 * temps; ++b)
                    a.push_back ({ t0 + b * temps1 / 2, t0 + (b + 1) * temps1 / 2, b % 2 == 0 ? bas : haute, forceAttaque,
                                   b == 0 && bas == cible ? raisonCible : "basse-jeu : octaves, " + nomHauteur (x, b % 2 == 0 ? bas : haute, ks) });
                break;
            }
            case JeuBasse::marchante:
            {
                a.push_back ({ t0, t0 + temps1, cible, forceAttaque, raisonCible });
                if (temps == 1)
                    break;
                // Le point d'arrivee du chemin : l'approche au dernier temps, ou la cible suivante.
                Choix ap;
                int avantApproche = -1;
                const bool avecApproche = suite && approche != Approche::aucune;
                const int vers = suite ? prochaine : cible;
                // L'approche se choisit d'apres la note qui la precede ; on la tire d'abord par rapport a la cible,
                // qui reste au plus pres du chemin (les deux sont dans la meme case).
                if (avecApproche)
                {
                    avantApproche = cible;
                    // Deux temps par accord : l'approche suit la cible, elle ne la repete pas.
                    ap = approcher (x, approche, prochaine, avantApproche, r.registre, cle, ks, temps == 2 ? cible : -1);
                }
                const int dernier = ap.hauteur >= 0 ? temps - 1 : temps;  // rang de la note d'arrivee du chemin
                const double arrivee = ap.hauteur >= 0 ? ap.hauteur : vers;
                int avant = cible;
                for (int b = 1; b < dernier; ++b)
                {
                    const double ideal = cible + (arrivee - cible) * b / static_cast<double> (dernier);
                    const bool fort = temps % 2 == 0 && b % 2 == 0;
                    // La derniere note du chemin ne repete pas ce qui la suit : l'approche, ou la cible suivante.
                    auto ch = chemin (x, ks, fort, ideal, avant, static_cast<int> (arrivee), r.registre,
                                      b == dernier - 1 ? (ap.hauteur >= 0 ? ap.hauteur : (suite ? prochaine : -1)) : -1);
                    if (ch.hauteur < 0)
                        ch = { avant, "basse-chemin : " + nomHauteur (x, avant, ks) + ", aucune autre note dans le registre" };
                    a.push_back ({ t0 + b * temps1, t0 + (b + 1) * temps1, ch.hauteur, forceAttaque, ch.raison });
                    avant = ch.hauteur;
                }
                if (ap.hauteur >= 0)
                    a.push_back ({ t0 + (temps - 1) * temps1, t1, ap.hauteur, forceAttaque, ap.raison });
                break;
            }
        }
        // Avec les autres jeux, une approche demandee remplace la derniere attaque de la case (s'il y en a deux).
        if (r.jeu != JeuBasse::marchante && approche != Approche::aucune && suite && a.size() >= 2)
        {
            const auto ap = approcher (x, approche, prochaine, a[a.size() - 2].h, r.registre, cle, ks, a[a.size() - 2].h);
            if (ap.hauteur >= 0)
            {
                a.back().h = ap.hauteur;
                a.back().raison = ap.raison;
            }
        }
        for (auto& at : a)
            poser (l, at.d, std::min (at.f, t1), at.h, at.force, std::move (at.raison));
    }

    // Une hauteur sonne une fois a la fois : une note rejouee coupe la precedente.
    for (size_t i = 1; i < l.notes.size(); ++i)
        for (size_t j = i; j-- > 0;)
            if (l.notes[j].hauteur == l.notes[i].hauteur)
            {
                if (l.notes[j].fin > l.notes[i].debut + epsilon)
                    l.notes[j].fin = l.notes[i].debut;
                break;
            }

    // La ligne posee, re-critiquee contre les voix d'accord : la basse prend la place de la voix grave (meme classe,
    // autre octave). Seuls les verdicts qui touchent la basse sont gardes : le reste est deja dans la realisation.
    if (debut == 0 && fin == n)
    {
        DemandeVoix d;
        d.mode = rec.mode;
        d.tonique = rec.tonique;
        d.accords = c.accords;
        d.voix = c.realisation.voix;
        d.tessitures.assign (static_cast<size_t> (d.voix), Tessiture { 0, 127 });
        if (! d.tessitures.empty())
            d.tessitures[0] = r.registre;
        d.ecriture = rec.ecriture;
        d.boucle = rec.boucle;
        auto h = c.realisation.hauteurs;
        for (size_t k = 0; k < h.size(); ++k)
            h[k][0] = cibles[k];
        const auto cr = critiquer (base, d, h);
        for (const auto& v : cr.verdicts)
            if ((v.voix == 0 || v.autre == 0) && v.gravite != Gravite::licence)
                l.verdicts.push_back (v);
    }
    return l;
}

std::vector<int> ordreArpege (OrdreArpege o, int n, std::uint64_t graine, std::uint32_t section, std::uint32_t case_, std::uint32_t tour)
{
    std::vector<int> s;
    if (n <= 0)
        return s;
    if (n == 1)
        return { 0 };
    switch (o)
    {
        case OrdreArpege::montant:
            for (int i = 0; i < n; ++i) s.push_back (i);
            break;
        case OrdreArpege::descendant:
            for (int i = n - 1; i >= 0; --i) s.push_back (i);
            break;
        case OrdreArpege::montantDescendant:
            for (int i = 0; i < n; ++i) s.push_back (i);
            for (int i = n - 2; i >= 1; --i) s.push_back (i);
            break;
        case OrdreArpege::montantDescendantRepete:
            for (int i = 0; i < n; ++i) s.push_back (i);
            for (int i = n - 1; i >= 0; --i) s.push_back (i);
            break;
        case OrdreArpege::convergent:
            for (int i = 0; static_cast<int> (s.size()) < n; ++i)
            {
                s.push_back (n - 1 - i);
                if (static_cast<int> (s.size()) < n)
                    s.push_back (i);
            }
            break;
        case OrdreArpege::divergent:
        {
            const int m = n / 2;
            s.push_back (m);
            for (int d = 1; static_cast<int> (s.size()) < n; ++d)
            {
                if (m - d >= 0) s.push_back (m - d);
                if (m + d < n && static_cast<int> (s.size()) < n) s.push_back (m + d);
            }
            break;
        }
        case OrdreArpege::pivotGrave:
            for (int i = 1; i < n; ++i) { s.push_back (0); s.push_back (i); }
            break;
        case OrdreArpege::pivotAigu:
            for (int i = 0; i < n - 1; ++i) { s.push_back (n - 1); s.push_back (i); }
            break;
        case OrdreArpege::alberti:
            s = { 0, n - 1, (n - 1) / 2, n - 1 };
            break;
        case OrdreArpege::melange:
        {
            for (int i = 0; i < n; ++i) s.push_back (i);
            // Fisher et Yates, un tirage par echange (cle : graine, role arpege, section, case, tour).
            for (int i = n - 1; i > 0; --i)
            {
                const Cle cle { graine, roleArpege, section, case_, tour * 64u + static_cast<std::uint32_t> (i), Usage::arpegeMelange };
                const int j = static_cast<int> (tirer (cle).entier() % static_cast<std::uint64_t> (i + 1));
                std::swap (s[static_cast<size_t> (i)], s[static_cast<size_t> (j)]);
            }
            break;
        }
    }
    return s;
}

LigneRole arpeger (const Base& base, const Composition& c, const ReglagesArpege& r, bool bassePosee)
{
    LigneRole l;
    if (! c)
    {
        l.erreur = c.erreur;
        return l;
    }
    const auto x = contexteDe (base, c);
    if (! x.erreur.empty())
    {
        l.erreur = x.erreur;
        return l;
    }
    if (! (r.pas > epsilon) || r.octaves < 1 || ! (r.gate > epsilon))
    {
        l.erreur = "champ \"roles.arpege\" : reglages hors bornes";
        return l;
    }
    const Recette& rec = c.recette;
    const double npc = noiresParCaseDe (rec);
    const double mesure = static_cast<double> (rec.temps);
    const bool sansBasse = r.voix == 1 || (r.voix < 0 && bassePosee);
    const int n = static_cast<int> (c.accords.size());
    std::map<int, size_t> sonne; // hauteur -> rang de sa derniere note
    int derniere = -1;
    for (int k = 0; k < n; ++k)
    {
        const size_t ks = static_cast<size_t> (k);
        std::vector<int> notes;
        const auto& h = c.realisation.hauteurs[ks];
        for (size_t v = sansBasse ? 1 : 0; v < h.size(); ++v)
            notes.push_back (h[v]);
        std::sort (notes.begin(), notes.end());
        notes.erase (std::unique (notes.begin(), notes.end()), notes.end());
        const int m = static_cast<int> (notes.size());
        if (m == 0)
            continue;
        const double t0 = k * npc, t1 = t0 + npc;
        const auto sec = static_cast<std::uint32_t> (c.sectionDe[ks]);
        const int sens = r.ordre == OrdreArpege::descendant ? -1 : 1;
        const int longueur = static_cast<int> (ordreArpege (r.ordre, m).size());
        // La hauteur jouee a la position p du motif (tour = p / longueur ; octave = tour modulo "octaves").
        const auto hauteurA = [&] (long long p, int& indice, int& tour)
        {
            tour = static_cast<int> (p / longueur);
            const auto s = ordreArpege (r.ordre, m, rec.graine, sec, static_cast<std::uint32_t> (k), static_cast<std::uint32_t> (tour));
            indice = s[static_cast<size_t> (p % longueur)];
            return notes[static_cast<size_t> (indice)] + sens * 12 * (tour % r.octaves);
        };
        // Les pas de la case : grille de la case (accord, proche) ou de la piece (mesure, continu).
        const bool grilleCase = r.redemarrage == Redemarrage::accord || r.redemarrage == Redemarrage::proche;
        long long premier = grilleCase ? 0 : static_cast<long long> (std::ceil (t0 / r.pas - epsilon));
        long long decalage = 0;
        if (r.redemarrage == Redemarrage::proche && derniere >= 0)
        {
            // Depart sur la note la plus proche de la derniere jouee (regle arpege-enchainement, SUPPOSE).
            int mieux = std::numeric_limits<int>::max();
            for (long long p = 0; p < static_cast<long long> (longueur) * r.octaves; ++p)
            {
                int i = 0, t = 0;
                const int e = std::abs (hauteurA (p, i, t) - derniere);
                if (e < mieux)
                {
                    mieux = e;
                    decalage = p;
                }
            }
        }
        for (long long j = premier;; ++j)
        {
            const double d = grilleCase ? t0 + static_cast<double> (j) * r.pas : static_cast<double> (j) * r.pas;
            if (d >= t1 - epsilon)
                break;
            long long position = j + decalage;
            if (r.redemarrage == Redemarrage::mesure)
                position = j - static_cast<long long> (std::ceil (std::floor (d / mesure + epsilon) * mesure / r.pas - epsilon));
            int indice = 0, tour = 0;
            const int hauteur = hauteurA (position, indice, tour);
            if (hauteur < 0 || hauteur > 127)
                continue;
            const double f = std::min (d + r.pas * r.gate, t1);
            if (const auto it = sonne.find (hauteur); it != sonne.end() && l.notes[it->second].fin > d + epsilon)
                l.notes[it->second].fin = d;
            sonne[hauteur] = l.notes.size();
            poser (l, d, f, hauteur, forceAttaque,
                   "arpege-ordre : " + std::string (nomOrdre (r.ordre)) + ", indice " + std::to_string (indice) + ", tour "
                       + std::to_string (tour) + ", " + nomHauteur (x, hauteur, ks));
            derniere = hauteur;
        }
    }
    return l;
}
}
