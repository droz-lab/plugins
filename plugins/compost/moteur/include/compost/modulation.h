#pragma once

#include "compost/savoir.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Modulation et emprunts phrases (etape AI de la chaine 6 ; regles modulation-tons-voisins, modulation-pivot,
// modulation-retour et modulation-directe de savoir/regles/progressions.json).
//
// Une partie peut etre dans un autre ton que le ton principal du morceau. Les tons voisins d'abord (Open Music Theory,
// Gotham et al., "Extended Tonicization and Modulation to Closely Related Keys", lu le 2026-12-05 : armatures a une
// alteration au plus ; en majeur I -> V et I -> vi sont les plus courants, en mineur i -> III et i -> v), puis le
// changement de ton du pop (un demi-ton ou un ton plus haut, souvent au dernier refrain : NPR 2022 d'apres Chris Dalla
// Riva, un quart des numeros un du Billboard des annees 1960 a 1990 ; Griffiths 2015, Popular Music 34(1), le resume).
//
// La partie est composee dans son ton (tonique et mode de la recette) ; la section dit d'ou elle vient
// ("modulation.depuis", le ton principal) et comment elle y entre et en sort :
// - pivot : un accord commun aux deux tons, de preference une sous-dominante dans les deux (ii, IV), a defaut l'ancienne
//   tonique devenue sous-dominante ; jamais la dominante de l'un ou de l'autre (Open Music Theory : "V becomes I" est
//   un mauvais pivot). Puis la dominante du nouveau ton et sa tonique : la cadence qui l'etablit ;
// - dominante : la dominante (secondaire, vue de l'ancien ton) du nouveau ton, puis sa tonique ;
// - directe : rien de prepare (changement de ton par phrase), et par defaut pas de retour.
// Retour (vrai par defaut, sauf directe) : la derniere case est la dominante du ton principal, ecrite comme un accord
// applique dans le ton de la partie ("V7/IV") : la partie suivante, dans le ton principal, entre sur une cadence. Un
// cycle assez long ajoute avant elle un pivot de retour (sous-dominante du ton principal, commune aux deux).
// Les cases de passage remplacent ce que la section ecrit a leur place. Rien n'est tire au hasard.
namespace compost
{
// Ou est une partie par rapport au ton principal.
enum class TonVoisin
{
    principal,
    dominante,
    sousDominante,
    relatif,
    relatifDominante,
    relatifSousDominante,
    homonyme,
    demiTon,
    ton
};
inline constexpr int nbTonsVoisins = 9;
const char* nomTonVoisin (TonVoisin);                        // "dominante", "relatif-dominante"...
std::optional<TonVoisin> lireTonVoisin (std::string_view);

enum class Passage
{
    directe,
    pivot,
    dominante
};
const char* nomPassage (Passage);                            // "directe", "pivot", "dominante"
std::optional<Passage> lirePassage (std::string_view);

// Un ton : la classe de sa tonique (0 = do) et l'identifiant de son mode.
struct Tonalite
{
    int classe = 0;
    std::string mode;
    bool operator== (const Tonalite&) const = default;
};

// Majeur si la tierce du mode est majeure (ionien, lydien, mixolydien...), mineur sinon.
bool modeMajeur (const Systeme&, const Mode&);

// Le ton d'une partie (regle modulation-tons-voisins). Dominante, sous-dominante, demi-ton et ton : meme mode, tonique
// a +7, +5, +1, +2 demi-tons. Relatif : un mode majeur donne l'eolien a +9, un mode mineur l'ionien a +3 ; relatif de
// la dominante et de la sous-dominante : le relatif de ces tons (majeur : iii et ii ; mineur : VII et VI). Homonyme :
// meme tonique, ionien <-> eolien. Rien si le mode est inconnu ou si le systeme n'a pas 12 pas.
std::optional<Tonalite> tonDe (const Base&, const Tonalite& principal, TonVoisin);

// Les cases de passage d'un cycle de "n" cases compose dans "section", venant de "principal" : un chiffrage classique
// (lu dans le mode de la section) par case de passage, "" ailleurs. "sons" : 3 (triades : V), 4 (V7).
// Cycle de 2 : seulement l'entree (dominante, tonique). Directe : seulement le retour s'il est demande.
// Rend n chaines vides si les deux tons sont les memes, ou si rien ne s'ecrit (mode sans triades).
std::vector<std::string> casesDePassage (const Base&, const Tonalite& section, const Tonalite& principal, Passage,
                                         bool retour, int n, int sons);

// Le pivot choisi (accord commun), en chiffrage dans le mode de la section ; vide s'il n'y en a aucun.
std::string pivotEntre (const Base&, const Tonalite& section, const Tonalite& principal, bool retour);
}
