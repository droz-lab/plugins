#pragma once

#include <filesystem>
#include <string>
#include <vector>

// Base de connaissances de Compost : les regles, chacune avec son identifiant, sa source,
// son niveau de preuve et son test. Format des fichiers : plugins/compost/savoir/FORMAT.md.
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

struct Base
{
    std::vector<Regle> regles;        // dans l'ordre du manifeste, puis du fichier
    std::vector<std::string> erreurs; // chaque message nomme le fichier et le champ

    bool valide() const { return erreurs.empty(); }
    const Regle* trouver (const std::string& id) const;
};

// Lit <dossier>/base.json puis les fichiers qu'il liste, dans l'ordre ecrit.
// Ne lance jamais d'exception. Avec la moindre erreur, aucune regle n'est rendue.
Base chargerBase (const std::filesystem::path& dossier);

const char* lettre (Niveau niveau); // "P", "C" ou "I"
}
