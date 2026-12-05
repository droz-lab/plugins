#pragma once

#include "compost/lignes.h"
#include "compost/savoir.h"

#include <string>
#include <vector>

// La batterie (paliers/PALIER-4.md 7, etape T ; regles batterie-* de savoir/regles/batterie.json, patrons de
// savoir/batterie/patrons.json). Un patron source par style, repete sur toute la piece, des remplissages en fin de
// phrase, et la relation entre la basse et le kick (Suit, Evite, Libre). Rien n'est tire au hasard : memes reglages,
// memes notes. Les notes ont pour hauteur le numero General MIDI de l'instrument (regle batterie-gm) et pour voix le
// rang de l'instrument dans instrumentsBatterie().
namespace compost
{
struct Composition;
struct Recette;

struct InstrumentBatterie
{
    const char* nom;    // tel que les patrons l'ecrivent
    int note;           // numero General MIDI (canal 10)
};

// Les instruments connus, dans l'ordre des lignes de la partition de percussion.
const std::vector<InstrumentBatterie>& instrumentsBatterie();

// Les patrons d'un style, du plus simple au plus dense (regle batterie-densite : attaques par mesure, puis ordre de la
// base). Vide si le style est inconnu.
std::vector<const PatronBatterie*> patronsDuStyle (const Base&, const std::string& style);

// Les styles de la base, dans l'ordre de leur premier patron.
std::vector<std::string> stylesBatterie (const Base&);

// Attaques par mesure d'un patron (toutes lignes, notes fantomes comprises).
double attaquesParMesure (const PatronBatterie&);

// La relation Basse et kick effective : celle de la recette, sinon celle du patron, sauf si le jeu de basse est ecrit
// dans la recette (Libre ; regle batterie-basse-defaut).
BasseKick basseKickDe (const Base&, const Roles&);

// La batterie de toute la piece (4/4 seulement : erreur sinon).
LigneRole jouerBatterie (const Base&, const Composition&, const ReglagesBatterie&);

// La basse posee recalee sur le kick de la batterie (Suit ou Evite) : la cible de chaque case, rythme du kick. Libre :
// la ligne rendue telle quelle.
LigneRole basseSurKick (const Composition&, const LigneRole& basse, const LigneRole& batterie, BasseKick);

// Etape AG (question 6 b de Fx ; regles batterie-fantomes, batterie-ouverture) : les reglages de jeu, apres le patron
// et la basse calee sur le kick (qui juge les kicks sur les forces du patron), avant la courbe de tension.
// Ouverture du charley : sur chaque mesure, round(4 x ouverture) charleys fermes des contretemps de croche deviennent
// ouverts, dans l'ordre "et" du 4, du 2, du 3, du 1 (le charley ouvert du "et" du 4 qui relance la mesure, puis les
// contretemps de la house) ; un contretemps sans charley ferme n'en gagne pas. Force des fantomes : les notes a la
// force fantome du patron prennent fantomes x la force d'une attaque (0,35 : 30, celle d'avant ; 0 : elles se taisent).
// Le swing ne se pose pas ici : il se pose avec le ternaire, au dernier moment (compost/ternaire.h).
void reglerBatterie (LigneRole&, const ReglagesBatterie&);

// Etape AG (regle rythme-ternaire) : le swing de chaque role a l'export. Ternaire : 1 partout ; la batterie prend le plus
// grand de son swing et du ternaire ; la basse calee sur le kick (Suit, Evite) prend celui de la batterie.
SwingRoles swingDesRoles (const Base&, const Recette&);

const char* nomBasseKick (BasseKick);
const char* nomRemplissage (Remplissage);
}
