#pragma once

#include "PluginProcessor.h"

#include <droz/pad_derive.h>
#include <droz/ui.h>

/** Liste "Ce que fait chaque zone" : pastille, nom, dosage, reglage en cours, barre. */
class ListeZones final : public juce::Component
{
public:
    std::array<float, derive::nZones> k {};
    std::array<juce::String, derive::nZones> textes;
    void paint (juce::Graphics&) override;
};

class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void lireEtat (droz::ui::PadDerive::Etat&);
    void placer (float x, float y);
    void debutGeste();
    void finGeste();

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    droz::ui::PadDerive pad;
    ListeZones liste;

    juce::TextButton maintien { "Maintien" };
    droz::ui::Knob retour { "Retour", juce::String::fromUTF8 ("Temps du retour au centre quand Maintien est éteint. Double-clic : valeur par défaut.") };
    droz::ui::Knob mix { "Mix", juce::String::fromUTF8 ("Son d'origine contre son traité. Double-clic : valeur par défaut.") };
    droz::ui::Knob sortie { "Sortie", juce::String::fromUTF8 ("Niveau de sortie. Double-clic : valeur par défaut.") };
    juce::AudioProcessorValueTreeState::ButtonAttachment maintienAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment retourAttachment, mixAttachment, sortieAttachment;

    juce::RangedAudioParameter* paramX = nullptr;
    juce::RangedAudioParameter* paramY = nullptr;
    bool appui = false;
    bool geste = false;
    bool retourEnCours = false;
    double retourDebut = 0.0;
    float retourX0 = 0.5f, retourY0 = 0.5f;

    juce::Rectangle<int> cadreFacade, cadreListe;
    float ouvertAffiche = 1.0f;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
