#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "core/Pattern.h"

namespace shaper
{

class ShaperHost;

/** Couleur de l'editeur d'un hote (rose de CCB Shaper par defaut). */
juce::Colour hostAccent (const ShaperHost&);

/** La grille de CCB Shaper : courbe de volume dessinee par points, pas par pas.

    Souris :
      - clic dans le vide : ajoute un point (snappe si Snap) ; glisser dans le vide : selection
      - glisser un point : le deplace (avec toute la selection s'il en fait partie)
      - glisser le losange au milieu d'un segment : le courbe
      - double-clic sur un point : le supprime (bords compris)
      - Maj + glisser : peint des marches (niveau plat par pas)
      - Ctrl / Cmd + glisser : peint des triangles ; Ctrl / Cmd + Maj : des rampes descendantes
      - Alt + glisser vertical : courbe les segments survoles
      - clic droit : menu (ratchet, verrou, copier / coller, grille, snap...)
      - bande du bas : ratchet (clic = suivant) et verrou de chaque pas
    Clavier : Suppr, Ctrl+A / C / V / Z / Y, Ctrl+D (dupliquer la 1re moitie), fleches (decaler). */
class GridView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit GridView (ShaperHost&);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

    //==========================================================================
    // Outils (boutons de la barre et raccourcis). Ils agissent sur les pas de la
    // selection s'il y en a une, sinon sur tout le pattern.
    void shiftSteps (int direction);
    void invertSteps();
    void mirrorSteps();
    void duplicateFirstHalf();
    void copySteps();
    void pasteSteps();
    void selectAll();
    void deleteSelection();
    void clearSelection() { selection.clear(); repaint(); }
    bool hasSelection() const noexcept { return ! selection.empty(); }

    /** Change la grille en gardant si possible la duree du pattern. */
    void setGridMode (GridMode);
    void setRate (Rate);
    void setNumSteps (int);

    void showContextMenu (int step, juce::Point<float> pos);

    std::function<void()> onEdited;

    static constexpr int stripHeight = 34;

private:
    struct PointRef
    {
        int step = -1, index = -1;
        bool operator== (const PointRef& o) const noexcept { return step == o.step && index == o.index; }
    };
    struct Hit
    {
        PointRef point;
        PointRef curveHandle;   // segment (point de depart)
        int step = -1;
    };
    enum class Drag { none, pendingClick, marquee, movePoints, bend, paintFlat, paintTriangle, paintRamp, bendSweep };

    const Pattern& pattern() const;
    int slot() const;
    template <typename F> void modify (F&& f);
    void beginGesture();
    void endGesture();

    juce::Rectangle<float> plotArea() const;
    juce::Rectangle<float> stripArea() const;
    float stepWidth() const;
    float xFor (int step, float local) const;
    float yFor (float level) const;
    int stepAt (float x) const;
    float localAt (float x, int step) const;     // 0..1 dans le pas
    float levelAt (float y) const;
    /** Position x d'un point (repetition "rep" en cas de ratchet). */
    float pointX (int step, const ShapePoint&, int rep) const;

    Hit hitTestAt (juce::Point<float>) const;
    std::vector<int> targetSteps() const;
    float snapX (float baseX, int step) const;
    float snapY (float level) const;
    void paintSteps (int fromStep, int toStep, float level, juce::Point<float> pos);
    void bendAt (int step, float baseX, float deltaUp);
    void deletePoint (PointRef);

    void paintGrid (juce::Graphics&, const Pattern&, juce::Rectangle<float>);
    void paintWaveform (juce::Graphics&, juce::Rectangle<float>);
    void paintCurve (juce::Graphics&, const Pattern&, juce::Rectangle<float>);
    void paintHandles (juce::Graphics&, const Pattern&);
    void paintStrip (juce::Graphics&, const Pattern&);
    void stripClick (const juce::MouseEvent&);

    ShaperHost& proc;
    std::vector<PointRef> selection;
    Hit hover;
    Drag drag = Drag::none;
    juce::Point<float> downPos, lastPos;
    juce::Rectangle<float> marquee;
    PointRef dragCurve;
    int lastPaintStep = -1;
    struct Start { PointRef ref; float x, y; };
    std::vector<Start> dragStart;
    bool gestureOpen = false;
};

} // namespace shaper
