#pragma once

#include "RackStrip.h"
#include "ui/ShaperScreen.h"
#include "ui/SlotBar.h"

namespace ccb
{

/** Couleur de chaque LFO (anneaux, courbe, main). */
juce::Colour lfoColour (int lfo);

/** Petit anneau d'une affectation : l'arc montre la plage et la direction (des deux cotes
    en bipolaire). Le meme sous le LFO et au-dessus du potard module. */
void drawAssignRing (juce::Graphics&, juce::Rectangle<float>, float amount, bool bipolar, juce::Colour, bool hot);

/** Anneau d'une affectation pose au-dessus du potard module (la vue les place) :
    glisser haut / bas ou molette = plage et direction (Maj = fin), double-clic = supprimer
    l'affectation. */
class RackModRing : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit RackModRing (RackUiContext&);
    void setAssignment (int index);
    int getAssignment() const noexcept { return index; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; repaint(); }
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    bool isDragging() const noexcept { return dragging; }

private:
    void updateTooltip();
    RackUiContext& ctx;
    int index = -1;
    bool dragging = false;
    float amount = 0.0f, lastY = 0.0f;
};

/** Petit de : une forme au hasard pour un LFO, sans ouvrir l'editeur. */
class RackDiceButton : public juce::Button
{
public:
    explicit RackDiceButton (int lfo);
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    int lfo;
};

/** Petite "main" d'un LFO : on la glisse sur un potard pour l'affecter.
    Pendant le glisser : la molette regle la plage et la direction, Maj = bipolaire. */
class RackLfoHand : public juce::Component, public juce::SettableTooltipClient
{
public:
    RackLfoHand (int lfo);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    std::function<void (int lfo, const juce::MouseEvent&)> onDragStart, onDragMove, onDragEnd;
    std::function<void (int lfo, float delta)> onWheel;

private:
    int lfo;
    bool dragging = false;
};

/** Un LFO dans la colonne de droite : sa forme en petit (avec la tete de lecture),
    sa main, et une rangee de petits anneaux, un par affectation :
      - glisser verticalement ou molette sur un anneau = plage et direction ;
      - double-clic sur un anneau = supprimer l'affectation.
    Clic sur la forme = deplier l'editeur complet. */
class RackLfoStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    RackLfoStrip (RackUiContext&, int lfo);
    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    std::function<void (int lfo)> onExpand;
    RackLfoHand hand;
    RackDiceButton dice;
    bool expanded = false;

    /** Anneaux d'affectation (index dans la liste du controleur, position). */
    std::vector<std::pair<int, juce::Rectangle<float>>> rings() const;
    juce::Rectangle<float> curveArea() const;

private:
    int ringAt (juce::Point<float>) const;
    juce::String targetName (const juce::String& paramID) const;

    RackUiContext& ctx;
    int lfo;
    juce::Colour colour;
    int dragRing = -1, hoverRing = -1;
    float dragStartAmount = 0.0f, lastY = 0.0f;
};

/** Editeur complet d'un LFO, deplie par-dessus la console : la grille du Shaper
    (dessin, outils, generateur par styles, Chaos / Densite, verrous, annuler),
    ses 8 slots, Smooth et Swing. */
class RackLfoPanel : public juce::Component
{
public:
    RackLfoPanel (RackUiContext&, int lfo);
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();
    int getLfo() const noexcept { return lfo; }
    std::function<void()> onClose;

private:
    RackUiContext& ctx;
    int lfo;
    shaper::SlotBar slots;
    shaper::ShaperScreen screen;
    juce::TextButton generate, close { "X" };
    RackDiceButton dice;
    CCBKnob smooth, swing, chaos, density;
};

} // namespace ccb
