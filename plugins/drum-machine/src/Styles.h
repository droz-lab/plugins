// Les styles : ceux des kits d'usine. Un son peut en avoir plusieurs (un bit chacun).
#pragma once

#include "moteur/Timbre.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace ddm::styles
{
/** Les noms affiches, dans l'ordre des kits. Le style numero i est le bit i. */
const std::vector<juce::String>& noms();
uint32_t duNom (const juce::String& style); // le bit d'un style, 0 s'il n'existe pas
/** Les styles lus dans un texte : etiquettes d'un son, ou nom d'un fichier et de ses dossiers. */
uint32_t lire (const juce::String& texte);
/** Un son d'usine : ses etiquettes, et les kits qui l'emploient. */
uint32_t de (const usine::Son& s);
} // namespace ddm::styles
