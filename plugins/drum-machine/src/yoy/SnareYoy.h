// Droz Snare (YoY) dans la Drum Machine : son moteur, son ecran et ses presets, lus par leur chemin dans plugins/snare,
// sans copie (accord de YoY). Aucun fichier de Droz Snare n'est inclus ici : les deux plugins ont des fichiers du meme nom.
// La snare reglee est rendue en un coup fini, que la piste joue comme un sample : ni latence ni calcul pendant le morceau.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>

#include <functional>
#include <memory>

namespace yoy
{
constexpr double frequence = 48000.0; // le rendu ne depend pas du projet : meme etat, meme coup

/** Une snare en cours de reglage. Fil de l'interface seulement. */
class Snare
{
public:
    static std::unique_ptr<Snare> creer();
    virtual ~Snare() = default;

    std::function<void()> onEcouter;                                       // le bouton Ecouter, ou l'ecoute automatique
    std::function<void (std::shared_ptr<const juce::AudioBuffer<float>>, double)> onEssayer; // un sample seul (nullptr : silence)

    /** Augmente a chaque changement du son. */
    virtual uint32_t version() const = 0;
    /** Le coup fini, effets et queue compris. Vide : rien a entendre. */
    virtual juce::AudioBuffer<float> rendre() const = 0;
    /** Tous les reglages, en texte. Les sons d'usine y sont par leur nom, les samples de la personne avec leur audio. */
    virtual juce::String etat() const = 0;
    virtual bool poser (const juce::String& etat) = 0;
    virtual juce::String nom() const = 0;
    virtual void presetUsine (int k) = 0;
    static int nbPresetsUsine();
    /** L'ecran de Droz Snare (960 x 700 au moins). A detruire avant la snare. */
    virtual std::unique_ptr<juce::Component> ecran() = 0;
};
} // namespace yoy
