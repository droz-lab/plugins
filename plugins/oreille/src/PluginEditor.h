#pragma once

#include "PluginProcessor.h"

#include <droz/controles.h>
#include <droz/icones.h>
#include <droz/ui.h>

#include <array>

/** Ce qu'Oreille entend : niveau, note, chroma (12 notes), placement, attaques qui defilent, brillance. */
class VueOreille final : public droz::ui::Visual
{
public:
    explicit VueOreille (PluginProcessor& p) : processor (p) {}
    void draw (juce::Graphics&, juce::Rectangle<float> area, double seconds) override;

private:
    PluginProcessor& processor;
    std::array<double, 48> attaques {}; // instants (secondes de la vue) des dernieres attaques
    int tete = 0;
    uint32_t dernierCompte = 0;
};

class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    void ouvrirAide();
    void menuReglages();
    void timerCallback() override;
    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    VueOreille vue { processor };
    droz::ui::VoyantBoson voyant;
    // 0.3 : comme les autres plugins de la serie du live, « ? » puis l'engrenage en haut a droite.
    droz::ui::BoutonIcone aide { droz::ui::BoutonIcone::Icone::aide }, engrenage { droz::ui::BoutonIcone::Icone::engrenage };
    droz::ui::PointInfo info;
    juce::Component::SafePointer<juce::Component> bulleAide; // une seule bulle a la fois
    droz::ui::Knob seuil { juce::String::fromUTF8 ("Seuil"),
                           juce::String::fromUTF8 ("Seuil de silence : en dessous, le musicien est vu comme silencieux (pas de note, pas "
                                                   "d'attaque). Le son n'est jamais touché. Double-clic : -50 dB."), " dB" };
    juce::ToggleButton ecoute { juce::String::fromUTF8 ("Écouter pour Cosmogony") };
    juce::ComboBox jeu;
    juce::AudioProcessorValueTreeState::SliderAttachment seuilA;
    juce::AudioProcessorValueTreeState::ButtonAttachment ecouteA;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment jeuA;
    juce::String pied;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
