#include "CCBScreen.h"

namespace ccb
{

CCBScreen::CCBScreen (juce::Colour a, int framesPerSecond)
    : accent (a), fps (juce::jlimit (10, 60, framesPerSecond))
{
}

CCBScreen::~CCBScreen()
{
    stopTimer();
}

void CCBScreen::visibilityChanged()
{
    if (isVisible()) { lastTime = juce::Time::getMillisecondCounterHiRes(); startTimerHz (fps); }
    else             stopTimer();
}

void CCBScreen::timerCallback()
{
    if (! isShowing())
        return;
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit (0.0, 0.1, (now - lastTime) * 0.001);
    lastTime = now;
    advance (dt);
}

void CCBScreen::setDragAxes (Axis h, Axis v)
{
    setDragAxes (h, v, Axis());
}

void CCBScreen::setDragAxes (Axis h, Axis v, Axis alt)
{
    axes[0] = h; axes[1] = v; axes[2] = alt;
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
}

juce::String CCBScreen::valueText (juce::RangedAudioParameter* p)
{
    if (p == nullptr) return {};
    const auto unit = p->getLabel();
    const auto t = p->getCurrentValueAsText();
    return unit.isEmpty() ? t : t + " " + unit;
}

void CCBScreen::mouseDown (const juce::MouseEvent& e)
{
    if (axes[0].param == nullptr && axes[1].param == nullptr)
        return;
    if (! isInDragArea (e.position))
        return;
    dragging = true;
    altDrag = e.mods.isAltDown() && axes[2].param != nullptr;
    lastPos = e.position;
    for (int i = 0; i < 3; ++i)
        if (axes[i].param != nullptr)
        {
            accum[i] = axes[i].param->getValue();
            axes[i].param->beginChangeGesture();
        }
    repaint();
}

void CCBScreen::mouseDrag (const juce::MouseEvent& e)
{
    mousePos = e.position;
    if (! dragging)
        return;
    // Incremental : Maj peut etre enfonce / relache pendant le geste sans saut
    const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
    altDrag = e.mods.isAltDown() && axes[2].param != nullptr;
    const auto d = (e.position - lastPos) * fine;
    lastPos = e.position;

    // Position cumulee en interne : les petits pas (Maj) ne sont pas perdus
    // dans l'arrondi des parametres a pas fixe.
    auto nudge = [this] (int i, float pixels)
    {
        const auto& a = axes[i];
        if (a.param == nullptr) return;
        accum[i] = juce::jlimit (0.0f, 1.0f, accum[i] + pixels / a.pixelsForFullRange);
        a.param->setValueNotifyingHost (accum[i]);
    };
    nudge (0, d.x);
    nudge (altDrag ? 2 : 1, -d.y);
    repaint();
}

void CCBScreen::mouseUp (const juce::MouseEvent&)
{
    if (! dragging)
        return;
    for (int i = 0; i < 3; ++i)
        if (axes[i].param != nullptr) axes[i].param->endChangeGesture();
    dragging = false;
    repaint();
}

void CCBScreen::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! isInDragArea (e.position))
        return;
    for (int i = 0; i < 3; ++i)
        if (auto* p = axes[i].param)
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->getDefaultValue());
            p->endChangeGesture();
        }
    repaint();
}

void CCBScreen::mouseMove (const juce::MouseEvent& e)  { mousePos = e.position; repaint(); }
void CCBScreen::mouseEnter (const juce::MouseEvent& e) { mouseInside = true; mousePos = e.position; repaint(); }
void CCBScreen::mouseExit (const juce::MouseEvent&)    { mouseInside = false; repaint(); }

void CCBScreen::drawAxesInfo (juce::Graphics& g) const
{
    if (! (dragging || (mouseInside && isInDragArea (mousePos))))
        return;
    if (axes[0].param == nullptr && axes[1].param == nullptr)
        return;

    auto line = [] (const Axis& a)
    {
        if (a.param == nullptr) return juce::String();
        return (a.name.isNotEmpty() ? a.name : a.param->getName (32)) + "  " + valueText (a.param);
    };
    juce::StringArray lines;
    if (axes[0].param != nullptr) lines.add (juce::String::fromUTF8 ("↔ ") + line (axes[0]));
    if (axes[1].param != nullptr) lines.add (juce::String::fromUTF8 ("↕ ") + line (axes[1]));
    if (axes[2].param != nullptr) lines.add (juce::String::fromUTF8 ("alt ↕ ") + line (axes[2]));

    const float w = 210.0f, h = 8.0f + 18.0f * (float) lines.size();
    float x = mousePos.x + 16.0f, y = mousePos.y + 16.0f;
    if (x + w > (float) getWidth() - 6.0f)  x = mousePos.x - w - 16.0f;
    if (y + h > (float) getHeight() - 6.0f) y = mousePos.y - h - 16.0f;
    const juce::Rectangle<float> box (x, y, w, h);
    g.setColour (colours::panel.withAlpha (0.92f));
    g.fillRect (box);
    g.setColour (accent.withAlpha (0.7f));
    g.drawRect (box, 1.0f);
    g.setFont (CCBLookAndFeel::monoFont (13.5f));
    for (int i = 0; i < lines.size(); ++i)
    {
        const bool active = dragging && ((i == 2) == altDrag || i == 0);
        g.setColour (active ? accent : colours::text);
        g.drawText (lines[i], box.reduced (8.0f, 4.0f).withHeight (18.0f).translated (0.0f, 18.0f * (float) i),
                    juce::Justification::centredLeft);
    }
}

void CCBScreen::drawHint (juce::Graphics& g, const juce::String& text) const
{
    g.setColour (colours::dim.withAlpha (0.8f));
    g.setFont (CCBLookAndFeel::monoFont (12.0f));
    g.drawText (text, getLocalBounds().toFloat().reduced (12.0f, 6.0f).removeFromBottom (16.0f), juce::Justification::centredLeft);
}

} // namespace ccb
