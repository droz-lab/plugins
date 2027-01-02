// Droz Riff : un motif, des courbes et des reglages en texte, pour l'etat du projet, les memoires et la bibliotheque.
// Fil de l'interface seulement.
#pragma once

#include "Reglages.h"
#include "moteur/Mouvement.h"

namespace riff
{
/** « famille;longueur:pas,hauteurs,duree,accent,glisse,noyau,genre ...|longueur:... » */
juce::String ecrire (const Riff& r);
bool lire (const juce::String& t, Riff& r);

/** « courbe;courbe;...#liens » : une courbe faite a la main garde ses points, une autre ses reglages. */
juce::String ecrire (const Mouvements& m);
/** Un texte vide ou illisible donne des courbes vides. */
/** v : les potards, pour lire un lien d'avant la 0.3 (des places fixes) autour d'eux. */
void lire (const juce::String& t, const Valeurs& v, Mouvements& m);

/** « id=valeur id=valeur ... » pour les reglages de ces groupes. prefixe : enleve du nom (« s1_ »). */
juce::String ecrire (const Valeurs& v, std::initializer_list<Groupe> groupes, const juce::String& prefixe = {});
/** Pose ce qui est lu, laisse le reste. Renvoie le nombre de noms inconnus. */
int lire (const juce::String& t, Valeurs& v, const juce::String& prefixe = {});
} // namespace riff
