#include "RackScreen.h"

namespace ccb
{

juce::Colour rackAccent (RackSlot s)
{
    namespace col = colours;
    switch (s)
    {
        case RackSlot::filter:     return col::violet;
        case RackSlot::distortion: return col::ember;
        case RackSlot::tape:       return col::cyan;
        case RackSlot::comp:       return col::amber;
        case RackSlot::crush:      return col::electric;
        case RackSlot::noise:      return col::phosphor;
        case RackSlot::delay:      return col::coral;
        case RackSlot::reverb:     return col::fogBlue;
        case RackSlot::eq1:
        case RackSlot::eq2:        return col::text;
        case RackSlot::multiband:  return col::magenta;
        case RackSlot::count:      break;
    }
    return col::cyan;
}

//==============================================================================
RackScreen::Axis RackScreen::linearAxis (juce::RangedAudioParameter* p, const juce::String& name, bool inverted)
{
    Axis a;
    a.param = p;
    a.name = name;
    if (p != nullptr)
    {
        const auto r = p->getNormalisableRange();
        const float lo = r.start, hi = r.end;
        a.toUnit   = [lo, hi, inverted] (float v) { const float u = (v - lo) / juce::jmax (1.0e-6f, hi - lo); return inverted ? 1.0f - u : u; };
        a.fromUnit = [lo, hi, inverted] (float u) { if (inverted) u = 1.0f - u; return lo + u * (hi - lo); };
    }
    return a;
}

RackScreen::Axis RackScreen::logAxis (juce::RangedAudioParameter* p, float lo, float hi, const juce::String& name)
{
    Axis a;
    a.param = p;
    a.name = name;
    const float k = std::log (hi / lo);
    a.toUnit   = [lo, k] (float v) { return std::log (juce::jmax (1.0e-6f, v) / lo) / k; };
    a.fromUnit = [lo, k] (float u) { return lo * std::exp (u * k); };
    return a;
}

RackScreen::Axis RackScreen::stepAxis (juce::RangedAudioParameter* p, const juce::String& name)
{
    Axis a;
    a.param = p;
    a.name = name;
    if (p != nullptr)
    {
        const auto r = p->getNormalisableRange();
        const float lo = r.start, hi = r.end;
        a.toUnit   = [lo, hi] (float v) { return (v - lo + 0.5f) / (hi - lo + 1.0f); };
        a.fromUnit = [lo, hi] (float u) { return juce::jlimit (lo, hi, std::floor (lo + u * (hi - lo + 1.0f))); };
    }
    return a;
}

//==============================================================================
RackScreen::RackScreen (juce::Colour a) : accent (a) {}

int RackScreen::addHandle (Handle h)
{
    handles.push_back (std::move (h));
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    return (int) handles.size() - 1;
}

juce::Rectangle<float> RackScreen::plotArea() const
{
    return getLocalBounds().toFloat().reduced (8.0f);
}

float RackScreen::unitOf (const Axis& a) const
{
    if (a.param == nullptr || ! a.toUnit) return 0.5f;
    return juce::jlimit (0.0f, 1.0f, a.toUnit (a.param->convertFrom0to1 (a.param->getValue())));
}

void RackScreen::setUnit (const Axis& a, float unit)
{
    if (a.param == nullptr || ! a.fromUnit) return;
    const float v = a.fromUnit (juce::jlimit (0.0f, 1.0f, unit));
    a.param->setValueNotifyingHost (a.param->convertTo0to1 (v));
}

juce::Point<float> RackScreen::handlePosition (int i, juce::Rectangle<float> plot) const
{
    const auto& h = handles[(size_t) i];
    const float ux = h.x.param != nullptr ? unitOf (h.x) : 0.5f;
    const float uy = h.y.param != nullptr ? unitOf (h.y) : h.fixedY;
    return { plot.getX() + ux * plot.getWidth(), plot.getBottom() - uy * plot.getHeight() };
}

int RackScreen::hitTest (juce::Point<float> p) const
{
    const auto plot = plotArea();
    int best = -1;
    float bestD = 16.0f;
    for (int i = 0; i < (int) handles.size(); ++i)
    {
        if (handles[(size_t) i].enabled && ! handles[(size_t) i].enabled()) continue;
        const float d = handlePosition (i, plot).getDistanceFrom (p);
        if (d < bestD) { bestD = d; best = i; }
    }
    if (best < 0 && grabAnywhere && handles.size() == 1 && plot.expanded (6.0f).contains (p))
        best = 0;
    return best;
}

void RackScreen::mouseMove (const juce::MouseEvent& e)
{
    const int h = hitTest (e.position);
    if (h != hover) { hover = h; repaint(); }
}

void RackScreen::mouseExit (const juce::MouseEvent&)
{
    if (hover >= 0) { hover = -1; repaint(); }
}

void RackScreen::mouseDown (const juce::MouseEvent& e)
{
    dragging = hitTest (e.position);
    if (dragging < 0) return;
    auto& h = handles[(size_t) dragging];
    start = e.position;
    altMode = e.mods.isAltDown() && h.wheel.param != nullptr;
    if (altMode)
    {
        h.wheel.param->beginChangeGesture();
        startUnit[2] = unitOf (h.wheel);
        lastShift = e.mods.isShiftDown();
        repaint();
        return;
    }
    // Prise n'importe ou (pad) : le point saute sous la souris
    if (grabAnywhere && handlePosition (dragging, plotArea()).getDistanceFrom (e.position) > 16.0f)
    {
        const auto plot = plotArea();
        if (h.x.param) { h.x.param->beginChangeGesture(); setUnit (h.x, (e.position.x - plot.getX()) / plot.getWidth()); }
        if (h.y.param) { h.y.param->beginChangeGesture(); setUnit (h.y, (plot.getBottom() - e.position.y) / plot.getHeight()); }
    }
    else
    {
        if (h.x.param) h.x.param->beginChangeGesture();
        if (h.y.param) h.y.param->beginChangeGesture();
    }
    startUnit[0] = unitOf (h.x);
    startUnit[1] = unitOf (h.y);
    lastShift = e.mods.isShiftDown();
    repaint();
}

void RackScreen::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    const auto& h = handles[(size_t) dragging];
    const auto plot = plotArea();
    // Maj enfonce ou relache en cours de geste : on repart de la position actuelle (pas de saut)
    if (e.mods.isShiftDown() != lastShift)
    {
        lastShift = e.mods.isShiftDown();
        start = e.position;
        startUnit[0] = unitOf (h.x);
        startUnit[1] = unitOf (h.y);
        startUnit[2] = unitOf (h.wheel);
    }
    const float fine = lastShift ? 0.2f : 1.0f;
    const auto d = (e.position - start) * fine;
    if (altMode)
    {
        setUnit (h.wheel, startUnit[2] - d.y / juce::jmax (1.0f, plot.getHeight()));
        repaint();
        return;
    }
    if (h.x.param) setUnit (h.x, startUnit[0] + d.x / juce::jmax (1.0f, plot.getWidth()));
    if (h.y.param) setUnit (h.y, startUnit[1] - d.y / juce::jmax (1.0f, plot.getHeight()));
    repaint();
}

void RackScreen::mouseUp (const juce::MouseEvent&)
{
    if (dragging < 0) return;
    auto& h = handles[(size_t) dragging];
    if (altMode)
    {
        h.wheel.param->endChangeGesture();
        altMode = false;
        dragging = -1;
        repaint();
        return;
    }
    if (h.x.param) h.x.param->endChangeGesture();
    if (h.y.param) h.y.param->endChangeGesture();
    dragging = -1;
    repaint();
}

void RackScreen::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int i = hitTest (e.position);
    if (i < 0) return;
    for (auto* a : { &handles[(size_t) i].x, &handles[(size_t) i].y })
        if (auto* p = a->param)
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->getDefaultValue());
            p->endChangeGesture();
        }
    repaint();
}

void RackScreen::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int i = hitTest (e.position);
    if (i < 0 || handles[(size_t) i].wheel.param == nullptr)
    {
        juce::Component::mouseWheelMove (e, w);
        return;
    }
    auto& a = handles[(size_t) i].wheel;
    const float dir = (w.isReversed ? -1.0f : 1.0f) * w.deltaY;
    if (std::abs (dir) < 1.0e-6f) return;
    a.param->beginChangeGesture();
    if (a.param->isDiscrete() || a.param->isBoolean())
    {
        // Parametre a crans (pente 12 / 24) : un cran par mouvement de molette
        const auto r = a.param->getNormalisableRange();
        const float cur = a.param->convertFrom0to1 (a.param->getValue());
        const float next = juce::jlimit (r.start, r.end, cur + (dir > 0.0f ? 1.0f : -1.0f));
        a.param->setValueNotifyingHost (a.param->convertTo0to1 (next));
    }
    else
    {
        setUnit (a, unitOf (a) + dir * (e.mods.isShiftDown() ? 0.03f : 0.12f));
    }
    a.param->endChangeGesture();
    hover = i;
    repaint();
}

//==============================================================================
void RackScreen::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (r, metrics::corner);
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), metrics::corner, 1.0f);

    const auto plot = plotArea();
    {
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (r.reduced (1.0f).toNearestInt());
        paintContent (g, plot);
    }
    paintHandles (g, plot);

    // Valeurs de la poignee survolee ou tiree, en haut de l'ecran
    const int shown = dragging >= 0 ? dragging : hover;
    if (shown >= 0)
    {
        const auto& h = handles[(size_t) shown];
        juce::StringArray lines;
        for (const auto* a : { &h.x, &h.y, &h.wheel })
            if (a->param != nullptr)
                lines.add ((a->name.isNotEmpty() ? a->name + " " : juce::String()) + a->param->getCurrentValueAsText());
        g.setFont (CCBLookAndFeel::monoFont (12.0f * textScale));
        const float lh = 14.0f * textScale;
        auto box = r.reduced (5.0f).removeFromTop (lh * (float) lines.size() + 4.0f);
        g.setColour (colours::background.withAlpha (0.8f));
        int longest = 1;
        for (const auto& l : lines) longest = juce::jmax (longest, l.length());
        g.fillRect (box.withWidth (juce::jmin (box.getWidth(), 7.0f * textScale * (float) longest + 8.0f)));
        g.setColour (accent);
        for (int i = 0; i < lines.size(); ++i)
            g.drawText (lines[i], box.reduced (4.0f, 2.0f).withHeight (lh).translated (0.0f, lh * (float) i),
                        juce::Justification::centredLeft);
    }
}

void RackScreen::paintHandles (juce::Graphics& g, juce::Rectangle<float> plot)
{
    for (int i = 0; i < (int) handles.size(); ++i)
    {
        const auto& h = handles[(size_t) i];
        const bool on = ! h.enabled || h.enabled();
        const auto p = handlePosition (i, plot);
        const bool hot = isActive (i);
        const float rad = (hot ? 7.0f : 5.5f) * textScale;
        if (hot)
        {
            g.setColour (accent.withAlpha (0.25f));
            g.fillEllipse (juce::Rectangle<float> (rad * 4.0f, rad * 4.0f).withCentre (p));
        }
        g.setColour (juce::Colour (0xff06070a));
        g.fillEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (p));
        g.setColour (on ? accent : colours::dim);
        g.drawEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (p), hot ? 2.0f : 1.5f);
        if (h.label.isNotEmpty())
        {
            g.setFont (CCBLookAndFeel::titleFont (10.5f * textScale));
            g.setColour (on ? colours::text.withAlpha (0.85f) : colours::dim);
            const float ty = p.y - rad - 14.0f * textScale < plot.getY() ? p.y + rad + 1.0f : p.y - rad - 14.0f * textScale;
            g.drawText (h.label, juce::Rectangle<float> (p.x - 30.0f, ty, 60.0f, 13.0f * textScale), juce::Justification::centred);
        }
    }
}

} // namespace ccb
