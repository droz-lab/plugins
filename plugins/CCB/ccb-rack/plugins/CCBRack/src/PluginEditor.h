#pragma once

#include "PluginProcessor.h"
#include "ui/CCBLookAndFeel.h"
#include "ui/rack/RackView.h"

/** Interface de CCB Rack : la vue ccb::RackView (1400 x 800), mise a l'echelle d'un bloc
    (ratio fixe, de 60 % a 200 %), taille gardee avec le projet. */
class CCBRackEditor : public juce::AudioProcessorEditor
{
public:
    explicit CCBRackEditor (CCBRackProcessor&);
    ~CCBRackEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

    ccb::RackView& getView() noexcept { return *view; }

private:
    CCBRackProcessor& proc;
    ccb::CCBLookAndFeel lnf;
    ccb::RackUiContext context;
    std::unique_ptr<ccb::RackView> view;
    bool ready = false;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBRackEditor)
};
