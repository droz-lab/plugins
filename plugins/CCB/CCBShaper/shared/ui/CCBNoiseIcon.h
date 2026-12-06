#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace ccb
{

/** Petite icone animee qui illustre un type de bruit :
    disque qui tourne (Vinyl), bobines (Tape Hiss), cassette (Cassette),
    onde secteur (Hum), cadran avec aiguille (Radio), pixels (Digital),
    traces de bruit plus ou moins lisses (White / Pink / Brown).
    L'animation suit l'activite du slot ; elle s'arrete quand le slot est coupe. */
class CCBNoiseIcon : public juce::Component, private juce::Timer
{
public:
    struct Source
    {
        std::function<int()>   type;       // index de type (ordre de NoiseType)
        std::function<float()> activity;   // 0..1
        std::function<bool()>  running;    // slot actif
    };

    CCBNoiseIcon (Source s, juce::Colour accent);
    ~CCBNoiseIcon() override;

    void paint (juce::Graphics&) override;
    void visibilityChanged() override;

private:
    void timerCallback() override;

    void drawVinyl (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void drawReels (juce::Graphics&, juce::Rectangle<float>, juce::Colour, bool cassette);
    void drawHum (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void drawRadio (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void drawDigital (juce::Graphics&, juce::Rectangle<float>, juce::Colour);
    void drawTrace (juce::Graphics&, juce::Rectangle<float>, juce::Colour, float smoothness);

    Source source;
    juce::Colour accent;
    double lastTime = 0.0;
    float phase = 0.0f, motion = 0.0f, act = 0.0f;
    juce::Random rng { 0xCCB };
    uint32_t frame = 0;
};

} // namespace ccb
