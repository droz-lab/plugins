#pragma once

#include "GranularWidgets.h"
#include "PluginProcessor.h"
#include <vector>

namespace ccbgran
{

/** Ecran d'une lane : forme d'onde, grains en lueurs neon, tete de lecture
    qu'on attrape a la souris, zone de grains (crochets en bas) et, en Warp,
    grille des temps et marqueurs.

    Souris :
      - glisser sur la forme d'onde : la tete de lecture suit (Position) ;
      - crochets du bas : debut / fin de la zone (double-clic : tout le sample) ;
      - Warp : triangles du haut = marqueurs (glisser, Alt = aimant sur la grille,
        clic droit = retirer), double-clic sur la forme d'onde = nouveau marqueur
        (cale sur l'attaque la plus proche). */
class LaneScreen : public juce::Component, public juce::SettableTooltipClient
{
public:
    LaneScreen (CCBGranularProcessor&, int lane);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    void addGrain (const ccb::granular::GranularEngine::GrainEvent&);
    void advance (float seconds);

    /** Zone du pied d'ecran ou ecrire l'etat (entre les boutons). */
    void setStateTextArea (juce::Rectangle<int> r) { stateArea = r; }

    std::function<void()> onEmptyClick;
    bool dragHover = false;   // un fichier survole la lane

    static constexpr int footH = 32;

private:
    struct VisualGrain { float pos, age, dur, speed, amp, pan; int oct, colour; };
    enum class Drag { none, head, zoneStart, zoneEnd, marker };

    juce::Rectangle<float> waveArea() const;
    bool warpOn() const;
    double gridBeats() const;
    float xOfBeat (double beat, double total) const;
    void setPositionFromX (float x);
    juce::String stateText() const;
    int markerAt (juce::Point<float>, const std::vector<ccb::granular::WarpMarker>&) const;

    CCBGranularProcessor& proc;
    ccb::granular::GranularEngine& engine;
    int lane;
    juce::Colour colour, alt;
    juce::Image glow, glowAlt;
    std::vector<VisualGrain> grains;
    juce::RangedAudioParameter *trim, *tonal;
    juce::RangedAudioParameter *position, *freeze, *scan, *key, *window, *shape, *sync,
                               *zoneStart, *zoneEnd, *warp, *warpMode, *bpm, *grid;
    juce::Rectangle<int> stateArea;

    Drag drag = Drag::none;
    int dragMarker = -1;
    bool snapping = false;
    std::vector<ccb::granular::WarpMarker> dragMarkers;
};

/** Une lane complete : en-tete (sample, accord, volume, M / S), ecran avec son
    pied (Key, Sync, Nuage, Freeze / Warp, algorithme, tempo, grille), puis la
    rangee de potards (Lecture, Grain, Hauteur, Espace, Grains colores). */
class LaneView : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    LaneView (CCBGranularProcessor&, int lane);

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { screen.dragHover = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { screen.dragHover = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override;

    void tick (float seconds);
    /** Lane repliee : seul l'en-tete reste (les autres lanes prennent la place). */
    bool isFolded() const;
    static constexpr int headerH = 40;
    std::function<void()> onFoldChanged;
    LaneScreen screen;

private:
    void chooseFile();
    void updateFileButton();
    void updateVisibility();

    CCBGranularProcessor& proc;
    int lane;
    juce::Colour colour;
    std::unique_ptr<juce::FileChooser> chooser;
    int shownVersion = -1;
    bool shownSync = false, shownWarp = false, shownFold = false;

    juce::TextButton fileButton, clearButton { juce::CharPointer_UTF8 ("\xc3\x97") };
    ParamNumber tuneSt, tuneCt;
    ccb::CCBToggle mute, solo;
    ParamSlider volume;
    MiniKnob panKnob;
    LaneFilterMini laneFilter;
    juce::TextButton foldButton;

    // Pied de l'ecran
    ccb::CCBToggle key, sync, freeze, warp;
    ParamTwoState cloud;
    ccb::CCBSelector warpMode, grid;
    ParamNumber bpm;

    ParamKnob position, scan, spray, size, sizeDiv, density, densDiv, window, shape,
              random, octave, reverse, spread, colorDose, colorInt;
    ccb::CCBToggle quant, colorTape, colorCrush, colorDrive, colorFilter;
    TonalKnob tonalKnob;
    MiniKnob trimKnob;
    juce::Label trimText { {}, "TRIM" };

    struct Group { juce::String name; std::vector<juce::Component*> items; };
    std::vector<Group> groups;
    std::vector<juce::Rectangle<int>> groupLabels;
};

} // namespace ccbgran
