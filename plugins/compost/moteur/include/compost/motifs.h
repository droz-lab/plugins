#pragma once

#include "compost/savoir.h"

#include <cstdint>
#include <vector>

// Motifs de jeu d'accords (paliers/CADRAGE-CATALOGUE.md, section 5 ; regle motif-lecture). Un motif dit comment un
// accord est joue pendant sa duree : plaque, blanches, croches, skank, gallop... Il ne joue que les notes de l'accord
// realise par la conduite des voix ; la batterie viendra a part (palier 3).
//
// Lecture d'une grille : chaque attaque (X, x, g) dure jusqu'au symbole suivant qui n'est pas une tenue (-) ; le
// dernier pas d'une note est raccourci au "gate" du motif ; une note fantome (g) dure 30 % d'un pas au plus. Le swing
// retarde le second pas de chaque paire. Un motif plus court que l'accord se repete depuis le debut de l'accord ; plus
// long, il est coupe au changement d'accord. Tout est deterministe : memes entrees, memes notes.
namespace compost
{
// Forces des symboles (SUPPOSE du cadrage, a regler a l'oreille). 85 = la velocite de reference du role.
constexpr int forceAccent = 110, forceAttaque = 85, forceFantome = 30,
              forceDouce = 65; // la premiere double apres le kick, les notes de passage d'une phrase ecrite

// Une attaque du motif, dates en fraction de sa longueur (0 a 1).
struct Frappe
{
    double debut = 0.0, fin = 0.0;
    std::uint32_t voix = 0; // masque : bit 0 = la voix grave (basse) ; "A" = toutes, "H" = toutes sauf la basse
    int force = forceAttaque;
    bool operator== (const Frappe&) const = default;
};

// Un motif pret a jouer : ses frappes triees par debut, puis par ligne.
struct MotifCompile
{
    std::vector<Frappe> frappes;
    double noires = 0.0;       // longueur du motif en noires ; 0 : la duree de l'accord (motif "duree": "accord")
    bool basseTenue = false;   // aucune ligne ne touche la basse : elle tient l'accord entier (plaque)
};

constexpr std::uint32_t voixToutes = 0xFFFFFFFFu;

MotifCompile compiler (const Motif&);

// Une note rythmee : dates en noires depuis le debut de la piece, voix = rang de la voix (0 = basse).
struct NoteRythmee
{
    double debut = 0.0, fin = 0.0;
    int voix = 0;
    int hauteur = 0;
    int force = forceAttaque;
    bool operator== (const NoteRythmee&) const = default;
};

// Joue le motif sur une suite d'accords realises (hauteurs[case][voix], de la basse vers le haut), chaque case durant
// "noiresParCase" noires, en ne gardant que les voix du masque "jouees". Une hauteur doublee a la meme date ne sonne
// qu'une fois (la voix la plus grave la porte) ; une note rejouee alors qu'elle sonne encore coupe la precedente.
// "tenir" (notes communes tenues) : une note qui dure toute sa case et se retrouve, entiere aussi, dans la case
// suivante se prolonge au lieu d'etre rejouee ; cela n'arrive qu'aux notes plaquees (question 6 du cadrage, choix a
// en SUPPOSE). Notes triees par debut, puis voix.
std::vector<NoteRythmee> rythmer (const MotifCompile&, const std::vector<std::vector<int>>& hauteurs, double noiresParCase,
                                  bool tenir, std::uint32_t jouees = voixToutes);

// Etape Y de la chaine 5 (duree et motif par case) : la meme lecture, chaque accord avec sa date, sa duree et son
// motif. rythmer() est ce cas avec des accords de meme duree, joues l'un apres l'autre avec le meme motif.
struct AccordRythme
{
    const MotifCompile* motif = nullptr; // nul : rien ne joue (silence de l'accord)
    std::vector<int> hauteurs;           // de la basse vers le haut
    double debut = 0.0, duree = 0.0;     // en noires
};
std::vector<NoteRythmee> rythmerAccords (const std::vector<AccordRythme>&, bool tenir, std::uint32_t jouees = voixToutes);

// Densite d'un motif, pour ranger le menu du plus simple au plus dense : nombre de dates d'attaque distinctes (toutes
// lignes confondues), ramene a une mesure de 4/4 (un motif en 2/4 compte double, il se repete deux fois). Un motif qui
// s'etale sur l'accord ("duree": "accord") compte ses attaques telles quelles (1 pour le plaque).
double attaquesParMesure (const Motif&);

// Vrai si le motif est le plaque : une seule frappe, toutes les voix, toute la duree de l'accord.
bool plaque (const MotifCompile&);
}
