// Fill <-> ValueTree (etat du projet, presets). Lecture tolerante : un fill illisible donne un fill vide.
#pragma once

#include "moteur/Types.h"

#include <juce_data_structures/juce_data_structures.h>

namespace pf
{
juce::ValueTree fillEnArbre (const Fill& f);
bool fillDepuis (const juce::ValueTree& v, Fill& f, int nbSons);
} // namespace pf
