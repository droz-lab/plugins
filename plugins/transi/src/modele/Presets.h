#pragma once

#include "Etat.h"

namespace transi
{
struct InfoPreset { juce::String nom, categorie; };
/** Les presets d'usine, dans l'ordre de preset (i). */
const std::vector<InfoPreset>& presetsUsine();
const juce::StringArray& categoriesPresets();
const juce::StringArray& nomsPresets();
Etat preset (int i);
/** Celui d'un plugin neuf, fait par yoy. Il n'est pas dans la liste. */
Etat presetInit();
} // namespace transi
