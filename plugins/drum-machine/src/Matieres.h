// Matieres de base : de petits sons fabriques ici (aucun fichier), a poser sur la couche Matiere du kick et sur les couches
// de la snare. Une matiere s'ecrit « matiere:<id> » la ou un sample ecrit son chemin : etat, presets et export suivent.
#pragma once

#include "Modele.h"

namespace ddm::matieres
{
enum class Place : uint8_t { kick = 0, attaque, corps, queue, snare, nb }; // snare : sa couche Matiere
struct Info
{
    const char* id; // fige : garde dans les projets
    const char* nom;
    Place place;
    const char* aide;
};
const std::vector<Info>& toutes();
/** nullptr si ce n'est pas une matiere. */
const Info* lire (const juce::String& sample);
inline juce::String cle (const Info& i) { return juce::String ("matiere:") + i.id; }
/** Le son, fabrique une fois et garde. Toujours le meme. Jamais dans processBlock. */
SamplePtr son (const Info& i);
/** Le nom a montrer pour un sample : celui de la matiere, sinon celui du fichier. */
juce::String nom (const juce::String& sample);
} // namespace ddm::matieres
