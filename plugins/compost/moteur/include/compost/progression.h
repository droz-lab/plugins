#pragma once

#include "compost/accords.h"
#include "compost/savoir.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

// Generateur de progressions (paliers/PALIER-1.md, module 7 ; regles progression-contraintes et
// surprise-inclinaison).
//
// 1. Les contraintes dures d'abord : chaque accord libre est un accord du mode (ou un emprunt
//    declare), deux accords qui se suivent different, les cases imposees sont respectees, et par
//    defaut la progression part d'un accord pose sur la tonique et se rejoue en boucle. Depuis l'etape AD, une case
//    libre peut reprendre l'accord de la case d'avant (repetition mesuree du style : regle progression-repetition) :
//    c'est le meme accord tenu, pas un accord nouveau, et la suite des accords nouveaux suit toujours la regle.
// 1 bis. La place dans la phrase (regle progression-cadence) : en fin de phrase, les accords que le style fait suivre
//    de la tonique pesent plus (cadence).
// 2. Puis le style : parmi les progressions permises, chacune pese P^b, ou P est sa probabilite
//    dans le modele du profil et b = (1 - surprise) / surprise.
//    Surprise 0 : la progression la plus probable, toujours la meme. 0,5 : le style tel qu'il est
//    mesure. 1 : toutes les progressions permises a egalite, seules les contraintes dures bornent.
//    Le contenu d'information moyen monte avec le reglage.
// 3. Le hasard est a compteur : meme base, meme demande, meme graine = memes accords.
//    Verifie a chaque PR sur Linux et Windows (x86-64) ; pas encore sur Mac.
//
// La progression d'une section se calcule toujours entiere : elle depend de sa longueur et de ses
// cases imposees, pas du point ou on commence a la jouer.
namespace compost
{
struct Demande
{
    std::string profil;                // identifiant du profil de style
    // Ponderation des styles (regle style-ponderation ; cadrage du catalogue, section 3). Vide : le modele du profil,
    // comme avant. Sinon : (identifiant de profil, poids >= 0), le modele est le melange des styles pese par ces poids
    // (Modele::melange) ; "profil" garde la theorie (fonctions) et, vide, prend le style le plus lourd.
    std::vector<std::pair<std::string, double>> styles;
    std::string mode;                  // identifiant ou alias du mode
    int sons = 3;                      // 3 : triades. 4 : triades et accords de quatre sons
    // Une case par accord, dans l'ordre. "?" : libre. Sinon un chiffrage classique lu dans le mode ("V7").
    // Des cases voisines qui portent le meme accord impose n'en font qu'un, tenu.
    std::vector<std::string> cases;
    std::vector<std::string> emprunts; // accords permis en plus de ceux du mode, memes chiffrages
    bool departTonique = true;         // une premiere case libre prend un accord pose sur le premier degre
    bool boucle = true;                // la progression se rejoue : le dernier accord revient au premier
    double surprise = 0.5;             // de 0 a 1
    // Etape AD (regles progression-cadence et progression-repetition). Les valeurs par defaut redonnent le generateur
    // d'avant ; la recette pose celles du style (cadence 1, repetition et acceleration du style).
    double cadence = 0.0;      // de 0 (aucune) a 2 : poids de la cadence en fin de phrase ; 1 = tel que le style le mesure
    int phrase = 0;            // cases par phrase ; 0 : 4 si le cycle en a au moins 8 et un multiple de 4, sinon tout le cycle
    double repetition = 0.0;   // probabilite qu'une case libre reprenne l'accord de la case libre d'avant ; -1 : celle du style
    double acceleration = -1.0;// de 0 (reprises partout) a 1 (au debut de la phrase seulement) ; -1 : celle du style
    std::uint64_t graine = 0;
    std::uint32_t section = 0;         // rang de la section dans la recette
};

struct Pas
{
    Accord accord;
    std::string chiffrage;      // l'accord ecrit dans le mode
    bool impose = false;
    bool tenu = false;          // meme accord que la case d'avant : rien de nouveau, 0 bit
    // bits : -log2 de sa probabilite dans le style, parmi les accords du mode et les emprunts (moins l'accord
    // d'avant). Le depart sur la tonique et les cases imposees filtrent sans changer cette mesure.
    double information = 0.0;
    double entropie = 0.0;      // bits : incertitude du style avant ce choix
    int candidats = 0;          // nombre d'accords parmi lesquels cette probabilite se lit
    int ordre = -1;             // accords de contexte qui ont servi : 2, 1, 0, ou -1 sans aucune donnee
    bool repli = false;         // le contexte complet n'a jamais ete prolonge dans les tables
    bool uniforme = false;      // aucun accord permis n'a ete compte : tirage a egalite
    std::vector<std::string> fonctions; // etiquettes de la theorie du profil, s'il en a une
};

struct Progression
{
    std::vector<Pas> pas;                 // un par case de la demande
    double information = 0.0;             // total, en bits
    std::vector<std::string> remarques;   // ce que le rapport doit dire
    std::string erreur;                   // non vide : rien n'a ete produit, le message nomme le champ

    explicit operator bool() const { return erreur.empty(); }
};

Progression progression (const Base&, const Demande&);

// Saisie accord par accord (paliers/PALIER-2.md, etape 4 ; regle progression-suggestions). Pour la case "indice" de
// la demande, les accords qu'on peut y poser, du plus probable au moins probable, avec le meme modele et les memes
// contraintes que le generateur : les autres cases gardent ce qu'elles sont (imposees ou libres), la case elle-meme
// est consideree libre. La probabilite d'un accord est la part, parmi toutes les progressions permises, de celles qui
// le posent la, chacune pesant sa probabilite dans le style tel qu'il est mesure (Surprise 0,5, quel que soit le
// reglage de la demande ; la graine ne sert pas). Un accord qu'aucune progression permise ne pose la (le meme qu'une
// case imposee voisine) n'est pas rendu. Le contenu d'information est -log2 de cette probabilite.
struct Suggestion
{
    Accord accord;
    std::string chiffrage;              // ecrit dans le mode
    double probabilite = 0.0;           // de 0 a 1 ; la somme des suggestions vaut 1
    double information = 0.0;           // bits
    std::vector<std::string> fonctions; // etiquettes de la theorie du profil, s'il en a une
};

struct Suggestions
{
    std::vector<Suggestion> accords;
    std::vector<std::string> remarques;
    std::string erreur;

    explicit operator bool() const { return erreur.empty(); }
};

Suggestions suggestions (const Base&, const Demande&, int indice);

// Catalogue des progressions (paliers/CADRAGE-CATALOGUE.md, section 2 ; regle catalogue-k-meilleures). Les K
// progressions permises les plus probables pour cette demande, de la plus probable a la moins, avec les memes
// contraintes dures et le meme modele que le generateur, au style tel qu'il est mesure (Surprise 0,5 quel que soit le
// reglage de la demande ; la graine ne sert pas). Le classement est exact : c'est celui du tri de toutes les
// progressions permises. A egalite de probabilite, l'ordre des accords du mode puis des emprunts, case apres case.
// L'identite d'une progression est la suite de ses accords (DECISIONS.md, reponse 8) : "cases".
inline constexpr int catalogueDefaut = 500;  // K, tranche par Fx le 2026-12-02 (DECISIONS.md, reponse 1)
inline constexpr int catalogueMaximum = 10000;

struct EntreeCatalogue
{
    std::vector<Accord> accords;     // un par case de la demande
    std::vector<std::string> cases;  // les memes, ecrits dans le mode
    double part = 0.0;               // sa probabilite divisee par la somme de celles de toutes les progressions permises
    double information = 0.0;        // -log2 de la part, en bits
};

struct Catalogue
{
    std::vector<EntreeCatalogue> progressions; // les K premieres (toutes s'il y en a moins)
    double masse = 0.0;                        // somme des parts listees, de 0 a 1 : la part du style que la liste montre
    double permises = 0.0;                     // nombre de progressions permises, compte sans les enumerer
    std::vector<std::string> remarques;
    std::string erreur;

    bool complet() const { return static_cast<double> (progressions.size()) >= permises; } // rien dans la queue
    explicit operator bool() const { return erreur.empty(); }
};

Catalogue catalogue (const Base&, const Demande&, int k = catalogueDefaut);

// La queue du catalogue (regle catalogue-queue) : une progression tiree au poids du style (Surprise 0,5) parmi celles
// qui ne sont pas dans la liste, par rejet : au plus "essaisQueue" tirages, chacun a sa cle de hasard (graine et
// section de la demande, usage catalogue, pas = numero d'essai). Queue vide, ou essais epuises (la tete couvre presque
// toute la masse) : la derniere progression de la liste. "liste" doit venir de catalogue() pour la meme demande.
inline constexpr int essaisQueue = 64; // SUPPOSE (cadrage, section 2.3)

struct ChoixQueue
{
    EntreeCatalogue progression;
    bool queue = false; // vrai : hors de la liste ; faux : la derniere de la liste
    int essais = 0;     // tirages faits
    std::string erreur;

    explicit operator bool() const { return erreur.empty(); }
};

ChoixQueue tirerQueue (const Base&, const Demande&, const Catalogue& liste);

// Le rang (regle catalogue-rang ; cadrage, section 2.5, curseur en masse cumulee tranche par Fx le 2026-12-02). Le
// curseur "Commune -> Rare" donne une position x de 0 a 1 dans la masse du style : la liste mise bout a bout, chaque
// progression occupe un segment de longueur sa part, la plus commune a gauche ; au-dela de la masse listee, la queue.
// Sans tirage : la progression dont le segment contient x (x = 0,5 : la progression mediane du style). Avec tirage
// (Nouvelle) : une position u tiree a egalite dans la fenetre [x - fenetreRang ; x + fenetreRang] (bornee a [0 ; 1]),
// puis la progression dont le segment contient u : chacune pesee par la part de son segment dans la fenetre. Cle de
// hasard : graine et section de la demande, role harmonie, usage 3 (rang), mesure 0, pas 0. Une position dans la queue
// donne tirerQueue (meme graine). "liste" doit venir de catalogue() pour la meme demande.
inline constexpr double fenetreRang = 0.05; // SUPPOSE (cadrage, section 2.5) : a regler a l'oreille

struct ChoixRang
{
    EntreeCatalogue progression;
    int indice = -1;        // rang dans la liste, de 0 a K - 1 ; -1 : dans la queue
    double position = 0.0;  // la position visee ou tiree, de 0 a 1
    std::string erreur;

    explicit operator bool() const { return erreur.empty(); }
};

ChoixRang choisirAuRang (const Base&, const Demande&, const Catalogue& liste, double rang, bool tirage);

// Scores de style (regle style-score ; cadrage du catalogue, sections 2.4 et 3.1). Pour chaque progression, et pour
// chaque style de la base (profil qui a un champ "style", dans l'ordre de la base) : P_s, sa probabilite dans le modele
// de ce style seul (le produit, case apres case, de la probabilite de chaque accord apres ses deux voisins d'avant,
// parmi les accords permis, comme la part du catalogue), divisee par la moyenne des P_t de tous les styles. 1 : aussi
// courante dans ce style qu'en moyenne ; 2 : deux fois plus ; pres de 0 : bien plus rare dans ce style (ou accord
// hors de son alphabet). Les cases imposees de la demande ne comptent pas pour elles-memes (le meme accord pour toutes
// les progressions notees ensemble) ; les transitions qui en partent comptent. Pour noter une progression entiere, la
// demande a toutes ses cases libres ("?"). Memes contraintes que la demande (mode, sons, emprunts, depart, boucle) ;
// la ponderation et le profil de la demande ne servent pas. Une progression = un accord par case de la demande.
struct ScoresStyle
{
    std::vector<std::string> profils;     // identifiants des styles, dans l'ordre de la base
    std::vector<std::string> noms;        // leurs noms courts ("Jazz")
    std::vector<std::vector<double>> scores; // scores[progression][style]
    std::string erreur;

    explicit operator bool() const { return erreur.empty(); }
};

ScoresStyle scoresStyle (const Base&, const Demande&, const std::vector<std::vector<Accord>>& progressions);

// Le filtre par style (regle style-filtre, retour d'ecoute 6 : pas de categorie hermetique) : les rangs, dans la liste,
// des progressions dont le score dans ce style atteint "seuil" (1 : au moins aussi courante qu'en moyenne). Rien n'est
// retire du catalogue ; style hors de la liste : toutes.
inline constexpr double seuilFiltreStyle = 1.0; // SUPPOSE : a regler a l'oreille
std::vector<int> filtrerStyle (const ScoresStyle&, int style, double seuil = seuilFiltreStyle);
}
