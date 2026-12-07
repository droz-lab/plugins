#include "CCBTapeReels.h"
#include "CCBLookAndFeel.h"

namespace ccb
{

CCBTapeReels::CCBTapeReels (Source s) : source (std::move (s))
{
    setInterceptsMouseClicks (false, false);
    setOpaque (false);
}

CCBTapeReels::~CCBTapeReels() { stopTimer(); }

void CCBTapeReels::visibilityChanged()
{
    if (isVisible()) { lastTime = juce::Time::getMillisecondCounterHiRes(); startTimerHz (30); }
    else             stopTimer();
}

void CCBTapeReels::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit (0.0, 0.1, (now - lastTime) * 0.001);
    lastTime = now;

    const bool run = source.running ? source.running() : true;
    motion += ((run ? 1.0f : 0.0f) - motion) * juce::jmin (1.0f, dt * 2.5f);   // demarrage / arret doux

    const float ips = source.ips ? source.ips() : 15.0f;
    const float wobble = 1.0f + 0.35f * (source.wowDepth ? source.wowDepth() : 0.0f)
                                     * (source.wowSignal ? source.wowSignal() : 0.0f);
    const float omegaR = juce::MathConstants<float>::twoPi * 0.04f * ips * wobble * motion;
    const float omegaL = omegaR * (0.55f / 0.86f);   // la bobine pleine tourne moins vite

    angleL = std::fmod (angleL + omegaL * dt, juce::MathConstants<float>::twoPi);
    angleR = std::fmod (angleR + omegaR * dt, juce::MathConstants<float>::twoPi);
    counter = std::fmod (counter + dt * ips * 0.1f * motion, 10000.0f);
    repaint();
}

void CCBTapeReels::drawReel (juce::Graphics& g, juce::Point<float> c, float flangeR, float packR, float angle, bool lit)
{
    using namespace colours;

    // Galette de bande : anneaux concentriques tres sombres
    g.setColour (juce::Colour (0xff15161c));
    g.fillEllipse (juce::Rectangle<float> (packR * 2.0f, packR * 2.0f).withCentre (c));
    g.setColour (juce::Colour (0xff1f212a));
    for (float r = flangeR * 0.26f; r < packR; r += 3.0f)
        g.drawEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c), 0.6f);

    // Flasque transparente : contour + trois fenetres qui tournent
    g.setColour (line);
    g.drawEllipse (juce::Rectangle<float> (flangeR * 2.0f, flangeR * 2.0f).withCentre (c), 1.5f);
    for (int i = 0; i < 3; ++i)
    {
        const float a = angle + (float) i * juce::MathConstants<float>::twoPi / 3.0f;
        juce::Path win;
        win.addCentredArc (c.x, c.y, flangeR * 0.62f, flangeR * 0.62f, 0.0f, a - 0.55f, a + 0.55f, true);
        win.addCentredArc (c.x, c.y, flangeR * 0.92f, flangeR * 0.92f, 0.0f, a + 0.42f, a - 0.42f, false);
        win.closeSubPath();
        g.setColour (cyan.withAlpha (lit ? 0.06f : 0.03f));
        g.fillPath (win);
        CCBLookAndFeel::strokeGlow (g, win, cyan.withAlpha (lit ? 0.55f : 0.25f), 1.2f, lit ? 0.6f : 0.0f);
    }

    // Moyeu et ses trois ergots
    const float hubR = flangeR * 0.2f;
    g.setColour (juce::Colour (0xff0b0c10));
    g.fillEllipse (juce::Rectangle<float> (hubR * 2.0f, hubR * 2.0f).withCentre (c));
    g.setColour (text.withAlpha (0.75f));
    g.drawEllipse (juce::Rectangle<float> (hubR * 2.0f, hubR * 2.0f).withCentre (c), 1.5f);
    for (int i = 0; i < 3; ++i)
    {
        const float a = angle + (float) i * juce::MathConstants<float>::twoPi / 3.0f;
        g.drawLine ({ c.getPointOnCircumference (hubR * 0.35f, a), c.getPointOnCircumference (hubR * 0.95f, a) }, 2.0f);
    }
}

void CCBTapeReels::paint (juce::Graphics& g)
{
    using namespace colours;
    auto area = getLocalBounds().toFloat();
    const bool lit = motion > 0.5f;

    // Fenetre de la platine
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (area, metrics::corner);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (area.reduced (0.5f), metrics::corner, 1.0f);

    const float h = area.getHeight();
    const float flangeR = h * 0.40f;
    const auto cl = juce::Point<float> (area.getX() + area.getWidth() * 0.22f, area.getY() + h * 0.47f);
    const auto cr = juce::Point<float> (area.getX() + area.getWidth() * 0.78f, area.getY() + h * 0.47f);
    const float packL = flangeR * 0.86f, packR = flangeR * 0.55f;

    // Chemin de bande : sous les bobines, par la tete de lecture
    const auto head = juce::Point<float> (area.getCentreX(), area.getY() + h * 0.86f);
    juce::Path tape;
    tape.startNewSubPath (cl.x, cl.y + packL);
    tape.lineTo (head.x - 60.0f, head.y);
    tape.lineTo (head.x + 60.0f, head.y);
    tape.lineTo (cr.x, cr.y + packR);
    g.setColour (juce::Colour (0xff2a2420));
    g.strokePath (tape, juce::PathStrokeType (3.0f));
    g.setColour (dim.withAlpha (0.35f));
    g.strokePath (tape, juce::PathStrokeType (1.0f));

    // Galets
    for (float dx : { -60.0f, 60.0f })
    {
        g.setColour (line);
        g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ head.x + dx, head.y }));
    }

    // Tete de lecture : s'allume quand la bande defile
    const auto headRect = juce::Rectangle<float> (34.0f, 14.0f).withCentre ({ head.x, head.y + 7.0f });
    g.setColour (juce::Colour (0xff1a1c24));
    g.fillRoundedRectangle (headRect, 2.0f);
    juce::Path hp;
    hp.addRoundedRectangle (headRect, 2.0f);
    CCBLookAndFeel::strokeGlow (g, hp, lit ? magenta : line, 1.2f, lit ? motion : 0.0f);

    drawReel (g, cl, flangeR, packL, angleL, lit);
    drawReel (g, cr, flangeR, packR, angleR, lit);

    // Afficheur central : vitesse et compteur
    const float ips = source.ips ? source.ips() : 15.0f;
    auto mid = juce::Rectangle<float> (220.0f, h * 0.6f).withCentre ({ area.getCentreX(), area.getY() + h * 0.40f });
    g.setColour (dim);
    g.setFont (CCBLookAndFeel::titleFont (12.0f));
    g.drawText ("TAPE SPEED", mid.removeFromTop (18.0f), juce::Justification::centred);
    g.setColour (lit ? cyan : dim);
    g.setFont (CCBLookAndFeel::monoFont (34.0f));
    g.drawText (juce::String (ips, ips < 10.0f ? 1 : 0) + " ips", mid.removeFromTop (40.0f), juce::Justification::centred);
    g.setColour (text.withAlpha (0.55f));
    g.setFont (CCBLookAndFeel::monoFont (15.0f));
    g.drawText (juce::String (counter, 1).paddedLeft ('0', 6), mid.removeFromTop (22.0f), juce::Justification::centred);

    // Voyant de lecture
    const auto dot = juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ area.getX() + 18.0f, area.getY() + 18.0f });
    g.setColour (lit ? magenta : line);
    g.fillEllipse (dot);
    g.setColour (dim);
    g.setFont (CCBLookAndFeel::titleFont (11.0f));
    g.drawText (lit ? "PLAY" : "BYPASS", juce::Rectangle<float> (80.0f, 16.0f).withPosition (area.getX() + 28.0f, area.getY() + 10.0f),
                juce::Justification::centredLeft);
}

} // namespace ccb
