#pragma once

#include "Etat.h"

namespace transi
{
const juce::StringArray& nomsPresets();
Etat preset (int i);
/** Le depart d'un plugin neuf : trois lanes, un filtre chacune, un volume qui monte puis redescend. */
Etat presetDepart();
} // namespace transi
