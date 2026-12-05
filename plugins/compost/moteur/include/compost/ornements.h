#pragma once

#include "compost/motifs.h"

#include <cstdint>
#include <string>
#include <vector>

// Ornements d'accords (etape AF de la chaine 6 ; retour 14 de Fx du 04/12, question 5 du 05/12, reponse b : un menu du
// type et un curseur de quantite ; regle accords-ornements). Sources : Wikipedia "Nonchord tone" et "Added tone chord"
// (lues le 04/12) ; Peterson, "Embellishing Tones", Open Music Theory (lu le 05/12).
//
// Un ornement se pose sur les notes deja rythmees des accords (compost::rythmerAccords) ; les accords eux-memes (la
// conduite des voix) ne changent pas. Trois types, sur la voix du haut :
// - appoggiature : la voix du haut attaque le degre de la gamme juste au-dessus de sa note (un ou deux demi-tons), sur le
//   temps fort du changement d'accord, et la rejoint par degre descendant (Open Music Theory : "usually on a strong
//   part of the beat", "left by step", "more common ... left by motion downward"). Elle dure la moitie de la premiere
//   frappe, une noire au plus ; une frappe plus courte qu'une croche est remplacee entiere, la frappe suivante de la
//   voix du haut, dans le meme accord, est la resolution (sans elle : pas d'appoggiature). La resolution est un peu plus
//   douce (force x 0,8, SUPPOSE).
// - note ajoutee : une triade majeure ou mineure recoit sa neuvieme (add9, seconde majeure au-dessus de la fondamentale)
//   ou sa sixte majeure (add6), sans septieme (Wikipedia "Added tone chord") ; la note doit etre dans la gamme. Elle se
//   place entre les voix du haut, la ou elle est le plus loin des notes de l'accord (jamais doublee), et suit les
//   frappes de la voix du haut (force x 0,85, SUPPOSE). Neuvieme deux fois sur trois (SUPPOSE).
// - anticipation : la note du haut de l'accord suivant est jouee une croche avant le changement, sur le temps faible
//   ("a chord tone heard early", "usually on a weaker part of the beat", quittee par la meme note : elle est rejouee au
//   changement) ; la voix du haut de l'accord d'avant s'arrete la. Pas d'anticipation sur le premier accord de la liste,
//   ni quand la note est deja dans l'accord d'avant (rien a anticiper), ni sur un accord de moins de deux croches.
// "melange" tire le type de chaque accord ornemente parmi les trois.
//
// La quantite est la chance qu'un accord porte un ornement : un tirage par accord (compost::Usage::accordOrnement),
// compare a la quantite ; plus de quantite = les memes accords, plus d'autres. Deterministe : memes entrees, memes notes.
namespace compost
{
enum class TypeOrnement : int
{
    appoggiature = 0,
    ajoutee = 1,
    anticipation = 2,
    melange = 3
};
inline constexpr int nbTypesOrnement = 4;
// "appoggiature", "ajoutee", "anticipation", "melange" (noms de la recette : harmonie.ornements.type).
const char* nomOrnement (TypeOrnement);
bool typeOrnementDe (const std::string& nom, TypeOrnement&);

struct ReglagesOrnements
{
    TypeOrnement type = TypeOrnement::appoggiature;
    double quantite = 0.0;   // 0 a 1 : chance qu'un accord porte un ornement ; 0 : rien ne change
    std::uint64_t graine = 0;
    double avance = 0.5;     // anticipation : en noires (une croche)
    bool operator== (const ReglagesOrnements&) const = default;
};

// Un ornement pose : l'accord (rang dans la liste), son type (jamais "melange"), la note ornementale et la note de
// l'accord qu'elle orne (appoggiature : sa resolution ; anticipation : la meme ; note ajoutee : la voix du haut), ses dates.
struct Ornement
{
    int accord = 0;
    TypeOrnement type = TypeOrnement::appoggiature;
    int hauteur = 0, reelle = 0;
    double debut = 0.0, fin = 0.0;
};

struct AccordsOrnes
{
    std::vector<NoteRythmee> notes;          // toutes les notes des accords, ornements compris, triees par debut puis voix
    std::vector<Ornement> ornements;         // dans l'ordre des accords
    std::vector<bool> dessusChange;          // par accord : ses notes de voix du haut ne sont plus celles d'avant
    int voixAjoutee = 0;                     // la voix des notes ajoutees (une de plus que la plus haute des accords)
};

// "notes" : les notes rythmees des accords (voix = rang dans les hauteurs de l'accord, 0 = la basse) ; "accords" : leurs
// dates, durees et hauteurs (le motif n'est pas lu) ; "gamme" : les classes absolues (0 = do) de la gamme jouee.
// Quantite nulle, aucun accord ou aucune gamme : les notes telles quelles.
AccordsOrnes orner (const std::vector<NoteRythmee>& notes, const std::vector<AccordRythme>& accords, const std::vector<int>& gamme,
                    const ReglagesOrnements&);

// La fondamentale (classe absolue) d'une triade majeure, mineure ou diminuee lue dans ses hauteurs (doublures permises),
// -1 sinon (autre accord, accord de plus ou moins de trois classes). "qualite" : 0 majeure, 1 mineure, 2 diminuee.
int fondamentaleTriade (const std::vector<int>& hauteurs, int& qualite);
}
