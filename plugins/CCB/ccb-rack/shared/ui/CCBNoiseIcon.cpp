#include "CCBNoiseIcon.h"
#include "CCBLookAndFeel.h"

namespace ccb
{

namespace
{
    // Doit suivre l'ordre de noise::NoiseType (pas de dependance au DSP ici).
    enum Type { vinyl = 0, tapeHiss, cassette, hum, radio, digital, white, pink, brown };
}

CCBNoiseIcon::CCBNoiseIcon (Source s, juce::Colour a) : source (std::move (s)), accent (a)
{
    setInterceptsMouseClicks (false, false);
    lastTime = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (30);
}

CCBNoiseIcon::~CCBNoiseIcon() { stopTimer(); }

void CCBNoiseIcon::visibilityChanged()
{
    if (isVisible()) { lastTime = juce::Time::getMillisecondCounterHiRes(); startTimerHz (30); }
    else             stopTimer();
}

void CCBNoiseIcon::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit (0.0, 0.1, (now - lastTime) * 0.001);
    lastTime = now;

    const bool on = source.running ? source.running() : true;
    const float a = source.activity ? source.activity() : 0.0f;
    // Demarrage / arret progressifs, comme une vraie mecanique
    motion += ((on ? 1.0f : 0.0f) - motion) * juce::jmin (1.0f, dt * 2.5f);
    act += (a - act) * juce::jmin (1.0f, dt * 8.0f);
    phase += dt * motion;
    ++frame;
    repaint();
}

void CCBNoiseIcon::paint (juce::Graphics& g)
{
    using namespace colours;
    auto area = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (juce::Colour (0xff07090d));
    g.fillRoundedRectangle (area, metrics::corner);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (area, metrics::corner, 1.0f);

    const auto c = accent.withMultipliedAlpha (0.35f + 0.65f * motion);
    const auto inner = area.reduced (8.0f);
    switch (source.type ? source.type() : 0)
    {
        case vinyl:    drawVinyl (g, inner, c); break;
        case tapeHiss: drawReels (g, inner, c, false); break;
        case cassette: drawReels (g, inner, c, true); break;
        case hum:      drawHum (g, inner, c); break;
        case radio:    drawRadio (g, inner, c); break;
        case digital:  drawDigital (g, inner, c); break;
        case pink:     drawTrace (g, inner, c, 0.55f); break;
        case brown:    drawTrace (g, inner, c, 0.88f); break;
        case white:
        default:       drawTrace (g, inner, c, 0.0f); break;
    }
}

void CCBNoiseIcon::drawVinyl (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    const float rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
    const auto ctr = r.getCentre().translated (-rad * 0.08f, 0.0f);
    const float angle = phase * juce::MathConstants<float>::twoPi * 0.555f; // 33 1/3 tours

    g.setColour (juce::Colour (0xff0d0f14));
    g.fillEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (ctr));
    // Sillons
    for (int k = 0; k < 5; ++k)
    {
        const float rr = rad * (0.95f - 0.11f * (float) k);
        g.setColour (c.withAlpha (0.18f + 0.04f * (float) k));
        g.drawEllipse (juce::Rectangle<float> (rr * 2.0f, rr * 2.0f).withCentre (ctr), 0.8f);
    }
    // Reflet qui tourne
    juce::Path shine;
    shine.addCentredArc (ctr.x, ctr.y, rad * 0.72f, rad * 0.72f, angle, -0.5f, 0.5f, true);
    CCBLookAndFeel::strokeGlow (g, shine, c, 1.4f, 0.8f);
    juce::Path shine2;
    shine2.addCentredArc (ctr.x, ctr.y, rad * 0.86f, rad * 0.86f, angle + juce::MathConstants<float>::pi, -0.35f, 0.35f, true);
    CCBLookAndFeel::strokeGlow (g, shine2, c.withMultipliedAlpha (0.6f), 1.0f, 0.4f);
    // Etiquette
    g.setColour (c.withMultipliedAlpha (0.5f));
    g.fillEllipse (juce::Rectangle<float> (rad * 0.5f, rad * 0.5f).withCentre (ctr));
    g.setColour (juce::Colours::black);
    g.fillEllipse (juce::Rectangle<float> (3.0f, 3.0f).withCentre (ctr));
    // Bras de lecture
    juce::Path arm;
    arm.startNewSubPath (r.getRight() - 2.0f, r.getY() + 3.0f);
    arm.lineTo (r.getRight() - 4.0f, r.getY() + rad * 1.1f);
    arm.lineTo (ctr.x + rad * 0.55f, ctr.y + rad * 0.45f);
    CCBLookAndFeel::strokeGlow (g, arm, colours::text.withAlpha (0.8f), 1.5f, 0.0f);
    // Crackle : petites etincelles aleatoires quand le slot joue
    if (act > 0.05f && rng.nextFloat() < act)
    {
        const float a2 = rng.nextFloat() * juce::MathConstants<float>::twoPi;
        const auto p = ctr.getPointOnCircumference (rad * (0.35f + 0.6f * rng.nextFloat()), a2);
        g.setColour (c);
        g.fillEllipse (p.x - 1.2f, p.y - 1.2f, 2.4f, 2.4f);
    }
}

void CCBNoiseIcon::drawReels (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool cassette)
{
    const float angle = phase * juce::MathConstants<float>::twoPi * (cassette ? 0.7f : 0.45f);
    auto reel = [&] (juce::Point<float> ctr, float rad, float a)
    {
        g.setColour (c.withAlpha (0.25f));
        g.fillEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (ctr));
        juce::Path ring;
        ring.addEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (ctr));
        CCBLookAndFeel::strokeGlow (g, ring, c, 1.2f, 0.5f);
        for (int k = 0; k < 3; ++k)
        {
            juce::Path spoke;
            const float sa = a + (float) k * juce::MathConstants<float>::twoPi / 3.0f;
            spoke.startNewSubPath (ctr.getPointOnCircumference (rad * 0.25f, sa));
            spoke.lineTo (ctr.getPointOnCircumference (rad * 0.85f, sa));
            g.setColour (c);
            g.strokePath (spoke, juce::PathStrokeType (1.4f));
        }
    };

    if (cassette)
    {
        auto body = r.withSizeKeepingCentre (r.getWidth(), r.getHeight() * 0.72f);
        g.setColour (c.withAlpha (0.12f));
        g.fillRoundedRectangle (body, 3.0f);
        juce::Path outline;
        outline.addRoundedRectangle (body, 3.0f);
        CCBLookAndFeel::strokeGlow (g, outline, c, 1.2f, 0.4f);
        auto window = body.reduced (body.getWidth() * 0.18f, body.getHeight() * 0.28f);
        g.setColour (juce::Colour (0xff07090d));
        g.fillRoundedRectangle (window, 2.0f);
        const float rad = window.getHeight() * 0.42f;
        reel ({ window.getX() + window.getWidth() * 0.25f, window.getCentreY() }, rad, angle);
        reel ({ window.getX() + window.getWidth() * 0.75f, window.getCentreY() }, rad, angle * 1.07f);
        g.setColour (c.withAlpha (0.4f));
        g.fillRect (body.getX() + body.getWidth() * 0.3f, body.getBottom() - 6.0f, body.getWidth() * 0.4f, 3.0f);
    }
    else
    {
        const float rad = juce::jmin (r.getWidth() * 0.24f, r.getHeight() * 0.36f);
        const juce::Point<float> a (r.getX() + r.getWidth() * 0.27f, r.getY() + r.getHeight() * 0.4f);
        const juce::Point<float> b (r.getX() + r.getWidth() * 0.73f, r.getY() + r.getHeight() * 0.4f);
        juce::Path tape;
        tape.startNewSubPath (a.x - rad, a.y);
        tape.lineTo (a.x - rad * 0.6f, r.getBottom() - 2.0f);
        tape.lineTo (b.x + rad * 0.6f, r.getBottom() - 2.0f);
        tape.lineTo (b.x + rad, b.y);
        g.setColour (c.withAlpha (0.6f));
        g.strokePath (tape, juce::PathStrokeType (1.0f));
        reel (a, rad, angle);
        reel (b, rad, angle * 0.93f);
    }
}

void CCBNoiseIcon::drawHum (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    // Onde secteur avec harmoniques (plus sale si le slot joue fort)
    juce::Path p;
    const int pts = 64;
    const float dirt = 0.15f + 0.5f * act;
    for (int i = 0; i <= pts; ++i)
    {
        const float t = (float) i / (float) pts;
        const float th = juce::MathConstants<float>::twoPi * (2.0f * t + phase * 1.5f);
        const float v = std::sin (th) + dirt * 0.35f * std::sin (2.0f * th) + dirt * 0.2f * std::sin (3.0f * th)
                      + dirt * 0.12f * (rng.nextFloat() - 0.5f);
        const float x = r.getX() + t * r.getWidth();
        const float y = r.getCentreY() - v * r.getHeight() * 0.3f;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (c.withAlpha (0.2f));
    g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight());
    CCBLookAndFeel::strokeGlow (g, p, c, 1.5f, 0.9f);
}

void CCBNoiseIcon::drawRadio (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    // Cadran de reglage : graduations, aiguille qui derive lentement
    auto dial = r.withSizeKeepingCentre (r.getWidth(), r.getHeight() * 0.62f);
    g.setColour (c.withAlpha (0.1f));
    g.fillRoundedRectangle (dial, 3.0f);
    juce::Path dialFrame;
    dialFrame.addRoundedRectangle (dial, 3.0f);
    CCBLookAndFeel::strokeGlow (g, dialFrame, c, 1.0f, 0.3f);
    for (int k = 0; k <= 16; ++k)
    {
        const float x = dial.getX() + 4.0f + (dial.getWidth() - 8.0f) * (float) k / 16.0f;
        const float h = (k % 4 == 0) ? 7.0f : 4.0f;
        g.setColour (c.withAlpha (0.55f));
        g.fillRect (x, dial.getY() + 3.0f, 1.0f, h);
    }
    const float drift = 0.5f + 0.32f * std::sin (phase * 0.7f) + 0.1f * std::sin (phase * 2.3f)
                      + 0.02f * act * (rng.nextFloat() - 0.5f);
    const float nx = dial.getX() + 4.0f + (dial.getWidth() - 8.0f) * drift;
    juce::Path needle;
    needle.startNewSubPath (nx, dial.getY() + 1.0f);
    needle.lineTo (nx, dial.getBottom() - 1.0f);
    CCBLookAndFeel::strokeGlow (g, needle, colours::magenta.withAlpha (c.getFloatAlpha()), 1.5f, 1.0f);
    // Petite antenne
    juce::Path ant;
    ant.startNewSubPath (dial.getRight() - 10.0f, dial.getY());
    ant.lineTo (dial.getRight() - 2.0f, r.getY());
    g.setColour (c);
    g.strokePath (ant, juce::PathStrokeType (1.2f));
}

void CCBNoiseIcon::drawDigital (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    // Grille de bits qui clignotent (plus agitee quand le slot joue fort)
    constexpr int cols = 8, rows = 6;
    const float cw = r.getWidth() / cols, ch = r.getHeight() / rows;
    juce::Random fr ((juce::int64) (frame / 3) * 7919 + 13);
    for (int y = 0; y < rows; ++y)
        for (int x = 0; x < cols; ++x)
        {
            const bool lit = fr.nextFloat() < 0.25f + 0.4f * act * motion;
            g.setColour (lit ? c : c.withAlpha (0.1f));
            g.fillRect (r.getX() + (float) x * cw + 1.0f, r.getY() + (float) y * ch + 1.0f, cw - 2.0f, ch - 2.0f);
        }
}

void CCBNoiseIcon::drawTrace (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float smoothness)
{
    juce::Path p;
    const int pts = 48;
    juce::Random fr (motion > 0.05f ? (juce::int64) frame * 31 + 7 : 7);
    float v = 0.0f;
    for (int i = 0; i <= pts; ++i)
    {
        const float x = r.getX() + r.getWidth() * (float) i / (float) pts;
        v = v * smoothness + (fr.nextFloat() * 2.0f - 1.0f) * (1.0f - smoothness * 0.75f);
        const float y = r.getCentreY() - juce::jlimit (-1.0f, 1.0f, v) * r.getHeight() * 0.42f * (0.35f + 0.65f * motion);
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    CCBLookAndFeel::strokeGlow (g, p, c, 1.2f, 0.7f);
}

} // namespace ccb
