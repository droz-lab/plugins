// Les images des cartes : lues une fois, reduites, gardees sur le disque. Sans reseau, les cartes gardent leur image
// (ecrit par YoY pour les captures, PR 260 ; repris ici pour les cartes illustrees). Aucune fenetre ici : tout peut tourner hors du fil de l'interface.
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace centre::vignettes
{
inline constexpr int largeurMax = 1200; // la largeur d'une carte.jpg : assez pour un ecran a 200 %

/** Ou la vignette de cette adresse est gardee. L'adresse porte l'empreinte de l'image : une image changee a son propre fichier. */
juce::File fichier (const juce::File& dossierDonnees, const juce::String& adresse);

/** Reduit a `largeur` au plus, en moyennant les pixels : les traits fins des planches ne scintillent pas. */
juce::Image reduire (const juce::Image& image, int largeur);

/** Vrai si le contenu est bien celui que l'adresse annonce (`?v=` et le debut de son SHA-256). Un telechargement coupe, ou
    une ancienne image encore servie par GitHub, ne doit pas etre garde. Adresse sans empreinte : toujours vrai. */
bool intacte (const juce::MemoryBlock& contenu, const juce::String& adresse);

/** La vignette, depuis le disque si elle y est, sinon lue a son adresse puis gardee. Image invalide si c'est rate.
    `dossierDonnees` vide : rien n'est garde. */
juce::Image charger (const juce::String& source, const juce::String& adresse, const juce::File& dossierDonnees);

/** Retire du disque les vignettes qui ne servent plus a aucune de ces adresses. */
void menage (const juce::File& dossierDonnees, const juce::StringArray& adresses);
} // namespace centre::vignettes
