#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include <functional>
#include <vector>

namespace ccb
{

/** Petites icones de mode / type, reliees a un parametre a choix.
    Remplacent les menus deroulants dans toute la suite CCB : un clic = un mode.

    Deux presentations :
      - inline  : icone a gauche, nom a droite (CCB Delay) ;
      - stacked : icone au-dessus, nom en petit dessous (CCB Crush).
    Le dessin de chaque icone est fourni par le plugin (fonction `draw`). */
class CCBModeIcons : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum class Style { inlineLabel, stacked };

    /** Dessine l'icone i dans r, couleur c ; on = mode actif. */
    using DrawFn = std::function<void (juce::Graphics&, int index, juce::Rectangle<float> r, juce::Colour c, bool on)>;

    struct Item
    {
        juce::String label;
        juce::String tooltip;
    };

    CCBModeIcons (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                  std::vector<Item> items, DrawFn draw, juce::Colour accent, Style style = Style::inlineLabel);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }

    int getSelected() const noexcept { return selected; }
    int getNumItems() const noexcept { return (int) items.size(); }

    /** Largeur conseillee pour n icones (gabarit). */
    static int preferredWidth (int numItems, Style style) { return numItems * (style == Style::stacked ? 100 : 110); }

    /** Appele quand le mode change (en plus du parametre). */
    std::function<void (int)> onChange;

private:
    int indexAt (juce::Point<float>) const;
    juce::Rectangle<float> cellBounds (int i) const;

    std::vector<Item> items;
    DrawFn draw;
    juce::Colour accent;
    Style style;
    int selected = 0, hover = -1;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

/** Bouton "..." qui ouvre / ferme le tiroir (meme dessin partout). */
class CCBDrawerButton : public juce::Button
{
public:
    explicit CCBDrawerButton (juce::Colour accent);
    void paintButton (juce::Graphics&, bool over, bool down) override;

private:
    juce::Colour accent;
};

} // namespace ccb
