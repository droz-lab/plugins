#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace ccb
{

/** Visuel anime : deux bobines de bande qui tournent.
    Vitesse liee a la vitesse de bande, legere irregularite liee au wow.
    Ne connait pas le DSP : il lit ses valeurs par des fonctions (atomiques
    cote processeur), donc aucun verrou avec le fil audio. */
class CCBTapeReels : public juce::Component, private juce::Timer
{
public:
    struct Source
    {
        std::function<float()> ips;        // 7.5 / 15 / 30
        std::function<float()> wowDepth;   // 0..1
        std::function<float()> wowSignal;  // -1..1, la modulation instantanee
        std::function<bool()>  running;    // false = bypass : les bobines ralentissent
    };

    explicit CCBTapeReels (Source s);
    ~CCBTapeReels() override;

    void paint (juce::Graphics&) override;
    void visibilityChanged() override;

private:
    void timerCallback() override;
    void drawReel (juce::Graphics&, juce::Point<float> c, float flangeR, float packR, float angle, bool lit);

    Source source;
    double lastTime = 0.0;
    float angleL = 0.0f, angleR = 0.0f, motion = 1.0f, counter = 0.0f;
};

} // namespace ccb
