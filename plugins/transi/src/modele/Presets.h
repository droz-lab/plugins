#pragma once

#include "Etat.h"

namespace transi
{
struct InfoPreset { juce::String nom, categorie; };
/** Les presets d'usine, dans l'ordre de preset (i). Les huit premiers datent d'avant la 0.3.0. */
const std::vector<InfoPreset>& presetsUsine();
const juce::StringArray& categoriesPresets();
const juce::StringArray& nomsPresets();
Etat preset (int i);
/** Le depart d'un plugin neuf : trois lanes, un filtre chacune, un volume qui monte puis redescend. */
Etat presetDepart();
} // namespace transi
