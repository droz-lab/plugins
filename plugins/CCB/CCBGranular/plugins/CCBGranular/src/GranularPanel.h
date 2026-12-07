#pragma once

#include "EnvelopeScreen.h"
#include "LaneView.h"
#include "ui/panels/FilterScreen.h"

namespace ccbgran
{

/** Interface complete de CCB Granular, dessinee a la taille de base 1480 x 1000
    puis mise a l'echelle d'un bloc par l'editeur.

        +-- barre : logo, Jeu, Voix, Glide, Gamme (+ clavier), Master, voix actives --+
        | LANE 1 (cyan)    en-tete / ecran / potards          | ENVELOPPE (AHDSR)    |
        | LANE 2 (magenta)                                    |                      |
        | LANE 3 (ambre)                                      | FILTRE (CCB Filter)  |
        +-----------------------------------------------------+----------------------+ */
class GranularPanel : public juce::Component
{
public:
    static constexpr int baseWidth = CCBGranularProcessor::baseWidth, baseHeight = CCBGranularProcessor::baseHeight;
    static constexpr int topH = 110, columnW = 344;

    explicit GranularPanel (CCBGranularProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Appele ~30 fois par seconde : grains, ecrans, voix actives. */
    void tick (float seconds);

    /** Liste les chevauchements entre elements (vide = mise en page saine). */
    juce::StringArray findLayoutProblems() const;

    std::array<std::unique_ptr<LaneView>, ccb::granular::numLanes> lanes;

private:
    CCBGranularProcessor& proc;

    // Barre du haut
    PresetBar presets;
    ccb::CCBChoice playMode;
    ParamNumber voices;
    ParamSlider glide;
    ccb::CCBSelector scaleRoot, scaleType;
    ScaleKeys scaleKeys;
    ParamSlider master;

    // Enveloppe
    EnvelopeScreen envScreen;
    ParamKnob attack, hold, decay, sustain, release;

    // Filtre (module CCB Filter)
    ccb::CCBChoice filterMode;
    ccb::FilterScreen filterScreen;
    ParamKnob drive, drift, fSpread, mix;
    juce::TextButton fineButton;
    ParamKnob resComp, output;
    ccb::CCBToggle autoGain, analyzer, bypass;
    ccb::CCBChoice oversampling;

    // Multibande (repris du CCB Rack)
    class BandMeters : public juce::Component
    {
    public:
        explicit BandMeters (ccb::MultibandProcessor& m) : mb (m) {}
        void paint (juce::Graphics&) override;
    private:
        ccb::MultibandProcessor& mb;
    };
    ccb::CCBToggle mbOn;
    BandMeters bandMeters;
    ParamKnob mbAmount, mbStyle, mbTime, mbInput, mbOutput;

    juce::Rectangle<int> envArea, filterArea, mbArea, ledArea;
    juce::String shownPreset;
    std::vector<ccb::granular::GranularEngine::GrainEvent> eventBuffer;
    int shownVoices = -1;
};

} // namespace ccbgran
