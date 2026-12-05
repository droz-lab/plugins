#pragma once

#include <array>
#include <cstdint>

// Hasard a compteur (paliers/PALIER-1.md, module 10 ; regles hasard-compteur et hasard-cle).
// Un tirage est une fonction pure de sa cle : (graine, role, section, mesure, pas, usage).
// Pas d'etat, pas d'ordre d'appel : la meme cle rend le meme tirage (arithmetique entiere seulement),
// qu'on parte du debut ou du milieu. Changer un seul champ de la cle donne un tirage sans rapport.
namespace compost
{
// Philox4x32-10 (Salmon, Moraes, Dror et Shaw 2011, "Parallel random numbers: as easy as 1, 2, 3") :
// un compteur de quatre mots et une cle de deux mots donnent quatre mots. Dix tours.
std::array<std::uint32_t, 4> philox4x32 (std::array<std::uint32_t, 4> compteur, std::array<std::uint32_t, 2> cle);

// A quoi sert un tirage. Les numeros sont stables a vie, comme un identifiant de parametre :
// en changer un change toutes les compositions deja ecrites. Un nouvel usage prend un nouveau numero.
enum class Usage : std::uint16_t
{
    accord = 1,   // le choix d'un accord dans une progression
    catalogue = 2, // un tirage dans la queue du catalogue (regle catalogue-queue) ; pas = numero d'essai
    rang = 3,      // Nouvelle : une position tiree pres du rang (regle catalogue-rang)
    basseApproche = 4, // la note d'approche d'une ligne de basse (regles basse-approche, basse-approche-corpus) ; mesure = case
    arpegeMelange = 5, // un echange du melange d'un arpege (regle arpege-ordre) ; mesure = case, pas = tour x 64 + rang
    melodieSquelette = 6,   // une note du squelette de la melodie (regle melodie-recherche) ; mesure = case, pas = croche dans la case
    melodieRythme = 7,      // la cellule rythmique d'une paire de phrases (regle melodie-rythme) ; mesure = rang de la paire
    melodieRemplissage = 8, // les notes des temps faibles d'un intervalle du squelette (regle melodie-ornement) ; mesure = case, pas = croche
    melodieOrnement = 9,    // appoggiature ou retard sur un temps fort (regle melodie-ornement) ; mesure = case
    melodieForme = 10,      // la densite d'une mesure en forme melangee (regle melodie-forme) ; mesure = rang de la paire, pas = mesure dans la phrase
    melodiePassage = 11,    // un intervalle rempli de notes de passage (regle melodie-passage) ; mesure = case, pas = demi-noire de la note
    melodieSilence = 12,    // une note raccourcie de moitie (regle melodie-silences) ; mesure = case, pas = quart de noire de la note
    tenue = 13,             // une case qui reprend l'accord d'avant (regle progression-repetition) ; mesure = case, pas = essai (0 : generateur)
    accordOrnement = 14     // un ornement d'accord (regle accords-ornements) ; mesure = rang de l'accord, pas 0 : porte-t-il un ornement,
                            // pas 1 : lequel (melange), pas 2 : neuvieme ou sixte (note ajoutee)
};

// Qui tire. Memes regles que les usages. 0 : l'harmonie, commune a tous les roles.
inline constexpr std::uint16_t roleHarmonie = 0;
// Roles des lignes (paliers/PALIER-3.md, 4.1). Sans lien avec le reglage "role" du plugin (index 0 Basse, 1 Accords).
inline constexpr std::uint16_t roleBasse = 1, roleArpege = 2, roleMelodie = 3;

struct Cle
{
    std::uint64_t graine = 0;
    std::uint16_t role = roleHarmonie;
    std::uint32_t section = 0;
    std::uint32_t mesure = 0;
    std::uint32_t pas = 0;
    Usage usage = Usage::accord;
};

struct Tirage
{
    std::array<std::uint32_t, 4> mots {};

    // Deux entiers de 64 bits par tirage : rang 0 ou 1. Tout autre rang rend le rang 0.
    std::uint64_t entier (int rang = 0) const;
    // Un nombre dans [0, 1), sur 53 bits : k / 2^53. Jamais 1.
    double unite (int rang = 0) const;
};

// Mots du compteur : (role * 65536 + usage, section, mesure, pas). Cle : la graine, poids faible d'abord.
Tirage tirer (const Cle&);
}
