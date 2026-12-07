#include "CCBModeIcons.h"

namespace ccb
{

CCBModeIcons::CCBModeIcons (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                            std::vector<Item> it, DrawFn d, juce::Colour a, Style s)
    : items (std::move (it)), draw (std::move (d)), accent (a), style (s)
{
    auto* p = state.getParameter (paramID);
    jassert (p != nullptr);
    attachment = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v)
    {
        const int n = juce::jlimit (0, juce::jmax (0, (int) items.size() - 1), juce::roundToInt (v));
        if (n != selected)
        {
            selected = n;
            if (onChange) onChange (n);
        }
        repaint();
    });
    attachment->sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

juce::Rectangle<float> CCBModeIcons::cellBounds (int i) const
{
    const float w = (float) getWidth() / (float) juce::jmax (1, (int) items.size());
    return { w * (float) i, 0.0f, w, (float) getHeight() };
}

int CCBModeIcons::indexAt (juce::Point<float> p) const
{
    const int n = (int) items.size();
    return juce::jlimit (0, n - 1, (int) (p.x / ((float) getWidth() / (float) juce::jmax (1, n))));
}

void CCBModeIcons::paint (juce::Graphics& g)
{
    using namespace colours;
    for (int i = 0; i < (int) items.size(); ++i)
    {
        const bool on = i == selected, over = i == hover;
        if (style == Style::inlineLabel)
        {
            auto r = cellBounds (i).reduced (3.0f, 1.0f);
            g.setColour (panel.brighter (over ? 0.15f : 0.0f));
            g.fillRoundedRectangle (r, 4.0f);
            juce::Path frame;
            frame.addRoundedRectangle (r, 4.0f);
            CCBLookAndFeel::strokeGlow (g, frame, on ? accent : panelEdge.brighter (0.3f), on ? 1.5f : 1.0f, on ? 0.8f : 0.0f);

            const auto c = on ? accent : (over ? text : dim);
            const auto icon = r.removeFromLeft (r.getHeight() * 1.3f).reduced (6.0f, 7.0f);
            if (draw) draw (g, i, icon, c, on);
            g.setColour (c);
            g.setFont (CCBLookAndFeel::titleFont (12.0f));
            g.drawText (items[(size_t) i].label, r, juce::Justification::centredLeft);
        }
        else
        {
            auto r = cellBounds (i).reduced (4.0f, 2.0f);
            g.setColour (on ? panelEdge.brighter (0.15f) : panel.withAlpha (0.7f));
            g.fillRoundedRectangle (r, metrics::corner);
            g.setColour (on ? accent.withAlpha (0.7f) : (over ? dim : panelEdge));
            g.drawRoundedRectangle (r.reduced (0.5f), metrics::corner, 1.0f);

            const auto c = on ? accent : (over ? text : dim);
            auto iconArea = r.withTrimmedBottom (14.0f).reduced (r.getWidth() * 0.3f, 6.0f);
            if (draw) draw (g, i, iconArea, c, on);
            g.setColour (c);
            g.setFont (CCBLookAndFeel::titleFont (10.5f));
            g.drawText (items[(size_t) i].label, r.removeFromBottom (15.0f), juce::Justification::centred);
        }
    }
}

void CCBModeIcons::mouseDown (const juce::MouseEvent& e)
{
    attachment->setValueAsCompleteGesture ((float) indexAt (e.position));
}

void CCBModeIcons::mouseMove (const juce::MouseEvent& e)
{
    const int i = indexAt (e.position);
    if (i != hover)
    {
        hover = i;
        setTooltip (items[(size_t) i].tooltip);
        repaint();
    }
}

//==============================================================================
CCBDrawerButton::CCBDrawerButton (juce::Colour a) : juce::Button ("drawer"), accent (a)
{
    setClickingTogglesState (true);
}

void CCBDrawerButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    using namespace colours;
    auto r = getLocalBounds().toFloat().reduced (2.0f, 1.0f);
    const bool open = getToggleState();
    g.setColour (panel.brighter (over ? 0.15f : 0.0f).darker (down ? 0.2f : 0.0f));
    g.fillRoundedRectangle (r, 4.0f);
    juce::Path frame;
    frame.addRoundedRectangle (r, 4.0f);
    CCBLookAndFeel::strokeGlow (g, frame, open ? accent : panelEdge.brighter (0.3f), open ? 1.5f : 1.0f, open ? 0.8f : 0.0f);
    g.setColour (open || over ? accent : colours::text);
    for (int k = -1; k <= 1; ++k)
        g.fillEllipse (r.getCentreX() + (float) k * 8.0f - 2.2f, r.getCentreY() - 2.2f, 4.4f, 4.4f);
}

} // namespace ccb
