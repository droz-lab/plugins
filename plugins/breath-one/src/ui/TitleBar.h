#pragma once

#include "Theme.h"

namespace breath::ui
{
    // En-tête commun des plugins Droz : logo Droz à gauche, « BREATH ONE » au centre, version à droite.
    class TitleBar : public juce::Component
    {
    public:
        TitleBar() { setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics& g) override { droz::ui::drawHeader (g, getLocalBounds(), "Breath One", JucePlugin_VersionString); }
    };
}
