#pragma once

#include "ui/CCBScreen.h"
#include "ui/CCBComponents.h"
#include "GridView.h"

namespace shaper
{

class ShaperHost;

/** Petit bouton a icone dessinee (outils de la grille, annuler / retablir). */
class IconButton : public juce::Button
{
public:
    enum class Icon { shiftLeft, shiftRight, invert, mirror, duplicate, undo, redo };
    IconButton (Icon, const juce::String& tooltip);
    void paintButton (juce::Graphics&, bool over, bool down) override;

private:
    Icon icon;
};


/** Nombre de pas : fleches (clics rapides acceptes), molette, glisser vertical. */
class StepsBox : public juce::Component, public juce::SettableTooltipClient
{
public:
    StepsBox();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    void setValue (int v) { if (v != value) { value = v; repaint(); } }
    std::function<void (int)> onChange;
    juce::Colour accent = ccb::colours::magenta;

private:
    void change (int v);
    int value = 16, dragStartValue = 16;
    bool dragging = false;
};

/** Ecran de CCB Shaper : barre de grille (pas, resolution, mode, snap, outils,
    presets), la grille, et la barre du generateur (style, generer, annuler,
    verrous de dimension). Le bouton GENERER est celui du gabarit (screenRnd),
    place par le panneau dans la case reservee. */
class ShaperScreen : public ccb::CCBScreen
{
public:
    ShaperScreen (ShaperHost&, juce::AudioProcessorValueTreeState&);

    void advance (float seconds) override;
    void resized() override;
    void paint (juce::Graphics&) override;

    /** Case reservee au bouton GENERER (coordonnees de l'ecran). */
    juce::Rectangle<int> generateArea() const noexcept { return genArea; }

    /** Met les barres a jour (slot change, annuler...). */
    void refresh();
    /** x2 (direction -1 : lecture deux fois plus rapide) / ÷2 (+1) : change la resolution, pas le dessin. */
    void changeSpeed (int direction);

    GridView grid;

private:
    void showRateMenu();
    void showGridMenu();
    void showPresetMenu();

    ShaperHost& proc;
    StepsBox steps;
    juce::TextButton rate, faster, slower, gridMode, snap { "SNAP" }, presets { "PRESETS" };
    IconButton shiftL, shiftR, invert, mirror, dup, undo, redo;
    ccb::CCBSelector style;
    ccb::CCBToggle lockRhythm, lockLevel, lockShape, lockRatchet;

    juce::Rectangle<int> genArea, lockLabelArea, presetNameArea;
    int lastVersion = -1;
    juce::String presetName;
};

} // namespace shaper
