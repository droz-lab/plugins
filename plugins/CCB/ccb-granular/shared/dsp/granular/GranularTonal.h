#pragma once

#include "GranularSample.h"
#include <atomic>

namespace ccb::granular
{

/** Les deux couches d'un sample : tonale (notes tenues) et transitoires (attaques,
    clics, bruits). tonal + transient = sample d'origine.

    Separation spectrale (STFT 2048 points, recouvrement 75 %) : pour chaque
    point temps / frequence, une mediane le long du temps fait ressortir ce qui
    tient (tonal), une mediane le long des frequences ce qui est bref et large
    (transitoires, bruits). Le masque est volontairement severe : la partie tonale
    doit l'emporter nettement (marge x2) pour rester tonale, donc tout ce qui
    ressemble a une transitoire ou a du bruit part dans l'autre couche. */
struct SampleLayers : public juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<SampleLayers>;

    juce::AudioBuffer<float> tonal, transient;
    const SampleData* source = nullptr;     // sample (d'origine ou warpe) a partir duquel elles ont ete calculees
    std::vector<float> tonalPeaks, transientPeaks;   // resumes pour l'affichage (memes reglages que SampleData::peaks)
};

/** Calcule les deux couches (fil quelconque, pas le fil audio). nullptr si annule. */
SampleLayers::Ptr separateLayers (const SampleData& s, const std::atomic<bool>* cancel = nullptr);

/** Resume (min, max) d'un buffer, comme SampleData::peaks. */
std::vector<float> computePeaksOf (const juce::AudioBuffer<float>& audio, int numPeaks = SampleData::numPeaks);

} // namespace ccb::granular
