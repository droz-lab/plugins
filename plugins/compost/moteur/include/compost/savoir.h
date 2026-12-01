#pragma once

#include "compost/gammes.h"
#include "compost/hauteurs.h"
#include "compost/tables.h"

#include <filesystem>
#include <string>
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

struct Base
{
    // Regles et notices, dans l'ordre du manifeste puis du fichier. Un systeme, une famille de
    // modes et une table ont chacun leur notice ici, sous leur identifiant : source, niveau et test.
    std::vector<Regle> regles;
    std::vector<Systeme> systemes;
    std::vector<Mode> modes;
    std::vector<Table> tables;
    std::vector<std::string> erreurs; // chaque message nomme le fichier et le champ

    bool valide() const { return erreurs.empty(); }
    const Regle* trouver (const std::string& id) const;
    const Systeme* systeme (const std::string& id) const;
    const Mode* mode (const std::string& idOuAlias) const;
    const Table* table (const std::string& id) const;
};

// Lit <dossier>/base.json puis les fichiers qu'il liste, dans l'ordre ecrit.
// Ne lance jamais d'exception. Avec la moindre erreur, la base rendue est vide.
Base chargerBase (const std::filesystem::path& dossier);

const char* lettre (Niveau niveau); // "P", "C" ou "I"
}
