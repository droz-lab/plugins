#pragma once

#include "compost/bend.h"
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
    marchante,           // une noire par temps : cible, chemin, approche (walking bass)
    // Etape YB (chaine 5, retour 13 de Fx : couvrir les motifs de basse classiques), au bout de la liste : les valeurs
    // d'avant ne changent pas. Chaque jeu joue un dessin d'une mesure de 4 temps, cale sur la mesure (regle
    // basse-jeu-dessins), coupe a la fin de la case.
    croches,             // la cible en croches (heavy eighths, rock)
    contretemps,         // la cible sur chaque contretemps de croche, rien sur les temps (house, sous le kick)
    pedale,              // la tonique du ton tenue sous tous les accords (pedale : note tenue a travers les harmonies)
    fondamentaleQuinteOctave, // 1-5-8-5, une noire par temps
    arpege135,           // 1-3-5-3, une noire par temps
    poussee,             // temps 1 et 3, et le "et" du 4 qui pousse vers la mesure suivante (pop, ballade)
    reggae,              // rien sur le 1 (drop one) : entree sur la croche qui suit, la quinte sur le "et" du 3
    tumbao,              // les deux contretemps du tresillo : la quinte sur le "et" du 2, la cible suivante au 4
    funk,                // le 1 accentue, octaves fantomes en doubles croches, le "et" du 4 (on the one)
    shuffle,             // boogie : 1 3 5 6 7 6 5 3 en croches ternaires (longue, courte)
    // Etape AG (chaine 6, question 7 de Fx : "la basse merite plus de jeux !"), au bout de la liste : les valeurs d'avant
    // ne changent pas. Dessins d'une mesure de 4 temps, comme ceux de l'etape YB (regle basse-jeu-dessins).
    roulante,            // trance, techno : les seize doubles croches, celle du temps plus douce (sous le kick)
    psytrance,           // les trois doubles croches apres chaque kick, la premiere plus douce (rolling, KBBB)
    pointee,             // croches pointees 3-3-3-3-4 (dotted eighths) : l'elan passe la barre de mesure
    galop,               // metal : une croche et deux doubles croches par temps (gallop, Iron Maiden)
    slap,                // funk slap : le pouce sur la cible, le "pop" a l'octave, des notes etouffees entre
    dub,                 // notes longues et rares : la cible tenue, la quinte grave au 3, une relance au "et" du 4
    drumAndBass,         // notes tenues et syncopees : la cible au 1, rejouee au "et" du 3 (avec le kick a deux pas)
    hipHop,              // 808, boom bap : notes longues sur les kicks types (1, le "a" du 2, le "et" du 3)
    bossa,               // bossa nova : noire pointee et croche, la cible au 1, la quinte au 3 avec sa croche avant
    afrobeat,            // riff court et syncope autour des temps, repete (afrobeat, Fela Kuti, Tony Allen)
    // 0.15.0 : mesure dans les morceaux de Fx (NOTES.md, « D'apres les morceaux de Fx »).
    deuxDoubles          // les deux dernieres doubles croches du temps, le kick respire (psy groovy, acidcore)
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
    bool jeuDonne = false;                // le jeu est ecrit dans la recette (regle batterie-basse-defaut)
    Tessiture registre { 28, 55 };        // mi1 a sol3 (regle basse-registre ; borne haute en SUPPOSE)
    std::string ecrite;                   // identifiant d'une phrase ecrite (regle phrase-lecture) : elle remplace le jeu calcule
    int centre = -1;                      // la premiere cible se pose au plus pres de cette hauteur ; -1 : le milieu du registre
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
    std::string ecrite;                   // identifiant d'une phrase ecrite (regle phrase-lecture) : elle remplace le jeu calcule
    int voix = -1;              // -1 : "haut" s'il y a une basse posee, sinon "toutes" ; 0 = toutes, 1 = sans la basse
};

// Densite rythmique de la melodie (regle melodie-rythme ; question 5 de PALIER-3.md, choix a en SUPPOSE).
enum class DensiteMelodie
{
    blanches, // une note par temps fort (temps 1 et 3 en 4/4, temps 1 en 3/4 et 2/4) et par changement d'accord
    noires,   // une note par temps
    croches,  // une note par temps, et dans chaque demi-mesure (mesure en 2/4 et 3/4) un temps coupe en deux croches
    // Etape ZM (chaine 5, retour 15 de Fx : "densite ronde"), au bout de la liste : les noms d'avant ne changent pas.
    rondes    // une note par mesure (temps 1) et par changement d'accord
};

// Forme rythmique de la phrase (etape ZM, retour 15 de Fx : "faire evoluer phrase pour alterner entre differentes
// durees de notes" ; PALIER-4.md 4.9 ; regle melodie-forme). Chaque lettre couvre une part egale de la phrase et porte
// une densite : a = la densite choisie, b et c = des densites voisines (contraste). La derniere mesure garde sa fin longue.
enum class FormePhrase
{
    egale,     // toute la phrase a la densite choisie (le rythme d'avant)
    ab,        // deux moities, la seconde en contraste
    aaba,      // quatre parts, la troisieme en contraste (forme AABA a l'echelle de la phrase)
    abac,      // quatre parts, deux contrastes differents
    periode,   // a b a b : antecedent et consequent faits de la meme idee et d'une idee contrastante
    sentence,  // a a b b : presentation (idee repetee, un cran plus calme), puis continuation plus rapide (acceleration, Caplin)
    melangee   // chaque mesure tiree autour de la densite choisie, la meme d'une phrase a l'autre d'une paire
};

// Etape AH (regle accents-grille-commune) : la grille d'attaques que la melodie prend (compost/groove.h, calerMelodie).
enum class AccentsMelodie
{
    libre,     // la melodie telle que composee (avant l'etape AH)
    batterie,  // sur les accents de la batterie (kick, caisse claire), en evitant la caisse claire en backbeat
    accords    // sur les attaques des accords (leur motif), en evitant la caisse claire en backbeat
};

struct ReglagesMelodie
{
    DensiteMelodie densite = DensiteMelodie::croches;
    int ambitus = 12;                 // ecart entre la note la plus grave et la plus aigue, en demi-tons (11 a 24)
    int phrase = 4;                   // longueur d'une phrase en mesures (1 a 16 ; regle melodie-phrase)
    Tessiture registre { 60, 84 };    // do4 a do6 (SUPPOSE, PALIER-3.md section 10 ; etape AC : jusqu'a do6 pour chanter au-dessus des accords)
    double ornements = 0.2;           // chance qu'un temps fort eligible porte une appoggiature ou un retard (0 a 1)
    // Etape ZM (chaine 5, retour 15 de Fx). Les valeurs par defaut redonnent la melodie d'avant, a la note pres.
    FormePhrase forme = FormePhrase::egale; // regle melodie-forme
    double passage = 0.0;   // chance qu'un intervalle de tierce ou de quarte entre deux notes se remplisse de notes de
                            // passage, a la fin de la premiere (regle melodie-passage ; 0 a 1)
    double silences = 0.0;  // chance qu'une note d'au moins un temps ne dure que sa premiere moitie (regle melodie-silences)
    bool liees = false;     // deux memes notes qui se suivent sont liees en une seule (regle melodie-liees)
    bool glide = false;     // deux notes differentes qui se suivent se chevauchent un peu : le portamento d'un synthe
                            // mono en mode legato (regle melodie-glide)
    // Etape AE (regle tension-roles) : la fenetre de la melodie part de "elevation" demi-tons plus haut au-dessus des
    // accords (le refrain chante plus haut). 0 : comme avant.
    int elevation = 0;
    // Etape AH : libre = comme avant, a la note pres.
    AccentsMelodie accents = AccentsMelodie::libre;
    std::string ecrite;                   // identifiant d'une phrase ecrite (regle phrase-lecture) : elle remplace le jeu calcule
    // Etape AM (regle melodie-bend) : la molette glisse d'une note a la suivante quand elles se touchent. Ne change pas
    // les notes : seulement les messages de molette de l'export (et du plugin).
    ReglagesBend bend;
};

// Batterie (paliers/PALIER-4.md 7, etape T ; compost/batterie.h).
enum class BasseKick
{
    suit,  // la basse attaque sur les kicks (regle batterie-basse-suit)
    evite, // la basse attaque entre les kicks et se tait au kick (regle batterie-basse-evite)
    libre  // la basse garde son jeu
};

enum class Remplissage
{
    aucun,
    quatre,  // fin de chaque phrase de 4 mesures (comptees depuis le debut de la section)
    huit,    // de 8 mesures
    section  // fin de chaque section
};

struct ReglagesBatterie
{
    std::string patron;              // identifiant d'un patron de la base (choisi par style et densite a la lecture)
    BasseKick basseKick = BasseKick::libre;
    bool basseKickDonne = false;     // faux : celui du patron, ou Libre si la recette choisit le jeu de basse
    Remplissage remplissage = Remplissage::aucun;
    // Etape YB (retour 16 de Fx, d'apres la macro Vitesse de son rack FLX_MIDI : ClipRate, /4 a x4, x1 au centre) : le
    // patron lu plus vite ou plus lentement, cale sur la mesure. 2 : deux fois par mesure ; 0,5 : une mesure du patron
    // sur deux mesures. Le remplissage garde sa vitesse (x1) : c'est une transition. 0,25, 0,5, 1, 2 ou 4.
    double vitesse = 1.0;
    // Etape AG (question 6 b de Fx ; PALIER-4.md 7.3) : les reglages qu'on regle le plus sur une boite a rythmes.
    // Swing : la seconde croche de chaque temps retardee, 0 (droit) a 1 (ternaire, 2:1 ; regle rythme-ternaire), pose a
    // l'export. Force des fantomes : en part de la force d'une attaque (0,35 = 30, la force d'avant ; 0 : muettes).
    // Ouverture du charley : part des contretemps de croche ou le charley ferme devient ouvert (0 : le patron tel quel).
    double swing = 0.0;
    double fantomes = 0.35;
    double ouverture = 0.0;
};

// Nappe (etape AN de la chaine 6 ; regles nappe-* de savoir/regles/lignes.json) : les accords tenus en notes longues,
// voix larges, conduite douce, au-dessus de la basse. Chaque accord est d'abord pose en position serree (n sons de
// l'accord empiles a partir d'un de ses sons, la fondamentale reprise a l'octave quand il y a plus de voix que de
// sons), puis ouvert par "drop" (Hoffmann, Drop 2 and Drop 2+4) ; la conduite choisit, case par case, la disposition qui
// bouge le moins (somme des deplacements des voix triees, Tymoczko 2008), plus court chemin exact, retour au debut
// compris en boucle.
enum class OuvertureNappe
{
    serree,  // position serree : les voix tiennent dans une octave (ou presque)
    ouverte, // drop 2 : la deuxieme voix depuis le haut descend d'une octave
    large    // drop 2 + 4 (a partir de 4 voix ; a 3 voix : 1 et 3, la triade etalee 1-5-10)
};

enum class MotifNappe
{
    tenue,  // chaque voix tient sa note ; une note commune a deux accords voisins est liee (pas rejouee)
    accord, // toutes les voix rejouees a chaque accord (l'enveloppe du synthe repart), une respiration avant le suivant
    mesure  // toutes les voix rejouees a chaque mesure (un accord de plusieurs mesures repart a chaque barre)
};

enum class PlaceNappe
{
    autour, // dans le registre des accords (centre vers mi4)
    dessus  // une octave plus haut (centre vers mi5)
};

struct ReglagesNappe
{
    int voix = 4;                                  // 3 a 6
    OuvertureNappe ouverture = OuvertureNappe::ouverte;
    MotifNappe motif = MotifNappe::tenue;
    PlaceNappe place = PlaceNappe::autour;
    // Pour le plugin (pas dans la recette) : la duree d'une mesure en noires (0 : recette.temps, une case du moteur dure
    // au plus une mesure) ; et, par case, 1 si elle continue l'accord de la case d'avant (accords de plusieurs cases :
    // en Par accord, pas de reattaque a l'interieur d'un accord ; en Par mesure, seulement aux barres).
    double mesure = 0.0;
    std::vector<std::uint8_t> suite;
};
inline constexpr int voixNappeMin = 3, voixNappeMax = 6;
inline constexpr int forceNappe = 72;              // plus douce que les accords (85) : un fond (SUPPOSE, a l'oreille)
inline constexpr double respirationNappe = 0.125;  // en noires : le silence avant une reattaque (SUPPOSE)

// Contrechant (etape AO de la chaine 6 ; regles contrechant-* de savoir/regles/lignes.json) : une seconde ligne qui
// repond a la melodie. Trois idees des sources lues le 06/12 : le rythme complementaire (quand la melodie bouge, le
// contrechant tient une note longue ; quand elle se tait ou tient, il bouge : Nick Ess, "A beginner's guide to
// counter-melodies") ; le mouvement contraire de preference, jamais de quintes ni d'octaves paralleles, pas de
// croisement (Open Music Theory, "First-species counterpoint") ; les notes guides, tierce et septieme de chaque accord,
// qui s'enchainent par notes communes et par degres (LearnJazzStandards, "How to Use Guide-Tones"). Les hauteurs sont
// choisies par un plus court chemin exact (Viterbi) sur toutes les attaques, chaque cout nomme dans la raison.
enum class JeuContrechant
{
    longues,        // une note par accord, la note guide qui bouge le moins (ligne de notes guides)
    complementaire, // une attaque a chaque temps ou la melodie n'attaque pas, et a chaque accord : il tient quand elle bouge
    reponse         // il ne joue que dans les silences et les notes longues de la melodie (questions-reponses)
};

enum class PlaceContrechant
{
    dessous, // sous la melodie, vers une octave plus bas (le fond, comme un cor sous le chant)
    dessus   // au-dessus de la melodie (un descant), vers une quinte plus haut
};

struct ReglagesContrechant
{
    JeuContrechant jeu = JeuContrechant::complementaire;
    PlaceContrechant place = PlaceContrechant::dessous;
    std::string ecrite;                   // identifiant d'une phrase ecrite (regle phrase-lecture) : elle remplace le jeu calcule
    double contraire = 0.6; // poids du mouvement contraire face a la melodie (0 : indifferent, 1 : le plus fort)
};
inline constexpr int forceContrechant = 74;      // sous la melodie (85) et au-dessus de la nappe (72) : SUPPOSE, a l'oreille
inline constexpr int forceContrechantFaible = 66; // une attaque hors des temps forts (SUPPOSE)

// Etape CF (regles fx-*) : la voix FX / Transitions. Des frappes calees sur la forme (fin de partie, break, drop),
// jouees sur une portee rythmique comme la batterie : une hauteur par effet, rangees sur les premiers pads d'un Drum Rack
// (do1 = 36), et une courbe de controle (CC) qui monte avec la montee et retombe apres. Le detail : compost/fx.h.
enum class JeuFx
{
    discret,     // coup inverse avant une partie plus forte, impact a son entree ; rien d'autre
    transitions, // et le bruit montant sur la montee, la retombee apres une partie plus forte, le coup inverse entre parties egales
    plein        // et la montee tenue, le roulement qui double (noires, croches, doubles, triples), le crash de bruit au drop
};
inline constexpr int noteImpact = 36, noteInverse = 37, noteRoulement = 38, noteMontee = 39, noteBruitMontant = 40,
                     noteBruitDescendant = 41;
// Etape DB (chaine 9, regles fx-echo, fx-coupure, fx-descente, fx-balayage) : quatre effets de plus, chacun en option,
// coupe par defaut (tout coupe : les frappes et la courbe de l'etape CF, a la note pres). Pads suivants du Drum Rack.
inline constexpr int noteEcho = 42, noteCoupure = 43, noteDescente = 44, noteBalayage = 45;
struct ReglagesFx
{
    JeuFx jeu = JeuFx::transitions;
    int montee = 4;  // longueur de la montee en mesures (1, 2, 4 ou 8 ; une partie "montee" entiere en est une)
    int numero = 74; // numero du CC de la courbe (0 : aucun ; sinon comme les messages, compost::numeroPermis)
    // Etape DB, hors des jeux (un jeu Discret peut les allumer) :
    bool echo = false;     // frappe 42 sur le dernier temps fort de la derniere mesure de chaque partie
    bool coupure = false;  // derniere mesure avant une partie plus forte : frappe 43 tenue, les roles tons se taisent
    bool descente = false; // frappe 44 (descente de 808) a l'entree d'une partie plus forte, tenue une mesure
    bool balayage = false; // partie de 16 mesures ou plus : frappe 45 tenue 8 mesures toutes les 8, la courbe fait un aller-retour
};

// Ce que la recette demande en plus des accords (section "roles"). Absent : rien de plus, comme avant.
struct Roles
{
    bool basse = false;
    ReglagesBasse reglagesBasse;
    bool arpege = false;
    ReglagesArpege reglagesArpege;
    bool melodie = false;
    ReglagesMelodie reglagesMelodie;
    bool batterie = false;
    ReglagesBatterie reglagesBatterie;
    bool nappe = false;          // etape AN
    ReglagesNappe reglagesNappe;
    bool contrechant = false;    // etape AO
    ReglagesContrechant reglagesContrechant;
    bool fx = false;             // etape CF
    ReglagesFx reglagesFx;

    bool aucun() const { return ! basse && ! arpege && ! melodie && ! batterie && ! nappe && ! contrechant && ! fx; }
};

// Etape AG (regle rythme-ternaire) : le swing de chaque role a l'export, d'apres le ternaire de la piece et le swing de
// la batterie. La basse calee sur le kick (Suit, Evite) prend celui de la batterie.
struct SwingRoles
{
    double accords = 0.0, basse = 0.0, arpege = 0.0, melodie = 0.0, batterie = 0.0, nappe = 0.0, contrechant = 0.0;
};

// Une ligne calculee : ses notes (dates en noires depuis le debut de la piece, voix = 0), la raison de chaque note
// (meme rang), et pour la basse les verdicts du critique sur la ligne posee contre les voix d'accord.
struct LigneRole
{
    std::vector<NoteRythmee> notes;
    std::vector<std::string> raisons;
    std::vector<Verdict> verdicts;
    std::vector<std::string> remarques; // ce que le rapport doit dire (contrainte relachee...)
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

// Registres des phrases ecrites qui n'en ont pas dans leurs reglages (SUPPOSE) : la fondamentale part une quinte au-dessus du bas.
inline constexpr Tessiture registreArpegeEcrit { 41, 77 }, registreContrechantEcrit { 48, 79 };

// Une phrase ecrite (regle phrase-lecture), rejouee en boucle sur toute la piece et calee sur la mesure : chaque degre est
// compte dans le mode depuis la fondamentale de l'accord en cours, posee dans l'octave qui part de "depart" (-1 : la plus
// proche de la cible de la basse). Ce qui sort de "registre" se replie d'une octave. En 4/4 seulement : "jouable" le dit.
bool phraseJouable (const Composition&);
LigneRole jouerPhrase (const Base&, const Composition&, const std::string& id, const std::string& role, const Tessiture& registre, int depart, int centre = -1); // centre : voir ReglagesBasse

// La suite d'indices d'un tour d'arpege sur n notes (regle arpege-ordre ; melange : tirage du tour "tour").
std::vector<int> ordreArpege (OrdreArpege, int n, std::uint64_t graine = 0, std::uint32_t section = 0, std::uint32_t case_ = 0,
                              std::uint32_t tour = 0);

// L'arpege de toute la piece.
LigneRole arpeger (const Base&, const Composition&, const ReglagesArpege&, bool bassePosee);

// La melodie de toute la piece (paliers/PALIER-3.md, etape O ; regles melodie-* de savoir/regles/lignes.json).
// 1. Squelette : une note de l'accord par temps fort et par changement d'accord, tiree par une chaine de Markov du
//    second ordre sous contraintes (Pachet, Roy et Barbieri 2011) : poids = attraction melodique de Lerdahl, biais
//    d'arche, notes guides ; notes imposees (cadences, reprise aa') garanties sans boucle d'essais.
// 2. Temps faibles : sons de l'accord, notes de passage, broderies (Open Music Theory), jamais de chromatisme.
// 3. Temps forts eligibles : appoggiature ou retard, avec la chance "ornements".
// 4. (etape ZM) Notes de passage ajoutees, silences, notes liees, glide, dans cet ordre.
// La basse (posee ou voix grave) sert au critique : quintes et octaves entre temps forts successifs.
LigneRole composerMelodie (const Base&, const Composition&, const ReglagesMelodie&);

// Le critique de la melodie contre la basse (regle melodie-critique) : quintes, octaves et unissons paralleles ou
// consecutifs entre deux notes du squelette successives (temps forts), et entre la derniere note d'un temps faible et
// la note du temps fort qui suit. Les notes du squelette sont celles dont la raison commence par melodie-squelette,
// melodie-cadence ou melodie-repetition. Erreur en texture independantes, licence en fusion.
std::vector<Verdict> critiquerMelodie (const Base&, const Composition&, const LigneRole& melodie);

// Critique "melodie contre accords" (paliers/PALIER-4.md 8.2 ; regles critique-*) : il signale et propose, ne corrige
// rien d'office. Un avis porte sur une note de la melodie (temps fort ou note d'au moins un temps) et une voix d'accord
// qui sonne avec elle (la case de la realisation, sans la voix de la basse posee).
struct Avis
{
    std::string regle;            // critique-doublure, critique-croisement, critique-seconde, critique-densite
    Gravite gravite = Gravite::avertissement;
    int case_ = 0;                // case de l'accord
    double date = 0.0;            // date de la note de melodie, en noires depuis le debut
    int melodie = -1;             // hauteur de la note de melodie
    int accord = -1;              // hauteur de la voix d'accord en cause (-1 : l'ensemble)
    int voix = -1;                // rang de cette voix dans la realisation
    std::string texte;
};

struct Proposition
{
    std::string id;     // accords-octave-bas, voix-elastiques, laisser
    std::string texte;  // ce qu'elle change, en clair
    int avant = 0;      // nombre d'avis avant
    int apres = 0;      // et apres (laisser : le meme)
};

std::vector<Avis> critiquerMelodieAccords (const Base&, const Composition&);

// Noms stables des reglages, tels que la recette les ecrit.
const char* nomJeu (JeuBasse);
const char* nomApproche (Approche);
const char* nomOrdre (OrdreArpege);
const char* nomRedemarrage (Redemarrage);
const char* nomDensite (DensiteMelodie);
const char* nomForme (FormePhrase);

// Etape AM (regle melodie-forme-lettres) : les lettres de la forme d'une phrase ("a", "ab", "aaba", "abac", "abab" pour la
// periode, "aass" pour la sentence : s = continuation) et la part que joue la mesure j d'une phrase de "longueur"
// mesures (rang dans ces lettres ; la derniere mesure garde la part de l'avant-derniere, sa fin longue).
const char* lettresDeForme (FormePhrase) noexcept;
int partDeMesure (FormePhrase, int j, int longueur) noexcept;

// Ou commencent les phrases de la melodie et les parts de leur forme, pour les dessiner sur la portee (etape AM).
// Une phrase s'ecrit A, la seconde d'une paire de meme longueur A' (regle melodie-repetition : elle reprend la
// premiere) ; une part s'ecrit en minuscule (a, b, c ; la continuation d'une sentence : b), seulement quand la forme
// a des parts (pas en Egale ni en Melangee). Une part qui ne joue pas (phrase trop courte pour toutes ses lettres) n'a
// pas de repere : on ecrit ce qui s'entend.
struct RepereForme
{
    double date = 0.0;        // en noires depuis le debut de la piece (une mesure = recette.temps noires)
    bool debutPhrase = false;
    bool reprise = false;     // debut d'une phrase a'
    char lettre = 0;          // 0 : pas de part
    int mesures = 0;          // jusqu'au repere suivant
};
std::vector<RepereForme> reperesForme (const Composition&, const ReglagesMelodie&);

// Etape AN : la nappe de toute la piece (voix = rang de la voix, 0 = la plus grave ; force forceNappe). Les sons de
// chaque accord sont ceux de la realisation (et la basse de l'accord en basse libre). Erreur : systeme autre que douze
// pas, reglages hors bornes, aucune disposition dans le registre.
LigneRole composerNappe (const Base&, const Composition&, const ReglagesNappe&);
// Les dispositions de la nappe, case par case (de la plus grave a la plus aigue), sans les dates : pour les tests et les
// mesures. Vide en cas d'erreur.
std::vector<std::vector<int>> dispositionsNappe (const Base&, const Composition&, const ReglagesNappe&, std::string* erreur = nullptr);
const char* nomOuverture (OuvertureNappe);
const char* nomMotifNappe (MotifNappe);
const char* nomPlace (PlaceNappe);

// Etape AO : le contrechant de toute la piece (voix 0, monophonique). Il lit la melodie de la composition (c.melodie,
// vide : il suit seulement les accords, en notes guides) et la basse (posee, sinon la voix grave des accords). Erreur :
// systeme autre que douze pas, aucune hauteur possible.
LigneRole composerContrechant (const Base&, const Composition&, const ReglagesContrechant&);
// Le critique du contrechant (regle contrechant-critique) : quintes, octaves et unissons paralleles ou consecutifs
// contre la melodie et contre la basse entre deux attaques successives, croisement avec la melodie, doublure (unisson
// ou octave avec elle) sur un temps fort. Erreur en texture independantes, licence en fusion ; croisement et doublure :
// avertissements. Verdict::accord = case.
std::vector<Verdict> critiquerContrechant (const Base&, const Composition&, const LigneRole& contrechant);
const char* nomJeuContrechant (JeuContrechant);
const char* nomPlaceContrechant (PlaceContrechant);

// Approche effective d'un reglage (la valeur par defaut du jeu si la recette ne la donne pas).
Approche approcheDe (const ReglagesBasse&);
}
