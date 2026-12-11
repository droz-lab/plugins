#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <array>
#include <memory>

class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    // Un potard = un droz::ui::Knob : libelle, valeur, info-bulle. Les autres controles : docs/HABILLAGE.md.
    // Les 8 reglages en facade de FICHE.md, dans le meme ordre.
    static constexpr int nombre = 8;
    std::array<std::unique_ptr<droz::ui::Knob>, nombre> knobs;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, nombre> attachments;

    // Drop (nom de l'univers : Nova) et snapshots (Constellation), banque de 16.
    juce::TextButton boutonDrop, boutonAnnuler;
    std::array<juce::TextButton, cosmo::nbSnapshots> cases;
    juce::ToggleButton avecTonalite;
    juce::ComboBox fondu;
    juce::TextButton boutonRec, boutonEffacer;
    // Energie par bus : un verrou et un curseur par bus. Bus non verrouille = suit l'energie generale.
    std::array<juce::ToggleButton, droz::boson::nbBus> verrous;
    std::array<juce::Slider, droz::boson::nbBus> curseursBus;
    void envoyerBus (int b);
    juce::ComboBox longueurGeste;
    juce::ToggleButton boutonLaunchpad;
    juce::String etat; // ligne d'etat du pied, refaite par le minuteur (fil de l'interface)

    void timerCallback() override;
    void clicCase (int i);

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
