#include "CCBVuMeter.h"
#include "CCBLookAndFeel.h"

namespace ccb
{

namespace
{
    constexpr float sweepDeg = 48.0f;           // demi-ouverture de l'echelle
    constexpr float maxDeflection = 1.07f;      // butee au-dela de +3 VU
    constexpr float omega = 19.0f, zeta = 0.8f; // ~300 ms, depassement ~1.5 %
    const int vuMarks[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
}

//==============================================================================
CCBVuMeter::CCBVuMeter (Feed f, juce::Colour a) : feed (std::move (f)), accent (a)
{
    setOpaque (false);
    pos = deflectionForVu (0.0f);
}

CCBVuMeter::~CCBVuMeter() { stopTimer(); }

void CCBVuMeter::visibilityChanged()
{
    if (isVisible()) { lastTime = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); }
    else stopTimer();
}

float CCBVuMeter::deflectionForVu (float vuDb)
{
    // Deviation proportionnelle a la tension : +3 VU = 1, 0 VU = 0.708, -20 VU = 0.07
    return juce::jlimit (0.0f, maxDeflection, std::pow (10.0f, vuDb / 20.0f) / 1.4125f);
}

float CCBVuMeter::targetDeflection() const
{
    const int src = feed.source ? feed.source() : 0;
    if (src == 0)
        return deflectionForVu (-(feed.grDb ? juce::jmax (0.0f, feed.grDb()) : 0.0f));
    const float dbfs = src == 1 ? (feed.inDb ? feed.inDb() : -100.0f) : (feed.outDb ? feed.outDb() : -100.0f);
    return dbfs < -90.0f ? 0.0f : deflectionForVu (dbfs - referenceDbfs);
}

void CCBVuMeter::advance (float seconds)
{
    const float target = targetDeflection();
    // Masse-ressort amorti, integre par pas d'1 ms (stable quelle que soit la cadence)
    const int steps = juce::jlimit (1, 200, (int) std::ceil (seconds * 1000.0f));
    const float dt = seconds / (float) steps;
    for (int i = 0; i < steps; ++i)
    {
        const float acc = omega * omega * (target - pos) - 2.0f * zeta * omega * vel;
        vel += acc * dt;
        pos += vel * dt;
        if (pos < 0.0f)          { pos = 0.0f; vel = juce::jmax (0.0f, vel); }
        if (pos > maxDeflection) { pos = maxDeflection; vel = juce::jmin (0.0f, vel); }
    }

    // Retroeclairage fatigue : respiration lente, et parfois un petit sursaut
    if (rng.nextFloat() < seconds * 0.8f)
        flickerTarget = 0.86f + 0.14f * rng.nextFloat();
    if (rng.nextFloat() < seconds * 0.15f)
        flicker = 0.78f;
    flicker += (flickerTarget - flicker) * juce::jmin (1.0f, seconds * 6.0f);
}

void CCBVuMeter::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit (0.0, 0.1, (now - lastTime) * 0.001);
    lastTime = now;
    advance (dt);
    repaint();
}

juce::Point<float> CCBVuMeter::pivot() const
{
    return { glass.getCentreX(), glass.getBottom() + glass.getHeight() * 0.12f };
}

float CCBVuMeter::angleFor (float d) const
{
    return juce::degreesToRadians (-sweepDeg + 2.0f * sweepDeg * d);
}

void CCBVuMeter::resized()
{
    glass = getLocalBounds().toFloat().reduced (16.0f, 16.0f);

    // Rayures et poussiere du verre, calculees une fois (graine fixe)
    const int w = juce::jmax (1, (int) glass.getWidth()), h = juce::jmax (1, (int) glass.getHeight());
    scratches = juce::Image (juce::Image::ARGB, w, h, true);
    juce::Graphics g (scratches);
    juce::Random r (0xC0B9);
    for (int i = 0; i < 70; ++i)
    {
        const float x = r.nextFloat() * (float) w, y = r.nextFloat() * (float) h;
        const float len = 6.0f + r.nextFloat() * (i < 6 ? 160.0f : 40.0f);
        const float ang = -0.6f + 0.35f * r.nextFloat() + (r.nextBool() ? 0.0f : 1.9f);
        g.setColour (juce::Colours::white.withAlpha (0.05f + 0.10f * r.nextFloat()));
        g.drawLine (x, y, x + len * std::cos (ang), y + len * std::sin (ang), 0.6f + 0.5f * r.nextFloat());
    }
    for (int i = 0; i < 160; ++i)
    {
        g.setColour ((r.nextBool() ? juce::Colours::black : juce::Colours::white).withAlpha (0.08f + 0.12f * r.nextFloat()));
        const float s = 0.6f + 1.4f * r.nextFloat();
        g.fillEllipse (r.nextFloat() * (float) w, r.nextFloat() * (float) h, s, s);
    }
    // Une felure dans le coin
    juce::Path crack;
    crack.startNewSubPath ((float) w, (float) h * 0.62f);
    crack.lineTo ((float) w * 0.93f, (float) h * 0.70f);
    crack.lineTo ((float) w * 0.90f, (float) h * 0.69f);
    crack.lineTo ((float) w * 0.84f, (float) h * 0.80f);
    crack.startNewSubPath ((float) w * 0.93f, (float) h * 0.70f);
    crack.lineTo ((float) w * 0.95f, (float) h * 0.84f);
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.strokePath (crack, juce::PathStrokeType (0.8f));
}

void CCBVuMeter::paint (juce::Graphics& g)
{
    using L = CCBLookAndFeel;
    const auto bounds = getLocalBounds().toFloat();
    const bool lit = feed.lit ? feed.lit() : true;
    const int src = feed.source ? feed.source() : 0;
    const float light = (lit ? 1.0f : 0.45f) * flicker;

    // --- Boitier ---------------------------------------------------------
    juce::ColourGradient body (juce::Colour (0xff1c1f28), bounds.getX(), bounds.getY(),
                               juce::Colour (0xff07080b), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (body);
    g.fillRoundedRectangle (bounds, 8.0f);
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.0f);
    for (auto p : { bounds.getTopLeft() + juce::Point<float> (8.0f, 8.0f), bounds.getTopRight() + juce::Point<float> (-8.0f, 8.0f),
                    bounds.getBottomLeft() + juce::Point<float> (8.0f, -8.0f), bounds.getBottomRight() + juce::Point<float> (-8.0f, -8.0f) })
    {
        g.setColour (juce::Colour (0xff2a2e3a));
        g.fillEllipse (p.x - 3.0f, p.y - 3.0f, 6.0f, 6.0f);
        g.setColour (juce::Colour (0xff0a0b0f));
        g.drawLine (p.x - 2.0f, p.y + 1.0f, p.x + 2.0f, p.y - 1.0f, 1.0f);
    }

    // Halo neon autour de la fenetre
    {
        juce::Path frame;
        frame.addRoundedRectangle (glass.expanded (2.0f), 5.0f);
        L::strokeGlow (g, frame, accent.withAlpha (0.55f * light), 1.2f, 1.2f * light);
    }

    g.saveState();
    juce::Path clip;
    clip.addRoundedRectangle (glass, 4.0f);
    g.reduceClipRegion (clip);

    // --- Fond retroeclaire (chaud, inegal) --------------------------------
    const auto paper = juce::Colour (0xfff3dcb0).interpolatedWith (accent, 0.18f);
    juce::ColourGradient back (paper.withMultipliedBrightness (light), glass.getCentreX(), glass.getY() + glass.getHeight() * 0.55f,
                               accent.darker (1.6f).withMultipliedBrightness (0.4f + 0.6f * light), glass.getX(), glass.getY(), true);
    g.setGradientFill (back);
    g.fillRect (glass);
    // Ampoule un peu decentree, comme une lampe qui a vieilli
    juce::ColourGradient bulb (accent.withAlpha (0.30f * light), glass.getX() + glass.getWidth() * 0.38f, glass.getBottom(),
                               accent.withAlpha (0.0f), glass.getX() + glass.getWidth() * 0.38f, glass.getY(), true);
    g.setGradientFill (bulb);
    g.fillRect (glass);

    // --- Echelle -----------------------------------------------------------
    const auto pv = pivot();
    const float R = glass.getHeight() * 0.86f;
    const auto ink = juce::Colour (0xff1d140c).withAlpha (0.82f);
    const auto red = juce::Colour (0xffc0281a);

    juce::Path arc;
    arc.addCentredArc (pv.x, pv.y, R, R, 0.0f, angleFor (0.0f), angleFor (1.0f), true);
    g.setColour (ink);
    g.strokePath (arc, juce::PathStrokeType (1.4f));
    if (src != 0)
    {
        juce::Path redArc;
        redArc.addCentredArc (pv.x, pv.y, R + 3.0f, R + 3.0f, 0.0f, angleFor (deflectionForVu (0.0f)), angleFor (1.0f), true);
        g.setColour (red.withAlpha (0.85f));
        g.strokePath (redArc, juce::PathStrokeType (5.0f));
    }

    g.setFont (L::monoFont (13.0f));
    for (int vu : vuMarks)
    {
        if (src == 0 && vu > 0) continue;
        const float a = angleFor (deflectionForVu ((float) vu));
        const bool major = vu == 0 || vu == -20 || vu == -10 || vu == -5 || vu == 3;
        const auto p1 = pv.getPointOnCircumference (R, a);
        const auto p2 = pv.getPointOnCircumference (R + (major ? 11.0f : 7.0f), a);
        g.setColour (src != 0 && vu > 0 ? red : ink);
        g.drawLine ({ p1, p2 }, major ? 1.6f : 1.1f);

        juce::String t = src == 0 ? juce::String (-vu) : (vu > 0 ? "+" + juce::String (vu) : juce::String (vu));
        const auto tp = pv.getPointOnCircumference (R + 22.0f, a);
        g.drawText (t, juce::Rectangle<float> (tp.x - 16.0f, tp.y - 8.0f, 32.0f, 16.0f), juce::Justification::centred);
    }

    // Graduation fine (petits traits tous les 0.5 dB entre -3 et +3)
    g.setColour (ink.withAlpha (0.5f));
    for (float vu = -6.0f; vu <= 3.0f; vu += 0.5f)
    {
        if (src == 0 && vu > 0.0f) break;
        const float a = angleFor (deflectionForVu (vu));
        g.drawLine ({ pv.getPointOnCircumference (R - 4.0f, a), pv.getPointOnCircumference (R, a) }, 0.8f);
    }

    g.setColour (ink);
    g.setFont (L::titleFont (26.0f));
    g.drawText ("VU", juce::Rectangle<float> (glass.getCentreX() - 40.0f, glass.getY() + glass.getHeight() * 0.50f, 80.0f, 30.0f),
                juce::Justification::centred);
    g.setFont (L::monoFont (12.0f));
    const char* srcText = src == 0 ? "GAIN REDUCTION  dB" : (src == 1 ? "INPUT  0 VU = -18 dBFS" : "OUTPUT  0 VU = -18 dBFS");
    g.setColour (ink.withAlpha (0.7f));
    g.drawText (srcText, juce::Rectangle<float> (glass.getX(), glass.getY() + glass.getHeight() * 0.66f, glass.getWidth(), 16.0f),
                juce::Justification::centred);
    g.drawText ("CCB // OPTICAL-VCA-FET UNIT", juce::Rectangle<float> (glass.getX() + 10.0f, glass.getY() + 6.0f, 240.0f, 14.0f),
                juce::Justification::centredLeft);

    // --- Aiguille ----------------------------------------------------------
    const float a = angleFor (pos);
    const auto tip = pv.getPointOnCircumference (R + 14.0f, a);
    const auto base = pv.getPointOnCircumference (glass.getHeight() * 0.18f, a);
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.drawLine ({ base.translated (3.0f, 4.0f), tip.translated (3.0f, 4.0f) }, 2.2f);
    g.setColour (juce::Colour (0xff120c08));
    g.drawLine ({ base, tip }, 1.8f);
    g.setColour (red);
    g.drawLine ({ pv.getPointOnCircumference (R - 2.0f, a), tip }, 1.8f);

    // Cache du pivot
    juce::Path cover;
    cover.addCentredArc (pv.x, pv.y, glass.getHeight() * 0.30f, glass.getHeight() * 0.30f, 0.0f,
                         juce::degreesToRadians (-80.0f), juce::degreesToRadians (80.0f), true);
    cover.lineTo (pv);
    cover.closeSubPath();
    juce::ColourGradient cg (juce::Colour (0xff2a2520), pv.x, pv.y - glass.getHeight() * 0.3f,
                             juce::Colour (0xff0b0907), pv.x, glass.getBottom(), false);
    g.setGradientFill (cg);
    g.fillPath (cover);

    // --- Verre : rayures, reflet, crasse sur les bords ----------------------
    g.drawImageAt (scratches, (int) glass.getX(), (int) glass.getY());
    juce::ColourGradient refl (juce::Colours::white.withAlpha (0.0f), glass.getX(), glass.getY(),
                               juce::Colours::white.withAlpha (0.0f), glass.getRight(), glass.getBottom(), false);
    refl.addColour (0.28, juce::Colours::white.withAlpha (0.0f));
    refl.addColour (0.33, juce::Colours::white.withAlpha (0.10f));
    refl.addColour (0.42, juce::Colours::white.withAlpha (0.0f));
    g.setGradientFill (refl);
    g.fillRect (glass);
    juce::ColourGradient grime (juce::Colours::transparentBlack, glass.getCentreX(), glass.getCentreY(),
                                juce::Colour (0xff1a0f05).withAlpha (0.55f), glass.getX(), glass.getY(), true);
    g.setGradientFill (grime);
    g.fillRect (glass);
    // Lignes de balayage tres legeres (la DA "ecran")
    g.setColour (juce::Colours::black.withAlpha (0.06f));
    for (float y = glass.getY(); y < glass.getBottom(); y += 3.0f)
        g.fillRect (glass.getX(), y, glass.getWidth(), 1.0f);

    g.restoreState();
}

//==============================================================================
CCBGrHistory::CCBGrHistory (Feed f, juce::Colour a) : feed (std::move (f)), accent (a)
{
    for (auto& l : level) l = -100.0f;
}

CCBGrHistory::~CCBGrHistory() { stopTimer(); }

void CCBGrHistory::visibilityChanged()
{
    if (isVisible()) startTimerHz (60);
    else stopTimer();
}

void CCBGrHistory::push()
{
    gr[write] = feed.grDb ? juce::jmax (0.0f, feed.grDb()) : 0.0f;
    level[write] = feed.inDb ? feed.inDb() : -100.0f;
    write = (write + 1) % numPoints;
}

void CCBGrHistory::timerCallback()
{
    push();
    repaint();
}

void CCBGrHistory::paint (juce::Graphics& g)
{
    using L = CCBLookAndFeel;
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff050608));
    g.fillRoundedRectangle (bounds, 6.0f);
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

    auto screen = bounds.reduced (10.0f, 10.0f);
    auto titleStrip = screen.removeFromTop (16.0f);
    screen.removeFromTop (4.0f);
    screen.removeFromRight (26.0f);
    auto yFor = [&] (float db) { return screen.getY() + screen.getHeight() * juce::jlimit (0.0f, 1.0f, db / rangeDb); };

    // Grille
    g.setFont (L::monoFont (11.0f));
    for (int db : { 0, 3, 6, 10, 20 })
    {
        const float y = yFor ((float) db);
        g.setColour (colours::line.withAlpha (db == 0 ? 0.9f : 0.5f));
        g.drawHorizontalLine ((int) y, screen.getX(), screen.getRight());
        g.setColour (colours::dim);
        g.drawText (db == 0 ? "0" : "-" + juce::String (db), juce::Rectangle<float> (screen.getRight() + 2.0f, y - 7.0f, 24.0f, 14.0f),
                    juce::Justification::centredLeft);
    }
    for (int i = 1; i < 4; ++i)
    {
        const float x = screen.getX() + screen.getWidth() * (float) i / 4.0f;
        g.setColour (colours::line.withAlpha (0.25f));
        g.drawVerticalLine ((int) x, screen.getY(), screen.getBottom());
    }

    const float dx = screen.getWidth() / (float) (numPoints - 1);

    // Niveau d'entree en fond (fantome)
    juce::Path lvl;
    for (int k = 0; k < numPoints; ++k)
    {
        const float v = level[(write + k) % numPoints];
        const float y = screen.getBottom() - screen.getHeight() * juce::jlimit (0.0f, 1.0f, (v + 60.0f) / 60.0f);
        const float x = screen.getX() + dx * (float) k;
        if (k == 0) lvl.startNewSubPath (x, y); else lvl.lineTo (x, y);
    }
    g.setColour (colours::cyan.withAlpha (0.18f));
    g.strokePath (lvl, juce::PathStrokeType (1.0f));

    // Reduction de gain : rideau qui descend depuis 0 dB
    juce::Path line, area;
    area.startNewSubPath (screen.getX(), screen.getY());
    for (int k = 0; k < numPoints; ++k)
    {
        const float x = screen.getX() + dx * (float) k;
        const float y = yFor (gr[(write + k) % numPoints]);
        if (k == 0) line.startNewSubPath (x, y); else line.lineTo (x, y);
        area.lineTo (x, y);
    }
    area.lineTo (screen.getRight(), screen.getY());
    area.closeSubPath();
    juce::ColourGradient fill (accent.withAlpha (0.28f), screen.getX(), screen.getY(),
                               accent.withAlpha (0.02f), screen.getX(), screen.getBottom(), false);
    g.setGradientFill (fill);
    g.fillPath (area);
    L::strokeGlow (g, line, accent, 1.6f, 1.2f);

    // Phosphore : balayage
    g.setColour (juce::Colours::black.withAlpha (0.20f));
    for (float y = screen.getY(); y < screen.getBottom(); y += 3.0f)
        g.fillRect (screen.getX(), y, screen.getWidth(), 1.0f);

    g.setColour (colours::dim);
    g.setFont (L::titleFont (11.5f));
    g.drawText ("GR HISTORY", titleStrip, juce::Justification::centredLeft);
    g.setFont (L::monoFont (11.0f));
    g.drawText ("~4 s", titleStrip.withTrimmedRight (30.0f), juce::Justification::centredRight);
}

} // namespace ccb
