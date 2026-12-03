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

const char* nomBasseKick (BasseKick);
const char* nomRemplissage (Remplissage);
}
