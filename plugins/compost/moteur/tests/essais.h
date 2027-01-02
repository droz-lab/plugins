#pragma once

#include <filesystem>
#include <string>

// Outillage commun aux tests du moteur. Sans dependance : un echec s'affiche et compte.
void verifier (bool condition, const std::string& quoi);

// Les tests que les regles de la base peuvent nommer dans leur champ "test".
bool testConnu (const std::string& nom);

void essaisSavoir (const std::filesystem::path& exemples, const std::filesystem::path& savoir);
void essaisTheorie (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // hauteurs, gammes, modes, accords
void essaisOracle (const std::filesystem::path& exemples, const std::filesystem::path& savoir);  // contre music21
void essaisTables (const std::filesystem::path& exemples, const std::filesystem::path& savoir);  // tables de comptage
void essaisHasard (const std::filesystem::path& exemples, const std::filesystem::path& savoir);  // hasard a compteur, calcul reproductible
void essaisProgression (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // modele, fonctions, profils, progressions
void essaisVoix (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // conduite des voix, critique
void essaisRecette (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // recette, composition, exports, fichiers de reference
void essaisMotifs (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // jeux d'accords
void essaisSuggestions (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // saisie accord par accord
void essaisCatalogue (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // catalogue des progressions
void essaisStyles (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // tables par style, ponderation, scores
void essaisFamilles (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // familles de fonctions
void essaisLignes (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // basse et arpege lies aux accords
void essaisMelodie (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // melodie liee aux accords
void essaisElastiques (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // voix elastiques, critique melodie contre accords, sorties
void essaisBatterie (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // batterie, basse et kick
void essaisNavigateur (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // navigateur de progressions, formes du morceau
void essaisTension (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // courbe de tension, profils des parties
void essaisOrnements (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // ornements d'accords
void essaisTernaire (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // ternaire, swing, fantomes, ouverture du charley
void essaisGroove (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // grooves, accords et melodie sur les accents
void essaisModulation (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // tons voisins, pivot, retour
void essaisCritique (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // critique d'une piece entiere, reparations
void essaisMessages (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // courbes de CC, ducking sur la grosse caisse
void essaisContrechant (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // contrechant (etape AO)
void essaisNappe (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // nappe (etape AN)
void essaisBend (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // pitch bend de la melodie, lettres de la forme
void essaisGrille (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // grille texte en degres (etape BB)
void essaisRetouche (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // retouches faites dans Live (etape BE)
void essaisFx (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // FX / Transitions (etape CF)
void essaisPhrases (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // phrases ecrites par genre
void essaisAccordage (const std::filesystem::path& exemples, const std::filesystem::path& savoir); // micro-tonalite (etape BH)
