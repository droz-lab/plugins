#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <memory>

/** Le visuel : a gauche l'onde de chaque couche (A en blanc, B en gris), a droite la courbe des filtres (le filtre 1
    au repos en blanc, ouvert par le balayage en gris fonce ; le filtre 2 en gris quand le routage s'en sert).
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
        int page = 0;
        juce::StringArray aides;      // une ligne d'aide par page, pour le pied
        juce::StringArray titresChoix;
        juce::Array<juce::Rectangle<int>> zonesTitres;
        juce::Array<int> pagesTitres;
    };

    static constexpr int nombreDePages = 7;

    void ajouterPotard (int page, const char* id, const char* nom, const char* bulle, const char* suffixe);
    void ajouterChoix (int page, const char* id, const char* nom, const char* bulle);
    void montrerPage (int page);

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    Contenu contenu;
    EcranHumus ecran;
    juce::OwnedArray<juce::TextButton> onglets;
    juce::OwnedArray<Potard> potards;
    juce::OwnedArray<juce::ComboBox> choix;
    juce::Array<int> pagesPotards, pagesChoix; // la page de chaque controle
    juce::OwnedArray<LienPotard> liensPotards;
    juce::OwnedArray<LienChoix> liensChoix;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
