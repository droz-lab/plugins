#pragma once

#include "RackStrip.h"
#include "RackOutput.h"
#include "RackLfoUi.h"

namespace ccb
{

/** Pastille d'un utilitaire (EQ 1, EQ 2, Multiband) entre deux tranches.
    Petit ON / OFF en haut, clic ailleurs = deplier son panneau, glisser = deplacer dans
    la chaine. Allume, son contour s'eclaire de sa couleur. */
class RackInsertChip : public juce::Component, public juce::SettableTooltipClient
{
public:
    RackInsertChip (RackSlot, RackUiContext&);
    RackSlot getSlot() const noexcept { return slot; }
    void tick();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void resized() override;

    std::function<void (RackSlot)> onClick;
    RackDragCallbacks drag;
    bool open = false;

private:
    RackSlot slot;
    RackUiContext& ctx;
    RackPowerButton power;
    bool on = false, dragging = false;
};

/** Panneau deplie d'un utilitaire : cadre, titre, ON, fermer. Toucher un reglage
    d'un utilitaire coupe l'allume (c'est qu'on veut s'en servir). */
class RackUtilityPanel : public juce::Component
{
public:
    RackUtilityPanel (RackSlot, RackUiContext&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    virtual void tick() {}
    std::function<void()> onClose;
    RackSlot getSlot() const noexcept { return slot; }

protected:
    juce::Rectangle<int> content() const { return getLocalBounds().reduced (14).withTrimmedTop (32); }
    void layoutHeader();
    RackSlot slot;
    RackUiContext& ctx;
    RackPowerButton power;
    juce::TextButton close { "X" };
};

/** EQ 4 bandes : courbe a poignees + pentes, Q, sortie. */
class RackEqPanel : public RackUtilityPanel
{
public:
    RackEqPanel (RackSlot, RackUiContext&);
    void resized() override;
    void tick() override { screen.refresh(); }
private:
    EqScreen screen;
    CCBChoice lcSlope, hcSlope;
    CCBKnob q1, q2, output;
};

/** Multiband : reduction / remontee de chaque bande, Amount, Style, Time, In, Out. */
class RackMultibandPanel : public RackUtilityPanel
{
public:
    RackMultibandPanel (RackUiContext&);
    void resized() override;
    void paint (juce::Graphics&) override;
    void tick() override;
private:
    CCBKnob amount, style, time, input, output;
    juce::Rectangle<int> meters;
    float shown[3] {};
};

/** Colonne de droite : petit pad XY (couche finale), la sortie du rack (spectre et
    correlation), les trois LFO, Width, Basse Mono et Tilt. Visible dans les deux vues
    (on peut glisser un LFO sur un potard de la vue detaillee). */
class RackXyColumn : public juce::Component
{
public:
    explicit RackXyColumn (RackUiContext&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();
    RackOutputAnalyzer& getAnalyzer() noexcept { return analyzer; }
    RackLfoStrip& getLfoStrip (int i) noexcept { return *lfoStrips[(size_t) i]; }

private:
    XyPadScreen pad;
    RackOutputAnalyzer analyzer;
    CCBKnob width, monoBass;
    RackTiltPad tilt;
    std::array<std::unique_ptr<RackLfoStrip>, RackLfo::numLfos> lfoStrips;
    juce::Rectangle<int> outputTitle;
};

} // namespace ccb
