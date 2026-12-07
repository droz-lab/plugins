#include "EnvelopeScreen.h"
#include "dsp/granular/GranularParams.h"

namespace ccbgran
{

using namespace ccb;
using namespace ccb::granular;

namespace
{
    constexpr float maxSegMs = 8000.0f;
    float value (juce::RangedAudioParameter* p) { return p->convertFrom0to1 (p->getValue()); }
}

EnvelopeScreen::EnvelopeScreen (juce::AudioProcessorValueTreeState& s)
    : att (s.getParameter (ids::envAttack)), hld (s.getParameter (ids::envHold)), dec (s.getParameter (ids::envDecay)),
      sus (s.getParameter (ids::envSustain)), rel (s.getParameter (ids::envRelease)),
      cA (s.getParameter (ids::envCurveA)), cD (s.getParameter (ids::envCurveD)), cR (s.getParameter (ids::envCurveR))
{
    setTooltip (juce::CharPointer_UTF8 ("Tire les points pour les temps et le sustain ; tire un losange pour courber le segment "
                                        "(double-clic : droit)."));
    startTimerHz (15);   // suit l'automation
}

float EnvelopeScreen::ms (juce::RangedAudioParameter* p) const { return value (p); }

EnvelopeScreen::Geometry EnvelopeScreen::geometry (bool allowRescale)
{
    const auto b = getLocalBounds().toFloat().reduced (12.0f, 14.0f);
    const float plateau = b.getWidth() * 0.14f;
    const float sum = std::sqrt (ms (att)) + std::sqrt (ms (hld)) + std::sqrt (ms (dec)) + std::sqrt (ms (rel));
    float k = (b.getWidth() - plateau) * 0.85f / juce::jmax (12.0f, sum);
    if (! allowRescale && lockedScale > 0.0f)
        k = lockedScale;
    lockedScale = k;
    auto w = [k] (float t) { return k * std::sqrt (juce::jlimit (0.0f, maxSegMs, t)); };

    Geometry g;
    g.scale = k;
    g.top = b.getY();
    g.bottom = b.getBottom();
    g.sustainY = g.bottom - (g.bottom - g.top) * value (sus) * 0.01f;
    g.x0 = b.getX();
    g.xA = g.x0 + w (ms (att));
    g.xH = g.xA + w (ms (hld));
    g.xD = g.xH + w (ms (dec));
    g.xS = g.xD + plateau;
    g.xR = g.xS + w (ms (rel));
    return g;
}

juce::Point<float> EnvelopeScreen::handlePos (const Geometry& g, Handle h) const
{
    switch (h)
    {
        case attack:  return { g.xA, g.top };
        case hold:    return { g.xH, g.top };
        case decay:   return { g.xD, g.sustainY };
        case release: return { g.xR, g.bottom };
        case curveA:  return { (g.x0 + g.xA) * 0.5f, g.bottom + (g.top - g.bottom) * envCurve (0.5f, value (cA)) };
        case curveD:  return { (g.xH + g.xD) * 0.5f, g.top + (g.sustainY - g.top) * envCurve (0.5f, value (cD)) };
        case curveR:  return { (g.xS + g.xR) * 0.5f, g.sustainY + (g.bottom - g.sustainY) * envCurve (0.5f, value (cR)) };
        case none: default: break;
    }
    return {};
}

bool EnvelopeScreen::curveVisible (const Geometry& g, Handle h) const
{
    float w = 0.0f, hgt = 0.0f;
    if (h == curveA) { w = g.xA - g.x0; hgt = g.bottom - g.top; }
    if (h == curveD) { w = g.xD - g.xH; hgt = g.sustainY - g.top; }
    if (h == curveR) { w = g.xR - g.xS; hgt = g.bottom - g.sustainY; }
    return w >= 16.0f && std::abs (hgt) >= 8.0f;
}

EnvelopeScreen::Handle EnvelopeScreen::hit (juce::Point<float> p)
{
    const auto g = geometry (dragging == none);
    // Les points passent avant les poignees de courbe
    Handle best = none;
    float bd = 12.0f;
    for (auto h : { attack, hold, decay, release })
    {
        const float d = handlePos (g, h).getDistanceFrom (p);
        if (d < bd) { bd = d; best = h; }
    }
    // Attaque et Hold confondus (Hold = 0) : a gauche l'attaque, a droite le hold
    if ((best == attack || best == hold) && std::abs (g.xA - g.xH) < 6.0f)
        best = p.x > g.xA ? hold : attack;
    if (best != none)
        return best;
    bd = 10.0f;
    for (auto h : { curveA, curveD, curveR })
    {
        if (! curveVisible (g, h)) continue;
        const float d = handlePos (g, h).getDistanceFrom (p);
        if (d < bd) { bd = d; best = h; }
    }
    return best;
}

void EnvelopeScreen::paint (juce::Graphics& gr)
{
    const auto b = getLocalBounds().toFloat();
    gr.setColour (juce::Colour (0xff06070a));
    gr.fillRoundedRectangle (b, 6.0f);

    const auto g = geometry (dragging == none);
    gr.setColour (colours::line.withAlpha (0.5f));
    for (int k = 1; k < 4; ++k)
    {
        const float y = g.top + (g.bottom - g.top) * (float) k / 4.0f;
        gr.drawHorizontalLine ((int) y, b.getX() + 1.0f, b.getRight() - 1.0f);
    }

    // Zone de sustain
    gr.setColour (colours::frost.withAlpha (0.04f));
    gr.fillRect (juce::Rectangle<float> (g.xD, g.top, g.xS - g.xD, g.bottom - g.top));
    gr.setFont (CCBLookAndFeel::monoFont (11.0f));
    gr.setColour (colours::dim);
    gr.drawText ("SUSTAIN", juce::Rectangle<float> (g.xD + 4.0f, g.top, 80.0f, 14.0f), juce::Justification::centredLeft);

    // Trace
    juce::Path p;
    p.startNewSubPath (g.x0, g.bottom);
    auto seg = [&p] (float xa, float xb, float ya, float yb, float c)
    {
        for (int k = 1; k <= 32; ++k)
        {
            const float t = (float) k / 32.0f;
            p.lineTo (xa + (xb - xa) * t, ya + (yb - ya) * envCurve (t, c));
        }
    };
    seg (g.x0, g.xA, g.bottom, g.top, value (cA));
    p.lineTo (g.xH, g.top);
    seg (g.xH, g.xD, g.top, g.sustainY, value (cD));
    p.lineTo (g.xS, g.sustainY);
    seg (g.xS, g.xR, g.sustainY, g.bottom, value (cR));

    auto fill = p;
    fill.lineTo (g.x0, g.bottom);
    fill.closeSubPath();
    gr.setGradientFill (juce::ColourGradient (colours::frost.withAlpha (0.16f), 0.0f, g.top,
                                              colours::frost.withAlpha (0.01f), 0.0f, g.bottom, false));
    gr.fillPath (fill);
    CCBLookAndFeel::strokeGlow (gr, p, colours::frost, 1.8f, 1.0f);

    // Points
    for (auto h : { attack, hold, decay, release })
    {
        const auto c = handlePos (g, h);
        const bool on = hover == h || dragging == h;
        const float r = on ? 6.0f : 4.5f;
        gr.setColour (on ? colours::frost : juce::Colour (0xff06070a));
        gr.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        gr.setColour (colours::frost);
        gr.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.5f);
    }
    // Poignees de courbe
    for (auto h : { curveA, curveD, curveR })
    {
        if (! curveVisible (g, h)) continue;
        const auto c = handlePos (g, h);
        const bool on = hover == h || dragging == h;
        juce::Path d;
        const float r = on ? 5.5f : 4.0f;
        d.addQuadrilateral (c.x, c.y - r, c.x + r, c.y, c.x, c.y + r, c.x - r, c.y);
        gr.setColour (colours::acid.withAlpha (on ? 1.0f : 0.6f));
        gr.fillPath (d);
    }

    // Valeur du point tenu ou survole
    const Handle shown = dragging != none ? dragging : hover;
    if (shown != none)
    {
        juce::String txt;
        switch (shown)
        {
            case attack:  txt = "Attaque " + att->getCurrentValueAsText(); break;
            case hold:    txt = "Hold " + hld->getCurrentValueAsText(); break;
            case decay:   txt = "Decay " + dec->getCurrentValueAsText() + juce::String (juce::CharPointer_UTF8 ("  \xc2\xb7  Sustain ")) + sus->getCurrentValueAsText(); break;
            case release: txt = "Release " + rel->getCurrentValueAsText(); break;
            case curveA: case curveD: case curveR:
                txt = "Courbe " + juce::String (value (shown == curveA ? cA : (shown == curveD ? cD : cR)), 2); break;
            case none: default: break;
        }
        gr.setFont (CCBLookAndFeel::monoFont (12.5f));
        gr.setColour (colours::frost);
        gr.drawText (txt, b.reduced (10.0f, 4.0f), juce::Justification::topRight);
    }

    gr.setColour (colours::line);
    gr.drawRoundedRectangle (b.reduced (0.5f), 6.0f, 1.0f);
}

void EnvelopeScreen::mouseMove (const juce::MouseEvent& e)
{
    const auto h = hit (e.position);
    if (h != hover)
    {
        hover = h;
        setMouseCursor (h == none ? juce::MouseCursor::NormalCursor : juce::MouseCursor::DraggingHandCursor);
        repaint();
    }
}

void EnvelopeScreen::mouseExit (const juce::MouseEvent&)
{
    hover = none;
    repaint();
}

void EnvelopeScreen::mouseDown (const juce::MouseEvent& e)
{
    dragging = hit (e.position);
    auto begin = [] (juce::RangedAudioParameter* p) { p->beginChangeGesture(); };
    switch (dragging)
    {
        case attack: begin (att); break;
        case hold: begin (hld); break;
        case decay: begin (dec); begin (sus); break;
        case release: begin (rel); break;
        case curveA: begin (cA); break;
        case curveD: begin (cD); break;
        case curveR: begin (cR); break;
        case none: default: break;
    }
}

void EnvelopeScreen::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging == none)
        return;
    const auto g = geometry (false);
    const auto p = e.position;
    auto set = [] (juce::RangedAudioParameter* prm, float v) { prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
    auto timeFrom = [&g] (float px) { const float u = juce::jmax (0.0f, px) / g.scale; return juce::jlimit (0.0f, maxSegMs, u * u); };
    switch (dragging)
    {
        case attack:  set (att, timeFrom (p.x - g.x0)); break;
        case hold:    set (hld, timeFrom (p.x - g.xA)); break;
        case decay:
            set (dec, timeFrom (p.x - g.xH));
            set (sus, juce::jlimit (0.0f, 100.0f, (g.bottom - p.y) / (g.bottom - g.top) * 100.0f));
            break;
        case release: set (rel, timeFrom (p.x - g.xS)); break;
        case curveA: set (cA, curveForMidpoint ((p.y - g.bottom) / (g.top - g.bottom))); break;
        case curveD: set (cD, curveForMidpoint ((p.y - g.top) / (g.sustainY - g.top))); break;
        case curveR: set (cR, curveForMidpoint ((p.y - g.sustainY) / (g.bottom - g.sustainY))); break;
        case none: default: break;
    }
    repaint();
}

void EnvelopeScreen::mouseUp (const juce::MouseEvent&)
{
    auto end = [] (juce::RangedAudioParameter* p) { p->endChangeGesture(); };
    switch (dragging)
    {
        case attack: end (att); break;
        case hold: end (hld); break;
        case decay: end (dec); end (sus); break;
        case release: end (rel); break;
        case curveA: end (cA); break;
        case curveD: end (cD); break;
        case curveR: end (cR); break;
        case none: default: break;
    }
    dragging = none;
    repaint();
}

void EnvelopeScreen::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto h = hit (e.position);
    if (h == curveA) setParam (cA, 0.0f);
    if (h == curveD) setParam (cD, 0.0f);
    if (h == curveR) setParam (cR, 0.0f);
}

} // namespace ccbgran
