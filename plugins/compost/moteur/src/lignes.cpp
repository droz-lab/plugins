// Lignes liees aux accords : basse et arpege (paliers/PALIER-3.md, etape M), melodie (etape O) ;
// savoir/regles/lignes.json.
#include "compost/lignes.h"

#include "compost/accords.h"
#include "compost/calcul.h"
#include "compost/hasard.h"
#include "compost/recette.h"
#include "compost/voix.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>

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
    std::vector<int> tierce, septieme;         // [case] classe de la tierce (ou de son remplacant : sus2, sus4) ; de la
                                               // septieme de l'accord, -1 s'il n'en a pas (etape YB)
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
        x.tierce.push_back (d.size() >= 3 ? d[1] : x.quinte.back());
        x.septieme.push_back (d.size() >= 4 ? d[3] : -1);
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

// Etape YB : les jeux dessines. Un dessin d'une mesure de 4 temps (dates et durees en temps), repete sur la case et coupe
// a sa fin. Chaque attaque dit quelle note jouer, relative a l'accord de la case (regle basse-jeu-dessins).
enum class NoteDessin
{
    cible,      // la cible de la case
    quinte,     // la quinte de l'accord au-dessus de la cible (la fondamentale si la cible est deja la quinte)
    quinteBas,  // la meme, a l'octave en dessous si elle tient dans le registre
    tierce,     // la tierce de l'accord au-dessus de la cible
    octave,     // la cible a l'octave au-dessus, sinon au-dessous (registre), sinon la cible
    suivante,   // la cible de la case suivante (anticipation ; la cible s'il n'y a pas de suite)
    boogie      // shuffle : le rang dans 1 3 5 6 7 6 5 3, compte par le champ "rang"
};

struct AttaqueDessin
{
    double debut, duree; // en temps
    NoteDessin note;
    int force;
    int rang = 0;        // shuffle : rang dans la figure
};

const std::vector<AttaqueDessin>& dessinDe (JeuBasse j)
{
    using N = NoteDessin;
    static const std::vector<AttaqueDessin> vide;
    static const std::vector<AttaqueDessin> croches = [] {
        std::vector<AttaqueDessin> v;
        for (int b = 0; b < 8; ++b)
            v.push_back ({ b * 0.5, 0.5, N::cible, forceAttaque });
        return v;
    }();
    static const std::vector<AttaqueDessin> contretemps = [] {
        std::vector<AttaqueDessin> v;
        for (int b = 0; b < 4; ++b)
            v.push_back ({ b + 0.5, 0.5, N::cible, forceAttaque });
        return v;
    }();
    static const std::vector<AttaqueDessin> q158 { { 0, 1, N::cible, forceAttaque }, { 1, 1, N::quinte, forceAttaque },
                                                   { 2, 1, N::octave, forceAttaque }, { 3, 1, N::quinte, forceAttaque } };
    static const std::vector<AttaqueDessin> a135 { { 0, 1, N::cible, forceAttaque }, { 1, 1, N::tierce, forceAttaque },
                                                   { 2, 1, N::quinte, forceAttaque }, { 3, 1, N::tierce, forceAttaque } };
    static const std::vector<AttaqueDessin> poussee { { 0, 2, N::cible, forceAttaque }, { 2, 1.5, N::cible, forceAttaque },
                                                      { 3.5, 0.5, N::cible, forceAttaque } };
    static const std::vector<AttaqueDessin> reggae { { 0.5, 0.75, N::cible, forceAttaque }, { 1.5, 0.5, N::cible, forceAttaque },
                                                     { 2.5, 0.75, N::quinteBas, forceAttaque }, { 3.5, 0.5, N::cible, forceAttaque } };
    static const std::vector<AttaqueDessin> tumbao { { 1.5, 1.5, N::quinteBas, forceAttaque }, { 3, 1, N::suivante, forceAccent } };
    static const std::vector<AttaqueDessin> funk { { 0, 0.75, N::cible, forceAccent }, { 1.5, 0.25, N::octave, forceFantome },
                                                   { 2, 0.5, N::cible, forceAttaque }, { 2.75, 0.25, N::octave, forceFantome },
                                                   { 3.5, 0.5, N::cible, forceAttaque } };
    static const std::vector<AttaqueDessin> shuffle = [] {
        std::vector<AttaqueDessin> v;
        for (int b = 0; b < 8; ++b)
            v.push_back ({ (b / 2) + (b % 2 == 0 ? 0.0 : 2.0 / 3.0), b % 2 == 0 ? 2.0 / 3.0 : 1.0 / 3.0, N::boogie,
                           b % 2 == 0 ? forceAttaque : forceAttaque - 15, b });
        return v;
    }();
    // Etape AG (question 7 de Fx). Sources lues le 2026-12-05 : LANDR "10 bassline styles" (trance : doubles croches
    // roulantes et sidechain ; dotted eighths ; the slap) ; Attack Magazine "Warehouse rolling techno bass" (la premiere
    // double croche de chaque temps laissee au kick) ; Bonedo "Psytrance produzieren #1" (trois doubles croches apres le
    // kick, la premiere plus douce) ; Wikipedia "Heavy metal gallop" (une croche et deux doubles croches) ; Talkingbass
    // "Bossa nova bass lines" (fondamentale au 1, quinte au 3, noire pointee et croche) ; Wikipedia "Dub music" ; Splice
    // "How to write a bassline for different genres" (DnB simple et tenue ; trap : le 808 avec le kick) ; Soundfly
    // "Afrobeat songs are long and repetitive" (la basse sur les temps, la syncope autour, le riff qui ne bouge pas).
    // Dates exactes deduites quand la source ne donne pas de grille : SUPPOSE (regle basse-jeu-dessins).
    static const std::vector<AttaqueDessin> roulante = [] {
        std::vector<AttaqueDessin> v;
        for (int b = 0; b < 16; ++b)
            v.push_back ({ b * 0.25, 0.25, N::cible, b % 4 == 0 ? 55 : forceAttaque });
        return v;
    }();
    static const std::vector<AttaqueDessin> psytrance = [] {
        std::vector<AttaqueDessin> v;
        for (int b = 0; b < 16; ++b)
            if (b % 4 != 0)
                v.push_back ({ b * 0.25, 0.25, N::cible, b % 4 == 1 ? 65 : forceAttaque });
        return v;
    }();
    static const std::vector<AttaqueDessin> deuxDoubles = [] {
        std::vector<AttaqueDessin> v;
        for (int b = 0; b < 4; ++b)
        {
            v.push_back ({ b + 0.5, 0.25, N::cible, forceAttaque });
            v.push_back ({ b + 0.75, 0.25, N::cible, forceAttaque });
        }
        return v;
    }();
    static const std::vector<AttaqueDessin> pointee { { 0, 0.75, N::cible, forceAccent }, { 0.75, 0.75, N::cible, forceAttaque },
                                                      { 1.5, 0.75, N::octave, forceAttaque }, { 2.25, 0.75, N::cible, forceAttaque },
                                                      { 3, 1, N::quinte, forceAttaque } };
    static const std::vector<AttaqueDessin> galop = [] {
        std::vector<AttaqueDessin> v;
        for (int b = 0; b < 4; ++b)
        {
            v.push_back ({ b + 0.0, 0.5, N::cible, b == 0 ? forceAccent : forceAttaque });
            v.push_back ({ b + 0.5, 0.25, N::cible, forceAttaque });
            v.push_back ({ b + 0.75, 0.25, N::cible, forceAttaque });
        }
        return v;
    }();
    static const std::vector<AttaqueDessin> slap { { 0, 0.25, N::cible, forceAccent }, { 0.5, 0.25, N::octave, forceAccent },
                                                   { 0.75, 0.25, N::cible, forceFantome }, { 1.5, 0.25, N::octave, forceAccent },
                                                   { 2, 0.25, N::cible, forceAccent }, { 2.25, 0.25, N::cible, forceFantome },
                                                   { 2.5, 0.25, N::octave, forceAccent }, { 3.25, 0.25, N::cible, forceAttaque },
                                                   { 3.5, 0.25, N::octave, forceAccent } };
    static const std::vector<AttaqueDessin> dub { { 0, 1.75, N::cible, forceAccent }, { 2, 1.5, N::quinteBas, forceAttaque },
                                                  { 3.5, 0.5, N::cible, forceAttaque } };
    static const std::vector<AttaqueDessin> dnb { { 0, 2.5, N::cible, forceAccent }, { 2.5, 1.5, N::cible, forceAttaque } };
    static const std::vector<AttaqueDessin> hipHop { { 0, 1.5, N::cible, forceAccent }, { 1.75, 0.75, N::cible, forceAttaque },
                                                     { 2.5, 1.5, N::cible, forceAttaque } };
    static const std::vector<AttaqueDessin> bossa { { 0, 1.5, N::cible, forceAttaque }, { 1.5, 0.5, N::quinteBas, forceAttaque },
                                                    { 2, 1.5, N::quinteBas, forceAttaque }, { 3.5, 0.5, N::cible, forceAttaque } };
    static const std::vector<AttaqueDessin> afrobeat { { 0, 0.5, N::cible, forceAccent }, { 0.75, 0.5, N::cible, forceAttaque },
                                                       { 1.5, 0.5, N::quinte, forceAttaque }, { 2.5, 0.5, N::octave, forceAttaque },
                                                       { 3, 0.5, N::quinte, forceAttaque }, { 3.5, 0.5, N::cible, forceFantome } };
    switch (j)
    {
        case JeuBasse::roulante: return roulante;
        case JeuBasse::psytrance: return psytrance;
        case JeuBasse::pointee: return pointee;
        case JeuBasse::galop: return galop;
        case JeuBasse::slap: return slap;
        case JeuBasse::dub: return dub;
        case JeuBasse::drumAndBass: return dnb;
        case JeuBasse::hipHop: return hipHop;
        case JeuBasse::bossa: return bossa;
        case JeuBasse::afrobeat: return afrobeat;
        case JeuBasse::deuxDoubles: return deuxDoubles;
        case JeuBasse::croches: return croches;
        case JeuBasse::contretemps: return contretemps;
        case JeuBasse::fondamentaleQuinteOctave: return q158;
        case JeuBasse::arpege135: return a135;
        case JeuBasse::poussee: return poussee;
        case JeuBasse::reggae: return reggae;
        case JeuBasse::tumbao: return tumbao;
        case JeuBasse::funk: return funk;
        case JeuBasse::shuffle: return shuffle;
        default: return vide;
    }
}

// La classe "cl" au-dessus de h (h compris), ramenee d'une octave si elle sort du registre.
int auDessusDans (int cl, int h, const Tessiture& reg)
{
    int p = h + classe12 (cl - h);
    if (p > reg.haut && p - 12 >= reg.bas)
        p -= 12;
    return p;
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
        case JeuBasse::croches: return "croches";
        case JeuBasse::contretemps: return "contretemps";
        case JeuBasse::pedale: return "pedale";
        case JeuBasse::fondamentaleQuinteOctave: return "fondamentale-quinte-octave";
        case JeuBasse::arpege135: return "arpege-1-3-5";
        case JeuBasse::poussee: return "poussee";
        case JeuBasse::reggae: return "reggae";
        case JeuBasse::tumbao: return "tumbao";
        case JeuBasse::funk: return "funk";
        case JeuBasse::shuffle: return "shuffle";
        case JeuBasse::roulante: return "roulante";
        case JeuBasse::psytrance: return "psytrance";
        case JeuBasse::pointee: return "pointee";
        case JeuBasse::galop: return "galop";
        case JeuBasse::slap: return "slap";
        case JeuBasse::dub: return "dub";
        case JeuBasse::drumAndBass: return "drum-and-bass";
        case JeuBasse::hipHop: return "hip-hop";
        case JeuBasse::bossa: return "bossa";
        case JeuBasse::afrobeat: return "afrobeat";
        case JeuBasse::deuxDoubles: return "deux-doubles";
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

const char* nomDensite (DensiteMelodie d)
{
    switch (d)
    {
        case DensiteMelodie::blanches: return "blanches";
        case DensiteMelodie::noires: return "noires";
        case DensiteMelodie::croches: return "croches";
        case DensiteMelodie::rondes: return "rondes";
    }
    return "?";
}

const char* nomForme (FormePhrase f)
{
    switch (f)
    {
        case FormePhrase::egale: return "egale";
        case FormePhrase::ab: return "ab";
        case FormePhrase::aaba: return "aaba";
        case FormePhrase::abac: return "abac";
        case FormePhrase::periode: return "periode";
        case FormePhrase::sentence: return "sentence";
        case FormePhrase::melangee: return "melangee";
    }
    return "?";
}

const char* lettresDeForme (FormePhrase f) noexcept
{
    switch (f)
    {
        case FormePhrase::egale: case FormePhrase::melangee: return "a";
        case FormePhrase::ab: return "ab";
        case FormePhrase::aaba: return "aaba";
        case FormePhrase::abac: return "abac";
        case FormePhrase::periode: return "abab";
        case FormePhrase::sentence: return "aass";
    }
    return "a";
}

int partDeMesure (FormePhrase f, int j, int longueur) noexcept
{
    // Les lettres se repartissent sur les mesures avant la derniere (elle garde sa fin longue) ; une phrase d'une mesure
    // n'a que a.
    const int nb = static_cast<int> (std::strlen (lettresDeForme (f)));
    const int utiles = std::max (1, longueur - 1);
    return std::clamp (std::min (nb - 1, std::min (std::max (0, j), utiles - 1) * nb / utiles), 0, nb - 1);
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
    const int milieu = r.centre >= 0 ? r.centre : (r.registre.bas + r.registre.haut) / 2;
    for (size_t k = 0; k < c.realisation.hauteurs.size(); ++k)
    {
        const auto& h = c.realisation.hauteurs[k];
        if (h.empty())
            return {};
        // Basse libre (voix elastiques) : la basse de l'accord, que la realisation ne porte plus forcement en bas.
        const int cl = c.basseLibre && k < c.basseDe.size() ? c.basseDe[k] : classe12 (h[0]);
        if (cibles.empty())
        {
            cibles.push_back (auPlusPres (cl, milieu, r.registre.bas, r.registre.haut));
            continue;
        }
        // Au plus proche de la cible d'avant ; quand deux octaves sont a une quinte au plus (quarte montante ou quinte
        // descendante, triton), celle du cote du milieu du registre : sans cela un cycle de quintes monte jusqu'au
        // plafond (retour vers le milieu de la tessiture, von Hippel et Huron 2000, recherche/passe2-D).
        const int avant = cibles.back();
        // Centre choisi : une fondamentale deja jouee revient a la meme hauteur, la tonique ne change pas d'octave en route.
        if (r.centre >= 0)
            if (const auto deja = std::find_if (cibles.begin(), cibles.end(), [cl] (int p) { return classe12 (p) == cl; }); deja != cibles.end())
            {
                const int h = *deja; // copie : l'ajout peut deplacer la liste
                cibles.push_back (h);
                continue;
            }
        int mieux = -1;
        for (int p = r.registre.bas; p <= r.registre.haut; ++p)
            if (classe12 (p) == cl && std::abs (p - avant) <= 7
                && (mieux < 0 || std::abs (p - milieu) < std::abs (mieux - milieu)
                    || (std::abs (p - milieu) == std::abs (mieux - milieu) && std::abs (p - avant) < std::abs (mieux - avant))))
                mieux = p;
        cibles.push_back (mieux >= 0 ? mieux : auPlusPres (cl, avant, r.registre.bas, r.registre.haut));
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
    if (! r.ecrite.empty() && phraseJouable (c))
        return jouerPhrase (base, c, r.ecrite, "basse", r.registre, -1, r.centre);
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
        const std::string raisonCible = "basse-cible : " + nomHauteur (x, cible, ks)
                                        + (c.basseLibre ? ", la basse de l'accord (voix elastiques)" : ", la voix grave de l'accord");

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
            case JeuBasse::pedale:
            {
                // La tonique du ton, a l'octave la plus proche du milieu du registre : la meme hauteur sous tous les
                // accords (une note tenue a travers les harmonies). Les cases se lient plus bas.
                const int ped = auPlusPres (x.tonique, r.centre >= 0 ? r.centre : (r.registre.bas + r.registre.haut) / 2, r.registre.bas, r.registre.haut);
                a.push_back ({ t0, t1, ped >= 0 ? ped : cible, forceAttaque,
                               "basse-jeu : pedale, " + nomHauteur (x, ped >= 0 ? ped : cible, ks) + ", la tonique tenue sous l'accord" });
                break;
            }
            case JeuBasse::croches:
            case JeuBasse::contretemps:
            case JeuBasse::fondamentaleQuinteOctave:
            case JeuBasse::arpege135:
            case JeuBasse::poussee:
            case JeuBasse::reggae:
            case JeuBasse::tumbao:
            case JeuBasse::funk:
            case JeuBasse::shuffle:
            case JeuBasse::roulante:
            case JeuBasse::psytrance:
            case JeuBasse::pointee:
            case JeuBasse::galop:
            case JeuBasse::slap:
            case JeuBasse::dub:
            case JeuBasse::drumAndBass:
            case JeuBasse::hipHop:
            case JeuBasse::bossa:
            case JeuBasse::afrobeat:
            case JeuBasse::deuxDoubles:
            {
                const auto& dessin = dessinDe (r.jeu);
                const char* nom = nomJeu (r.jeu);
                // La fondamentale sous la cible (shuffle : la figure se bati sur elle), dans le registre.
                int racine = cible - classe12 (cible - x.fondamentale[ks]);
                if (racine < r.registre.bas)
                    racine += 12;
                // Shuffle : 1 3 5 6 7 6 5 3 (boogie). La septieme : celle de l'accord s'il en a une, sinon la septieme
                // mineure (couleur blues ; Yamaha : septieme mineure ajoutee aux accords de septieme). La sixte : majeure
                // sur un accord a tierce majeure (Yamaha : sixte ajoutee aux accords majeurs), sinon celle du mode (la
                // sixte majeure si la fondamentale est hors du mode).
                const int tierceAcc = classe12 (x.tierce[ks] - racine);
                int sixte = racine + 9;
                if (const auto it = std::find (x.gamme.begin(), x.gamme.end(), x.fondamentale[ks]);
                    tierceAcc != 4 && it != x.gamme.end() && x.gamme.size() == 7)
                    sixte = racine + classe12 (x.gamme[(static_cast<size_t> (it - x.gamme.begin()) + 5) % 7] - racine);
                const int sept = racine + (x.septieme[ks] >= 0 ? classe12 (x.septieme[ks] - racine) : 10);
                const int figure[8] = { racine, racine + classe12 (x.tierce[ks] - racine), racine + classe12 (x.quinte[ks] - racine), sixte,
                                        sept, sixte, racine + classe12 (x.quinte[ks] - racine), racine + classe12 (x.tierce[ks] - racine) };
                // Ce qui sort du registre par le haut descend d'une octave (la figure se replie, elle ne disparait pas).
                const auto dansRegistre = [&r] (int h) { return h > r.registre.haut && h - 12 >= r.registre.bas ? h - 12 : h; };
                const double tempsDessin = temps1; // un temps du dessin = un temps de la case
                const double longueur = 4.0 * tempsDessin;
                // Le dessin se cale sur la mesure de 4 temps, pas sur la case : avec deux accords par mesure, la seconde
                // case joue les temps 3 et 4 du dessin. Si la mesure de la recette n'est pas un multiple de 4 temps
                // (3/4...), il part du debut de la case et se coupe a sa fin.
                const bool grille4 = rec.temps % 4 == 0;
                const double depart = grille4 ? std::floor ((t0 + epsilon) / longueur) * longueur : t0;
                for (double repetition = depart; repetition < t1 - epsilon; repetition += longueur)
                    for (const auto& ad : dessin)
                    {
                        const double d = repetition + ad.debut * tempsDessin;
                        if (d >= t1 - epsilon || d < t0 - epsilon)
                            continue;
                        const bool derniere = repetition + longueur >= t1 - epsilon; // la repetition qui finit la case
                        int h = cible;
                        std::string quoi;
                        switch (ad.note)
                        {
                            case NoteDessin::cible: h = cible; break;
                            case NoteDessin::quinte:
                            case NoteDessin::quinteBas:
                            {
                                const int cl = classe12 (cible) == x.quinte[ks] ? x.fondamentale[ks] : x.quinte[ks];
                                h = auDessusDans (cl, cible, r.registre);
                                if (h == cible)
                                    h = cible + 12 <= r.registre.haut ? cible + 12 : cible;
                                if (ad.note == NoteDessin::quinteBas && h > cible && h - 12 >= r.registre.bas)
                                    h -= 12;
                                quoi = cl == x.quinte[ks] ? ", quinte de l'accord" : ", fondamentale de l'accord";
                                break;
                            }
                            case NoteDessin::tierce:
                                h = auDessusDans (x.tierce[ks], cible, r.registre);
                                quoi = ", tierce de l'accord";
                                break;
                            case NoteDessin::octave:
                                // L'octave au-dessus, sinon au-dessous (registre), sinon la cible.
                                h = cible + 12 <= r.registre.haut ? cible + 12 : (cible - 12 >= r.registre.bas ? cible - 12 : cible);
                                quoi = h != cible ? ", octave" : "";
                                break;
                            case NoteDessin::suivante:
                                // L'anticipation seulement juste avant le changement d'accord (derniere repetition).
                                h = suite && derniere ? prochaine : cible;
                                quoi = suite && derniere ? ", la cible de l'accord suivant, anticipee" : "";
                                break;
                            case NoteDessin::boogie:
                                h = dansRegistre (figure[ad.rang]);
                                break;
                        }
                        // Un accord qui change au milieu du dessin (deux accords par mesure) : sa premiere attaque pose
                        // la cible (sauf shuffle, bati sur la fondamentale), le reste du dessin suit.
                        if (a.empty() && repetition < t0 - epsilon && r.jeu != JeuBasse::shuffle)
                        {
                            h = cible;
                            quoi.clear();
                        }
                        a.push_back ({ d, d + ad.duree * tempsDessin, h, ad.force,
                                       a.empty() && h == cible ? raisonCible
                                                               : std::string ("basse-jeu : ") + nom + ", " + nomHauteur (x, h, ks) + quoi });
                    }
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
        // Tumbao : sa derniere attaque est deja l'anticipation de l'accord suivant, l'approche ne la remplace pas.
        if (r.jeu != JeuBasse::marchante && r.jeu != JeuBasse::tumbao && approche != Approche::aucune && suite && a.size() >= 2)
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

    // Pedale (etape YB) : la note tenue a travers les harmonies, sans etre rejouee a chaque accord.
    if (r.jeu == JeuBasse::pedale)
    {
        LigneRole liee;
        liee.verdicts = l.verdicts;
        liee.remarques = l.remarques;
        for (size_t i = 0; i < l.notes.size(); ++i)
        {
            if (! liee.notes.empty() && liee.notes.back().hauteur == l.notes[i].hauteur
                && std::abs (liee.notes.back().fin - l.notes[i].debut) < epsilon)
            {
                liee.notes.back().fin = l.notes[i].fin;
                continue;
            }
            liee.notes.push_back (l.notes[i]);
            liee.raisons.push_back (l.raisons[i]);
        }
        l.notes = std::move (liee.notes);
        l.raisons = std::move (liee.raisons);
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
        if (c.basseLibre)
        {
            // Basse libre : la ligne s'ajoute sous les voix d'accord (elle ne remplace aucune voix).
            ++d.voix;
            d.tessitures.insert (d.tessitures.begin(), r.registre);
            d.tessitures[1] = Tessiture { 0, 127 };
            for (size_t k = 0; k < h.size(); ++k)
                h[k].insert (h[k].begin(), cibles[k]);
        }
        else
            for (size_t k = 0; k < h.size(); ++k)
                h[k][0] = cibles[k];
        const auto cr = critiquer (base, d, h);
        for (const auto& v : cr.verdicts)
            if ((v.voix == 0 || v.autre == 0) && v.gravite != Gravite::licence)
                l.verdicts.push_back (v);
    }
    return l;
}

bool phraseJouable (const Composition& c) { return c.recette.temps % 4 == 0; }

LigneRole jouerPhrase (const Base& base, const Composition& c, const std::string& id, const std::string& role, const Tessiture& registre, int depart, int centre)
{
    LigneRole l;
    const auto* f = base.phrase (id);
    if (f == nullptr || f->role != role)
    {
        l.erreur = "champ \"roles." + role + ".ecrite\" : \"" + id + "\" : phrase inconnue pour ce role";
        return l;
    }
    const auto x = contexteDe (base, c);
    if (! x.erreur.empty())
    {
        l.erreur = x.erreur;
        return l;
    }
    const auto* mode = base.mode (c.recette.mode);
    const int n = static_cast<int> (c.accords.size());
    const double npc = noiresParCaseDe (c.recette), fin = n * npc, longueur = 4.0 * f->mesures;
    std::vector<int> cibles;
    if (role == "basse")
    {
        ReglagesBasse rb;
        rb.registre = registre;
        rb.centre = centre;
        cibles = ciblesBasse (c, rb);
        if (static_cast<int> (cibles.size()) != n)
        {
            l.erreur = "champ \"roles.basse.registre\" : il faut au moins une octave entiere";
            return l;
        }
    }
    // Les sept degres au-dessus de la fondamentale de la case, en demi-tons : ceux du mode (un mode a deux septiemes donne
    // la premiere ecrite, la mineure de fx-mineur-plus), la tierce, la quinte et la septieme de l'accord quand il les a.
    // Un mode sans ce degre (pentatonique) prend sa note juste au-dessous.
    const auto degres = [&] (size_t k)
    {
        const int racine = x.fondamentale[k];
        int nominalRacine = 0, ecart = 99;
        for (size_t i = 0; i < x.gamme.size(); ++i)
            if (const int e = std::min (classe12 (x.gamme[i] - racine), classe12 (racine - x.gamme[i])); e < ecart)
            {
                ecart = e;
                nominalRacine = mode->degres[i].nominal;
            }
        std::array<int, 7> d {};
        for (int j = 1; j < 7; ++j)
        {
            d[static_cast<size_t> (j)] = d[static_cast<size_t> (j - 1)];
            for (size_t i = 0; i < x.gamme.size(); ++i)
                if ((mode->degres[i].nominal - nominalRacine + 14) % 7 == j)
                {
                    d[static_cast<size_t> (j)] = classe12 (x.gamme[i] - racine);
                    break;
                }
        }
        if (x.tierce[k] != x.quinte[k])
            d[2] = classe12 (x.tierce[k] - racine);
        d[4] = classe12 (x.quinte[k] - racine);
        if (x.septieme[k] >= 0)
            d[6] = classe12 (x.septieme[k] - racine);
        return d;
    };
    std::vector<std::array<int, 7>> tables;
    std::vector<int> racines;
    for (size_t k = 0; k < static_cast<size_t> (n); ++k)
    {
        tables.push_back (degres (k));
        racines.push_back (cibles.empty() ? depart + classe12 (x.fondamentale[k] - depart)
                                          : auPlusPres (x.fondamentale[k], cibles[k], registre.bas, registre.haut));
    }
    for (double t0 = 0.0; t0 < fin - epsilon; t0 += longueur)
        for (size_t i = 0; i < f->notes.size(); ++i)
        {
            const auto& np = f->notes[i];
            const double d = t0 + np.debut;
            if (d >= fin - epsilon)
                break;
            const auto k = static_cast<size_t> (std::min (n - 1, static_cast<int> (std::floor (d / npc + epsilon))));
            int h = racines[k] + tables[k][static_cast<size_t> (np.degre)] + 12 * np.octave;
            while (h > registre.haut && h - 12 >= registre.bas)
                h -= 12;
            while (h < registre.bas && h + 12 <= registre.haut)
                h += 12;
            double f1 = d + np.duree;
            // Le glisse : la note chevauche la suivante si elles se touchent (comme melodie-glide), jamais par-dessus la fin.
            if (np.glisse && i + 1 < f->notes.size() && std::abs (f->notes[i + 1].debut - np.debut - np.duree) < epsilon
                && (f->notes[i + 1].degre != np.degre || f->notes[i + 1].octave != np.octave))
                f1 += std::min (0.125, f->notes[i + 1].duree / 2.0);
            poser (l, d, std::min (f1, fin), h, np.force,
                   "phrase-lecture : " + f->nom + ", " + nomHauteur (x, h, k) + ", degre " + std::to_string (np.degre + 1));
        }
    // Une hauteur sonne une fois a la fois (deux degres voisins replies sur la meme note, un changement d'accord).
    for (size_t i = 1; i < l.notes.size(); ++i)
        if (l.notes[i - 1].hauteur == l.notes[i].hauteur && l.notes[i - 1].fin > l.notes[i].debut + epsilon)
            l.notes[i - 1].fin = l.notes[i].debut;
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
    if (! r.ecrite.empty() && phraseJouable (c))
        return jouerPhrase (base, c, r.ecrite, "arpege", registreArpegeEcrit, registreArpegeEcrit.bas + 7);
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
    // Basse libre (voix elastiques) : la realisation ne porte que des voix d'accord, "haut" les joue toutes.
    const bool sansBasse = ! c.basseLibre && (r.voix == 1 || (r.voix < 0 && bassePosee));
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

// ---------------------------------------------------------------------------------------------------------------
// Melodie (paliers/PALIER-3.md, etape O ; regles melodie-* de savoir/regles/lignes.json).
// ---------------------------------------------------------------------------------------------------------------
namespace
{
// Intervalle au-dessus de la fondamentale, en demi-tons (0 a 11).
int auDessus (const Contexte& x, size_t k, int h) { return classe12 (h - x.fondamentale[k]); }

bool sonDe (const Contexte& x, size_t k, int h) { return dans (x.sons[k], h); }

// L'accord porte une septieme : un son a 10 ou 11 demi-tons de la fondamentale.
bool aSeptieme (const Contexte& x, size_t k)
{
    for (int c : x.sons[k])
    {
        const int i = classe12 (c - x.fondamentale[k]);
        if (i == 10 || i == 11)
            return true;
    }
    return false;
}

// Nom de la fonction d'un son dans son accord, pour le rapport.
const char* fonctionDans (const Contexte& x, size_t k, int h)
{
    switch (auDessus (x, k, h))
    {
        case 0: return "fondamentale";
        case 1: case 2: return "seconde";
        case 3: case 4: return "tierce";
        case 5: return "quarte";
        case 6: case 7: case 8: return "quinte";
        case 9: return "sixte";
        default: return "septieme";
    }
}

// Force d'ancrage d'une hauteur dans l'espace de base melodique de l'accord (Lerdahl, Tonal Pitch Space, version
// melodique ou la quinte rejoint la triade ; Henry 2017) : fondamentale 4, autres sons de la triade 3, autres notes du
// mode 2 (une septieme ou une sixte de l'accord comprise), chromatique 1.
double ancrage (const Contexte& x, size_t k, int h)
{
    if (classe12 (h) == x.fondamentale[k])
        return 4.0;
    if (sonDe (x, k, h))
    {
        const int i = auDessus (x, k, h);
        return i >= 9 ? 2.0 : 3.0;
    }
    return dans (x.gamme, h) ? 2.0 : 1.0;
}

// Attraction melodique de Lerdahl : (s2 / s1) / n^2, n = distance en demi-tons. Une note repetee n'a pas d'attraction
// dans la formule : on lui donne celle d'une tierce majeure entre deux notes d'egal ancrage, 1/16 (SUPPOSE, a regler a
// l'oreille ; a 1/4, celle d'un ton, la ligne pietinait sur une meme note).
double attraction (const Contexte& x, size_t k, int de, int vers)
{
    if (de == vers)
        return 1.0 / 16.0;
    const double n = std::abs (vers - de);
    return ancrage (x, k, vers) / ancrage (x, k, de) / (n * n);
}

int signe (int v) { return (v > 0) - (v < 0); }

// Retour apres un saut (von Hippel et Huron 2000) : apres un intervalle d'une quarte ou plus, la ligne ne continue pas
// dans le meme sens (une note repetee est permise).
bool continueApresSaut (int a, int b, int c)
{
    return a >= 0 && std::abs (b - a) >= 5 && c != b && signe (c - b) == signe (b - a);
}

// Etape AC : l'arche de la phrase (regle melodie-contour), en part de la fenetre, pour u de 0 (debut) a 1 (fin des
// mesures qui chantent). Un seul sommet (atteint une fois : "reached once", Music Theory, University of Queensland,
// lu le 2026-12-05), place aux deux tiers (SUPPOSE : la meme source le place au milieu pour Hildegard, Ewer, Secrets of
// Songwriting 2012, plutot tard, en fin de refrain ; les deux tiers les departagent). Depart et fin au bas de la
// fenetre : la melodie monte vers le sommet et redescend vers la cadence (SUPPOSE ; avant l'etape AC, un quart et trois
// quarts de la fenetre, et la melodie restait sur trois hauteurs).
constexpr double placeSommet = 2.0 / 3.0, departArche = 0.0, finArche = 0.0;
double arche (double u)
{
    u = std::clamp (u, 0.0, 1.0);
    if (u <= placeSommet)
    {
        const double t = 1.0 - u / placeSommet; // montee qui ralentit en approchant du sommet (quatre operations seulement :
        return departArche + (1.0 - departArche) * (1.0 - t * t); // regle calcul-reproductible)
    }
    const double v = (u - placeSommet) / (1.0 - placeSommet);
    return finArche + (1.0 - finArche) * (1.0 - v * v);
}

// Une attaque de la melodie : date en noires, case, phrase, et si c'est un temps fort (note du squelette).
struct Attaque
{
    double t = 0.0;
    size_t k = 0;
    int phrase = 0;
    bool fort = false;
};

// Une phrase : ses mesures [m0, m1), sa section, son rang dans la section, et si elle finit la section.
struct Phrase
{
    int m0 = 0, m1 = 0;
    int section = 0, rang = 0;
    bool finSection = false;
};

struct NoteM
{
    double debut = 0.0, fin = 0.0;
    int h = 0;
    size_t k = 0;
    bool squelette = false;
    std::string raison;
};

// La hauteur de la basse qui sonne a la date t : la ligne de basse posee, sinon la voix grave de l'accord.
int basseA (const Composition& c, double t)
{
    const auto& r = c.recette;
    const double npc = noiresParCaseDe (r);
    if (! c.basse.notes.empty())
    {
        int h = -1;
        for (const auto& n : c.basse.notes)
        {
            if (n.debut > t + epsilon)
                break;
            h = n.hauteur;
        }
        if (h >= 0)
            return h;
    }
    const size_t k = std::min (c.realisation.hauteurs.size() - 1, static_cast<size_t> (std::max (0.0, std::floor (t / npc + epsilon))));
    return c.realisation.hauteurs[k].empty() ? -1 : c.realisation.hauteurs[k][0];
}

// Deux intervalles justes de meme categorie (unisson ou octave, quinte) entre la basse et la melodie : paralleles ou
// consecutifs (regle melodie-critique). Rend le nom de la faute, vide sinon.
std::string fauteEntre (const Systeme& s, int b1, int b2, int m1, int m2)
{
    if (b1 < 0 || b2 < 0 || (b1 == b2 && m1 == m2))
        return {};
    const auto q = quatuor (s, b1, b2, m1, m2);
    if (q.unissonsParalleles) return "unissons paralleles";
    if (q.octavesParalleles) return "octaves paralleles";
    if (q.quintesParalleles) return "quintes paralleles";
    if (q.octavesContraires) return "octaves consecutives par mouvement contraire";
    if (q.quintesContraires) return "quintes consecutives par mouvement contraire";
    return {};
}

bool estSquelette (const std::string& raison)
{
    return raison.rfind ("melodie-squelette", 0) == 0 || raison.rfind ("melodie-cadence", 0) == 0
           || raison.rfind ("melodie-repetition", 0) == 0;
}
}

std::vector<Verdict> critiquerMelodie (const Base& base, const Composition& c, const LigneRole& m)
{
    std::vector<Verdict> v;
    const Mode* mode = base.mode (c.recette.mode);
    const Systeme* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (s == nullptr || c.realisation.hauteurs.empty())
        return v;
    const double npc = noiresParCaseDe (c.recette);
    const Gravite g = c.recette.ecriture.texture == Texture::fusion ? Gravite::licence : Gravite::erreur;
    int avant = -1; // rang de la note de squelette precedente
    for (size_t i = 0; i < m.notes.size() && i < m.raisons.size(); ++i)
    {
        if (! estSquelette (m.raisons[i]))
            continue;
        const auto& n = m.notes[i];
        const int k = static_cast<int> (std::floor (n.debut / npc + epsilon));
        const auto dire = [&] (const std::string& faute, const char* ou)
        {
            if (! faute.empty())
                v.push_back ({ "melodie-critique", g, k, 0, -1, faute + " entre la basse et la melodie (" + ou + ")" });
        };
        if (avant >= 0)
        {
            const auto& a = m.notes[static_cast<size_t> (avant)];
            dire (fauteEntre (*s, basseA (c, a.debut), basseA (c, n.debut), a.hauteur, n.hauteur), "temps forts successifs");
        }
        // La note d'un temps faible juste avant (si ce n'est pas la note de squelette precedente) : premiere espece.
        if (i > 0 && static_cast<int> (i) - 1 != avant)
        {
            const auto& p = m.notes[i - 1];
            dire (fauteEntre (*s, basseA (c, p.debut), basseA (c, n.debut), p.hauteur, n.hauteur), "temps faible vers temps fort");
        }
        avant = static_cast<int> (i);
    }
    return v;
}

std::vector<Avis> critiquerMelodieAccords (const Base& base, const Composition& c)
{
    std::vector<Avis> avis;
    const auto& m = c.melodie;
    const Mode* mode = base.mode (c.recette.mode);
    const Systeme* s = mode != nullptr ? base.systeme (mode->systeme) : nullptr;
    if (! c || s == nullptr || s->periode != 12 || m.notes.empty() || c.realisation.hauteurs.empty())
        return avis;
    const double npc = noiresParCaseDe (c.recette);
    const int temps = c.recette.temps;
    const size_t premiere = static_cast<size_t> (premiereVoixAccords (c));
    const auto x = contexteDe (base, c);
    if (! x.erreur.empty())
        return avis;
    // Les attaques d'une ligne a une date (densite).
    const auto attaques = [&] (const LigneRole& l, double t, std::vector<int>& sortie) {
        for (const auto& n : l.notes)
            if (std::abs (n.debut - t) < epsilon)
                sortie.push_back (n.hauteur);
    };
    int octaveAvant = -1; // note de melodie precedente (jugee) doublee a l'octave par la voix haute, -1 sinon
    for (size_t i = 0; i < m.notes.size() && i < m.raisons.size(); ++i)
    {
        const auto& n = m.notes[i];
        const bool fort = estSquelette (m.raisons[i]);
        const bool longue = n.fin - n.debut >= 1.0 - epsilon;
        if (! fort && ! longue)
            continue;
        const size_t k = std::min (c.realisation.hauteurs.size() - 1, static_cast<size_t> (std::max (0.0, std::floor (n.debut / npc + epsilon))));
        const auto& h = c.realisation.hauteurs[k];
        if (h.size() <= premiere)
            continue;
        const auto nom = [&] (int hauteur) { return nomHauteur (x, hauteur, k); };
        const int mesure = static_cast<int> (std::floor (n.debut / temps + epsilon));
        const double dansMesure = n.debut - mesure * temps;
        std::string lieu = "mesure " + std::to_string (mesure + 1) + ", temps " + std::to_string (static_cast<int> (std::floor (dansMesure + epsilon)) + 1);
        if (std::abs (dansMesure - std::round (dansMesure)) > epsilon)
            lieu += " et demi";
        const auto dire = [&] (const char* regle, int voix, int accord, std::string texte) {
            avis.push_back ({ regle, Gravite::avertissement, static_cast<int> (k), n.debut, n.hauteur, accord, voix, lieu + " : " + texte });
        };
        size_t haute = premiere;
        for (size_t v = premiere; v < h.size(); ++v)
            if (h[v] > h[haute])
                haute = v;
        // Croisement (regle critique-croisement) : la melodie sous la voix haute des accords.
        if (n.hauteur < h[haute])
            dire ("critique-croisement", static_cast<int> (haute), h[haute],
                  "la melodie (" + nom (n.hauteur) + ") passe sous la voix haute des accords (" + nom (h[haute]) + ")");
        // Doublure (regle critique-doublure) : la voix haute des accords joue la melodie, a l'unisson, ou a l'octave
        // au-dessous quand elle la suit d'une note a l'autre (octaves paralleles : les deux lignes fusionnent).
        {
            const int d = n.hauteur - h[haute];
            const bool unisson = d == 0;
            const bool suit = d == 12 && octaveAvant >= 0 && octaveAvant != n.hauteur;
            if (unisson || suit)
                dire ("critique-doublure", static_cast<int> (haute), h[haute],
                      "la voix haute des accords (" + nom (h[haute]) + ") double la melodie "
                          + (unisson ? std::string ("a l'unisson") : "a l'octave d'une note a l'autre") + " (" + nom (n.hauteur) + ")");
            octaveAvant = d == 12 ? n.hauteur : -1;
        }
        // Seconde (regle critique-seconde) : la melodie un demi-ton (seconde mineure) ou une neuvieme mineure au-dessus
        // d'une voix d'accord qui sonne (la "note a eviter" du jazz).
        for (size_t j = h.size(); j-- > premiere;)
        {
            const int d = n.hauteur - h[j];
            if (d == 1 || d == 13)
            {
                dire ("critique-seconde", static_cast<int> (j), h[j],
                      std::string ("la melodie (") + nom (n.hauteur) + ") est " + (d == 1 ? "une seconde mineure" : "une neuvieme mineure")
                          + " au-dessus d'une voix d'accord (" + nom (h[j]) + ")");
                break;
            }
        }
        // Densite (regle critique-densite) : sur une attaque d'accord, plus de cinq hauteurs attaquees ensemble dans moins
        // d'une octave et demie (melodie, voix d'accord, basse et arpege qui attaquent a la meme date).
        if (std::abs (n.debut - static_cast<double> (k) * npc) < epsilon)
        {
            std::vector<int> ensemble { n.hauteur };
            for (size_t v = premiere; v < h.size(); ++v)
                ensemble.push_back (h[v]);
            attaques (c.basse, n.debut, ensemble);
            attaques (c.arpege, n.debut, ensemble);
            std::sort (ensemble.begin(), ensemble.end());
            ensemble.erase (std::unique (ensemble.begin(), ensemble.end()), ensemble.end());
            if (ensemble.size() > 5 && ensemble.back() - ensemble.front() < 18)
                dire ("critique-densite", -1, -1, std::to_string (ensemble.size()) + " notes attaquees ensemble entre " + nom (ensemble.front())
                                                       + " et " + nom (ensemble.back()) + " (moins d'une octave et demie)");
        }
    }
    return avis;
}

LigneRole composerMelodie (const Base& base, const Composition& c, const ReglagesMelodie& r)
{
    LigneRole l;
    if (! c)
    {
        l.erreur = c.erreur;
        return l;
    }
    if (! r.ecrite.empty() && phraseJouable (c))
        return jouerPhrase (base, c, r.ecrite, "melodie", r.registre, r.registre.bas);
    const auto x = contexteDe (base, c);
    if (! x.erreur.empty())
    {
        l.erreur = x.erreur;
        return l;
    }
    const Recette& rec = c.recette;
    const size_t n = c.accords.size();
    if (n == 0 || c.realisation.hauteurs.size() != n || x.gamme.size() < 5)
    {
        l.erreur = "champ \"roles.melodie\" : il faut des accords realises et un mode d'au moins cinq notes";
        return l;
    }
    if (r.ambitus < 11 || r.registre.haut - r.registre.bas < r.ambitus || r.phrase < 1)
    {
        l.erreur = "champ \"roles.melodie\" : reglages hors bornes";
        return l;
    }
    const double npc = noiresParCaseDe (rec);
    const int temps = rec.temps;
    const int apm = rec.accordsParMesure;
    const int mesures = static_cast<int> ((n + static_cast<size_t> (apm) - 1) / static_cast<size_t> (apm));
    const double finPiece = static_cast<double> (n) * npc;
    const bool fusion = rec.ecriture.texture == Texture::fusion;

    // Etape AC (chaine 6) : la melodie chante au-dessus des accords (regle melodie-registre).
    // La voix haute REALISEE des accords, case par case (sans la voix de la basse posee), comme le critique la lit.
    std::vector<int> haut (n, -1);
    {
        const size_t premiere = static_cast<size_t> (premiereVoixAccords (c));
        for (size_t k = 0; k < n; ++k)
            for (size_t v = premiere; v < c.realisation.hauteurs[k].size(); ++v)
                haut[k] = std::max (haut[k], c.realisation.hauteurs[k][v]);
    }
    // La fenetre : "ambitus" demi-tons qui commencent sur la tonique ou la dominante (ambitus authentique ou plagal des
    // modes), la plus basse au-dessus du quartile haut des voix hautes des accords ; ramenee dans le registre s'il le
    // faut (regle melodie-registre ; le quartile est un SUPPOSE : les rares accords plus hauts sont tenus note par note).
    int lo = 0, hi = 0;
    {
        std::vector<int> hauts;
        for (int h : haut)
            if (h >= 0)
                hauts.push_back (h);
        std::sort (hauts.begin(), hauts.end());
        const int plancher = (hauts.empty() ? r.registre.bas : hauts[(hauts.size() * 3) / 4] + 1) + std::clamp (r.elevation, 0, 12);
        lo = plancher;
        while (classe12 (lo) != x.tonique && classe12 (lo) != classe12 (x.tonique + 7))
            ++lo;
        if (lo + r.ambitus > r.registre.haut)
        {
            lo = r.registre.haut - r.ambitus;
            l.remarques.push_back ("melodie : fenetre ramenee sous le haut du registre (les accords montent haut : la melodie "
                                   "reste au-dessus d'eux note par note, quand c'est possible)");
        }
        lo = std::max (lo, r.registre.bas);
        hi = lo + r.ambitus;
    }
    // Une note qui sonne avec un accord : au-dessus de sa voix haute (ni unisson, ni croisement).
    const auto dessus = [&] (size_t k, int h) { return haut[k] < 0 || h > haut[k]; };

    // Phrases : "phrase" mesures dans chaque section, la derniere plus courte s'il le faut (regle melodie-phrase).
    std::vector<Phrase> phrases;
    {
        int m0 = 0;
        for (size_t s = 0; s < rec.sections.size(); ++s)
        {
            const int ms = rec.sections[s].mesures;
            for (int j = 0; j * r.phrase < ms; ++j)
                phrases.push_back ({ m0 + j * r.phrase, m0 + std::min (ms, (j + 1) * r.phrase), static_cast<int> (s), j,
                                     (j + 1) * r.phrase >= ms });
            m0 += ms;
        }
        if (phrases.empty() || phrases.back().m1 != mesures)
        {
            l.erreur = "champ \"roles.melodie\" : sections et accords ne tombent pas juste";
            return l;
        }
    }

    // Etape AC : la place d'une date dans sa phrase, de 0 a 1, la derniere mesure (la fin longue, la cadence) comptee
    // comme la fin : l'arche monte et redescend sur les mesures qui chantent.
    const auto placeDans = [&] (const Phrase& ph, double t)
    {
        const double t0 = ph.m0 * temps, duree = (ph.m1 - ph.m0 > 1 ? ph.m1 - ph.m0 - 1 : 1) * static_cast<double> (temps);
        return std::clamp ((t - t0) / duree, 0.0, 1.0);
    };

    // Les attaques (regle melodie-rythme), en croches. Temps forts : 1 (et 3 en 4/4) et chaque changement d'accord.
    // Derniere mesure d'une phrase : les temps forts seulement ; derniere mesure d'une section : les changements
    // d'accord seulement (fin longue, POP909). Ailleurs, la cellule de la paire de phrases.
    std::vector<Attaque> at;
    const int groupe = temps == 4 ? 2 : temps;
    // Niveau d'une densite, du plus lent au plus rapide : 0 rondes, 1 blanches, 2 noires, 3 croches.
    const auto niveauDe = [] (DensiteMelodie d)
    {
        switch (d)
        {
            case DensiteMelodie::rondes: return 0;
            case DensiteMelodie::blanches: return 1;
            case DensiteMelodie::noires: return 2;
            case DensiteMelodie::croches: return 3;
        }
        return 3;
    };
    const int densiteBase = niveauDe (r.densite);
    // Forme de la phrase (regle melodie-forme) : les lettres et leur densite. b contraste avec a d'un cran (plus rapide,
    // sauf en croches), c de deux crans ; la sentence accelere toujours (continuation plus rapide, Caplin).
    const int contrasteB = densiteBase < 3 ? densiteBase + 1 : densiteBase - 1;
    const int contrasteC = densiteBase + 2 <= 3 ? densiteBase + 2 : (contrasteB > densiteBase ? densiteBase - 1 : densiteBase - 2);
    const char* lettres = lettresDeForme (r.forme);
    for (size_t p = 0; p < phrases.size(); ++p)
    {
        const auto& ph = phrases[p];
        const int paire = ph.rang / 2;
        const Cle cleR { rec.graine, roleMelodie, static_cast<std::uint32_t> (ph.section), static_cast<std::uint32_t> (paire), 0,
                         Usage::melodieRythme };
        const int coupe = static_cast<int> (tirer (cleR).entier() % static_cast<std::uint64_t> (groupe));
        const int longueur = ph.m1 - ph.m0;
        for (int m = ph.m0; m < ph.m1; ++m)
        {
            const bool derniere = m == ph.m1 - 1;
            // La densite de cette mesure.
            int d = densiteBase;
            const int j = m - ph.m0;
            if (r.forme == FormePhrase::melangee)
            {
                const Cle cleF { rec.graine, roleMelodie, static_cast<std::uint32_t> (ph.section), static_cast<std::uint32_t> (paire),
                                 static_cast<std::uint32_t> (j), Usage::melodieForme };
                d = std::clamp (densiteBase - 1 + static_cast<int> (tirer (cleF).entier() % 3u), 0, 3);
            }
            else
            {
                // Les lettres se repartissent sur les mesures avant la derniere (elle garde sa fin longue) ; une phrase
                // d'une mesure n'a que a.
                const char lettre = lettres[partDeMesure (r.forme, j, longueur)];
                d = lettre == 'b' ? contrasteB : lettre == 'c' ? contrasteC : densiteBase;
                // Sentence : la presentation un cran plus calme, la continuation au moins deux crans plus vite qu'elle
                // (acceleration, fragmentation) ; elle se distingue ainsi de aaba.
                if (r.forme == FormePhrase::sentence && longueur > 2)
                {
                    const int presentation = std::max (0, densiteBase - 1);
                    d = lettre == 's' ? std::min (3, std::max (presentation + 2, densiteBase + 1)) : presentation;
                }
            }
            std::set<int> croches; // positions dans la mesure, en croches
            for (int b = 0; b < temps; ++b)
            {
                const bool changement = b % (temps / apm) == 0;
                const bool tempsFort = b == 0 || (temps == 4 && b == 2);
                if (derniere && ph.finSection)
                {
                    if (changement) croches.insert (2 * b);
                    continue;
                }
                if (changement || b == 0 || (d >= 1 && tempsFort) || (! derniere && d >= 2))
                    croches.insert (2 * b);
                if (! derniere && d == 3 && b % groupe == coupe)
                    croches.insert (2 * b + 1);
            }
            for (int q : croches)
            {
                const double t = m * temps + q * 0.5;
                const size_t k = std::min (n - 1, static_cast<size_t> (std::floor (t / npc + epsilon)));
                if (t >= finPiece - epsilon)
                    continue;
                const int b = q / 2;
                const bool fort = q % 2 == 0 && (b % (temps / apm) == 0 || b == 0 || (temps == 4 && b == 2));
                at.push_back ({ t, k, static_cast<int> (p), fort });
            }
        }
    }

    // Le squelette, phrase par phrase : chaine du second ordre sous contraintes (Pachet, Roy et Barbieri 2011).
    std::vector<int> hauteur (at.size(), -1);
    std::vector<std::string> raison (at.size());
    // La case dont un temps fort prend les tirages de ses temps faibles : la sienne, ou celle de la note reprise (aa' :
    // memes accords et memes notes, memes temps faibles).
    std::vector<size_t> cleCase (at.size());
    for (size_t i = 0; i < at.size(); ++i)
        cleCase[i] = at[i].k;
    const int toniqueC = x.tonique;
    const int domC = classe12 (x.tonique + 7);
    const int tierceMode = x.gamme.size() >= 3 ? x.gamme[2] : -1;
    const auto aPasDeTonique = [&] (int h) { const int d = classe12 (h - toniqueC); return d == 1 || d == 2 || d == 10 || d == 11; };
    std::vector<std::vector<size_t>> squelettes (phrases.size());
    std::vector<int> sommetDe (phrases.size(), 1000); // etape AC : la hauteur du sommet impose de chaque phrase
    const auto sommetA = [&] (double t)
    {
        for (size_t q = 0; q < phrases.size(); ++q)
            if (t >= phrases[q].m0 * temps - epsilon && t < phrases[q].m1 * temps - epsilon)
                return sommetDe[q];
        return 1000;
    };
    for (size_t i = 0; i < at.size(); ++i)
        if (at[i].fort)
            squelettes[static_cast<size_t> (at[i].phrase)].push_back (i);

    int precedente = -1, avantPrecedente = -1; // les deux dernieres notes du squelette deja posees
    for (size_t p = 0; p < phrases.size(); ++p)
    {
        const auto& ph = phrases[p];
        const auto& sl = squelettes[p];
        const size_t L = sl.size();
        if (L == 0)
            continue;
        const double tp0 = ph.m0 * temps, tp1 = ph.m1 * temps;
        // Domaines : sons de l'accord dans la fenetre.
        // Etape AC : au-dessus de la voix haute de l'accord (regle melodie-registre). Si la fenetre n'en a aucun, la note
        // peut monter jusqu'au haut du registre ; sinon, la fenetre seule (le critique le signale).
        std::vector<std::vector<int>> dom (L);
        for (size_t i = 0; i < L; ++i)
        {
            const size_t k = at[sl[i]].k;
            for (int h = lo; h <= hi; ++h)
                if (sonDe (x, k, h) && dessus (k, h))
                    dom[i].push_back (h);
            if (dom[i].empty())
                for (int h = hi + 1; h <= r.registre.haut; ++h)
                    if (sonDe (x, k, h) && dessus (k, h))
                        dom[i].push_back (h);
            if (dom[i].empty())
            {
                for (int h = lo; h <= hi; ++h)
                    if (sonDe (x, k, h))
                        dom[i].push_back (h);
                l.remarques.push_back ("melodie : case " + std::to_string (k + 1) + ", aucun son de l'accord au-dessus de sa voix haute "
                                       "dans le registre (la melodie la croise)");
            }
        }
        // Contraintes de cadence (regle melodie-cadence) : derniere note de la phrase.
        std::vector<std::string> pourquoi (L);
        std::vector<std::vector<int>> cadence (L);
        {
            const size_t i = L - 1;
            const size_t k = at[sl[i]].k;
            const bool estV = x.fondamentale[k] == domC;
            const bool estI = x.fondamentale[k] == toniqueC;
            const bool apresV = i > 0 && x.fondamentale[at[sl[i - 1]].k] == domC;
            const auto filtrer = [&] (size_t j, auto pred, const std::string& texte)
            {
                for (int h : dom[j])
                    if (pred (h))
                        cadence[j].push_back (h);
                if (! cadence[j].empty())
                    pourquoi[j] = texte;
            };
            if ((ph.finSection || (estI && apresV)) && dans (x.sons[k], toniqueC))
            {
                // Etape AC : la tonique de la cadence, au-dessus de la voix haute de l'accord ; si la fenetre n'en a pas,
                // la plus proche au-dessus jusqu'au haut du registre. S'il n'y en a aucune, la voix haute des accords
                // chante deja la tonique (ou la croiserait) : la cadence de la melodie est relachee, elle reste au-dessus.
                if (std::none_of (dom[i].begin(), dom[i].end(), [&] (int h) { return classe12 (h) == toniqueC; }))
                {
                    for (int h = hi + 1; h <= r.registre.haut; ++h)
                        if (classe12 (h) == toniqueC && dessus (k, h))
                        {
                            dom[i].push_back (h);
                            break;
                        }
                    if (std::none_of (dom[i].begin(), dom[i].end(), [&] (int h) { return classe12 (h) == toniqueC; }))
                        l.remarques.push_back ("phrase " + std::to_string (p + 1) + " : cadence relachee (aucune tonique au-dessus de la "
                                               "voix haute des accords dans le registre : la melodie reste au-dessus d'elle)");
                }
                filtrer (i, [&] (int h) { return classe12 (h) == toniqueC; },
                         ph.finSection ? "tonique, fin de section" : "tonique, cadence parfaite");
                if (apresV)
                    filtrer (i - 1, aPasDeTonique, "degre 2 ou 7 sur V, avant la tonique");
            }
            else if (estV)
                filtrer (i, aPasDeTonique, ph.finSection ? "demi-cadence sur V, fin de section" : "demi-cadence sur V, fin de phrase");
        }
        // Reprise aa' (regle melodie-repetition) : la premiere moitie de la seconde phrase d'une paire reprend les notes
        // du squelette de la premiere, quand elles sont des sons de l'accord.
        // Les notes sont appariees par leur place dans la phrase (la derniere mesure, plus longue, ne compte pas).
        std::vector<int> reprise (L, -1);
        std::vector<size_t> repriseDe (L, 0);
        if (ph.rang % 2 == 1 && p > 0 && phrases[p - 1].m1 - phrases[p - 1].m0 == ph.m1 - ph.m0)
        {
            const double tq0 = phrases[p - 1].m0 * temps, moitie = (tp1 - tp0) / 2.0;
            for (size_t i = 0; i < L; ++i)
            {
                const double place = at[sl[i]].t - tp0;
                if (place >= moitie - epsilon)
                    break;
                if (! cadence[i].empty())
                    continue; // la fin change : une note de cadence n'est jamais reprise
                for (size_t j : squelettes[p - 1])
                    if (std::abs (at[j].t - tq0 - place) < epsilon
                        && std::find (dom[i].begin(), dom[i].end(), hauteur[j]) != dom[i].end())
                    {
                        reprise[i] = hauteur[j];
                        repriseDe[i] = j;
                    }
            }
        }

        // Poids d'une transition vers la position i (a, b : les deux notes d'avant, -1 si absentes).
        int niveau = 0; // 0 : tout ; 1 : sans reprise ; 2 : sans critique ; 3 : sans cadence ; 4 : sans retour apres saut
        // Au niveau 0, la reprise se raccourcit d'abord par la fin (la tete de la phrase reste la meme).
        size_t garde = 0;
        for (size_t i = 0; i < L; ++i)
            if (reprise[i] >= 0)
                garde = i + 1;
        const size_t repriseEntiere = garde;
        // Etape AC : un seul sommet par phrase (regle melodie-contour). La note du squelette la plus proche des deux
        // tiers des mesures qui chantent porte la hauteur "sommet" ; toutes les autres notes de la phrase restent
        // dessous. -1 : pas de sommet impose (phrase de moins de trois notes, ou aucun sommet ne tient).
        int sommet = -1;
        size_t iSommet = 0;
        {
            double ecart = 1e9;
            for (size_t i = 0; i < L; ++i)
            {
                const double e = std::abs (placeDans (ph, at[sl[i]].t) - placeSommet);
                if (e < ecart - epsilon)
                {
                    ecart = e;
                    iSommet = i;
                }
            }
        }
        const auto permis = [&] (size_t i, int h)
        {
            if (sommet >= 0 && (i == iSommet ? h != sommet : h >= sommet))
                return false;
            if (niveau < 1 && reprise[i] >= 0 && i < garde)
                return h == reprise[i];
            if (niveau < 3 && ! cadence[i].empty())
                return std::find (cadence[i].begin(), cadence[i].end(), h) != cadence[i].end();
            return true;
        };
        const auto poids = [&] (size_t i, int a, int b, int h) -> double
        {
            if (! permis (i, h))
                return 0.0;
            const auto& A = at[sl[i]];
            const size_t k = A.k;
            const double cible = lo + r.ambitus * arche (placeDans (ph, A.t));
            const double sigma = r.ambitus / 4.0, d = (h - cible) / sigma;
            // Arche (regle melodie-contour). Etape AC : au carre, pour qu'elle tienne contre l'attraction et les notes
            // guides (avant, la melodie restait sur trois hauteurs) ; mise a part de la racine du debut de phrase.
            const double wArche = 1.0 / ((1.0 + d * d) * (1.0 + d * d));
            double w = 1.0;
            if (b >= 0)
            {
                if (std::abs (h - b) > 12)
                    return 0.0;
                // Etape AC : pas deux notes de suite doublees a l'octave par la voix haute des accords (octaves
                // paralleles : la melodie fusionne avec elle ; regle critique-doublure).
                const size_t kAvant = i > 0 ? at[sl[i - 1]].k : (p > 0 && ! squelettes[p - 1].empty() ? at[squelettes[p - 1].back()].k : k);
                if (niveau < 2 && (i > 0 || p > 0) && h != b && haut[k] >= 0 && h - haut[k] == 12 && haut[kAvant] >= 0
                    && b - haut[kAvant] == 12)
                    return 0.0;
                if (niveau < 4 && continueApresSaut (a, b, h))
                    return 0.0;
                if (niveau < 2 && ! fusion && i > 0)
                    if (const Systeme* s = x.systeme;
                        ! fauteEntre (*s, basseA (c, at[sl[i - 1]].t), basseA (c, A.t), b, h).empty())
                        return 0.0;
                if (niveau < 2 && ! fusion && i == 0 && p > 0 && ! squelettes[p - 1].empty())
                    if (! fauteEntre (*x.systeme, basseA (c, at[squelettes[p - 1].back()].t), basseA (c, A.t), b, h).empty())
                        return 0.0;
                w *= attraction (x, k, b, h);
                // Notes guides (Smither 2019) : sur un accord de septieme, tierce ou septieme a un ton au plus.
                if (aSeptieme (x, k) && std::abs (h - b) <= 2 && (auDessus (x, k, h) == 3 || auDessus (x, k, h) == 4 || auDessus (x, k, h) >= 10))
                    w *= 4.0;
            }
            if (i == 0)
                w = std::sqrt (w); // debut de phrase : choix moins previsibles (regle melodie-surprise ; racine exacte en IEEE 754)
            if (i == 0 && classe12 (h) == tierceMode)
                w *= 2.0; // degre 3 en debut de phrase (Dai et al. 2020)
            return w * wArche;
        };
        // Arriere : beta[i][a][b] sur les paires (note i-1, note i) ; la note "i-1" de la position 0 est la derniere de
        // la phrase precedente (fixe). Normalise couche par couche.
        std::vector<int> choisis;
        // Les essais, du plus contraint au moins contraint : la reprise entiere, puis de plus en plus courte, puis sans
        // reprise, sans critique, sans cadence, sans retour apres saut.
        // Etape AC : d'abord avec un sommet unique, du plus haut dans la fenetre au plus bas (trois hauteurs au plus),
        // puis au-dessus de la fenetre, puis sans sommet impose.
        struct Essai { int niveau; size_t garde; int sommet; };
        std::vector<Essai> essais;
        {
            std::vector<int> sommets;
            if (L >= 3 && iSommet + 1 < L && cadence[iSommet].empty() && iSommet < repriseEntiere && reprise[iSommet] >= 0)
                sommets.push_back (reprise[iSommet]); // phrase courte : le sommet tombe dans la reprise aa', il la garde
            else if (L >= 3 && iSommet + 1 < L && cadence[iSommet].empty())
            {
                for (size_t z = dom[iSommet].size(); z-- > 0 && sommets.size() < 3;)
                    if (dom[iSommet][z] <= hi)
                        sommets.push_back (dom[iSommet][z]);
                for (int h : dom[iSommet])
                    if (h > hi)
                        sommets.push_back (h);
            }
            for (int hs : sommets)
            {
                for (size_t g = repriseEntiere; g >= 1; --g)
                    essais.push_back ({ 0, g, hs });
                if (repriseEntiere == 0)
                    essais.push_back ({ 0, 0, hs });
            }
        }
        for (size_t g = repriseEntiere; g >= 1; --g)
            essais.push_back ({ 0, g, -1 });
        if (repriseEntiere == 0)
            essais.push_back ({ 0, 0, -1 });
        for (int nv = 1; nv <= 4; ++nv)
            essais.push_back ({ nv, 0, -1 });
        bool trouve = false;
        for (const auto& [nv, g, hs] : essais)
        {
            niveau = nv;
            garde = g;
            sommet = hs;
            const auto avantDe = [&] (size_t i) -> std::vector<int> { return i == 0 ? std::vector<int> { precedente } : dom[i - 1]; };
            std::vector<std::vector<std::vector<double>>> beta (L);
            for (size_t i = L; i-- > 0;)
            {
                const auto av = avantDe (i);
                beta[i].assign (av.size(), std::vector<double> (dom[i].size(), 0.0));
                double maxi = 0.0;
                for (size_t ia = 0; ia < av.size(); ++ia)
                    for (size_t ib = 0; ib < dom[i].size(); ++ib)
                    {
                        double v = 0.0;
                        if (i + 1 == L)
                            v = 1.0;
                        else
                            for (size_t ic = 0; ic < dom[i + 1].size(); ++ic)
                                v += poids (i + 1, av[ia], dom[i][ib], dom[i + 1][ic]) * beta[i + 1][ib][ic];
                        beta[i][ia][ib] = v;
                        maxi = std::max (maxi, v);
                    }
                if (maxi > 0.0)
                    for (auto& ligne : beta[i])
                        for (auto& v : ligne)
                            v /= maxi;
            }
            // Avant : tirage seme, note par note.
            choisis.clear();
            int a = avantPrecedente, b = precedente;
            bool ok = true;
            for (size_t i = 0; i < L && ok; ++i)
            {
                const size_t ia = i == 0 ? 0 : static_cast<size_t> (std::find (dom[i - 1].begin(), dom[i - 1].end(), b) - dom[i - 1].begin());
                std::vector<double> w (dom[i].size());
                double somme = 0.0;
                for (size_t ib = 0; ib < dom[i].size(); ++ib)
                {
                    w[ib] = poids (i, a, b, dom[i][ib]) * beta[i][ia][ib];
                    somme += w[ib];
                }
                if (! (somme > 0.0))
                {
                    ok = false;
                    break;
                }
                const auto& A = at[sl[i]];
                const Cle cle { rec.graine, roleMelodie, static_cast<std::uint32_t> (c.sectionDe[A.k]), static_cast<std::uint32_t> (A.k),
                                static_cast<std::uint32_t> (std::lround ((A.t - static_cast<double> (A.k) * npc) * 2.0)), Usage::melodieSquelette };
                double u = tirer (cle).unite() * somme;
                size_t pris = 0;
                for (size_t ib = 0; ib < w.size(); ++ib)
                {
                    if (w[ib] <= 0.0)
                        continue;
                    pris = ib;
                    if (u < w[ib])
                        break;
                    u -= w[ib];
                }
                choisis.push_back (dom[i][pris]);
                a = b;
                b = dom[i][pris];
            }
            if (ok && choisis.size() == L)
            {
                trouve = true;
                break;
            }
        }
        if (trouve && sommet >= 0)
            sommetDe[p] = sommet;
        if (! trouve)
        {
            l.erreur = "champ \"roles.melodie\" : aucune melodie possible dans ce registre (elargir \"ambitus\" ou \"registre\")";
            return l;
        }
        static const char* relache[] = { "", "reprise aa' relachee", "critique basse contre melodie relachee",
                                          "cadence relachee", "retour apres saut relache" };
        if (niveau == 0 && garde < repriseEntiere)
            l.remarques.push_back ("phrase " + std::to_string (p + 1) + " : reprise aa' raccourcie a " + std::to_string (garde)
                                   + " note(s) du squelette (la suite ne tenait pas les autres contraintes)");
        if (niveau > 0)
            l.remarques.push_back ("phrase " + std::to_string (p + 1) + " : " + relache[niveau] + " (aucune melodie ne tenait toutes les contraintes)");
        for (size_t i = 0; i < L; ++i)
        {
            const size_t j = sl[i];
            const int h = choisis[i];
            hauteur[j] = h;
            const size_t k = at[j].k;
            const std::string nom = nomHauteur (x, h, k) + ", " + fonctionDans (x, k, h) + " de l'accord";
            if (niveau < 3 && ! cadence[i].empty())
                raison[j] = "melodie-cadence : " + nom + ", " + pourquoi[i];
            else if (niveau < 1 && reprise[i] >= 0 && i < garde)
            {
                raison[j] = "melodie-repetition : " + nom + ", reprise de la phrase precedente";
                if (c.accords[at[repriseDe[i]].k] == c.accords[k])
                    cleCase[j] = cleCase[repriseDe[i]];
            }
            else
                raison[j] = "melodie-squelette : " + nom
                            + (aSeptieme (x, k) && (auDessus (x, k, h) == 3 || auDessus (x, k, h) == 4 || auDessus (x, k, h) >= 10) ? ", note guide" : "");
            avantPrecedente = precedente;
            precedente = h;
        }
    }

    // Temps faibles (regle melodie-ornement) : sons de l'accord, notes de passage, broderies ; notes du mode seulement.
    std::vector<NoteM> notes;
    for (size_t i = 0; i < at.size(); ++i)
    {
        if (! at[i].fort)
            continue;
        notes.push_back ({ at[i].t, 0.0, hauteur[i], at[i].k, true, raison[i] });
        // Les temps faibles qui suivent, jusqu'au prochain temps fort.
        std::vector<size_t> faibles;
        size_t j = i + 1;
        for (; j < at.size() && ! at[j].fort; ++j)
            faibles.push_back (j);
        if (faibles.empty())
            continue;
        const int A = hauteur[i];
        const int B = j < at.size() ? hauteur[j] : -1;
        const size_t kB = j < at.size() ? at[j].k : at[i].k;
        // La note apres B si B n'a pas de temps faibles : le prochain temps fort.
        int C = -1;
        if (j < at.size() && j + 1 < at.size() && at[j + 1].fort)
            C = hauteur[j + 1];
        const int pp = notes.size() >= 2 ? notes[notes.size() - 2].h : -1;
        const size_t k = at[i].k;
        const size_t nf = faibles.size();
        std::vector<int> candidats;
        for (int h = lo; h <= std::max ({ hi, A, B }); ++h)
            if (dans (x.gamme, h) || sonDe (x, k, h))
                candidats.push_back (h);
        std::vector<int> seq (nf);
        std::vector<std::vector<int>> valides;
        std::vector<double> scores;
        const bool debutPhrase = at[i].phrase != (i > 0 ? at[i - 1].phrase : -1);
        // Le type d'une note de temps faible entre "avant" et "apres" ; vide si elle n'est d'aucun type permis.
        const auto typeDe = [&] (int avant, int h, int apres) -> std::string
        {
            if (sonDe (x, k, h))
                return "son de l'accord";
            if (! dans (x.gamme, h) || apres < 0)
                return {};
            if (std::abs (h - avant) <= 2 && std::abs (apres - h) <= 2 && signe (h - avant) != 0 && signe (h - avant) == signe (apres - h))
                return "note de passage";
            if (std::abs (h - avant) <= 2 && apres == avant && h != avant)
                return h > avant ? "broderie superieure" : "broderie inferieure";
            return {};
        };
        const std::function<void (size_t)> essayer = [&] (size_t q)
        {
            if (q == nf)
            {
                std::vector<int> s { pp, A };
                for (int h : seq) s.push_back (h);
                s.push_back (B);
                if (B >= 0 && C >= 0) s.push_back (C);
                double w = 1.0;
                for (size_t z = 1; z < s.size(); ++z)
                {
                    if (s[z] < 0 || s[z - 1] < 0)
                        continue;
                    if (std::abs (s[z] - s[z - 1]) > 12)
                        return;
                    if (z >= 2 && s[z - 2] >= 0 && continueApresSaut (s[z - 2], s[z - 1], s[z]))
                        return;
                }
                for (size_t z = 0; z < nf; ++z)
                    if (typeDe (z == 0 ? A : seq[z - 1], seq[z], z + 1 < nf ? seq[z + 1] : B).empty())
                        return;
                // Etape AC : une note d'au moins un temps reste au-dessus de la voix haute de l'accord (regle
                // melodie-registre) ; une note plus courte peut passer dessous.
                // Les notes jugees par le critique (le temps fort, les notes d'au moins un temps, le temps fort suivant) :
                // jamais deux de suite doublees a l'octave par la voix haute des accords (regle critique-doublure).
                // Les temps faibles restent entre les notes du squelette qui les entourent, a un ton pres : le
                // squelette porte l'arche, les temps faibles le remplissent.
                int jugee = A, octave = haut[k] >= 0 && A - haut[k] == 12 ? A : -1;
                for (size_t z = 0; z < nf; ++z)
                {
                    if (B >= 0 && (seq[z] > std::max (A, B) + 2 || seq[z] < std::min (A, B) - 2))
                        return;
                    if (seq[z] >= sommetA (at[faibles[z]].t)) // sous le sommet de la phrase
                        return;
                    const double finZ = z + 1 < nf ? at[faibles[z + 1]].t : (j < at.size() ? at[j].t : finPiece);
                    if (finZ - at[faibles[z]].t < 1.0 - epsilon)
                        continue;
                    if (! dessus (k, seq[z]))
                        return;
                    const bool oct = haut[k] >= 0 && seq[z] - haut[k] == 12;
                    if (oct && octave >= 0 && seq[z] != jugee)
                        return;
                    jugee = seq[z];
                    octave = oct ? seq[z] : -1;
                }
                if (B >= 0 && haut[kB] >= 0 && B - haut[kB] == 12 && octave >= 0 && B != jugee)
                    return;
                if (B >= 0 && ! fusion
                    && ! fauteEntre (*x.systeme, basseA (c, at[faibles.back()].t), basseA (c, at[j].t), seq.back(), B).empty())
                    return;
                int prev = A;
                for (size_t z = 0; z < nf; ++z)
                {
                    w *= attraction (x, k, prev, seq[z]);
                    prev = seq[z];
                }
                if (B >= 0)
                    w *= attraction (x, kB, prev, B);
                // Etape AC : les temps faibles suivent aussi l'arche (regle melodie-contour).
                for (size_t z = 0; z < nf; ++z)
                {
                    const double cz = lo + r.ambitus * arche (placeDans (phrases[static_cast<size_t> (at[faibles[z]].phrase)], at[faibles[z]].t));
                    const double dz = (seq[z] - cz) / (r.ambitus / 6.0);
                    w *= 1.0 / (1.0 + dz * dz);
                }
                if (debutPhrase)
                    w = std::sqrt (w);
                valides.push_back (seq);
                scores.push_back (w);
                return;
            }
            const int avant = q == 0 ? A : seq[q - 1];
            for (int h : candidats)
            {
                if (std::abs (h - avant) > 12)
                    continue;
                seq[q] = h;
                essayer (q + 1);
            }
        };
        essayer (0);
        std::vector<int> pris (nf, A);
        bool repli = valides.empty();
        if (! repli)
        {
            double somme = 0.0;
            for (double w : scores) somme += w;
            const size_t kc = cleCase[i];
            const Cle cle { rec.graine, roleMelodie, static_cast<std::uint32_t> (c.sectionDe[kc]), static_cast<std::uint32_t> (kc),
                            static_cast<std::uint32_t> (std::lround ((at[i].t - static_cast<double> (k) * npc) * 2.0)), Usage::melodieRemplissage };
            double u = tirer (cle).unite() * somme;
            size_t z = 0;
            for (; z + 1 < scores.size(); ++z)
            {
                if (u < scores[z])
                    break;
                u -= scores[z];
            }
            pris = valides[z];
        }
        for (size_t q = 0; q < nf; ++q)
        {
            const int h = pris[q];
            std::string type = repli ? std::string ("note repetee, son de l'accord") : typeDe (q == 0 ? A : pris[q - 1], h, q + 1 < nf ? pris[q + 1] : B);
            if (type == "note de passage")
                type += " de " + nomHauteur (x, q == 0 ? A : pris[q - 1], k) + " a " + nomHauteur (x, q + 1 < nf ? pris[q + 1] : B, q + 1 < nf ? k : kB);
            else if (type.rfind ("broderie", 0) == 0)
                type += " de " + nomHauteur (x, q == 0 ? A : pris[q - 1], k);
            notes.push_back ({ at[faibles[q]].t, 0.0, h, k, false, "melodie-ornement : " + nomHauteur (x, h, k) + ", " + type + " (temps faible)" });
        }
    }
    for (size_t i = 0; i < notes.size(); ++i)
        notes[i].fin = i + 1 < notes.size() ? notes[i + 1].debut : finPiece;

    // Temps forts : appoggiature ou retard (regle melodie-ornement), sur un changement d'accord d'au moins un temps,
    // ni en debut de phrase ni sur une note de cadence ou de reprise.
    if (r.ornements > 0.0)
    {
        std::vector<NoteM> o;
        for (size_t i = 0; i < notes.size(); ++i)
        {
            auto nt = notes[i];
            const bool changement = nt.squelette && i > 0 && notes[i - 1].k != nt.k;
            const bool libre = nt.raison.rfind ("melodie-squelette", 0) == 0;
            bool debutPhrase = false;
            for (const auto& ph : phrases)
                debutPhrase = debutPhrase || std::abs (nt.debut - ph.m0 * temps) < epsilon;
            if (! changement || ! libre || debutPhrase || nt.fin - nt.debut < 1.0 - epsilon || o.empty())
            {
                o.push_back (nt);
                continue;
            }
            const Cle cle { rec.graine, roleMelodie, static_cast<std::uint32_t> (c.sectionDe[nt.k]), static_cast<std::uint32_t> (nt.k), 0,
                            Usage::melodieOrnement };
            const auto tir = tirer (cle);
            if (! (tir.unite (0) < r.ornements))
            {
                o.push_back (nt);
                continue;
            }
            auto& prec = o.back();
            const int p = prec.h, S = nt.h;
            const int pp = o.size() >= 2 ? o[o.size() - 2].h : -1;
            const double milieu = nt.debut + (nt.fin - nt.debut) / 2.0;
            // Retard : la note d'avant, son de l'accord d'avant, hors de l'accord, tenue sur le temps fort, se resout
            // par degre conjoint (en descendant : suspension ; en montant : retardation).
            const bool retard = ! sonDe (x, nt.k, p) && dans (x.gamme, p) && sonDe (x, prec.k, p) && std::abs (p - S) <= 2 && p != S
                                && dessus (nt.k, p) && (prec.squelette || dessus (prec.k, p)); // etape AC : tenu (long), il reste
                                                                                                    // au-dessus des deux accords
            // Appoggiature : abordee par saut, resolue par degre conjoint dans l'autre sens. La note d'avant est un son de
            // son accord : une note de passage ou une broderie garde ainsi la note vers laquelle elle va.
            std::vector<int> appuis;
            for (int d : { 1, 2, -1, -2 })
            {
                if (! sonDe (x, prec.k, p))
                    break;
                const int a = S + d;
                if (a < lo || a > std::max (hi, S) || sonDe (x, nt.k, a) || ! dans (x.gamme, a) || ! dessus (nt.k, a)
                    || a >= sommetA (nt.debut))
                    continue;
                if (std::abs (a - p) < 3 || std::abs (a - p) > 12 || signe (a - p) != -signe (S - a))
                    continue;
                if (continueApresSaut (pp, p, a))
                    continue;
                if (std::find (appuis.begin(), appuis.end(), a) == appuis.end())
                    appuis.push_back (a);
            }
            const size_t choix = retard + appuis.size();
            if (choix == 0)
            {
                o.push_back (nt);
                continue;
            }
            const size_t z = static_cast<size_t> (tir.entier (1) % choix);
            // La note du squelette passe au milieu du temps : elle ne doit pas y faire, avec la basse, une faute que le
            // squelette evitait (regle melodie-critique), ni avec la note de squelette d'avant, ni avec la suivante, ni
            // depuis la note qui la precede maintenant (l'appoggiature ou le retard).
            if (! fusion)
            {
                const NoteM* skAvant = nullptr;
                for (size_t q = o.size(); q-- > 0;)
                    if (o[q].squelette)
                    {
                        skAvant = &o[q];
                        break;
                    }
                const NoteM* skApres = nullptr;
                for (size_t q = i + 1; q < notes.size() && skApres == nullptr; ++q)
                    if (notes[q].squelette)
                        skApres = &notes[q];
                const int orne = retard && z == 0 ? p : appuis[z - (retard ? 1 : 0)];
                const double dOrne = retard && z == 0 ? prec.debut : nt.debut;
                const bool faute = (skAvant != nullptr && ! fauteEntre (*x.systeme, basseA (c, skAvant->debut), basseA (c, milieu), skAvant->h, S).empty())
                                   || (skApres != nullptr && ! fauteEntre (*x.systeme, basseA (c, milieu), basseA (c, skApres->debut), S, skApres->h).empty())
                                   || ! fauteEntre (*x.systeme, basseA (c, dOrne), basseA (c, milieu), orne, S).empty();
                if (faute)
                {
                    o.push_back (nt);
                    continue;
                }
            }
            if (retard && z == 0)
            {
                prec.fin = milieu;
                const std::string texte = "retard prepare, tenu sur le temps fort, resolu sur " + nomHauteur (x, S, nt.k)
                                          + (p > S ? " (suspension)" : " (retardation)");
                // Une note du squelette garde sa regle ; une note de temps faible devient le retard.
                prec.raison = prec.squelette ? prec.raison + " ; melodie-ornement : " + texte
                                             : "melodie-ornement : " + nomHauteur (x, p, nt.k) + ", " + texte;
            }
            else
            {
                const int a = appuis[z - (retard ? 1 : 0)];
                o.push_back ({ nt.debut, milieu, a, nt.k, false,
                               "melodie-ornement : " + nomHauteur (x, a, nt.k) + ", appoggiature (temps fort), resolue sur " + nomHauteur (x, S, nt.k) });
            }
            nt.debut = milieu;
            o.push_back (nt);
        }
        notes = std::move (o);
    }

    // Etape ZM. La fin de chaque phrase (sa derniere note garde sa duree : fin longue, regle melodie-cadence).
    const auto finDePhrase = [&] (const NoteM& nt)
    {
        for (const auto& ph : phrases)
            if (nt.debut < ph.m1 * temps - epsilon && nt.fin > ph.m1 * temps - epsilon)
                return true;
        return false;
    };

    // Notes de passage ajoutees (regle melodie-passage) : entre deux notes qui se touchent, a une tierce ou une quarte
    // (une ou deux notes du mode entre elles), la fin de la premiere se remplit de notes de passage, d'une croche a un
    // temps chacune. Jamais une faute avec la basse vers la note d'arrivee.
    if (r.passage > 0.0)
    {
        std::vector<NoteM> o;
        for (size_t i = 0; i < notes.size(); ++i)
        {
            auto nt = notes[i];
            // La derniere note d'une phrase garde sa fin longue (regle melodie-cadence).
            if (i + 1 >= notes.size() || std::abs (nt.fin - notes[i + 1].debut) > epsilon || finDePhrase (nt))
            {
                o.push_back (nt);
                continue;
            }
            const NoteM& B = notes[i + 1];
            // Une appoggiature s'aborde par saut : son saut reste.
            if (B.raison.find ("appoggiature") != std::string::npos)
            {
                o.push_back (nt);
                continue;
            }
            std::vector<int> entre;
            const int pas = B.h > nt.h ? 1 : -1;
            for (int h = nt.h + pas; h != B.h && std::abs (h - nt.h) < 7; h += pas)
                if (dans (x.gamme, h))
                    entre.push_back (h);
            const bool intervalle = std::abs (B.h - nt.h) >= 3 && std::abs (B.h - nt.h) <= 5;
            const double duree = nt.fin - nt.debut;
            const size_t nb = entre.size();
            // Etape AC : les notes de passage restent au-dessus de la voix haute des accords (regle melodie-registre).
            bool sous = false;
            for (int h : entre)
                sous = sous || ! dessus (nt.k, h) || ! dessus (B.k, h);
            if (! intervalle || nb < 1 || nb > 2 || duree < static_cast<double> (nb) - epsilon || entre.front() < lo - 2
                || entre.back() > std::max (hi, std::max (nt.h, B.h)) + 2 || sous)
            {
                o.push_back (nt);
                continue;
            }
            const Cle cle { rec.graine, roleMelodie, static_cast<std::uint32_t> (c.sectionDe[nt.k]), static_cast<std::uint32_t> (nt.k),
                            static_cast<std::uint32_t> (std::lround (nt.debut * 2.0)), Usage::melodiePassage };
            if (! (tirer (cle).unite() < r.passage))
            {
                o.push_back (nt);
                continue;
            }
            // Elles prennent la fin de la note, un temps chacune au plus et la moitie de la note en tout : sur une
            // ronde, le 4e temps ; sur une noire, la croche du "et". Jamais sur un temps fort.
            const double part = duree / 2.0 / static_cast<double> (nb) >= 1.0 - epsilon ? 1.0 : 0.5;
            const double milieu = nt.fin - part * static_cast<double> (nb);
            bool fortTouche = milieu < nt.debut + epsilon;
            for (size_t q = 0; q < nb; ++q)
            {
                const double t = milieu + part * static_cast<double> (q);
                const double dansMesure = t - std::floor (t / temps + epsilon) * temps;
                const double dansCase = t - std::floor (t / npc + epsilon) * npc;
                fortTouche = fortTouche || std::abs (dansMesure) < epsilon || std::abs (dansCase) < epsilon
                             || (temps == 4 && std::abs (dansMesure - 2.0) < epsilon);
            }
            if (fortTouche)
            {
                o.push_back (nt);
                continue;
            }
            if (! fusion && ! fauteEntre (*x.systeme, basseA (c, milieu + part * static_cast<double> (nb - 1)), basseA (c, B.debut), entre.back(), B.h).empty())
            {
                o.push_back (nt);
                continue;
            }
            const double finNote = nt.fin;
            nt.fin = milieu;
            o.push_back (nt);
            for (size_t q = 0; q < nb; ++q)
            {
                const size_t kq = std::min (n - 1, static_cast<size_t> (std::floor ((milieu + part * static_cast<double> (q)) / npc + epsilon)));
                o.push_back ({ milieu + part * static_cast<double> (q), q + 1 == nb ? finNote : milieu + part * static_cast<double> (q + 1),
                               entre[q], kq, false,
                               "melodie-passage : " + nomHauteur (x, entre[q], kq) + ", note de passage de " + nomHauteur (x, nt.h, nt.k) + " a "
                                   + nomHauteur (x, B.h, B.k) });
            }
        }
        notes = std::move (o);
    }

    // Silences (regle melodie-silences) : une note d'au moins un temps ne dure que sa premiere moitie, sauf la derniere
    // note d'une phrase.
    if (r.silences > 0.0)
        for (size_t i = 0; i < notes.size(); ++i)
        {
            auto& nt = notes[i];
            // La preparation d'un retard reste tenue (le retard est cette note prolongee).
            if (i + 1 < notes.size() && notes[i + 1].raison.find ("retard") != std::string::npos)
                continue;
            // Un retard ou une appoggiature garde sa duree : il se resout sur la note qui suit.
            if (nt.fin - nt.debut < 1.0 - epsilon || finDePhrase (nt) || nt.raison.find ("retard") != std::string::npos
                || nt.raison.find ("appoggiature") != std::string::npos)
                continue;
            const Cle cle { rec.graine, roleMelodie, static_cast<std::uint32_t> (c.sectionDe[nt.k]), static_cast<std::uint32_t> (nt.k),
                            static_cast<std::uint32_t> (std::lround (nt.debut * 4.0)), Usage::melodieSilence };
            if (tirer (cle).unite() < r.silences)
            {
                nt.fin = nt.debut + (nt.fin - nt.debut) / 2.0;
                nt.raison += " ; melodie-silences : la seconde moitie se tait";
            }
        }

    // Notes liees (regle melodie-liees) : deux memes notes qui se touchent n'en font qu'une. Une note du squelette garde
    // sa raison (le critique la reconnait).
    if (r.liees)
    {
        std::vector<NoteM> o;
        for (const auto& nt : notes)
        {
            // Pas par-dessus la fin d'une phrase (la respiration reste), ni d'un temps faible vers une note du squelette
            // (le critique juge le squelette a sa date).
            // Etape AC : une note qui devient longue (au moins un temps) reste au-dessus de la voix haute de son accord.
            if (! o.empty() && o.back().h == nt.h && std::abs (o.back().fin - nt.debut) < epsilon && ! finDePhrase (o.back())
                && (o.back().squelette || ! nt.squelette) && (nt.fin - o.back().debut < 1.0 - epsilon || dessus (o.back().k, nt.h)))
            {
                auto& a = o.back();
                a.fin = nt.fin;
                a.raison += " ; melodie-liees : liee a la meme note qui suit";
                continue;
            }
            o.push_back (nt);
        }
        notes = std::move (o);
    }

    // Glide (regle melodie-glide) : deux notes differentes qui se touchent se chevauchent d'une triple croche (au plus la
    // moitie de la suivante), pour qu'un synthe mono en mode legato glisse de l'une a l'autre.
    if (r.glide)
        for (size_t i = 0; i + 1 < notes.size(); ++i)
            if (notes[i].h != notes[i + 1].h && std::abs (notes[i].fin - notes[i + 1].debut) < epsilon)
            {
                notes[i].fin = notes[i + 1].debut + std::min (0.125, (notes[i + 1].fin - notes[i + 1].debut) / 2.0);
                notes[i].raison += " ; melodie-glide : chevauche la suivante";
            }

    // Etape AC : dynamique de phrase (regle melodie-dynamique). En decibels autour du sommet de la phrase :
    // - arche de la phrase : crescendo vers le sommet puis diminuendo, en parabole (regle Phrase arch du systeme KTH,
    //   speech.kth.se, lu le 2026-12-05), de -4 dB aux bords a 0 au sommet (amplitude SUPPOSE) ;
    // - plus aigu, plus fort : 3 dB par octave autour du milieu de la fenetre (regle High loud, Friberg 1991, DPC 1B) ;
    // - temps fort : +1,5 dB (SUPPOSE).
    // Velocite = 90 x 10^(dB/40) (90 : a peine au-dessus de 85, la force de reference des lignes que le plugin et l'export
    // rapportent a la velocite du role ; relation velocite et niveau la plus repandue chez les synthes, SUPPOSE), bornee a 66..110 (sous
    // 66, la portee la dessinerait en note fantome). Aucun hasard : meme recette, memes velocites.
    const double milieu = (lo + hi) / 2.0;
    const double ln10 = 2.302585092994045684;
    for (const auto& nt : notes)
    {
        double u = 0.0;
        for (const auto& ph : phrases)
            if (nt.debut >= ph.m0 * temps - epsilon && nt.debut < ph.m1 * temps - epsilon)
                u = placeDans (ph, nt.debut);
        const double e = u <= placeSommet ? (u - placeSommet) / placeSommet : (u - placeSommet) / (1.0 - placeSommet);
        double db = -4.0 * e * e;
        db += 3.0 * (nt.h - milieu) / 12.0;
        const double dansMesure = nt.debut - std::floor (nt.debut / temps + epsilon) * temps;
        const double dansCase = nt.debut - std::floor (nt.debut / npc + epsilon) * npc;
        if (std::abs (dansMesure) < epsilon || std::abs (dansCase) < epsilon || (temps == 4 && std::abs (dansMesure - 2.0) < epsilon))
            db += 1.5;
        const int force = std::clamp (static_cast<int> (std::lround (90.0 * exponentielle (db / 40.0 * ln10))), 66, 110);
        poser (l, nt.debut, nt.fin, nt.h, force, nt.raison);
    }
    l.verdicts = critiquerMelodie (base, c, l);
    return l;
}

std::vector<RepereForme> reperesForme (const Composition& c, const ReglagesMelodie& r)
{
    std::vector<RepereForme> v;
    if (! c)
        return v;
    const Recette& rec = c.recette;
    const int temps = std::max (1, rec.temps);
    const int phrase = std::max (1, r.phrase);
    const char* lettres = lettresDeForme (r.forme);
    const bool parts = r.forme != FormePhrase::egale && r.forme != FormePhrase::melangee;
    int m0 = 0;
    for (size_t s = 0; s < rec.sections.size(); ++s)
    {
        const int ms = rec.sections[s].mesures;
        int longueurAvant = -1;
        for (int j = 0; j * phrase < ms; ++j)
        {
            const int a = m0 + j * phrase, b = m0 + std::min (ms, (j + 1) * phrase);
            const int longueur = b - a;
            // Regle melodie-repetition : la seconde phrase d'une paire, de meme longueur, reprend la premiere (a').
            const bool reprise = j % 2 == 1 && longueur == longueurAvant;
            int partAvant = -1;
            for (int m = a; m < b; ++m)
            {
                const int part = parts ? partDeMesure (r.forme, m - a, longueur) : 0;
                if (m != a && part == partAvant)
                    continue;
                // Sentence : la continuation (s s) est une seule part, ecrite une fois.
                if (m != a && partAvant >= 0 && lettres[part] == 's' && lettres[partAvant] == 's')
                {
                    partAvant = part;
                    continue;
                }
                RepereForme x;
                x.date = static_cast<double> (m) * temps;
                x.debutPhrase = m == a;
                x.reprise = x.debutPhrase && reprise;
                const char l = parts ? lettres[part] : 0;
                x.lettre = l == 's' ? 'b' : l; // sentence : presentation a a, continuation b
                x.mesures = 0;
                v.push_back (x);
                partAvant = part;
            }
            longueurAvant = longueur;
        }
        m0 += ms;
    }
    // La longueur de chaque repere, jusqu'au suivant (le dernier : jusqu'a la fin de la piece).
    int total = 0;
    for (const auto& sec : rec.sections)
        total += sec.mesures;
    for (size_t i = 0; i < v.size(); ++i)
    {
        const double fin = i + 1 < v.size() ? v[i + 1].date : static_cast<double> (total) * temps;
        v[i].mesures = static_cast<int> (std::lround ((fin - v[i].date) / temps));
    }
    return v;
}

//==============================================================================
// Nappe (etape AN de la chaine 6 ; regles nappe-disposition, nappe-conduite, nappe-motif, nappe-registre).
const char* nomOuverture (OuvertureNappe o)
{
    switch (o)
    {
        case OuvertureNappe::serree: return "serree";
        case OuvertureNappe::ouverte: return "ouverte";
        case OuvertureNappe::large: return "large";
    }
    return "?";
}

const char* nomMotifNappe (MotifNappe m)
{
    switch (m)
    {
        case MotifNappe::tenue: return "tenue";
        case MotifNappe::accord: return "accord";
        case MotifNappe::mesure: return "mesure";
    }
    return "?";
}

const char* nomPlace (PlaceNappe p)
{
    return p == PlaceNappe::dessus ? "dessus" : "autour";
}

namespace
{
// Les dispositions candidates d'un accord : "sons" = ses classes (la fondamentale d'abord), n voix. Position serree a
// partir de chaque son, la plus basse dans [plancher, plancher + 12), puis l'ouverture ; gardees si elles tiennent dans
// [bas, haut]. Triees du grave a l'aigu. Ordre fixe (son de depart, du plus grave au plus aigu) : meme entree, meme sortie.
std::vector<std::vector<int>> candidatsNappe (const std::vector<int>& sons, int n, OuvertureNappe ouverture, int plancher, int bas, int haut)
{
    std::vector<std::vector<int>> c;
    const int m = static_cast<int> (sons.size());
    if (m == 0)
        return c;
    // Les classes rangees en montant depuis la fondamentale (empilement par tierces dans un accord en etat fondamental).
    std::vector<int> rel;
    for (int s : sons)
        rel.push_back (classe12 (s - sons[0]));
    std::sort (rel.begin(), rel.end());
    rel.erase (std::unique (rel.begin(), rel.end()), rel.end());
    const int k = static_cast<int> (rel.size());
    for (int depart = 0; depart < k; ++depart)
    {
        // La premiere hauteur de cette classe dans [plancher, plancher + 12).
        int h = plancher + classe12 (sons[0] + rel[static_cast<size_t> (depart)] - plancher);
        std::vector<int> v { h };
        for (int i = 1; i < n; ++i)
        {
            const int cl = classe12 (sons[0] + rel[static_cast<size_t> ((depart + i) % k)]);
            int x = v.back() + 1;
            while (classe12 (x) != cl)
                ++x;
            v.push_back (x);
        }
        // Ouverture : rangs comptes depuis le haut (1 = la voix du haut). Avec plus de voix que de sons, la voix a
        // descendre peut retomber sur sa doublure (unisson) : on essaie alors la suivante vers le bas (drop 3, drop 2 + 5...),
        // dans un ordre fixe, et on garde la premiere qui ne fait pas d'unisson.
        std::vector<std::vector<int>> essais;
        if (ouverture == OuvertureNappe::serree)
            essais = { {} };
        else if (ouverture == OuvertureNappe::ouverte)
            essais = { { 2 }, { 3 }, { 4 } };
        else if (n >= 4)
            essais = { { 2, 4 }, { 2, 5 }, { 3, 5 }, { 2, 6 }, { 3, 6 } };
        else
            essais = { { 1, 3 } };
        std::vector<int> retenue;
        for (const auto& rangs : essais)
        {
            auto w = v;
            for (int rang : rangs)
                if (const int i = static_cast<int> (w.size()) - rang; i >= 0)
                    w[static_cast<size_t> (i)] -= 12;
            std::sort (w.begin(), w.end());
            if (std::adjacent_find (w.begin(), w.end()) == w.end())
            {
                retenue = std::move (w);
                break;
            }
        }
        if (retenue.empty())
            continue; // aucune ouverture sans unisson a partir de ce son
        v = std::move (retenue);
        if (v.front() >= bas && v.back() <= haut)
            c.push_back (std::move (v));
    }
    return c;
}

int deplacementNappe (const std::vector<int>& a, const std::vector<int>& b)
{
    int d = 0;
    for (size_t i = 0; i < a.size() && i < b.size(); ++i)
        d += std::abs (a[i] - b[i]);
    return d;
}
}

std::vector<std::vector<int>> dispositionsNappe (const Base& base, const Composition& c, const ReglagesNappe& r, std::string* erreur)
{
    const auto echec = [erreur] (const std::string& e) { if (erreur != nullptr) *erreur = e; return std::vector<std::vector<int>> {}; };
    if (! c)
        return echec (c.erreur);
    const auto x = contexteDe (base, c);
    if (! x.erreur.empty())
        return echec (x.erreur);
    if (r.voix < voixNappeMin || r.voix > voixNappeMax)
        return echec ("champ \"roles.nappe.voix\" : attendu 3 a 6");
    const int n = static_cast<int> (c.accords.size());
    if (n == 0 || c.realisation.hauteurs.size() != static_cast<size_t> (n))
        return echec ("nappe : aucun accord");
    // Registre (regle nappe-registre) : la position serree commence entre plancher et plancher + 11 ; la nappe tient dans
    // [bas, haut] et la conduite la tire vers "centre" (moyenne des voix). Autour : centre mi4 (64), au-dessus de sol2
    // (43, sous lequel elle brouillerait la basse) ; Dessus : une octave plus haut.
    const int octave = r.place == PlaceNappe::dessus ? 12 : 0;
    const int centre = 64 + octave;
    const int bas = 43 + octave, haut = 88 + octave;
    std::vector<std::vector<std::vector<int>>> cand (static_cast<size_t> (n));
    for (int k = 0; k < n; ++k)
    {
        const auto ks = static_cast<size_t> (k);
        // Les sons : ceux de l'accord (contexte), fondamentale d'abord ; la realisation ne les change pas (une quinte
        // omise par les accords revient dans la nappe : elle a ses propres voix).
        std::vector<int> sons { x.fondamentale[ks] };
        for (int s : x.sons[ks])
            if (s != x.fondamentale[ks])
                sons.push_back (s);
        // Un plancher par octave : chaque depart, a chaque octave du registre (sans doublon).
        for (int plancher = bas - 12; plancher <= haut - 12; plancher += 12)
        {
            for (auto& v : candidatsNappe (sons, r.voix, r.ouverture, plancher, bas, haut))
                if (std::find (cand[ks].begin(), cand[ks].end(), v) == cand[ks].end())
                    cand[ks].push_back (std::move (v));
        }
        if (cand[ks].empty())
            return echec ("nappe : aucune disposition de l'accord " + std::to_string (k + 1) + " dans le registre");
    }
    // Cout d'une disposition seule : l'ecart de sa moyenne au centre (en demi-tons, departage de la conduite).
    const auto registre = [centre] (const std::vector<int>& v)
    {
        double s = 0.0;
        for (int h : v)
            s += h;
        return static_cast<int> (std::lround (std::abs (s / static_cast<double> (v.size()) - centre)));
    };
    // Plus court chemin exact (regle nappe-conduite) : cout = deplacement x 4 + registre (la conduite d'abord). En boucle,
    // on essaie chaque depart et on ajoute le retour au premier accord.
    const bool boucle = c.recette.boucle && n > 1;
    constexpr long long infini = std::numeric_limits<long long>::max() / 4;
    std::vector<int> meilleur;
    long long meilleurCout = infini;
    const size_t departs = boucle ? cand[0].size() : 1;
    for (size_t d0 = 0; d0 < departs; ++d0)
    {
        std::vector<std::vector<long long>> cout (static_cast<size_t> (n));
        std::vector<std::vector<int>> prec (static_cast<size_t> (n));
        for (int k = 0; k < n; ++k)
        {
            const auto ks = static_cast<size_t> (k);
            cout[ks].assign (cand[ks].size(), infini);
            prec[ks].assign (cand[ks].size(), -1);
        }
        for (size_t j = 0; j < cand[0].size(); ++j)
            if (! boucle || j == d0)
                cout[0][j] = registre (cand[0][j]);
        for (int k = 1; k < n; ++k)
        {
            const auto ks = static_cast<size_t> (k);
            for (size_t j = 0; j < cand[ks].size(); ++j)
                for (size_t i = 0; i < cand[ks - 1].size(); ++i)
                {
                    if (cout[ks - 1][i] >= infini)
                        continue;
                    const long long v = cout[ks - 1][i] + 4LL * deplacementNappe (cand[ks - 1][i], cand[ks][j]) + registre (cand[ks][j]);
                    if (v < cout[ks][j])
                    {
                        cout[ks][j] = v;
                        prec[ks][j] = static_cast<int> (i);
                    }
                }
        }
        const auto ns = static_cast<size_t> (n - 1);
        for (size_t j = 0; j < cand[ns].size(); ++j)
        {
            if (cout[ns][j] >= infini)
                continue;
            const long long v = cout[ns][j] + (boucle ? 4LL * deplacementNappe (cand[ns][j], cand[0][d0]) : 0);
            if (v < meilleurCout)
            {
                meilleurCout = v;
                meilleur.assign (static_cast<size_t> (n), 0);
                int jj = static_cast<int> (j);
                for (int k = n - 1; k >= 0; --k)
                {
                    meilleur[static_cast<size_t> (k)] = jj;
                    jj = k > 0 ? prec[static_cast<size_t> (k)][static_cast<size_t> (jj)] : jj;
                }
            }
        }
    }
    if (meilleur.empty())
        return echec ("nappe : aucune conduite");
    std::vector<std::vector<int>> v;
    for (int k = 0; k < n; ++k)
        v.push_back (cand[static_cast<size_t> (k)][static_cast<size_t> (meilleur[static_cast<size_t> (k)])]);
    return v;
}

LigneRole composerNappe (const Base& base, const Composition& c, const ReglagesNappe& r)
{
    LigneRole l;
    std::string e;
    const auto disp = dispositionsNappe (base, c, r, &e);
    if (disp.empty())
    {
        l.erreur = e.empty() ? "nappe : rien a jouer" : e;
        return l;
    }
    const Recette& rec = c.recette;
    const double npc = noiresParCaseDe (rec);
    const double mesure = r.mesure > epsilon ? r.mesure : static_cast<double> (rec.temps);
    const int n = static_cast<int> (disp.size());
    const int voix = r.voix;
    // Motif (regle nappe-motif). Tenue : une voix qui garde sa hauteur d'un accord au suivant tient (une seule note) ;
    // le cycle ne se lie pas a lui-meme (il se rejoue). Accord, Mesure : reattaque, avec une respiration avant ; une case
    // qui continue l'accord d'avant (r.suite, plugin) ne reattaque pas, sauf a une barre en Par mesure.
    std::vector<int> ouverte (static_cast<size_t> (voix), -1); // rang de la derniere note de chaque voix
    int tenues = 0;
    const auto finDe = [] (double a, double b) { return b - std::min (respirationNappe, (b - a) * 0.25); };
    const auto surBarre = [mesure] (double t) { return mesure > epsilon && std::abs (t / mesure - std::round (t / mesure)) < 1.0e-6; };
    for (int k = 0; k < n; ++k)
    {
        const double t0 = k * npc, t1 = t0 + npc;
        const auto& d = disp[static_cast<size_t> (k)];
        const bool suite = k > 0 && static_cast<size_t> (k) < r.suite.size() && r.suite[static_cast<size_t> (k)] != 0;
        // Les segments de la case : la case entiere, ou ses mesures (barres comptees depuis le debut).
        std::vector<std::pair<double, double>> segments;
        if (r.motif == MotifNappe::mesure && mesure > epsilon)
        {
            double a = t0;
            while (a < t1 - epsilon)
            {
                const double barre = (std::floor (a / mesure + 1.0e-6) + 1.0) * mesure;
                const double b = std::min (t1, barre);
                segments.push_back ({ a, b });
                a = b;
            }
        }
        else
            segments.push_back ({ t0, t1 });
        for (int v = 0; v < voix && v < static_cast<int> (d.size()); ++v)
        {
            const auto vs = static_cast<size_t> (v);
            const int h = d[vs];
            const bool memeNote = k > 0 && ouverte[vs] >= 0 && l.notes[static_cast<size_t> (ouverte[vs])].hauteur == h;
            if (r.motif == MotifNappe::tenue)
            {
                if (memeNote)
                {
                    l.notes[static_cast<size_t> (ouverte[vs])].fin = t1;
                    ++tenues;
                    continue;
                }
                ouverte[vs] = static_cast<int> (l.notes.size());
                l.notes.push_back ({ t0, t1, v, h, forceNappe });
                l.raisons.push_back ("nappe-conduite : voix " + std::to_string (v + 1) + ", accord " + std::to_string (k + 1));
                continue;
            }
            for (size_t j = 0; j < segments.size(); ++j)
            {
                const auto [a, b] = segments[j];
                const bool continuer = j == 0 && suite && memeNote && (r.motif == MotifNappe::accord || ! surBarre (a));
                if (continuer)
                {
                    auto& prec = l.notes[static_cast<size_t> (ouverte[vs])];
                    prec.fin = finDe (prec.debut, b);
                    continue;
                }
                ouverte[vs] = static_cast<int> (l.notes.size());
                l.notes.push_back ({ a, finDe (a, b), v, h, forceNappe });
                l.raisons.push_back ("nappe-motif : " + std::string (nomMotifNappe (r.motif)) + ", voix " + std::to_string (v + 1));
            }
        }
    }
    std::vector<size_t> ordre (l.notes.size());
    for (size_t i = 0; i < ordre.size(); ++i)
        ordre[i] = i;
    std::stable_sort (ordre.begin(), ordre.end(), [&l] (size_t a, size_t b) {
        return std::tie (l.notes[a].debut, l.notes[a].voix) < std::tie (l.notes[b].debut, l.notes[b].voix);
    });
    LigneRole triee;
    for (size_t i : ordre)
    {
        triee.notes.push_back (l.notes[i]);
        triee.raisons.push_back (l.raisons[i]);
    }
    triee.remarques.push_back ("nappe : " + std::to_string (voix) + " voix, ouverture " + nomOuverture (r.ouverture) + ", motif "
                               + nomMotifNappe (r.motif) + ", place " + nomPlace (r.place)
                               + (r.motif == MotifNappe::tenue ? ", " + std::to_string (tenues) + " notes communes tenues" : std::string()));
    return triee;
}

// --- Etape AO : contrechant (regles contrechant-*) ---

const char* nomJeuContrechant (JeuContrechant j)
{
    switch (j)
    {
        case JeuContrechant::longues: return "longues";
        case JeuContrechant::complementaire: return "complementaire";
        case JeuContrechant::reponse: return "reponse";
    }
    return "complementaire";
}

const char* nomPlaceContrechant (PlaceContrechant p) { return p == PlaceContrechant::dessus ? "dessus" : "dessous"; }

namespace
{
// La note de la melodie qui sonne a la date t (debut <= t < fin), -1 : silence.
int melodieA (const LigneRole& m, double t)
{
    int h = -1;
    for (const auto& n : m.notes)
    {
        if (n.debut > t + epsilon)
            break;
        if (n.fin > t + epsilon)
            h = n.hauteur;
    }
    return h;
}

// Une attaque du contrechant : date, fin, case, temps fort.
struct AttaqueC
{
    double t = 0.0, fin = 0.0;
    size_t k = 0;
    bool fort = false;
    bool changement = false; // debut d'une case (changement d'accord)
};

// Les attaques du jeu choisi (regle contrechant-rythme), triees, chacune jusqu'a la suivante (ou la fin de sa zone).
std::vector<AttaqueC> attaquesContrechant (const Composition& c, const ReglagesContrechant& r, bool& replie)
{
    replie = false;
    const Recette& rec = c.recette;
    const double npc = noiresParCaseDe (rec);
    const size_t n = c.accords.size();
    const double total = static_cast<double> (n) * npc;
    const double mesure = static_cast<double> (std::max (1, rec.temps));
    const auto& m = c.melodie;
    const bool avecMelodie = ! m.notes.empty();
    const auto caseDe = [&] (double t) { return std::min (n - 1, static_cast<size_t> (std::max (0.0, std::floor (t / npc + epsilon)))); };
    const auto debutCase = [&] (double t) { return std::abs (t / npc - std::round (t / npc)) < 1.0e-6; };
    // Temps fort : le debut d'une case, d'une mesure, ou de sa seconde moitie (temps 3 en 4/4).
    const auto fortA = [&] (double t) {
        const double x = std::fmod (t + epsilon, mesure);
        return debutCase (t) || x < 2.0 * epsilon || (rec.temps % 2 == 0 && std::abs (x - mesure / 2.0) < 2.0 * epsilon);
    };
    // Une attaque de la melodie dans [a, b) ?
    const auto melodieAttaque = [&] (double a, double b) {
        for (const auto& x : m.notes)
            if (x.debut >= a - epsilon && x.debut < b - epsilon)
                return true;
        return false;
    };
    std::vector<double> dates;
    std::vector<std::pair<double, double>> zones; // jeu Reponse : ou il peut jouer
    JeuContrechant jeu = r.jeu;
    if (jeu == JeuContrechant::reponse && ! avecMelodie)
        jeu = JeuContrechant::complementaire; // rien a quoi repondre : il complete les accords
    if (jeu == JeuContrechant::reponse)
    {
        // Les zones de reponse : apres le premier temps d'une note de melodie d'au moins deux temps, jusqu'a l'attaque
        // suivante ; et chaque silence d'au moins un temps. Calees sur les temps.
        std::vector<std::pair<double, double>> brutes;
        double avant = 0.0;
        for (const auto& x : m.notes)
        {
            if (x.debut - avant >= 1.0 - epsilon)
                brutes.push_back ({ avant, x.debut });
            avant = std::max (avant, x.fin);
        }
        if (total - avant >= 1.0 - epsilon)
            brutes.push_back ({ avant, total });
        for (size_t i = 0; i < m.notes.size(); ++i)
        {
            const auto& x = m.notes[i];
            const double suivante = i + 1 < m.notes.size() ? m.notes[i + 1].debut : total;
            if (x.fin - x.debut >= 2.0 - epsilon)
                brutes.push_back ({ x.debut + 1.0, suivante });
        }
        for (auto [a, b] : brutes)
        {
            a = std::ceil (a - epsilon);
            if (b - a >= 1.0 - epsilon)
                zones.push_back ({ a, b });
        }
        std::sort (zones.begin(), zones.end());
        for (const auto& [a, b] : zones)
            for (double t = a; t < b - epsilon; t += 1.0)
                if (dates.empty() || t > dates.back() + epsilon)
                    dates.push_back (t);
        if (dates.empty())
        {
            replie = true; // la melodie ne laisse aucune place : notes longues
            jeu = JeuContrechant::longues;
            zones.clear();
        }
    }
    if (jeu == JeuContrechant::longues)
        for (size_t k = 0; k < n; ++k)
            dates.push_back (static_cast<double> (k) * npc);
    else if (jeu == JeuContrechant::complementaire)
        for (double t = 0.0; t < total - epsilon; t += 1.0)
            if (debutCase (t) || ! avecMelodie || ! melodieAttaque (t, t + 1.0))
                dates.push_back (t);
    std::vector<AttaqueC> a;
    for (size_t i = 0; i < dates.size(); ++i)
    {
        AttaqueC x;
        x.t = dates[i];
        x.k = caseDe (x.t);
        x.fort = fortA (x.t);
        x.changement = debutCase (x.t);
        x.fin = i + 1 < dates.size() ? dates[i + 1] : total;
        if (! zones.empty()) // Reponse : la note s'arrete au bout de sa zone (la melodie reprend)
            for (const auto& [za, zb] : zones)
                if (x.t >= za - epsilon && x.t < zb - epsilon)
                    x.fin = std::min (x.fin, zb);
        if (x.fin > x.t + epsilon)
            a.push_back (x);
    }
    return a;
}
}

LigneRole composerContrechant (const Base& base, const Composition& c, const ReglagesContrechant& r)
{
    LigneRole l;
    if (! r.ecrite.empty() && phraseJouable (c))
        return jouerPhrase (base, c, r.ecrite, "contrechant", registreContrechantEcrit, registreContrechantEcrit.bas + 7);
    const Contexte x = contexteDe (base, c);
    if (! x.erreur.empty())
    {
        l.erreur = "contrechant : " + x.erreur;
        return l;
    }
    if (c.accords.empty())
    {
        l.erreur = "contrechant : rien a jouer";
        return l;
    }
    bool replie = false;
    const auto att = attaquesContrechant (c, r, replie);
    if (att.empty())
    {
        l.erreur = "contrechant : aucune attaque";
        return l;
    }
    const auto& m = c.melodie;
    const bool avecMelodie = ! m.notes.empty();
    // Registre (regle contrechant-registre) : autour de la mediane de la melodie, une octave plus bas (Dessous) ou une
    // quinte plus haut (Dessus) ; sans melodie, do4 ou sol5. Fenetre de 18 demi-tons, jamais sous sol2 (la basse).
    int centre = r.place == PlaceContrechant::dessus ? 79 : 60;
    if (avecMelodie)
    {
        std::vector<int> h;
        for (const auto& n : m.notes)
            h.push_back (n.hauteur);
        std::nth_element (h.begin(), h.begin() + static_cast<long> (h.size() / 2), h.end());
        centre = h[h.size() / 2] + (r.place == PlaceContrechant::dessus ? 7 : -12);
    }
    centre = std::clamp (centre, 52, 91);
    const int bas = std::max (43, centre - 9), haut = std::min (100, centre + 9);
    const double contraire = std::clamp (r.contraire, 0.0, 1.0);
    const size_t N = att.size();
    // Les hauteurs candidates de chaque attaque : sons de l'accord, et sur un temps faible les notes de la gamme.
    std::vector<std::vector<int>> cand (N);
    std::vector<int> mel (N, -1), bas_ (N, -1);
    for (size_t i = 0; i < N; ++i)
    {
        const auto& a = att[i];
        for (int p = bas; p <= haut; ++p)
            if (sonDe (x, a.k, p) || (! a.fort && dans (x.gamme, p)))
                cand[i].push_back (p);
        if (cand[i].empty())
            for (int p = bas; p <= haut; ++p)
                if (dans (x.gamme, p))
                    cand[i].push_back (p);
        if (cand[i].empty())
        {
            l.erreur = "contrechant : aucune hauteur possible dans le registre";
            return l;
        }
        if (avecMelodie)
            mel[i] = melodieA (m, a.t + epsilon);
        bas_[i] = basseA (c, a.t + epsilon);
    }
    const bool dessous = r.place == PlaceContrechant::dessous;
    // Cout d'une hauteur seule (regles contrechant-notes-guides, contrechant-registre, contrechant-critique).
    const auto cout1 = [&] (size_t i, int p) {
        const auto& a = att[i];
        double v = 0.05 * std::abs (p - centre);
        const bool son = sonDe (x, a.k, p);
        if (! son)
            v += 1.0; // note de passage ou broderie : seulement sur un temps faible, atteinte et quittee par degre (cout2)
        else
        {
            const int cl = classe12 (p);
            if (cl == x.tierce[a.k] || cl == x.septieme[a.k])
                v -= a.fort ? 1.5 : 0.5; // notes guides
            else if (cl == x.fondamentale[a.k] && a.fort)
                v += 0.6; // la fondamentale : deja dans la basse
        }
        const int mh = mel[i];
        if (mh >= 0)
        {
            if ((dessous && p >= mh) || (! dessous && p <= mh))
                v += 20.0; // croisement ou unisson avec la melodie
            const int d = std::abs (p - mh), ic = d % 12;
            if (ic == 0) v += a.fort ? 4.0 : 2.0;  // doublure a l'octave
            else if (ic == 1 || ic == 11) v += 6.0; // seconde mineure, septieme majeure, neuvieme mineure
            else if (ic == 2) v += 1.5;
            else if (ic == 6) v += 1.0;
            if (d < 3) v += 2.0;   // trop pres : la ligne se confond avec la melodie
            if (d > 19) v += 1.0;  // trop loin : elle ne lui repond plus
        }
        const int b = bas_[i];
        if (b >= 0)
        {
            if (p <= b) v += 20.0;
            else if (p - b < 3) v += 5.0;
        }
        return v;
    };
    const auto cout2 = [&] (size_t i, int q, int p) {
        double v = 0.0;
        const int s = std::abs (p - q);
        if (s == 0) v += 0.3;
        else if (s <= 2) v += 0.0;
        else if (s <= 4) v += 1.2;
        else if (s <= 7) v += 2.5;
        else v += 5.0;
        if (s == 6 || s == 10 || s == 11) v += 3.0; // triton, septiemes : sauts interdits en contrepoint
        // Complementaire, Reponse : une attaque hors d'un changement d'accord est la pour bouger (la melodie tient ou se
        // tait) ; la meme note y serait liee a la precedente et l'attaque perdue.
        if (s == 0 && r.jeu != JeuContrechant::longues && ! att[i].changement)
            v += 3.0;
        if (! sonDe (x, att[i].k, p) && s > 2) v += 6.0; // une note etrangere s'atteint par degre
        if (i >= 1 && ! sonDe (x, att[i - 1].k, q) && s > 2) v += 6.0; // et se quitte par degre
        const int m1 = mel[i - 1], m2 = mel[i];
        if (m1 >= 0 && m2 >= 0)
        {
            const int dm = signe (m2 - m1), dc = signe (p - q);
            if (dm != 0 && dc == -dm) v -= 2.0 * contraire;     // mouvement contraire
            else if (dm != 0 && dc == dm) v += 1.5 * contraire; // mouvement direct
            const auto f = dessous ? fauteEntre (*x.systeme, q, p, m1, m2) : fauteEntre (*x.systeme, m1, m2, q, p);
            if (! f.empty()) v += 30.0;
            // Quinte ou octave directe (atteinte par mouvement direct) : evitee (Open Music Theory)
            const int ic = std::abs (p - m2) % 12;
            if (dm != 0 && dc == dm && (ic == 0 || ic == 7)) v += 3.0;
        }
        const int b1 = bas_[i - 1], b2 = bas_[i];
        if (b1 >= 0 && b2 >= 0 && ! fauteEntre (*x.systeme, b1, b2, q, p).empty())
            v += 30.0;
        return v;
    };
    // Plus court chemin exact (Viterbi).
    std::vector<std::vector<double>> d (N);
    std::vector<std::vector<int>> pred (N);
    for (size_t i = 0; i < N; ++i)
    {
        d[i].assign (cand[i].size(), 1.0e18);
        pred[i].assign (cand[i].size(), -1);
        for (size_t j = 0; j < cand[i].size(); ++j)
        {
            const double u = cout1 (i, cand[i][j]);
            if (i == 0)
            {
                d[i][j] = u;
                continue;
            }
            for (size_t q = 0; q < cand[i - 1].size(); ++q)
            {
                const double v = d[i - 1][q] + cout2 (i, cand[i - 1][q], cand[i][j]) + u;
                if (v < d[i][j])
                {
                    d[i][j] = v;
                    pred[i][j] = static_cast<int> (q);
                }
            }
        }
    }
    std::vector<int> choix (N, 0);
    {
        size_t j = 0;
        for (size_t q = 1; q < d[N - 1].size(); ++q)
            if (d[N - 1][q] < d[N - 1][j])
                j = q;
        for (size_t i = N; i-- > 0;)
        {
            choix[i] = cand[i][j];
            if (i > 0)
                j = static_cast<size_t> (std::max (0, pred[i][j]));
        }
    }
    // Les notes : une meme hauteur qui suit sans silence est liee (pas rejouee).
    int contraires = 0, directs = 0, guides = 0;
    for (size_t i = 0; i < N; ++i)
    {
        const auto& a = att[i];
        const int p = choix[i];
        if (i > 0 && p == choix[i - 1] && std::abs (l.notes.back().fin - a.t) < epsilon)
        {
            l.notes.back().fin = a.fin;
            continue;
        }
        std::string raison;
        const int cl = classe12 (p);
        if (! sonDe (x, a.k, p))
            raison = "contrechant-mouvement : note de passage";
        else if (cl == x.tierce[a.k] || cl == x.septieme[a.k])
        {
            raison = std::string ("contrechant-notes-guides : ") + (cl == x.tierce[a.k] ? "tierce" : "septieme");
            ++guides;
        }
        else
            raison = "contrechant-notes-guides : son de l'accord";
        if (i > 0 && mel[i - 1] >= 0 && mel[i] >= 0)
        {
            const int dm = signe (mel[i] - mel[i - 1]), dc = signe (p - choix[i - 1]);
            if (dm != 0 && dc == -dm) { raison += ", contraire"; ++contraires; }
            else if (dm != 0 && dc == dm) { raison += ", direct"; ++directs; }
            else raison += ", oblique";
        }
        l.notes.push_back ({ a.t, a.fin, 0, p, a.fort ? forceContrechant : forceContrechantFaible });
        l.raisons.push_back (raison);
    }
    l.remarques.push_back ("contrechant : jeu " + std::string (nomJeuContrechant (r.jeu)) + ", place " + nomPlaceContrechant (r.place)
                           + ", " + std::to_string (l.notes.size()) + " notes, " + std::to_string (guides) + " notes guides, "
                           + std::to_string (contraires) + " mouvements contraires et " + std::to_string (directs)
                           + " directs face a la melodie" + (avecMelodie ? "" : " (pas de melodie : ligne de notes guides)"));
    if (replie)
        l.remarques.push_back ("contrechant : la melodie ne laisse aucun silence ni note longue ou repondre, notes longues a la place");
    l.verdicts = critiquerContrechant (base, c, l);
    return l;
}

std::vector<Verdict> critiquerContrechant (const Base& base, const Composition& c, const LigneRole& l)
{
    std::vector<Verdict> v;
    const Contexte x = contexteDe (base, c);
    if (! x.erreur.empty() || l.notes.empty())
        return v;
    const Recette& rec = c.recette;
    const double npc = noiresParCaseDe (rec);
    const double mesure = static_cast<double> (std::max (1, rec.temps));
    const Gravite g = rec.ecriture.texture == Texture::fusion ? Gravite::licence : Gravite::erreur;
    const auto& m = c.melodie;
    const auto caseDe = [&] (double t) { return static_cast<int> (std::floor (t / npc + epsilon)); };
    for (size_t i = 0; i < l.notes.size(); ++i)
    {
        const auto& n = l.notes[i];
        const int k = caseDe (n.debut);
        const int mh = m.notes.empty() ? -1 : melodieA (m, n.debut + epsilon);
        const bool fort = std::abs (n.debut / npc - std::round (n.debut / npc)) < 1.0e-6 || std::fmod (n.debut + epsilon, mesure) < 2.0 * epsilon;
        // Le croisement : la melodie est la voix du haut, sauf si le contrechant est tout entier au-dessus (descant).
        if (mh >= 0)
        {
            if (fort && n.hauteur != mh && std::abs (n.hauteur - mh) % 12 == 0)
                v.push_back ({ "contrechant-critique", Gravite::avertissement, k, -1, -1, "doublure a l'octave de la melodie sur un temps fort" });
            else if (n.hauteur == mh)
                v.push_back ({ "contrechant-critique", Gravite::avertissement, k, -1, -1, "unisson avec la melodie" });
        }
        if (i == 0)
            continue;
        const auto& p = l.notes[i - 1];
        if (! m.notes.empty())
        {
            const int m1 = melodieA (m, p.debut + epsilon), m2 = mh;
            if (m1 >= 0 && m2 >= 0)
            {
                const bool dessous = p.hauteur < m1;
                const auto f = dessous ? fauteEntre (*x.systeme, p.hauteur, n.hauteur, m1, m2) : fauteEntre (*x.systeme, m1, m2, p.hauteur, n.hauteur);
                if (! f.empty())
                    v.push_back ({ "contrechant-critique", g, k, -1, -1, f + " entre le contrechant et la melodie" });
                if ((p.hauteur < m1) != (n.hauteur < m2) && n.hauteur != m2 && p.hauteur != m1)
                    v.push_back ({ "contrechant-critique", Gravite::avertissement, k, -1, -1, "croisement avec la melodie" });
            }
        }
        const int b1 = basseA (c, p.debut + epsilon), b2 = basseA (c, n.debut + epsilon);
        if (const auto f = fauteEntre (*x.systeme, b1, b2, p.hauteur, n.hauteur); ! f.empty())
            v.push_back ({ "contrechant-critique", g, k, -1, -1, f + " entre la basse et le contrechant" });
    }
    return v;
}
}
