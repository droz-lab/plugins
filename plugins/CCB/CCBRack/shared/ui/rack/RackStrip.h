#pragma once

#include "RackScreens.h"
#include "ui/CCBComponents.h"
#include "rack/RackController.h"
#include <array>

namespace ccb
{

/** Ce dont l'interface du rack a besoin (fourni par le plugin). */
struct RackUiContext
{
    juce::AudioProcessorValueTreeState& state;
    RackEngine& engine;
    RackController& controller;
    std::array<std::atomic<bool>, numRackSlots>* drawers = nullptr;
    std::function<double()> hostRate;
    std::function<int()> latency;
    juce::String version;
};

/** Petit interrupteur marche / arret d'un emplacement du rack. */
class RackPowerButton : public juce::Component, public juce::SettableTooltipClient
{
public:
    RackPowerButton (RackController&, RackSlot, juce::Colour accent);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
private:
    RackController& controller;
    RackSlot slot;
    juce::Colour accent;
};

/** Gros bouton BYPASS d'un module (vue detaillee) : a la couleur du module, plein quand
    le module est contourne. Relie au meme parametre que ON / OFF. */
class RackBypassButton : public juce::Button
{
public:
    RackBypassButton (juce::AudioProcessorValueTreeState&, const juce::String& paramID, juce::Colour accent);
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    juce::Colour accent;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

/** Cadenas d'un module : verrouille = ni RND global, ni deplacement. */
class RackLockButton : public juce::Component, public juce::SettableTooltipClient
{
public:
    RackLockButton (RackController&, RackSlot, juce::Colour accent);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
private:
    RackController& controller;
    RackSlot slot;
    juce::Colour accent;
};

/** Gestes de glisser-deposer d'un element de la console (tranche ou pastille). */
struct RackDragCallbacks
{
    std::function<void (RackSlot, const juce::MouseEvent&)> start, move, end;
};

/** Tranche verticale d'un module dans la vue d'ensemble.
    En-tete (nom = clic pour la vue detaillee, glisser pour deplacer, ON, cadenas),
    ecran (large) ou afficheur (etroite), selecteur de mode, 3-4 potards, Mix, niveau. */
class RackStrip : public juce::Component
{
public:
    RackStrip (RackSlot, RackUiContext&);
    ~RackStrip() override;

    static bool isWide (RackSlot) noexcept;
    RackSlot getSlot() const noexcept { return slot; }

    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    std::function<void (RackSlot)> onOpen;
    RackDragCallbacks drag;

    /** Zone de l'en-tete (nom) : sert aux tests et a l'aide. */
    juce::Rectangle<int> nameArea() const;

private:
    void addKnob (const juce::String& id, const juce::String& label, const juce::String& tip, bool bipolar = false);

    RackSlot slot;
    RackUiContext& ctx;
    juce::Colour accent;
    RackPowerButton power;
    RackLockButton lock;
    std::unique_ptr<RackScreen> screen;
    std::unique_ptr<juce::Component> selector;
    std::unique_ptr<CCBToggle> extraToggle;      // Sync (Delay), Freeze (Reverb)
    juce::OwnedArray<CCBKnob> knobs;
    std::unique_ptr<CCBKnob> mix;
    float level = 0.0f;
    bool on = true, hoverName = false, dragging = false, grabbedName = false;
};

} // namespace ccb
