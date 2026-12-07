#pragma once

#include "GranularPanel.h"

/** Editeur de CCB Granular : affiche le panneau a sa taille de base et le met
    a l'echelle (rapport fixe, redimensionnable de 50 % a 200 %). */
class CCBGranularEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CCBGranularEditor (CCBGranularProcessor&);
    ~CCBGranularEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

    ccbgran::GranularPanel& getPanel() noexcept { return panel; }
    /** Pour les captures : un pas d'animation sans boucle de messages. */
    void step (float seconds) { panel.tick (seconds); }

private:
    void timerCallback() override;

    CCBGranularProcessor& proc;
    ccb::CCBLookAndFeel lnf;
    ccbgran::GranularPanel panel;
    bool ready = false;
    double lastTick = 0.0;
    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBGranularEditor)
};
