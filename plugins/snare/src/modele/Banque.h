// Droz Snare : decodage des samples (WAV, AIFF, FLAC, MP3) et codage sans perte pour l'etat du projet.
// Jamais dans le fil audio.
#pragma once

#include "moteur/Analyse.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <map>
#include <memory>

namespace snare
{
using EchPtr = std::shared_ptr<const Echantillon>;

struct Chargement
{
    EchPtr ech;
    juce::String erreur; // vide si tout va bien
};

class Decodeur
{
public:
    Decodeur();

    static constexpr double dureeMax = 10.0; // s

    Chargement depuisFichier (const juce::File& f);
    Chargement depuisMemoire (const void* data, size_t taille, const juce::String& nom, const juce::String& chemin = {});
    /** Audio deja en memoire (export glisse sur un layer). */
    static EchPtr depuisTampon (const juce::AudioBuffer<float>& b, double sr, const juce::String& nom);

    /** FLAC 24 bits (sans perte pour des sources de 24 bits et moins), memorise par empreinte. */
    juce::MemoryBlock versFlac (const Echantillon& e);
    Chargement depuisFlac (const juce::MemoryBlock& data, const juce::String& nom, const juce::String& chemin, double srVrai);

    juce::AudioFormatManager& formats() { return manager; }

private:
    Chargement lire (std::unique_ptr<juce::AudioFormatReader> r, const juce::String& nom, const juce::String& chemin);
    static std::uint64_t empreinte (const Echantillon& e);
    static EchPtr finir (std::unique_ptr<Echantillon> e);

    juce::AudioFormatManager manager;
    std::map<std::uint64_t, juce::MemoryBlock> cacheFlac;
    juce::CriticalSection verrouCache; // l'etat du projet peut etre lu depuis un autre fil
};
} // namespace snare
