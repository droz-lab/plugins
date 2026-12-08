// Photo du pool lue par le fil audio : immuable une fois publiee. L'audio est partage (shared_ptr), jamais copie.
#pragma once

#include "Types.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <memory>
#include <vector>

namespace pf
{
struct DonneesPool
{
    struct Audio
    {
        const float* g = nullptr;
        const float* d = nullptr;
        int debut = 0, fin = 0;        // region jouee, en echantillons du fichier
        int fonduDebut = 0, fonduFin = 0; // fondus d'entree et de sortie, en echantillons du fichier
        double sr = 48000.0;
    };

    InfoPool info;
    Audio audio[maxSons];
    std::vector<std::shared_ptr<const juce::AudioBuffer<float>>> tampons; // garde l'audio en vie
};
} // namespace pf
