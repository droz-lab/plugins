#include "CCBSections.h"

namespace ccb
{

int CCBSections::addSection (const juce::String& title, int columns, juce::Colour accent)
{
    sections.push_back ({ title, juce::jmax (1, columns), accent, {} });
    return (int) sections.size() - 1;
}

void CCBSections::add (int section, juce::Component& c, int column, int row, int span, Fit fit)
{
    jassert (section >= 0 && section < (int) sections.size());
    jassert (row >= 0 && row < numRows);
    sections[(size_t) section].items.push_back ({ &c, column, row, juce::jmax (1, span), fit });
    addAndMakeVisible (c);
}

juce::Rectangle<int> CCBSections::getSectionBounds (int index) const
{
    int totalCols = 0;
    for (const auto& s : sections) totalCols += s.columns;
    const int n = (int) sections.size();
    const int avail = getWidth() - gap * juce::jmax (0, n - 1);
    int x = 0;
    for (int i = 0; i < n; ++i)
    {
        const int w = i == n - 1 ? getWidth() - x : avail * sections[(size_t) i].columns / juce::jmax (1, totalCols);
        if (i == index)
            return { x, 0, w, getHeight() };
        x += w + gap;
    }
    return {};
}

juce::Rectangle<int> CCBSections::cellBounds (int section, int column, int row, int span) const
{
    const auto& s = sections[(size_t) section];
    auto area = getSectionBounds (section).withTrimmedTop (titleHeight).reduced (4, 4);
    const int cw = area.getWidth() / s.columns;
    const int rh = area.getHeight() / numRows;
    const int x0 = area.getX() + (area.getWidth() - cw * s.columns) / 2;
    return { x0 + cw * column, area.getY() + rh * row, cw * span, rh };
}

void CCBSections::paint (juce::Graphics& g)
{
    using namespace colours;
    for (int i = 0; i < (int) sections.size(); ++i)
    {
        const auto& s = sections[(size_t) i];
        const auto r = getSectionBounds (i).toFloat();
        g.setColour (panel.withAlpha (0.6f));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (panelEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);

        // Titre : petit repere neon + texte, filet qui s'efface
        auto head = r.withHeight ((float) titleHeight).reduced (10.0f, 0.0f);
        g.setColour (s.accent);
        g.fillRect (head.getX(), head.getCentreY() - 3.5f, 3.0f, 7.0f);
        g.setColour (text.withAlpha (0.85f));
        g.setFont (CCBLookAndFeel::titleFont (12.5f));
        g.drawText (CCBLookAndFeel::upper (s.title), head.withTrimmedLeft (9.0f), juce::Justification::centredLeft);
        juce::ColourGradient rule (s.accent.withAlpha (0.35f), r.getX(), 0.0f, s.accent.withAlpha (0.0f), r.getRight(), 0.0f, false);
        g.setGradientFill (rule);
        g.fillRect (r.getX() + 10.0f, r.getY() + (float) titleHeight, r.getWidth() - 20.0f, 1.0f);
    }
}

void CCBSections::resized()
{
    for (int i = 0; i < (int) sections.size(); ++i)
        for (const auto& it : sections[(size_t) i].items)
        {
            const auto cell = cellBounds (i, it.column, it.row, it.span);
            switch (it.fit)
            {
                case Fit::knob:   it.comp->setBounds (cell.reduced (1, 2)); break;
                case Fit::button: it.comp->setBounds (cell.withSizeKeepingCentre (juce::jmin (cell.getWidth() - 8, 140), 30)); break;
                case Fit::fill:   it.comp->setBounds (cell.reduced (4, 0).withSizeKeepingCentre (cell.getWidth() - 8, juce::jmin (cell.getHeight(), 52))); break;
            }
        }
}

juce::StringArray CCBSections::findProblems() const
{
    juce::StringArray problems;
    for (int i = 0; i < (int) sections.size(); ++i)
    {
        const auto& s = sections[(size_t) i];
        const auto box = getSectionBounds (i);
        for (size_t a = 0; a < s.items.size(); ++a)
        {
            const auto ra = s.items[a].comp->getBounds();
            if (! box.contains (ra))
                problems.add ("section " + s.title + " : un element depasse");
            if (s.items[a].column + s.items[a].span > s.columns)
                problems.add ("section " + s.title + " : colonne hors grille");
            for (size_t b = a + 1; b < s.items.size(); ++b)
            {
                const auto& ia = s.items[a];
                const auto& ib = s.items[b];
                if (ia.row == ib.row && ia.column == ib.column)
                    continue;    // meme case : composants superposes, un seul visible (ex. ms / division)
                if (ra.intersects (ib.comp->getBounds()))
                    problems.add ("section " + s.title + " : deux elements se chevauchent");
            }
        }
    }
    return problems;
}

} // namespace ccb
