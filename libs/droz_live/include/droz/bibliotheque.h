// Bibliotheque de presets commune a tous les plugins Droz (fiche : "Architecture des presets Droz").
//
// Trois types de briques, plus les assemblages :
//   Reglages (comment ca joue)  : jeu, trajectoire, regles, role, evolution
//   Motifs   (ce qui est joue)   : rythme, phrase, harmonie, courbe, faisceau
//   Sons     (avec quoi ca sonne) : fiche (pointeur vers un son externe), son (son Droz, V2)
//   Kit : plusieurs briques d'un meme plugin (ex. les ensembles de Biocycles)
//
// Un preset = un fichier texte lisible (.droz) : un en-tete "cle=valeur", une ligne "---", puis le contenu.
//   <racine>/<Type>/<sous-categorie>/<nom>-<id>.droz      (racine par defaut : Documents/Droz/Bibliotheque)
//   <racine>/A trier/<nom>-<id>.droz                      (captures du jam, a ranger apres le live)
//   <live>/Bibliotheque/<id>.droz                         (copies "emportees" dans le dossier de live)
// Une memoire (scene) ne recopie pas un preset : elle garde une Ref (son id), sauf si elle est figee.
// C++ pur, sans JUCE. Acces fichiers : jamais dans processBlock.
#pragma once

#include <droz/boson.h>
#include <droz/courbes/courbe.h>

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace droz::biblio
{
namespace fs = std::filesystem;

enum class Type : uint8_t { reglages = 0, motifs, sons, kit };
enum class Origine : uint8_t { droz = 0, mes, collectif };

constexpr int nombreTypes = 4;

/** Identifiant stable ("reglages", "motifs", "sons", "kit") et nom affiche ("Réglages"...), en UTF-8. */
const char* idType (Type t) noexcept;
const char* nomType (Type t) noexcept;
std::optional<Type> typeDepuisId (const std::string& id);
const char* idOrigine (Origine o) noexcept;

struct SousCategorie
{
    const char* id;
    const char* nom; // UTF-8
    Type type;
};

/** Toutes les sous-categories, dans l'ordre d'affichage. */
const std::vector<SousCategorie>& sousCategories();
std::vector<SousCategorie> sousCategoriesDe (Type t);
const SousCategorie* sousCategorie (const std::string& id);

/** Sous-categories (identifiants). */
namespace sc
{
inline constexpr const char* jeu = "jeu";
inline constexpr const char* trajectoire = "trajectoire";
inline constexpr const char* regles = "regles";
inline constexpr const char* role = "role";
inline constexpr const char* evolution = "evolution";
inline constexpr const char* rythme = "rythme";
inline constexpr const char* phrase = "phrase";
inline constexpr const char* harmonie = "harmonie";
inline constexpr const char* courbe = "courbe";
inline constexpr const char* faisceau = "faisceau";
inline constexpr const char* fiche = "fiche";
inline constexpr const char* son = "son";
inline constexpr const char* kit = "kit";
} // namespace sc

/** Formats de contenu neutres (lisibles par tous les plugins). Un plugin peut aussi ecrire son propre format
    ("drum-sequencer-1"...) : les autres plugins l'ignorent. */
namespace format
{
inline constexpr const char* courbe = "droz-courbe-1";
inline constexpr const char* faisceau = "droz-faisceau-1";
inline constexpr const char* rythme = "droz-rythme-1";
inline constexpr const char* harmonie = "droz-harmonie-1";
inline constexpr const char* phrase = "droz-phrase-1";
inline constexpr const char* fiche = "droz-fiche-son-1";
inline constexpr const char* kit = "droz-kit-1";
} // namespace format

struct Preset
{
    std::string id;        // unique et stable (16 caracteres hexadecimaux)
    Type type = Type::motifs;
    std::string sousCat;   // sc::...
    std::string nom;       // UTF-8
    std::string plugin;    // dossier du plugin qui l'a ecrit ("drum-sequencer", "courbes", "orbiter", "cosmogony")
    std::string format;    // format::... ou "<plugin>-<n>"
    std::string version;   // version du plugin qui l'a ecrit
    Origine origine = Origine::mes;
    std::vector<std::string> etiquettes; // style, role, longueur, energie... (minuscules conseillees)
    int etoiles = 0;       // 0 a 3
    int couleur = -1;      // -1 = aucune, sinon index de droz::ui::colours::track
    bool aTrier = false;   // tombe dans "A trier"
    int64_t cree = 0;      // secondes depuis 1970
    int64_t modifie = 0;
    std::string contenu;   // corps, dans le format annonce

    fs::path fichier;      // d'ou il a ete lu (vide pour un preset d'usine)

    bool aEtiquette (const std::string& e) const;
    bool lectureSeule() const noexcept { return origine == Origine::droz; }
};

/** Un identifiant neuf. */
std::string nouvelId();

/** Texte d'un preset (en-tete + contenu) et relecture tolerante (nullopt si ce n'est pas un preset Droz). */
std::string ecrireTexte (const Preset& p);
std::optional<Preset> lireTexte (const std::string& texte);

//==============================================================================
// Disque

/** Ou vit la bibliotheque (defaut : Documents/Droz/Bibliotheque ; DROZ_DONNEES/Bibliotheque dans les tests). */
fs::path racine();
bool choisirRacine (const fs::path& dossier);

/** Dossier ou le preset est (ou sera) range. */
fs::path dossierDe (const Preset& p);

/** Enregistre (cree l'id et les dates s'ils manquent, remplace le fichier du meme id). Refuse un preset d'usine. */
bool enregistrer (Preset& p);

/** Raccourci pour le jam : enregistre directement dans "A trier", avec ses etiquettes automatiques. */
std::optional<Preset> capturer (Type type, const std::string& sousCat, const std::string& plugin,
                                const std::string& format, const std::string& contenu,
                                std::vector<std::string> etiquettes, const std::string& nom = {});

/** Tous les presets : usine + disque (+ copies emportees dans le live en cours, si l'original manque). */
std::vector<Preset> lister();

/** Un preset par son id : copie emportee dans le live d'abord, puis la bibliotheque, puis l'usine. */
std::optional<Preset> trouver (const std::string& id);

bool supprimer (const std::string& id);
bool renommer (const std::string& id, const std::string& nouveauNom);
/** Sort de "A trier" vers sa sous-categorie (change de dossier). */
bool ranger (const std::string& id);
bool noter (const std::string& id, int etoiles);
bool etiqueter (const std::string& id, const std::vector<std::string>& etiquettes);

/** Presets d'usine (lecture seule), fournis par les plugins au demarrage. Remplace un preset d'usine du meme id. */
void ajouterUsine (Preset p);
void viderUsine();

//==============================================================================
// Recherche

struct Filtre
{
    std::optional<Type> type;
    std::string sousCat;        // vide = toutes
    std::string plugin;         // vide = tous les plugins
    std::string format;         // vide = tous les formats
    std::string texte;          // cherche dans le nom et les etiquettes (sans casse ni accents)
    std::vector<std::string> etiquettes; // toutes requises
    std::optional<Origine> origine;
    bool aTrierSeulement = false;
    bool inclureATrier = false; // sinon "A trier" n'apparait que dans son onglet
    int etoilesMin = 0;         // 1 = favoris
    bool recentsSeulement = false; // les 20 derniers charges, dans l'ordre
};

bool correspond (const Preset& p, const Filtre& f);

/** Etiquettes communes "cle:valeur" (une seule par cle), posees automatiquement a l'enregistrement. */
namespace cle
{
inline constexpr const char* style = "style";
inline constexpr const char* energie = "energie";   // 1 a 5
inline constexpr const char* role = "role";
inline constexpr const char* longueur = "longueur"; // en mesures
inline constexpr const char* tonalite = "ton";
} // namespace cle
void poserEtiquette (Preset& p, const std::string& cle, const std::string& valeur);
std::string etiquette (const Preset& p, const std::string& cle);
/** Texte affiche : "style:dub techno" -> "dub techno", "energie:3" -> "énergie 3", "longueur:4" -> "4 mesures". */
std::string afficherEtiquette (const std::string& e);

/** Ce que le plugin sait de son etat, pour etiqueter tout seul. Vide ou negatif = inconnu. */
struct Auto
{
    std::string style, role;
    float energie = -1.0f; // 0 a 1
    int mesures = 0;
    int tonique = -1;
    uint16_t masque = 0;
};
void etiqueterAuto (Preset& p, const Auto& a);

/** Recents : les 20 derniers presets charges (le plus recent d'abord). */
void noterRecent (const std::string& id);
std::vector<std::string> recents();

/** Surprends-moi : un preset au hasard parmi les candidats, jamais `eviter` s'il y a un autre choix. */
std::optional<Preset> auHasard (const std::vector<Preset>& candidats, const std::string& eviter, uint64_t& graine);
/** Tries : etoiles, puis plus recents, puis nom. */
std::vector<Preset> chercher (const Filtre& f);
/** Les etiquettes deja utilisees (pour proposer des filtres), triees par frequence. */
std::vector<std::string> etiquettesConnues (const Filtre& f = {});

/** Ordre "naturel" des noms (2 avant 10), sans accents ni majuscules. */
int comparerNoms (const std::string& a, const std::string& b);

/** Minuscules sans accents (pour comparer et chercher). */
std::string pli (const std::string& utf8);

//==============================================================================
// Scenes : une memoire pointe vers des presets.

struct Ref
{
    std::string id;
    bool fige = false;      // true : la scene garde sa copie et ne suit plus la bibliotheque
    std::string copie;      // texte du preset fige (ecrireTexte)
    std::string retouches;  // retouches locales, dans le format du plugin (vide = aucune)

    bool vide() const noexcept { return id.empty() && copie.empty(); }
};

/** Une ligne, sans saut de ligne (pour un etat de plugin ou un attribut XML). */
std::string ecrireRef (const Ref& r);
Ref lireRef (const std::string& ligne);

/** Le preset vise : la copie si fige, sinon trouver(id) ; la copie en dernier recours. */
std::optional<Preset> resoudre (const Ref& r);
/** Fige une ref (copie le preset actuel dedans). */
Ref figer (const Ref& r);

/** Cadenas par type : un chargement ou une memoire ne touche pas a un type verrouille. */
struct Cadenas
{
    bool reglages = false, motifs = false, sons = false;
    bool bloque (Type t) const noexcept
    {
        return (t == Type::reglages && reglages) || (t == Type::motifs && motifs) || (t == Type::sons && sons);
    }
    void basculer (Type t) noexcept;
    std::string texte() const; // "RMS" en minuscules ou majuscules (majuscule = verrouille)
    static Cadenas depuisTexte (const std::string& t);
};

//==============================================================================
// Emporter : copie dans le dossier de live tous les presets que ses scenes utilisent.

struct BilanEmporter
{
    int copies = 0;
    std::vector<std::string> manquants;
};

fs::path dossierEmporte(); // <live>/Bibliotheque
BilanEmporter emporter (const std::vector<std::string>& ids);
/** Ids cites dans un texte d'etat (refs "@id"), pour emporter sans connaitre le format du plugin. */
std::vector<std::string> idsCites (const std::string& texte);

/** Extensions : un contenu neutre peut porter en plus la forme propre d'un plugin (ligne "x.<cle>=..."), que les
    autres plugins ignorent. Ex. un rythme du Drum Sequencer garde son pattern complet a cote des pas neutres. */
std::string avecExtension (std::string contenu, const std::string& cle, const std::string& valeur);
std::string lireExtension (const std::string& contenu, const std::string& cle);

//==============================================================================
// Kits : plusieurs briques d'un meme plugin + ce que le plugin veut en plus.

struct Kit
{
    std::vector<std::string> ids; // presets references (reglages, motifs, sons)
    std::string plugin;           // contenu propre au plugin (son etat complet par exemple)
};
std::string ecrireKit (const Kit& k);
Kit lireKit (const std::string& contenu);

//==============================================================================
// Contenus neutres : passent d'un plugin a l'autre.

/** Courbe : points + longueur en temps (noires). */
std::string ecrireCourbe (const courbes::Courbe& c, double longueurTemps, const std::string& famille = {});
bool lireCourbe (const std::string& contenu, courbes::Courbe& c, double& longueurTemps, std::string* famille = nullptr);

/** Faisceau : plusieurs courbes liees. */
std::string ecrireFaisceau (const std::vector<std::string>& courbes);
std::vector<std::string> lireFaisceau (const std::string& contenu);

/** Rythme : pistes de pas (velocite 0-127, 0 = silence ; probabilite 0-100). */
struct PisteRythme
{
    std::string role; // kick, ghost-kick, snare, ghost-snare, hat, open-hat, perc...
    int note = -1;    // note MIDI conseillee (-1 = aucune)
    std::vector<uint8_t> velocites;
    std::vector<uint8_t> probabilites; // vide = 100 partout
};
struct Rythme
{
    int pasParTemps = 4;
    int tempsParMesure = 4;
    std::vector<PisteRythme> pistes;
};
std::string ecrireRythme (const Rythme& r);
bool lireRythme (const std::string& contenu, Rythme& r);

/** Harmonie : grille en degres (memes champs que boson::Accord). Dans le fichier, les durees sont en doubles croches
    (16 par mesure). parMesure = l'unite des durees de l'appelant : 16, ou 48 pour Cosmogony (triolets) ; la ligne
    « ticks= » garde alors aussi la duree exacte. */
std::string ecrireHarmonie (const std::vector<boson::Accord>& grille, int parMesure = 16);
/** Le contenu seul (durees en doubles croches). Pour un preset de la bibliotheque, prendre lireHarmoniePreset. */
bool lireHarmonie (const std::string& contenu, std::vector<boson::Accord>& grille);
/** La grille d'un preset, durees dans l'unite demandee. Lit aussi les grilles rangees par Cosmogony jusqu'a la 0.8,
    qui ecrivait ses ticks (48 par mesure) a la place des doubles croches. */
bool lireHarmoniePreset (const Preset& p, std::vector<boson::Accord>& grille, int parMesure = 16);

/** Harmonie dans laquelle une phrase a ete ecrite (ou sera jouee) : tonique, gamme (masque 12 notes, bit 0 = tonique)
    et grille en degres (vide = l'accord de tonique). */
struct Contexte
{
    int tonique = 0;          // 0 = do ... 11 = si
    uint16_t masque = 0x0AB5; // majeur
    std::vector<boson::Accord> grille;
};

/** Comment une phrase se lit dans une autre harmonie. */
enum class Lecture : uint8_t
{
    accord = 0, // une note de l'accord reste la meme note de l'accord (tierce -> tierce), les autres suivent la gamme
    gamme,      // chaque note garde son degre dans la gamme
    fixe        // les notes telles qu'elles ont ete jouees
};
const char* idLecture (Lecture l) noexcept;
const char* nomLecture (Lecture l) noexcept; // UTF-8
Lecture lectureDepuisId (const std::string& id);

/** Notes de l'accord (classes de hauteur 0-11 absolues, fondamentale d'abord). */
std::vector<int> tonsAccord (const boson::Accord& a, int tonique, uint16_t masque);
/** L'accord qui sonne a cet instant (en double-croches, la grille boucle). Pas vide ou tenu : l'accord d'avant. */
boson::Accord accordA (const std::vector<boson::Accord>& grille, int seiziemes);
/** "la mineur", "re dorien"... (UTF-8). */
std::string nomTonalite (int tonique, uint16_t masque);

/** Phrase : notes a plat (pour l'echange et l'export .mid) ; le plugin peut garder sa forme "en fonctions" a cote. */
struct NotePhrase
{
    int debut = 0;     // en double-croches
    int duree = 1;     // en double-croches
    int hauteur = 0;   // demi-tons au-dessus de la tonique (peut etre negatif)
    int velocite = 100;
};
struct Phrase
{
    int longueur = 16; // en double-croches
    std::vector<NotePhrase> notes;
    std::string fonctions; // forme "en fonctions" propre au plugin (Orbiter), vide sinon
    bool aContexte = false;
    Contexte contexte;     // l'harmonie ou elle a ete ecrite (hauteurs relatives a contexte.tonique)
    Lecture lecture = Lecture::accord; // choisie au chargement (le navigateur l'ecrit dans le contenu)
};
std::string ecrirePhrase (const Phrase& p);
bool lirePhrase (const std::string& contenu, Phrase& p);
/** Les notes de la phrase dans une autre harmonie (hauteurs relatives a cible.tonique). */
std::vector<NotePhrase> rendre (const Phrase& p, const Contexte& cible, Lecture l);
/** Remplace (ou ajoute) la lecture dans le contenu d'une phrase. */
std::string avecLecture (const std::string& contenu, Lecture l);

/** Fiche son : pointeur vers un son externe (rien du son lui-meme). */
struct FicheSon
{
    std::string synthe;          // "Analog Lab V", "Vital", "Virus TI2"...
    int canal = 1;               // 1 a 16
    int msb = -1, lsb = -1;      // Bank Select (-1 = rien envoye)
    int programme = -1;          // Program Change 0-127 (-1 = rien)
    int ccSelecteur = -1;        // CC d'un selecteur d'instrument (Bitwig Instrument Selector) (-1 = rien)
    int valeurSelecteur = 0;
    std::string vstpreset;       // chemin d'un .vstpreset (chaine hebergee dans Biocycles)
    std::string note;            // texte libre
};
std::string ecrireFiche (const FicheSon& f);
bool lireFiche (const std::string& contenu, FicheSon& f);
} // namespace droz::biblio
