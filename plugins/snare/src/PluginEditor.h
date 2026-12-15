#pragma once

#include "PluginProcessor.h"
#include "vue/VueSnare.h"

#include <droz/ui.h>

/** Fenetre du plugin : l'en-tete Droz, puis VueSnare (qui ne connait que le modele). */
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    snare::vue::VueSnare& vue() { return *ecran; }

private:
    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    std::unique_ptr<snare::vue::VueSnare> ecran;
    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
