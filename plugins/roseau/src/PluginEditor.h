#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <array>

/** Le visuel : le souffle des dernieres secondes, en matiere blanche, sa tete en orange. A droite, ce que le plugin
    comprend des gestes : roulis (et le temps de glisse qu'il donne) et tangage. */
class EcranSouffle final : public droz::ui::Visual
{
public:
    explicit EcranSouffle (PluginProcessor& p) : processor (p) {}
    void draw (juce::Graphics&, juce::Rectangle<float> area, double seconds) override;

private:
    PluginProcessor& processor;
    std::array<float, 180> trace {}; // six secondes a 30 images par seconde
    size_t tete = 0;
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
    using LienPotard = juce::AudioProcessorValueTreeState::SliderAttachment;
    using LienChoix = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    /** Tout le contenu, dessine a la taille de base et mis a l'echelle de la fenetre (ratio fixe). */
    struct Contenu final : public juce::Component
    {
        void paint (juce::Graphics&) override;
        juce::String aide;
        juce::StringArray titres;
        juce::Array<juce::Rectangle<int>> zones;
        juce::Array<int> pages;
        int page = 0;
    };

    static constexpr int nombreDePages = 2;

    void ajouterPotard (int page, const char* id, const char* nom, const char* bulle, const char* suffixe);
    void ajouterChoix (int page, const char* id, const char* nom, const char* bulle);
    void montrerPage (int page);

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    Contenu contenu;
    EcranSouffle ecran;
    juce::OwnedArray<juce::TextButton> onglets;
    juce::OwnedArray<droz::ui::Knob> potards;
    juce::OwnedArray<juce::ComboBox> choix;
    juce::Array<int> pagesPotards;
    juce::OwnedArray<LienPotard> liensPotards;
    juce::OwnedArray<LienChoix> liensChoix;
    juce::TextButton garder;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
