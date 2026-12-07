#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "ui/CCBLookAndFeel.h"
#include "rack/RackEngine.h"
#include <functional>
#include <vector>

namespace ccb
{

/** Couleur de chaque emplacement du rack (celle de son plugin). */
juce::Colour rackAccent (RackSlot s);

/** Petit ecran interactif de CCB Rack (tranches, EQ, pad XY).

    Des poignees qu'on attrape a la souris : chacune pilote un parametre en X et / ou
    en Y. La poignee suit la souris (Maj = reglage fin), double-clic = valeurs par
    defaut. Les axes peuvent etre lineaires ou logarithmiques (frequences).
    L'interieur est dessine par la classe derivee (paintContent). */
class RackScreen : public juce::Component, public juce::SettableTooltipClient
{
public:
    /** Correspondance valeur reelle <-> position 0..1 (0 = gauche / bas). */
    struct Axis
    {
        juce::RangedAudioParameter* param = nullptr;
        std::function<float (float)> toUnit;     // valeur reelle -> 0..1
        std::function<float (float)> fromUnit;   // 0..1 -> valeur reelle
        juce::String name;
    };
    static Axis linearAxis (juce::RangedAudioParameter*, const juce::String& name, bool inverted = false);
    static Axis logAxis (juce::RangedAudioParameter*, float lo, float hi, const juce::String& name);
    /** Axe d'un parametre a choix (index), reparti sur toute la largeur. */
    static Axis stepAxis (juce::RangedAudioParameter*, const juce::String& name);

    struct Handle
    {
        Axis x, y;
        juce::String label;                       // petit nom pres du point ("HP")
        std::function<bool()> enabled;            // poignee eteinte (module partiel coupe)
        float fixedY = 0.5f;                      // si pas d'axe Y
        /** Molette sur la poignee, et Alt + haut / bas : un troisieme reglage (pente, Q). */
        Axis wheel;
    };

    explicit RackScreen (juce::Colour accent);

    int addHandle (Handle h);
    /** Une poignee unique se prend n'importe ou sur l'ecran (pad, pad XY...). */
    void setGrabAnywhere (bool g) noexcept { grabAnywhere = g; }

    /** Rafraichi par la vue (~30 images/s). */
    virtual void refresh() { repaint(); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    juce::Colour accent;
    /** Taille des textes (les grands ecrans montent un peu). */
    float textScale = 1.0f;

protected:
    /** Zone de trace (par defaut : l'ecran moins une petite marge). */
    virtual juce::Rectangle<float> plotArea() const;
    virtual void paintContent (juce::Graphics&, juce::Rectangle<float> plot) = 0;
    /** Dessine les poignees ; surchargeable. */
    virtual void paintHandles (juce::Graphics&, juce::Rectangle<float> plot);

    /** Position affichee d'une poignee (surchargeable : poignee posee sur une courbe). */
    virtual juce::Point<float> handlePosition (int index, juce::Rectangle<float> plot) const;
    float unitOf (const Axis&) const;
    bool isActive (int index) const noexcept { return index == dragging || index == hover; }
    int getDragging() const noexcept { return dragging; }
    std::vector<Handle> handles;

private:
    int hitTest (juce::Point<float>) const;
    void setUnit (const Axis&, float unit);

    bool grabAnywhere = false;
    int dragging = -1, hover = -1;
    juce::Point<float> start;
    float startUnit[3] {};
    bool lastShift = false, altMode = false;
};

} // namespace ccb
