// Le dossier de live (nom de l'univers : Universe) : toutes les memoires de tous les plugins Droz d'un live, rangees
// ensemble comme un projet, pour enregistrer "le live du 9 juin 2027" et le rouvrir ailleurs.
//   <donnees>/Droz/Univers.txt   : racine=<dossier des lives>  et  live=<nom du live courant>
//   <racine>/<live>/<plugin>/    : ce que chaque plugin y range
// Acces fichiers : jamais dans processBlock.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace droz::univers
{
namespace fs = std::filesystem;

/** Dossier de donnees du poste (comme juce userApplicationDataDirectory) + "Droz". Variable DROZ_DONNEES pour les
    tests. */
fs::path dossierDroz();

/** Ou vivent les lives (defaut : <donnees>/Droz/Lives ; reglable, par exemple une cle USB). */
fs::path racine();
bool choisirRacine (const fs::path& dossier);

/** Le live en cours (defaut : "Live"). Cree s'il n'existe pas. */
std::string liveCourant();
fs::path dossierLive();
bool choisirLive (const std::string& nom);

/** Le dossier d'un plugin dans le live en cours (cree s'il manque). Exemple : dossierPlugin ("drum-sequencer"). */
fs::path dossierPlugin (const std::string& plugin);

/** Les lives de la racine, par nom. */
std::vector<std::string> lives();

/** Copie le live en cours sous un autre nom (sans l'ecraser s'il existe) et en fait le live en cours. */
bool enregistrerSous (const std::string& nouveauNom);

/** Premiere ouverture : recopie un ancien dossier de plugin (ex. Droz/Drum Sequencer) dans le live, s'il y est vide. */
bool reprendreAncien (const fs::path& ancien, const std::string& plugin);

/** Un nom de live acceptable (pas vide, pas de / \ : * ? " < > |, pas "." ni ".."). */
bool nomValide (const std::string& nom);
} // namespace droz::univers
