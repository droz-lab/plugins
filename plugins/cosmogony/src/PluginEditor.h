#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <array>
#include <memory>

class PluginEditor final : public juce::AudioProcessorEditor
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

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
