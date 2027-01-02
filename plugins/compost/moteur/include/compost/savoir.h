#pragma once

#include "compost/gammes.h"
#include "compost/hauteurs.h"
#include "compost/tables.h"

#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Base de connaissances de Compost : systemes de hauteurs, modes, regles et tables de comptage,
// chacun avec son identifiant, sa source, son niveau de preuve et son test. Format des fichiers :
// plugins/compost/savoir/FORMAT.md.
namespace compost
{
// Trois niveaux de savoir (paliers/PALIER-1.md).
enum class Niveau
{
    prouve,     // P : mesure ou mathematique
    convention, // C : convention d'une tradition nommee
    imaginaire  // I : imaginaire personnel, signe, remplacable
};

// Famille d'une regle d'ecriture. "aucune" : la regle n'est pas une regle d'ecriture.
enum class Famille
{
    aucune,
    perceptive,  // derivee de principes d'ecoute, active par defaut, debrayable
    stylistique  // convention d'un traite ou d'un repertoire, active dans ses profils seulement
};

struct Source
{
    std::string ref;     // "Huron 2001", ou "choix Fx" quand il n'y a pas de source
    std::string url;     // facultatif
    std::string licence; // licence des donnees ou du texte dont la regle est tiree
};

struct Regle
{
    std::string id;     // minuscules, chiffres et tirets ; unique dans toute la base ; stable a vie
    std::string titre;
    Niveau niveau = Niveau::imaginaire;
    Famille famille = Famille::aucune;
    Source source;
    std::string signe;                // obligatoire au niveau I : qui porte ce choix
    std::vector<std::string> profils; // obligatoire pour une regle stylistique
    std::string test;                 // nom du test qui verifie la regle
    std::string fichier;              // d'ou elle vient, relatif a la base
};

// Un mode : une gamme ordonnee et orthographiee. Le masque (gamme) sert aux calculs,
// les degres disent l'ordre et l'ecriture ("b7" et "7" peuvent cohabiter).
struct Mode
{
    std::string id;
    std::string nom;
    std::vector<std::string> alias;
    std::string famille;           // identifiant de sa famille, qui porte la source et le niveau
    std::string systeme;
    int rotation = 0;              // rang, depuis 0, du degre de la famille qui sert de tonique
    std::vector<Degre> degres;     // chemin montant, la tonique en tete
    Gamme gamme;

    // Prevu par le format, vide tant qu'aucun mode ne s'en sert.
    std::vector<Degre> descendants;      // chemin descendant s'il differe du montant
    std::vector<double> poidsMelodie;    // un poids par degre
    std::vector<double> poidsHarmonie;
};

// Une etiquette de fonction : les noms de degres qu'elle admet, et ceux qui la declenchent.
// Seul le nom du degre compte, pas son alteration ("b7" et "7" sont le meme nom).
struct Etiquette
{
    std::string id;                 // "T", "S", "D"
    std::string nom;                // "tonique"
    std::vector<int> degres;        // noms de degres (rangs depuis 0), tries, sans double
    std::vector<int> declencheurs;  // une partie des precedents
};

// Une exception : un accord fait exactement de ces noms de degres porte cette etiquette.
struct Exception
{
    std::vector<int> degres;
    std::string etiquette;
};

// Une theorie des fonctions (paliers/PALIER-1.md, module 4) : des etiquettes par contenu en degres.
// Sa notice (source, niveau, test) est rangee avec les regles, sous son identifiant.
struct Fonction
{
    std::string id;
    std::string systeme;
    std::vector<Etiquette> etiquettes;
    std::vector<Exception> exceptions;
};

// Un profil de style : les tables ou il tire ses probabilites et la theorie des fonctions qui
// l'etiquette. Les deux sont facultatives : un profil dit lui-meme ce qui est mesure.
struct Profil
{
    std::string id;
    std::string systeme;
    std::vector<std::string> tables; // identifiants ; leurs comptes s'additionnent
    std::string fonction;            // identifiant, ou vide
    // Non vide : le profil est un style pesable et note (regle style-ponderation) ; le nom court affiche ("Jazz").
    // Un style repose sur au moins une table.
    std::string style;
    // Rythme harmonique mesure (etape AD ; regle progression-repetition) : probabilite qu'une case reprenne l'accord de
    // la case d'avant (0 : jamais, comme avant), et acceleration vers la fin de la phrase (0 : uniforme ; 1 : deux fois
    // plus de reprises au debut de la phrase qu'en moyenne, aucune a la fin). Facultatifs dans la base.
    double repetition = 0.0;
    double acceleration = 0.0;
};

// Tessiture d'une voix, en hauteurs absolues (lireHauteur), bornes comprises.
struct Tessiture
{
    int bas = 0;
    int haut = 0;
    bool operator== (const Tessiture&) const = default;
};

// Un profil d'ecriture (paliers/PALIER-1.md, "Deux familles de regles d'ecriture") : les regles
// stylistiques qui le nomment dans leur champ "profils" s'activent avec lui ; les regles perceptives
// sont actives dans tous. Il donne aussi les tessitures. Sa notice est rangee avec les regles.
struct ProfilEcriture
{
    std::string id;
    std::string systeme;
    int voix = 0;                       // nombre de voix impose, 0 = libre
    std::vector<Tessiture> tessitures;  // de la basse vers le haut ; une seule = pour toutes les voix
};

// Un motif de jeu d'accords (paliers/CADRAGE-CATALOGUE.md, section 5 ; FORMAT.md, "Motifs") : comment un accord est
// joue pendant sa duree. Une grille de pas par ligne de voix ; sa notice (source, niveau, test) est rangee avec les
// regles, sous son identifiant. Les calculs sont dans compost/motifs.h.
struct LigneMotif
{
    std::string voix;   // "A" accord entier, "B" basse seule, "H" voix du haut sans la basse, "1" a "8" index (1 = grave)
    std::string grille; // un symbole par pas, espaces retires : X x g - .
};
struct Motif
{
    std::string id;
    int temps = 4, unite = 4;  // mesure de la grille ("3/4")
    int pas = 16;              // pas de la grille, toutes mesures comprises
    int mesures = 1;           // longueur de la grille en mesures
    bool dureeAccord = false;  // "duree": "accord" : la grille s'etale sur la duree de l'accord (plaque)
    int swing = 50;            // pour cent : 50 droit, 66 shuffle ; deuxieme pas de chaque paire retarde
    int gate = 100;            // pour cent du dernier pas d'une note
    std::string groupe;        // groupe d'usage du menu (une regle "groupe-motif-..." de la base) ; vide : aucun
    std::vector<LigneMotif> lignes;
};

// Un patron de batterie (paliers/PALIER-4.md 7 ; FORMAT.md, "Batterie" ; regles batterie-*) : une grille par ligne
// d'instrument ("kick", "snare", "clap", "rim", "charley-ferme", "charley-pied", "charley-ouvert", "ride", "crash",
// "tom-aigu", "tom-grave"), symboles X x g et ".". Un remplissage a la meme forme et remplace la fin d'une mesure.
// Sa notice (source, niveau, test) est rangee avec les regles, sous son identifiant. Calculs dans compost/batterie.h.
struct LigneBatterie
{
    std::string instrument;
    std::string grille; // un symbole par pas, espaces retires
};
struct PatronBatterie
{
    std::string id;
    bool remplissage = false;          // "type": "remplissage"
    std::string style;                 // patron : "house", "rock"... (vide pour un remplissage)
    int pas = 16;                      // pas par mesure : en 4/4, 16 (doubles croches) ou 12 (triolets de croches)
    int mesures = 1;
    // Etape AL (regle batterie-mesures) : la mesure du patron, "mesure" dans le fichier (4/4 par defaut) : 3/4, 5/4, 6/8,
    // 7/8 ou 12/8 en plus. Ses pas partagent la mesure en parts egales (6 croches en 3/4, 7 en 7/8...).
    int mesureNum = 4;
    int mesureDen = 4;
    double noiresMesure() const noexcept { return 4.0 * mesureNum / mesureDen; }
    std::string basseKick = "libre";   // patron : "suit", "evite" ou "libre" (regle batterie-basse-defaut)
    std::string remplissageId;         // patron : son remplissage (vide : aucun)
    int debut = 1;                     // remplissage : premier pas remplace (1 = toute la mesure)
    std::vector<std::string> garde;    // remplissage : lignes du patron qui continuent pendant le remplissage
    std::vector<LigneBatterie> lignes;
};

// Une phrase ecrite (FORMAT.md, "Phrases" ; regle phrase-lecture) : une ligne composee pour un role et un genre, en degres,
// durees, accents et glisses, sur 1 a 4 mesures de 4/4. Elle remplace le jeu calcule du role. "numero" est l'identifiant
// stable du reglage du plugin (jamais reutilise, 0 = pas de phrase).
struct NotePhrase
{
    double debut = 0.0, duree = 0.0; // en noires depuis le debut de la phrase
    int degre = 0;                   // 0 a 6 : rang au-dessus de la fondamentale de l'accord, dans le mode
    int octave = 0;
    int force = 85;
    bool glisse = false;             // chevauche la suivante : le portamento d'un synthe mono
};
struct PhraseEcrite
{
    std::string id;
    int numero = 0;
    std::string nom;                 // nom affiche
    std::string role;                // basse, arpege, melodie ou contrechant
    std::vector<std::string> genres;
    int pas = 16;                    // pas par mesure : 16, 12 (triolets de croches) ou 24 (triolets de doubles)
    int mesures = 1;
    std::vector<NotePhrase> notes;
};

// Une forme de morceau (paliers/PALIER-4.md 6 ; FORMAT.md, "Formes" ; regles forme-*) : la suite de ses parties
// (intro, couplet, refrain...), dans l'ordre joue. Le fichier les range de la plus courante a la plus rare ; "numero" est
// l'identifiant stable du reglage "forme" du plugin (jamais reutilise). Deux parties de meme nom partagent leur
// progression : 8 noms distincts au plus. Sa notice (source, niveau, test) est rangee avec les regles. Calculs dans
// compost/formes.h.
struct Forme
{
    std::string id;
    int numero = 0;
    std::string nom;                 // nom affiche ("Couplet-refrain avec pont")
    std::vector<std::string> parties; // identifiants de parties (compost::partiesConnues)
    std::vector<std::string> styles; // profils de style pesables ou elle est courante ; vide : tous les styles
};

struct Base
{
    // Regles et notices, dans l'ordre du manifeste puis du fichier. Un systeme, une famille de
    // modes et une table ont chacun leur notice ici, sous leur identifiant : source, niveau et test.
    std::vector<Regle> regles;
    std::vector<Systeme> systemes;
    std::vector<Mode> modes;
    std::vector<Table> tables;
    std::vector<Fonction> fonctions;
    std::vector<Profil> profils;
    std::vector<ProfilEcriture> ecritures;
    std::vector<Motif> motifs;
    std::vector<PatronBatterie> patrons; // patrons et remplissages de batterie
    std::vector<PhraseEcrite> phrases;         // phrases ecrites par role et par genre
    std::vector<Forme> formes;           // de la plus courante a la plus rare (ordre du fichier)
    std::vector<std::string> erreurs; // chaque message nomme le fichier et le champ

    bool valide() const { return erreurs.empty(); }
    const Regle* trouver (const std::string& id) const;
    const Systeme* systeme (const std::string& id) const;
    const Mode* mode (const std::string& idOuAlias) const;
    const Table* table (const std::string& id) const;
    const Fonction* fonction (const std::string& id) const;
    const Profil* profil (const std::string& id) const;
    const ProfilEcriture* ecriture (const std::string& id) const;
    const Motif* motif (const std::string& id) const;
    const PatronBatterie* patron (const std::string& id) const;
    const PhraseEcrite* phrase (const std::string& id) const;
    const PhraseEcrite* phraseDeNumero (int numero) const;
    const Forme* forme (const std::string& id) const;
};

// Les etiquettes de fonction d'un accord (ses sons, tels que degresAccord les rend). Regle : la
// fonction qui admet tous les noms de degres de l'accord ; a plusieurs, celle qui a le plus de
// declencheurs dans l'accord ; encore a egalite, toutes. Aucune : liste vide. Une exception passe avant.
std::vector<std::string> etiquettesDe (const Fonction&, const std::vector<Degre>& sons);

// Lit <dossier>/base.json puis les fichiers qu'il liste, dans l'ordre ecrit.
// Ne lance jamais d'exception. Avec la moindre erreur, la base rendue est vide.
Base chargerBase (const std::filesystem::path& dossier);

// Un fichier de la base deja en memoire (embarque dans le plugin) : son nom relatif a la base, comme sur disque
// ("base.json", "modes/fx.json"), et son contenu, qui doit vivre aussi longtemps que l'appel.
struct FichierBase
{
    std::string nom;
    std::string_view contenu;
};

// Meme lecture que depuis un dossier : meme manifeste, meme ordre, memes verifications, memes messages. Un fichier
// que le manifeste nomme et qui manque ici est "introuvable" ; deux fichiers de meme nom sont une erreur.
Base chargerBase (const std::vector<FichierBase>& fichiers);

const char* lettre (Niveau niveau); // "P", "C" ou "I"

// Les parties qu'une forme peut nommer, dans l'ordre ou un menu les montre : (identifiant, nom affiche).
const std::vector<std::pair<std::string, std::string>>& partiesConnues();
}
