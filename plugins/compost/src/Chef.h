#pragma once

#include <juce_core/juce_core.h>

#include "compost/motifs.h"
#include "compost/recette.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

// Le chef (paliers/PALIER-2.md, etape 2) : ses reglages deviennent une recette, le moteur la compose dans un fil hors
// temps reel, et le resultat est copie dans une table de taille fixe, publiee sous juce::SpinLock. Le fil audio ne
// fait qu'un ScopedTryLock et une copie : aucun calcul, aucune allocation. Si la composition echoue, la table d'avant
// reste publiee et le message est garde pour l'interface.
namespace compost_plugin
{
// Les modes et les styles proposes, dans un ordre fige : le rang est la valeur du reglage, gardee dans l'etat et dans
// les automations de l'hote. Un mode ajoute a la base s'ajoute en fin de liste (test compost_routage).
extern const char* const modesDuPlugin[];
extern const int nbModes;
extern const char* const stylesDuPlugin[]; // identifiants de profils de style (savoir/profils/)
extern const int nbStyles;
// Les motifs de jeu d'accords proposes (savoir/motifs/), dans un ordre fige : le rang est la valeur du reglage "motif".
// Un motif ajoute a la base s'ajoute en fin de liste ; le premier (plaque) est celui d'avant les motifs.
extern const char* const motifsDuPlugin[];
extern const int nbMotifs;

// Ordre d'affichage du menu Motif (etape E) : les groupes d'usage de la base (regles "groupe-motif-...", champ
// "groupe" de chaque motif), chacun sous un intitule, et dans un groupe du plus simple au plus dense (attaques par
// mesure). Affichage seulement : la valeur du reglage reste le rang dans motifsDuPlugin. Calcule hors temps reel.
struct EntreeMotifs
{
    std::string intitule; // non vide : un intitule de groupe (rang = -1)
    int rang = -1;        // rang dans motifsDuPlugin
};
std::vector<EntreeMotifs> ordreDesMotifs (const compost::Base&);

// Ordre d'affichage du menu des gammes (retour de Fx du 2026-12-02, DECISIONS.md) : les modes d'eglise du plus clair
// au plus sombre (Lydien, Ionien, Mixolydien, Dorien, Eolien, Phrygien, Locrien), puis les autres par familles de la
// base, chacune sous un intitule. Affichage seulement : la valeur du reglage reste le rang dans modesDuPlugin.
struct EntreeModes
{
    const char* intitule; // non nul : un intitule de categorie (pas un mode)
    const char* mode;     // identifiant dans modesDuPlugin
};
extern const EntreeModes ordreDesModes[];
extern const int nbEntreesModes;
int rangDuMode (const std::string& id); // rang dans modesDuPlugin, -1 si absent

constexpr int casesMax = 16;     // 8 accords, deux par mesure, cycle impair joue deux fois
constexpr int accordsMax = 8;    // longueur du cycle au plus
constexpr int voixTable = 4;     // quatre voix realisees : la basse, puis les trois voix des accords
constexpr int chiffrageMax = 32; // octets, zero final compris

// Une case du cycle saisie par le chef (palier 2, etape 4) : un chiffrage classique lu dans le mode ("V7"), ou vide
// pour une case libre, tiree par la graine. Taille fixe : les reglages restent de simples valeurs.
using CaseSaisie = std::array<char, chiffrageMax>;
using CasesSaisies = std::array<CaseSaisie, accordsMax>;

struct Reglages
{
    int tonique = 9;        // classe de hauteur, do = 0
    int gamme = 5;          // rang dans modesDuPlugin (eolien)
    int style = 1;          // rang dans stylesDuPlugin (rock-pop-folk)
    int surprise = 50;      // en centiemes, de 0 a 100 : la recette l'ecrit exactement
    int graine = 0;         // de 0 a 9999
    int accords = 4;        // longueur du cycle, de 2 a 8
    int sons = 3;           // 3 (triades) ou 4 (quatre sons)
    int accordsParMesure = 1; // 2 : une demi-mesure par accord (reglage "duree_accord")
    int mesuresParAccord = 1; // 2 : deux mesures par accord (avec accordsParMesure = 1)
    int motif = 0;            // rang dans motifsDuPlugin (0 : plaque)
    bool fusion = false;    // texture : voix independantes ou fusion
    CasesSaisies cases {};  // case i du cycle : imposee (chiffrage) ou libre (vide) ; au-dela de "accords", gardees
    bool operator== (const Reglages&) const = default;

    bool imposee (int i) const noexcept { return i >= 0 && i < accordsMax && cases[static_cast<size_t> (i)][0] != 0; }
    std::string chiffrage (int i) const; // vide si la case est libre
};

// Ecrit "texte" dans une case (tronque a chiffrageMax - 1 octets, jamais au milieu d'un caractere UTF-8). Un caractere
// de controle laisse la case libre.
void saisir (CaseSaisie&, const std::string& texte) noexcept;

// Une frappe du motif dans la table (compost::Frappe en taille fixe) : dates en fraction de la longueur du motif.
struct FrappeTable
{
    double debut = 0.0, fin = 0.0;
    std::uint32_t voix = 0; // masque, bit 0 = basse
    int force = 85; // compost::forceAttaque (litteral : GCC 13 refuse sinon "Table t = {}")
};
static_assert (compost::forceAttaque == 85);
constexpr int frappesMax = 64;

// Table publiee aux pupitres : de taille fixe, copiable par memcpy.
struct Table
{
    int cases = 0;            // 0 : aucune table encore
    int accordsParMesure = 1;
    int mesuresParAccord = 1; // une case dure mesure x mesuresParAccord / accordsParMesure

    // Le motif de jeu d'accords (compost::MotifCompile en taille fixe). Aucune frappe : le plaque (table d'avant 0.0.7).
    int motif = 0;            // rang dans motifsDuPlugin
    int nbFrappes = 0;
    FrappeTable frappes[frappesMax] {};
    double noiresMotif = 0.0; // 0 : le motif dure la case
    bool basseTenue = false;
    int hauteurs[casesMax][voixTable] {};   // MIDI, de la basse vers le haut
    char chiffrages[casesMax][chiffrageMax] {};
    int tonique = -1, gamme = -1; // reglages du chef qui l'a composee (nom du clip), -1 si inconnus
    int accords = 0;              // longueur du cycle de ces reglages : case k de la table = case k % accords du cycle
    std::uint32_t numero = 0; // monte a chaque publication

    // Orthographe pour la portee de l'interface (compost::orthographier, regle export-orthographe) : par case et par
    // voix, lettre (0 = do ... 6 = si), alteration (-2 a +2), octave (4 = celle du do central) ; armature en quintes.
    // "orthographiee" faux : pas d'orthographe (systeme autre que sept noms en douze pas, ou note hors de l'accord) ;
    // l'interface montre alors les chiffrages sans portee.
    bool orthographiee = false;
    int quintes = 0;
    signed char lettres[casesMax][voixTable] {};
    signed char alterations[casesMax][voixTable] {};
    signed char octaves[casesMax][voixTable] {};
};
static_assert (std::is_trivially_copyable_v<Table>);

// Copie le motif de rang "motif" dans la table. Faux si le motif manque a la base ou ne tient pas (la table n'est alors
// pas publiee).
bool ecrireMotif (const compost::Base&, int motif, Table&, std::string& erreur);
// Bornes remises (longueur, dates des frappes) ; une table sans frappe recoit celle du plaque (une frappe, tout
// l'accord). Sans allocation : aussi sur le fil audio.
void completerMotif (Table&) noexcept;
// Le motif de la table, pour compost::rythmer (fil de l'interface et tests).
compost::MotifCompile motifDe (const Table&);
// Longueur d'une case de la table en noires, pour une mesure de "mesureNoires" noires.
double noiresParCase (const Table&, double mesureNoires) noexcept;
// Les notes d'un role (masque de voix de la table) sur "cycles" tours du cycle, comme la lecture les joue : motif de la
// table, notes communes tenues ou rejouees (regle motif-notes-communes). Dates en noires depuis le debut du cycle.
std::vector<compost::NoteRythmee> notesDuRole (const Table&, std::uint32_t voix, bool tenir, double mesureNoires, int cycles = 1);

// La recette JSON des reglages, telle que la ligne de commande la lirait (meme base = meme composition).
// Vide si les reglages ne se traduisent pas (mode absent de la base...) : "erreur" dit pourquoi.
std::string recetteDe (const compost::Base&, const Reglages&, std::string& erreur);

// Copie une composition dans une table. Faux si elle n'y tient pas (trop de cases, autre nombre de voix, hauteur hors
// de 0 a 127, chiffrage trop long) : "erreur" dit pourquoi.
bool tableDe (const compost::Composition&, Table&, std::string& erreur);

// Recopie dans la table l'orthographe de la composition (compost::orthographier), pour la portee de l'interface.
// Laisse "orthographiee" a faux si le systeme ne s'y prete pas.
void ecrireOrthographe (const compost::Base&, const compost::Composition&, Table&);

// La demande au generateur pour le cycle des reglages (memes contraintes que la recette : depart sur la tonique,
// boucle). Rien si les reglages ne se traduisent pas.
std::optional<compost::Demande> demandeDe (const compost::Base&, const Reglages&, std::string& erreur);

// Saisie accord par accord : les accords qu'on peut poser a la case "indice" du cycle, classes par probabilite dans le
// style (compost::suggestions, memes modele et contraintes que le generateur). Jusqu'a 0,5 s (8 cases, quatre sons,
// 21 accords possibles) : l'interface le lancera hors du fil de message (etape 5).
compost::Suggestions suggestionsDe (const compost::Base&, const Reglages&, int indice);

// Ecoute au clic (retours de Fx sur le 0.0.4) : une disposition simple de l'accord "chiffrage" dans le mode et la tonique
// des reglages, pour l'entendre avant de le choisir. Basse : la note de basse de l'accord (fondamentale, ou celle du
// renversement), entre mi2 et re#3 ; dessus : les autres sons (les trois premiers apres la basse, la fondamentale
// reprise s'il en manque), serres au-dessus du sol3. "hauteurs" de la basse vers le haut. Faux si l'accord ne se lit pas.
bool dispositionEcoute (const compost::Base&, const Reglages&, const std::string& chiffrage, int (&hauteurs)[voixTable]);

// Vrai si "chiffrage" se lit dans le mode des reglages (le generateur l'acceptera comme case imposee).
bool chiffrageLisible (const compost::Base&, const Reglages&, const std::string& chiffrage, std::string& erreur);

// Selecteur d'accords (palier 2, etape 5). Les accords du mode des reglages (triades ou quatre sons), en chiffrage
// classique, dans l'ordre des degres. Vide si le mode n'est pas dans la base.
std::vector<std::string> accordsDuModeDe (const compost::Base&, const Reglages&);

// Un accord hors du mode qu'on peut imposer a une case : emprunt a un mode parallele (meme tonique) ou dominante
// secondaire. "origine" : le nom court du mode d'ou il vient, ou "dominante secondaire".
struct Emprunt
{
    std::string chiffrage;
    std::string origine;
};
// Au plus empruntsMax, sans doublon (memes sons, meme basse) ni accord du mode ; chacun se relit dans le mode
// (chiffrageLisible). Ordre : les modes paralleles usuels (majeur, mineur, dorien, mixolydien, phrygien, lydien, mineur
// harmonique, mineur melodique), puis les dominantes secondaires.
constexpr int empruntsMax = 16;
std::vector<Emprunt> empruntsDe (const compost::Base&, const Reglages&);

// Chiffrage affiche (reglage "chiffrage", retour de Fx du 2026-12-02). Classique : tel quel, lu dans le mode ("VII" en
// la mineur = sol majeur). Moderne : l'ecriture de reference, rapportee a la gamme majeure de la tonique ("bVII",
// "IM7", "Vsus4"). Un chiffrage qui ne se relit pas dans le mode reste tel quel.
std::string chiffrageAffiche (const compost::Base&, int gamme, const std::string& classique, bool moderne);
// L'inverse pour la saisie : un chiffrage moderne ("bVI") rendu en chiffrage classique du mode ("VI" en eolien). Vide
// s'il ne se lit pas en ecriture de reference.
std::string classiqueDepuisModerne (const compost::Base&, int gamme, const std::string& moderne);

// Compose une table a partir des reglages, comme le fera le fil du chef (pour lui et pour les tests).
bool composerTable (const compost::Base&, const Reglages&, Table&, std::string& erreur);

// Table du chef mise a disposition des pupitres du meme processus (palier 2, etape 3). Un seul chef y ecrit a la fois
// (le meneur), depuis son fil hors temps reel ; les pupitres la lisent sur leur fil audio par un ScopedTryLock et
// gardent leur copie si le verrou est pris. Le numero de la table diffusee monte a chaque ecriture, quel que soit le
// chef qui ecrit : un pupitre voit donc aussi un changement de meneur.
class Diffusion
{
public:
    // Les auteurs sont designes par un identifiant unique dans le processus (jamais 0, jamais reutilise), pas par une
    // adresse : une instance neuve peut reprendre l'adresse d'une disparue.
    static std::uint64_t nouvelIdentifiant() noexcept;

    // Fil du chef : publie "t" au nom de "auteur". Verrou bloquant bref.
    void publier (const Table& t, std::uint64_t auteur);
    // Fil audio d'un pupitre : copie la table diffusee si elle vient de "auteur" et a change. Vrai si "dest" a change.
    // La table d'un autre auteur (l'ancien meneur, avant que le nouveau ait publie) n'est pas prise.
    bool lire (Table& dest, std::uint64_t auteur) noexcept;
    // Fil de l'interface ou des tests : la table diffusee, vide si elle n'est pas de "auteur".
    Table derniere (std::uint64_t auteur) const;
    bool aJour (std::uint64_t auteur, std::uint32_t numeroDuChef) const noexcept
    {
        return auteurCourant.load() == auteur && numeroSource.load() == numeroDuChef;
    }

private:
    juce::SpinLock verrou;
    Table table;
    std::uint32_t compteur = 0;
    std::atomic<std::uint64_t> auteurCourant { 0 };
    std::atomic<std::uint32_t> numeroSource { 0 }; // numero de la table chez son chef
};

class Chef final : private juce::Thread
{
public:
    // "reglages" est appele depuis le fil du chef : il lit les parametres (atomiques) et rend faux si l'instance n'est
    // pas chef (rien a composer). "meneur" dit si ce chef est celui que suivent les pupitres : sa table est alors
    // recopiee dans "diffusion" au nom de "auteur" (facultatif : sans diffusion, rien n'est partage).
    Chef (const compost::Base&, std::function<bool (Reglages&)> reglages, Diffusion* diffusion = nullptr,
          std::function<bool()> meneur = {}, std::uint64_t auteur = 0);
    ~Chef() override;

    // Fil audio : copie la table publiee si elle est plus recente que "dest". Verrou pris : on garde l'ancienne.
    // Rend vrai si "dest" a change.
    bool lire (Table& dest) noexcept;

    // Fil de l'interface ou des tests.
    Table derniere() const;               // la table publiee (verrou bloquant bref, jamais sur le fil audio)
    std::string erreur() const;           // vide si la derniere composition a reussi
    bool attendre (int millisecondes);    // vrai quand les reglages courants ont ete traites (tests)

private:
    void run() override;

    void diffuser();

    const compost::Base& base;
    std::function<bool (Reglages&)> lireReglages;
    Diffusion* diffusion;
    std::function<bool()> estMeneur;
    std::uint64_t auteur;

    juce::SpinLock verrouTable;
    Table publiee;

    mutable juce::CriticalSection verrouEtat; // erreur et derniers reglages traites : jamais touches par le fil audio
    std::string message;
    Reglages traites;
    bool dejaTraite = false;
};
}
