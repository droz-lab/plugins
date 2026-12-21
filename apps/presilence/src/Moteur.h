// Droz Pre-Silence : le moteur, sans fenetre. Lit un WAV, le convertit si on le demande, ajoute un silence
// numerique en tete et ecrit un nouveau WAV a cote. Fiche : apps/presilence/FICHE.md.
#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

#include <atomic>
#include <functional>

namespace presilence
{
// Reglages de la fiche. 0 = "comme l'original".
struct Reglages
{
    int silenceMs = 200;     // silence_ms : 0 a 2000
    int resolution = 0;      // resolution : 0, 16, 24 ou 32 (32 = flottant)
    double frequence = 0.0;  // frequence : 0, 44100, 48000, 88200 ou 96000
    bool dither = true;      // dither : TPDF quand le fichier doit etre requantifie
};

inline constexpr int silenceMax = 2000;
inline constexpr int resolutions[] = { 0, 16, 24, 32 };
inline constexpr double frequences[] = { 0.0, 44100.0, 48000.0, 88200.0, 96000.0 };

struct Resultat
{
    bool ok = false;
    juce::File sortie;
    juce::String message;            // en clair, pour le pied de fenetre
    juce::int64 ecretes = 0;         // echantillons ecretes apres conversion
    juce::int64 zeros = 0;           // echantillons de silence ajoutes (par canal)
    double frequenceSortie = 0.0;
    int resolutionSortie = 0;
    bool dithere = false;
};

// Nom du fichier ecrit : <nom>_pre200ms.wav, ou <nom>_pre200ms_44k1_16b.wav si conversion.
// Jamais un fichier existant : _2, _3... ajoutes au besoin.
juce::File fichierSortie (const juce::File& entree, const Reglages& r, double frequenceEntree, int resolutionEntree);

// Traite un fichier. progres (0..1) est appele depuis le fil qui traite. stop arrete proprement (fichier retire).
Resultat traiter (const juce::File& entree, const Reglages& r,
                  const std::atomic<bool>* stop = nullptr,
                  const std::function<void (float)>& progres = {});

juce::String fr (const char* texte);
} // namespace presilence
