#pragma once

#include "compost/accords.h"
#include "compost/lignes.h"
#include "compost/savoir.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

// Courbe de tension et forme qui pilote la musique (etape AE de la chaine 6 ; decision du 01/12 ; regles
// tension-harmonique, tension-courbe, tension-roles et forme-profil de savoir/regles/navigateur-formes.json).
//
// 1. Tension harmonique de chaque case : distance de Lerdahl de la tonique a l'accord, delta = i + j + k (Tonal Pitch
//    Space ; regles lues dans Henry 2017 et Wagner 2014, recherche/passe2-C-harmonie-constantes.md 2.2), plus la
//    tension de surface (+2 renverse, +1 par son au-dela de la triade). C'est la tension hierarchique la plus simple :
//    la tonique domine tout le cycle.
// 2. Courbe de tension d'une partie, de 0 a 1 par case : l'energie de la partie (son profil, ou le reglage), plus
//    l'ecart de la tension harmonique a sa moyenne dans la partie, plus l'arche de la phrase (sommet vers les deux
//    tiers), plus la pente de la partie (une montee monte). Elle se lit, elle ne compose rien.
// 3. Ce que les roles en font, par ordre de poids des indices de tension mesures par Farbood (2012 : nuance et
//    hauteur de la melodie 3, densite des attaques 2, harmonie 1) : la velocite de toutes les notes suit la courbe ;
//    le registre de la melodie et l'ouverture de l'arpege suivent l'energie de la partie ; sa densite eclaircit la
//    batterie et l'arpege, ou change d'un cran la densite de la melodie.
// Rien n'est tire au hasard. Une recette sans "tension" donne les fichiers d'avant, a l'octet.
namespace compost
{
struct Composition;

// Le profil d'une partie de la forme (regle forme-profil) : energie et densite de 0 a 1, registre de la melodie en
// demi-tons, facteur de la cadence en fin de phrase (multiplie harmonie.cadence : 0,5 ouverte, 1,5 conclusive), pente
// de l'energie sur la partie (de -pente/2 au debut a +pente/2 a la fin).
struct ProfilPartie
{
    std::string partie;
    double energie = 0.5;
    double densite = 0.6;
    int registre = 0;
    double cadence = 1.0;
    double pente = 0.0;
};

// Le profil d'une partie connue (compost::partiesConnues) ; inconnue : celui de la boucle (neutre).
ProfilPartie profilPartie (const std::string& partie);
const std::vector<ProfilPartie>& profilsParties();
// Le profil d'une partie avec une energie donnee (-1 : celle du profil). Densite et registre suivent l'ecart d'energie :
// densite + ecart, registre + 5 x ecart demi-tons (arrondi).
ProfilPartie profilSelon (const std::string& partie, double energie);

// Distance de Lerdahl d'un accord a un autre dans un mode (12 pas seulement) : i (regions sur le cercle des quintes),
// j (quintes entre fondamentales sur le cercle de la region), k (classes nouvelles aux niveaux fondamentale, quinte,
// triade, diatonique). -1 si le systeme n'a pas 12 pas par octave.
int distanceLerdahl (const Systeme&, const Gamme& mode, const Accord& depuis, const Accord& vers);

// Tension harmonique brute de chaque case de la piece : distance depuis l'accord de tonique du mode, plus la surface.
// Vide si la composition a echoue ou si le systeme n'a pas 12 pas.
std::vector<int> tensionHarmonique (const Base&, const Composition&);

// Cases par phrase d'un cycle (comme la regle progression-cadence) : 4 dans un cycle d'au moins 8 cases multiple de 4,
// sinon le cycle entier.
int casesParPhrase (int cycle, int phrase = 0);

// La courbe de tension de toute la piece, une valeur de 0 a 1 par case (regle tension-courbe). energies[s] : l'energie
// voulue de la section s (-1 : celle de son profil) ; vide : celle de la recette (sections[s].energie). Sans tension harmonique (systeme qui n'a pas 12 pas) : energie, arche et pente seulement.
std::vector<double> courbeTension (const Base&, const Composition&, const std::vector<double>& energies);

// Facteur de velocite d'une tension t (regle tension-roles) : 0,7 + 0,6 t (1 a t = 0,5 ; SUPPOSE).
double nuance (double t);
inline int nuancer (int force, double t) { return std::clamp (static_cast<int> (std::lround (force * nuance (t))), 1, 127); }

// Velocites d'une ligne suivant la courbe : chaque note prend le facteur de la case ou elle commence.
void nuancerLigne (LigneRole&, const std::vector<double>& courbe, double noiresParCase);

// Densite d'une partie appliquee aux roles (regle tension-roles). Batterie : sous 0,5 sans notes fantomes et charleston
// sur les temps seulement, sous 0,3 un temps sur deux. Arpege : sous 0,5 une note sur deux (celles qui tombent sur la croche), la note
// gardee tient jusqu'a la suivante ou deux fois sa duree. Melodie : un cran plus clairsemee sous 0,45, plus dense au-dela
// de 0,85 (rondes < blanches < noires < croches).
// Seules les notes qui commencent dans [debut, fin) (en noires) sont touchees.
void eclaircirBatterie (LigneRole&, double densite, double debut = 0.0, double fin = 1.0e18);
void eclaircirArpege (LigneRole&, double densite, double debut = 0.0, double fin = 1.0e18);
DensiteMelodie densiteSelon (DensiteMelodie, double densite);
// Registre de la melodie decale de "registre" demi-tons ; octaves de l'arpege, une de plus a partir d'une energie de 0,75.
Tessiture registreSelon (Tessiture, int registre);
int octavesSelon (int octaves, double energie);

// Les reglages des roles d'une partie selon son profil (registre, densite, ouverture), appliques avant de composer.
void reglerRoles (Roles&, const ProfilPartie& profil);
}
