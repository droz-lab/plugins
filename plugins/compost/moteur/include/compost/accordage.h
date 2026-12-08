#pragma once

#include "compost/hauteurs.h"

#include <cstdint>
#include <string>
#include <vector>

// Micro-tonalite (etape BH de la chaine 7, palier 6 ; regle accordage-micro de savoir/regles/gammes.json).
//
// La musique se compose toujours dans le systeme (douze pas, sept noms) ; l'accordage dit seulement a quelle hauteur
// chaque note sonne. L'ecart d'une note se lit sur son degre au-dessus de la tonique : le degre du mode quand le mode a
// cette classe, sinon l'orthographe par defaut de l'accordage. Il est donc le meme pour toutes les notes de meme classe
// dans un ton : une table de "periode" ecarts (en cents) par ton suffit, et le plugin, l'export et le rendu la lisent.
//
// Limites (dites par la regle) : l'accordage suit la tonique de la partie (une modulation change la table, pas le
// calcul) ; en juste intonation fixe, l'accord de ii a une quinte courte d'un comma (22 cents) : c'est le prix connu
// d'une juste intonation sur la tonique. Aucun "12" ici : tout vient du systeme et de l'accordage.
namespace compost
{
struct Mode;

// L'accordage "id" du systeme, ou nullptr. "" et "tempere" : nullptr (le tempere n'est pas un accordage a part).
const Accordage* accordageDe (const Systeme&, const std::string& id);

// Cents du degre relatif "d" au-dessus de la tonique selon l'accordage (une octave plus haut pour un nom au-dela de la
// periode, comme pasRelatif).
double centsDegre (const Systeme&, const Accordage&, Degre d);

// Ecart du degre relatif "d" a sa hauteur temperee, en cents (positif : plus haut que le tempere).
double ecartDegre (const Systeme&, const Accordage&, Degre d);

// La table des ecarts d'un ton : pour chaque classe absolue (0 a periode - 1, do = 0 en 12-tet), l'ecart en cents de la
// note de cette classe. "mode" peut etre nul (orthographe par defaut seule). Vide si le systeme n'a pas de periode.
std::vector<double> ecartsDuTon (const Systeme&, const Accordage&, const Mode* mode, Degre tonique);

// MIDI Tuning Standard, accordage d'une note en temps reel (Real Time Single Note Tuning Change, F0 7F 7F 08 02) :
// chaque touche 0 a 127 recoit la hauteur "touche + ecart de sa classe". Les messages complets, F0 et F7 compris (deux
// messages de 64 touches). "ecarts" a une entree par classe ; hors bornes ou vide : aucun message.
std::vector<std::vector<std::uint8_t>> messagesMts (const std::vector<double>& ecarts);

// Relit des messages MTS (ceux de messagesMts, ou d'un fichier) : l'ecart en cents de chaque touche 0 a 127 (0 pour une
// touche non accordee). Rend faux si un message n'est pas un MTS d'accordage de notes.
bool lireMts (const std::vector<std::vector<std::uint8_t>>& messages, double (&ecartTouche)[128]);
}
