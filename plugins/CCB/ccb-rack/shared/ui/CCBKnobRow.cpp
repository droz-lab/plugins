#include "CCBKnobRow.h"

namespace ccb
{

void CCBKnobRow::addCell (std::vector<juce::Component*> comps)
{
    jassert ((int) cells.size() < maxCells);   // 6 potards maximum en facade
    for (auto* c : comps)
        addAndMakeVisible (c);
    cells.push_back (std::move (comps));
    resized();
}

juce::Rectangle<int> CCBKnobRow::getCellBounds (int index) const
{
    // Largeur de case fixe (celle d'une rangee de 6) : meme taille de potard
    // partout, les rangees plus courtes sont centrees.
    auto row = getLocalBounds().reduced (10, 8);
    const int w = row.getWidth() / maxCells;
    const int n = juce::jmax (1, (int) cells.size());
    const int x0 = row.getX() + (row.getWidth() - w * n) / 2;
    return { x0 + w * index, row.getY(), w, row.getHeight() };
}

void CCBKnobRow::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (colours::panel.withAlpha (0.55f));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    if (highlightCell >= 0 && highlightCell < (int) cells.size())
    {
        const auto c = getCellBounds (highlightCell).toFloat().reduced (4.0f, 0.0f);
        g.setColour (highlightColour.withAlpha (0.07f));
        g.fillRoundedRectangle (c, 8.0f);
        juce::Path frame;
        frame.addRoundedRectangle (c, 8.0f);
        CCBLookAndFeel::strokeGlow (g, frame, highlightColour.withAlpha (0.55f), 1.0f, 0.7f);
    }
}

void CCBKnobRow::resized()
{
    for (int i = 0; i < (int) cells.size(); ++i)
        for (auto* c : cells[(size_t) i])
            c->setBounds (getCellBounds (i).reduced (8, 0));
}

} // namespace ccb
