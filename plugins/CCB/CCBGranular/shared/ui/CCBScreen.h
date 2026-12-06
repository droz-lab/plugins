#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"

namespace ccb
{

/** Base des grands ecrans interactifs de la suite CCB.

    - Animation legere : advance (dt) est appele par un timer (30 images/s par
      defaut, 60 au maximum), seulement quand l'ecran est visible.
    - Glisser standard (optionnel, setDragAxes) : horizontal = un parametre,
      vertical = un autre (vers le haut = plus), Alt + vertical = un troisieme.
      Maj = reglage fin (x5), double-clic = valeurs par defaut, et le cartouche
      des valeurs s'affiche au survol et pendant le reglage.
    Un ecran qui a sa propre logique de souris (noeuds, poignees...) surcharge
    simplement les fonctions souris. */
class CCBScreen : public juce::Component,
                  public juce::SettableTooltipClient,
                  private juce::Timer
{
public:
    explicit CCBScreen (juce::Colour accent, int framesPerSecond = 30);
    ~CCBScreen() override;

    /** Avance l'animation (timer, ou outil de capture sans boucle de messages). */
    virtual void advance (float seconds) { juce::ignoreUnused (seconds); repaint(); }

    struct Axis
    {
        juce::RangedAudioParameter* param = nullptr;
        float pixelsForFullRange = 400.0f;
        juce::String name;      // libelle du cartouche (vide = nom du parametre)
    };
    void setDragAxes (Axis horizontal, Axis vertical);
    void setDragAxes (Axis horizontal, Axis vertical, Axis altVertical);

    /** Zone ou le glisser standard agit (par defaut : tout l'ecran). */
    virtual bool isInDragArea (juce::Point<float>) const { return true; }

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void visibilityChanged() override;

protected:
    /** Cartouche "Drive 42 %  ·  Wow 30 %" pres du curseur (survol / reglage). */
    void drawAxesInfo (juce::Graphics&) const;
    /** Petit texte d'aide en bas de l'ecran. */
    void drawHint (juce::Graphics&, const juce::String& text) const;
    static juce::String valueText (juce::RangedAudioParameter*);

    bool isDraggingAxes() const noexcept { return dragging; }
    bool isAltDrag() const noexcept { return altDrag; }

    juce::Colour accent;
    juce::Point<float> mousePos;
    bool mouseInside = false;

private:
    void timerCallback() override;

    Axis axes[3];
    float accum[3] {};
    bool dragging = false, altDrag = false;
    juce::Point<float> lastPos;
    double lastTime = 0.0;
    int fps;
};

} // namespace ccb
