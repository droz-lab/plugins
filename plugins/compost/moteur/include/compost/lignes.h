#pragma once

#include "compost/motifs.h"
#include "compost/savoir.h"
#include "compost/voix.h"

#include <cstdint>
#include <string>
#include <vector>

// Lignes liees aux accords (paliers/PALIER-3.md, etape M ; regles basse-* et arpege-* de savoir/regles/lignes.json).
//
// Une ligne part d'une composition deja faite (accords, realisation des voix) et ne change rien a l'harmonie : une
// recette sans section "roles" donne les memes fichiers qu'avant. Methode commune, "cible puis chemin" (Dias et Guedes,
// SMC 2013) : pour chaque case, la note d'arrivee d'abord, puis le chemin jusqu'a la suivante.
//
// Tout est deterministe : le hasard vient de compost::tirer, cle (graine, role, section, case, pas, usage), sans etat.
// Chaque note porte sa raison (l'identifiant d'une regle de la base et ce qu'elle a decide), pour le rapport.
namespace compost
{
struct Composition;

// Jeux de basse, du plus simple au plus dense (regle basse-jeu).
enum class JeuBasse
{
    motif,               // le rythme de la ligne de basse du motif d'accords (0.1.0) ; sans motif : tenue
    tenue,               // la cible tenue toute la case
    pulsee,              // la cible a chaque temps (Yamaha, niveau 1)
    fondamentaleQuinte,  // cible et quinte en alternance, une par temps (basse alternee)
    octaves,             // cible et son octave en croches (octaves disco)
    marchante            // une noire par temps : cible, chemin, approche (walking bass)
};

// La note qui precede une cible (regles basse-approche et basse-approche-corpus).
enum class Approche
{
    aucune,       // pas d'approche : le chemin (sons de l'accord, notes de la gamme) va jusqu'a la cible suivante
    diatonique,   // la note de la gamme juste au-dessus ou au-dessous de la cible
    quinte,       // la quinte de la cible, dessous (arrivee par quarte montante) ou dessus
    chromatique,  // un demi-ton au-dessus ou au-dessous de la cible
    corpus        // tiree avec les poids du corpus FiloBass (walking bass jazz)
};

struct ReglagesBasse
{
    JeuBasse jeu = JeuBasse::motif;
    Approche approche = Approche::aucune;
    bool approcheDonnee = false;          // faux : la valeur par defaut du jeu (diatonique en marchante, sinon aucune)
    Tessiture registre { 28, 55 };        // mi1 a sol3 (regle basse-registre ; borne haute en SUPPOSE)
};

// Ordres d'arpege, chacun defini par une suite d'indices sur les notes triees du grave a l'aigu (regle arpege-ordre).
enum class OrdreArpege
{
    montant,                   // 0 1 ... n-1
    descendant,                // n-1 ... 0
    montantDescendant,         // 0 ... n-1, n-2 ... 1 (extremes joues une fois)
    montantDescendantRepete,   // 0 ... n-1, n-1 ... 0 (extremes repetes)
    convergent,                // n-1 0 n-2 1 ... (de l'exterieur vers le centre)
    divergent,                 // n/2, n/2-1, n/2+1, n/2-2 ... (du centre vers l'exterieur)
    pivotGrave,                // 0 1 0 2 ... 0 n-1
    pivotAigu,                 // n-1 0 n-1 1 ... n-1 n-2
    alberti,                   // 0 n-1 (n-1)/2 n-1 : bas, haut, milieu, haut (0 2 1 2 sur trois notes)
    melange                    // chaque note une fois par tour, ordre rebattu a chaque tour, seme
};

enum class Redemarrage
{
    accord,  // le motif repart au debut a chaque case
    mesure,  // il repart a chaque mesure
    continu, // il ne repart jamais : la position court sur toute la piece
    proche   // a chaque case, il repart de la note la plus proche de la derniere jouee (SUPPOSE : arpege-enchainement)
};

struct ReglagesArpege
{
    OrdreArpege ordre = OrdreArpege::montant;
    double pas = 0.25;          // duree d'un pas en noires (1/16 = 0,25 ; 1/8 triolet = 1/3)
    std::string vitesse = "1/16";
    int octaves = 1;            // 1 a 4 : au tour k, le motif est transpose de k octaves (vers le bas en descendant)
    double gate = 0.8;          // part du pas que dure la note : moins de 1 detache, plus de 1 legato
    Redemarrage redemarrage = Redemarrage::accord;
    int voix = -1;              // -1 : "haut" s'il y a une basse posee, sinon "toutes" ; 0 = toutes, 1 = sans la basse
};

// Ce que la recette demande en plus des accords (section "roles"). Absent : rien de plus, comme avant.
struct Roles
{
    bool basse = false;
    ReglagesBasse reglagesBasse;
    bool arpege = false;
    ReglagesArpege reglagesArpege;

    bool aucun() const { return ! basse && ! arpege; }
};

// Une ligne calculee : ses notes (dates en noires depuis le debut de la piece, voix = 0), la raison de chaque note
// (meme rang), et pour la basse les verdicts du critique sur la ligne posee contre les voix d'accord.
struct LigneRole
{
    std::vector<NoteRythmee> notes;
    std::vector<std::string> raisons;
    std::vector<Verdict> verdicts;
    std::string erreur;

    explicit operator bool() const { return erreur.empty(); }
};

// Hauteur de la cible de chaque case (regle basse-cible) : la classe de la voix grave realisee, a l'octave la plus
// proche de la cible precedente dans le registre ; la premiere au plus pres du milieu du registre. Vide si le
// registre ne contient pas une octave entiere.
std::vector<int> ciblesBasse (const Composition&, const ReglagesBasse&);

// La ligne de basse des cases [debut, fin) (fin = -1 : jusqu'au bout). Une case ne depend que de sa cible, de la
// suivante et de ses tirages : un decoupage different donne les memes notes.
LigneRole ligneDeBasse (const Base&, const Composition&, const ReglagesBasse&, int debut = 0, int fin = -1);

// La suite d'indices d'un tour d'arpege sur n notes (regle arpege-ordre ; melange : tirage du tour "tour").
std::vector<int> ordreArpege (OrdreArpege, int n, std::uint64_t graine = 0, std::uint32_t section = 0, std::uint32_t case_ = 0,
                              std::uint32_t tour = 0);

// L'arpege de toute la piece.
LigneRole arpeger (const Base&, const Composition&, const ReglagesArpege&, bool bassePosee);

// Noms stables des reglages, tels que la recette les ecrit.
const char* nomJeu (JeuBasse);
const char* nomApproche (Approche);
const char* nomOrdre (OrdreArpege);
const char* nomRedemarrage (Redemarrage);

// Approche effective d'un reglage (la valeur par defaut du jeu si la recette ne la donne pas).
Approche approcheDe (const ReglagesBasse&);
}
