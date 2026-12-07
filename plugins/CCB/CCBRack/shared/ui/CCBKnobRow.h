#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include <vector>

namespace ccb
{

/** Rangee unique de potards sous l'ecran (6 au maximum), commune a la suite CCB.
    Chaque case peut contenir plusieurs composants superposes, dont un seul est
    visible a la fois (ex. Time en ms ou en division selon Sync). */
class CCBKnobRow : public juce::Component
{
public:
    static constexpr int maxCells = 6;

    void addCell (std::vector<juce::Component*> components);
    void addCell (juce::Component& c) { addCell (std::vector<juce::Component*> { &c }); }

    int getNumCells() const noexcept { return (int) cells.size(); }

    /** Met une case en valeur (halo neon discret derriere le potard principal). */
    void setHighlight (int cellIndex, juce::Colour c) { highlightCell = cellIndex; highlightColour = c; repaint(); }
    juce::Rectangle<int> getCellBounds (int index) const;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    std::vector<std::vector<juce::Component*>> cells;
    int highlightCell = -1;
    juce::Colour highlightColour;
};

} // namespace ccb
