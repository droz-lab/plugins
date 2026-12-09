#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <array>
#include <memory>

/** La grille : 12 pistes x 16 pas de la mesure affichee, avec ses calques (variation, fill) et la tete de lecture. */
class Grille final : public droz::ui::Visual
{
public:
    explicit Grille (PluginProcessor& p) : processor (p) {}

    void draw (juce::Graphics& g, juce::Rectangle<float> area, double seconds) override;

    /** Rang d'une piste a l'ecran (avec les espaces entre groupes), pour placer les boutons M. */
    static juce::Rectangle<int> ligne (juce::Rectangle<int> zone, int v);
    static constexpr int largeurNoms = 150, hauteurLigne = 28, espaceGroupe = 14;

    int mesureAffichee = 0; // 0..3 dans le cycle
    bool suivre = true;

private:
    PluginProcessor& processor;
    dds::Reglages vu {};
    bool aCalculer = true;
    dds::Motif a, b;
    dds::Kit kit;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Grille)
};

/** Tout le contenu, dessine a sa taille de base puis mis a l'echelle d'un bloc par l'editeur. */
class Contenu final : public juce::Component, private juce::Timer
{
public:
    explicit Contenu (PluginProcessor&);
    ~Contenu() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;

    std::function<void (int)> changerTaille;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void choisirValeur (const char* id, int valeur);
    juce::Rectangle<int> caseMesure (int i) const;
    void majBoutons();

    PluginProcessor& processor;
    droz::ui::LookAndFeel look;

    juce::ComboBox styleBox, formeBox, tailleBox;
    std::unique_ptr<ComboAttachment> styleAttachment, formeAttachment;

    std::array<juce::TextButton, 4> varBoutons, fillBoutons;
    std::array<std::unique_ptr<ButtonAttachment>, 4> varAttachments, fillAttachments;
    juce::ToggleButton suivre;

    Grille grille;
    std::array<juce::TextButton, dds::nbPistes> muets;
    std::array<std::unique_ptr<ButtonAttachment>, dds::nbPistes> muetAttachments;

    std::array<juce::TextButton, 5> doses, intensites;
    juce::TextButton muterBouton;

    struct Potard
    {
        std::unique_ptr<droz::ui::Knob> knob;
        std::unique_ptr<SliderAttachment> attachment;
    };
    std::array<Potard, 8> potards;

    juce::ToggleButton fills, ecoute;
    std::unique_ptr<ButtonAttachment> fillsAttachment, ecouteAttachment;
    juce::ComboBox longueurFill;
    std::unique_ptr<ComboAttachment> longueurAttachment;
    juce::Slider canal { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    std::unique_ptr<SliderAttachment> canalAttachment;

    juce::TooltipWindow tooltips { this };
    int derniereMesure = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Contenu)
};

class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    PluginProcessor& processor;
    Contenu contenu;
    bool ready = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
