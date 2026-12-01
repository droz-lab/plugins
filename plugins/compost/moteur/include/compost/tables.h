#pragma once

#include "compost/accords.h"
#include "compost/hauteurs.h"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Tables de comptage (paliers/PALIER-1.md, module 5). Format des fichiers : savoir/FORMAT.md, "Tables".
// Une table dit combien de fois des suites d'accords se rencontrent dans un corpus. Elle ne calcule
// ni probabilite ni surprise : c'est le travail du generateur (etape 4).
namespace compost
{
// Une suite d'accords et son compte.
struct Ligne
{
    std::vector<int> suite;        // rangs dans les symboles du comptage
    std::int64_t occurrences = 0;  // nombre de fois ou la suite se rencontre
    int analyses = 0;              // nombre d'analyses du corpus ou elle se rencontre au moins une fois
};

// Un vocabulaire et les suites comptees dans ce vocabulaire.
// Un passage = des accords qui se suivent dans un meme ton, sans coupure. Deux accords identiques
// qui se suivent n'en font qu'un : une suite ne contient jamais deux fois de suite le meme symbole.
struct Comptage
{
    std::string nom;                  // "fondamentales", "triades", "accords"
    bool enAccords = false;           // faux : les symboles sont des degres ; vrai : des accords
    std::vector<std::string> ecrits;  // les symboles comme ils sont ecrits dans le fichier
    std::vector<Degre> degres;        // un par symbole si ! enAccords
    std::vector<Accord> accords;      // un par symbole si enAccords
    std::int64_t passages = 0;        // nombre de passages comptes
    std::vector<std::pair<std::string, std::int64_t>> hors; // accords que ce vocabulaire n'ecrit pas : raison, nombre
    // suites[n - 1] : les suites de n symboles. Les fonctions de recherche ci-dessous supposent ce que le
    // chargeur garantit : chaque ligne a n symboles, et les lignes sont triees par ordre croissant de suite.
    std::vector<std::vector<Ligne>> suites;

    int longueur() const { return static_cast<int> (suites.size()); } // la plus longue suite comptee
    int rang (std::string_view ecrit) const;                          // -1 si le symbole n'existe pas
    std::int64_t total (int longueur) const;                          // somme des occurrences des suites de cette longueur
    const Ligne* trouver (const std::vector<int>& suite) const;       // nullptr si elle n'a jamais ete rencontree
    std::int64_t occurrences (const std::vector<int>& suite) const;   // 0 si elle n'a jamais ete rencontree

    // Les suites qui prolongent "contexte" d'un symbole, triees par ce symbole.
    // Contexte vide : tous les symboles. Contexte trop long pour la table, ou jamais prolonge : rien.
    std::span<const Ligne> suivants (const std::vector<int>& contexte) const;
};

struct Archive
{
    std::string url;
    std::string sha256;
};

// D'ou vient une table : de quoi refaire le comptage et le verifier.
struct Corpus
{
    std::string nom;
    std::string version;
    std::string recupere;   // date de recuperation, "2026-12-01"
    std::string script;     // le script qui a compte, relatif au dossier du plugin
    int analyses = 0;       // nombre d'analyses comptees
    int morceaux = 0;       // nombre de morceaux distincts
    std::vector<Archive> archives;
};

// Une table. Sa notice (source, licence, niveau, test) est rangee avec les regles, sous son identifiant.
struct Table
{
    std::string id;
    std::string systeme;
    std::string fichier;
    Corpus corpus;
    std::vector<Comptage> comptages;

    const Comptage* comptage (std::string_view nom) const;
};
}
