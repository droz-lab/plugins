#pragma once

#include "RackUtilities.h"
#include "ui/CCBModuleLayout.h"

namespace ccb
{

/** Barre des presets : precedent / suivant, menu par categorie, sauvegarde. */
class RackPresetBar : public juce::Component
{
public:
    explicit RackPresetBar (RackController&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void refresh() { repaint(); }
    juce::Rectangle<int> nameBox() const;

private:
    struct Entry { RackPreset preset; };
    std::vector<RackPreset> allPresets() const;
    void step (int delta);
    void showMenu();
    void showSaveDialog();

    RackController& controller;
    juce::TextButton prev { juce::String::fromUTF8 ("◀") }, next { juce::String::fromUTF8 ("▶") }, save { "SAVE" };
};

/** Interface complete de CCB Rack, dessinee a 1400 x 800 puis mise a l'echelle.

        +------------------------------------------------------------------------+
        | CCB // RACK  [◀ ▶ preset ▾  SAVE]  [RND amount]  IN OUT AMOUNT [BYPASS]|
        | +-----+ +-+ +---+ +---+ +-----+ +-----+ +-+ +---+ +-----+ +-----+ +--+ |
        | |FILT.| |E| |DST| |TAP| |COMP | |CRUSH| |E| |NOI| |DELAY| |REVRB| |XY| |
        | |ecran| |Q| |   | |   | |ecran| |ecran| |Q| |   | |ecran| |ecran| |  | |
        | |pots | |1| |pot| |pot| |pots | |pots | |2| |pot| |pots | |pots | |  | |
        | +-----+ +-+ +---+ +---+ +-----+ +-----+ +-+ +---+ +-----+ +-----+ +--+ |
        | pied de page                                                           |
        +------------------------------------------------------------------------+

    Vue detaillee : barre de navigation (chaine en miniature) + panneau complet du module. */
class RackView : public juce::Component, private juce::Timer, private juce::AsyncUpdater
{
public:
    static constexpr int baseWidth = 1400, baseHeight = 800;

    explicit RackView (RackUiContext&);
    ~RackView() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

    //==========================================================================
    // Navigation (publiques pour les captures et les tests)
    void openDetail (RackSlot);
    void showOverview();
    bool isDetailOpen() const noexcept { return detailPanel != nullptr; }
    CCBModuleLayout* getDetailPanel() const noexcept { return detailPanel.get(); }
    void toggleUtility (RackSlot);
    /** Un pas d'interface complet sans boucle de messages (captures). */
    void step();
    /** Chevauchements dans la vue d'ensemble (vide = mise en page saine). */
    juce::StringArray findLayoutProblems() const;
    RackStrip* getStrip (RackSlot s) const;
    juce::Component& getConsole() noexcept { return console; }
    RackXyColumn& getColumn() noexcept { return xyColumn; }

    //==========================================================================
    // LFO (publiques pour les captures et les tests)
    void toggleLfoPanel (int lfo);
    bool isLfoPanelOpen() const noexcept { return lfoPanel != nullptr; }
    void lfoDragStart (int lfo, const juce::MouseEvent&);
    void lfoDragMove (int lfo, const juce::MouseEvent&);
    void lfoDragEnd (int lfo, const juce::MouseEvent&);
    void lfoDragWheel (float delta);
    CCBKnob* modulatableKnobAt (juce::Point<int> viewPos);
    /** Anneaux d'affectation poses au-dessus des potards modules (tests). */
    const std::vector<std::unique_ptr<RackModRing>>& getModRings() const noexcept { return modRings; }

private:
    void timerCallback() override;
    void handleAsyncUpdate() override;
    void layoutConsole (bool animate);
    void layoutOrder (const RackOrder&, RackSlot skip, bool animate);
    int positionOf (const RackOrder&, RackSlot) const;
    juce::Component* itemFor (RackSlot) const;
    int itemWidth (RackSlot) const;
    void startDrag (RackSlot, const juce::MouseEvent&);
    void moveDrag (RackSlot, const juce::MouseEvent&);
    void endDrag (RackSlot, const juce::MouseEvent&);
    int insertionIndexFor (int x, RackSlot dragged) const;
    void positionPopup();
    std::unique_ptr<CCBModuleLayout> createPanel (RackSlot);
    juce::String footerText() const;

    RackUiContext& ctx;

    // En-tete
    RackPresetBar presets;
    juce::TextButton rnd { "RND" };
    CCBKnob rndAmount, input, output, amount;
    CCBToggle bypass, zeroLatency;

    // Console
    juce::Component console;
    std::array<std::unique_ptr<RackStrip>, numRackModules> strips;
    std::array<std::unique_ptr<RackInsertChip>, 3> chips;
    RackXyColumn xyColumn;
    std::unique_ptr<RackUtilityPanel> popup;
    juce::Random rng;

    // Glisser-deposer
    RackSlot draggingSlot = RackSlot::count;
    int dragOffsetX = 0, insertMarkerX = -1, dragPreviewIndex = -1;

    // Vue detaillee
    struct DetailNav : public juce::Component
    {
        explicit DetailNav (RackView& v) : view (v) {}
        void paint (juce::Graphics&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override { repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        std::vector<std::pair<RackSlot, juce::Rectangle<int>>> buttons() const;
        juce::Rectangle<int> backButton() const { return { 0, 0, 150, getHeight() }; }
        RackView& view;
    } nav { *this };
    juce::Component detailHolder;
    std::unique_ptr<CCBModuleLayout> detailPanel;
    std::unique_ptr<RackBypassButton> detailBypass;
    RackSlot detailSlot = RackSlot::count;

    juce::String footer;

    // LFO
    void paintModulation (juce::Graphics&);
    bool isKnobHidden (CCBKnob*, juce::Rectangle<float> box) const;
    void updatePreview();
    void updateModRings();
    std::unique_ptr<RackLfoPanel> lfoPanel;
    std::vector<std::unique_ptr<RackModRing>> modRings;
    int previewIndex = -1;
    int draggingLfo = -1;
    juce::Component::SafePointer<CCBKnob> hoverKnob;
    float previewAmount = 0.5f;
    bool previewBipolar = false;
    juce::Point<int> lfoDragPos;
};

} // namespace ccb
