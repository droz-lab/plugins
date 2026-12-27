// Rendu hors ligne d'un fill (glisser vers le DAW, tests). Memes briques que la lecture : l'export sonne comme l'ecoute.
#pragma once

#include "DonneesPool.h"
#include "Master.h"
#include "Types.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace pf
{
struct OptionsRendu
{
    double sr = 48000.0;
    double bpm = 120.0;
    float swing = 0.0f;
    bool queue = true; // garder la queue (reverb, fin des sons) ou couper pile a la fin du fill
    float pitchKit = 0.0f; // demi-tons, tout le kit
    bool mono = false;
};

juce::AudioBuffer<float> rendreFill (const Fill& fill, const DonneesPool& pool, const ReglagesMaster& master, const OptionsRendu& o);
} // namespace pf
