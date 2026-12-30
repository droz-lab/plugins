#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <memory>

/** Le visuel : a gauche la forme de l'onde, a droite la courbe du filtre (au repos, et ouverte par le balayage).
    Le point orange sur la coupure grossit avec le niveau de sortie : il montre que ca joue. */
class EcranHumus final : public droz::ui::Visual
{
public:
    explicit EcranHumus (PluginProcessor& p) : processor (p) {}
    void draw (juce::Graphics&, juce::Rectangle<float> area, double seconds) override;

private:
    PluginProcessor& processor;
    float niveau = 0.0f;
};

class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int largeurBase = 820, hauteurBase = 480;

private:
    using Potard = droz::ui::Knob;
    using LienPotard = juce::AudioProcessorValueTreeState::SliderAttachment;
    using LienChoix = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    /** Tout le contenu, dessine a la taille de base et mis a l'echelle de la fenetre (ratio fixe). */
    struct Contenu final : public juce::Component
    {
        void paint (juce::Graphics&) override;
        juce::Rectangle<int> cadreJeu;
        juce::StringArray titresChoix;
        juce::Array<juce::Rectangle<int>> zonesTitres;
    };

    void ajouterPotard (const char* id, const char* nom, const char* bulle, const char* suffixe, bool facade);
    void ajouterChoix (const char* id, const char* nom, const char* bulle);

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    Contenu contenu;
    EcranHumus ecran;
    juce::OwnedArray<Potard> facade, jeu;
    juce::OwnedArray<juce::ComboBox> choix;
    juce::OwnedArray<LienPotard> liensPotards;
    juce::OwnedArray<LienChoix> liensChoix;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
