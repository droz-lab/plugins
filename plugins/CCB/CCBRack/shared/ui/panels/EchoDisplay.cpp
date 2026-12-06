#include "EchoDisplay.h"
#include "ui/CCBLookAndFeel.h"

namespace
{
    using Dly = ccb::DelayProcessor;
    using IDs = Dly::IDs;
    namespace col = ccb::colours;
    using L = ccb::CCBLookAndFeel;

    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    // Fenetres de temps possibles (ms) : l'echelle change par paliers, jamais pendant un geste.
    constexpr float spans[] = { 125.0f, 250.0f, 500.0f, 1000.0f, 2000.0f, 4000.0f, 8000.0f };
    constexpr float levelTop = 1.1f;        // haut de l'ecran = 110 %
    constexpr float handleRadius = 9.0f;

    juce::String msText (float ms)
    {
        if (ms >= 1000.0f) return juce::String (ms / 1000.0f, 2) + " s";
        if (ms < 10.0f)    return juce::String (ms, 1) + " ms";
        return juce::String (juce::roundToInt (ms)) + " ms";
    }

    /** Pseudo-bruit deterministe (tremblement des barres). */
    float wobble (float t, float seed)
    {
        return 0.6f * std::sin (t * 5.3f + seed * 1.7f) + 0.4f * std::sin (t * 13.1f + seed * 4.1f);
    }
}

//==============================================================================
EchoDisplay::EchoDisplay (juce::AudioProcessorValueTreeState& s, const ccb::DelayProcessor& d,
                          std::function<bool()> hostTempo, juce::Colour a)
    : state (s), delay (d), hasHostTempo (std::move (hostTempo)), accent (a)
{
    auto& st = state;
    pTime     = st.getParameter (IDs::time);
    pSync     = st.getParameter (IDs::sync);
    pDiv      = st.getParameter (IDs::division);
    pFeedback = st.getParameter (IDs::feedback);
    pOffset   = st.getParameter (IDs::offset);
    echoes.reserve (128);
    setOpaque (false);

    advance (0.0f);
    span = spanGoal = targetSpan();
    startTimerHz (30);
}

EchoDisplay::~EchoDisplay() { stopTimer(); }

void EchoDisplay::visibilityChanged()
{
    if (isVisible()) startTimerHz (30);
    else             stopTimer();
}

//==============================================================================
float EchoDisplay::maxTimeMs() const
{
    const float t1 = (float) Dly::baseTimeMs (settings, bpm);
    return juce::jmax (t1, t1 * (1.0f + settings.offset));
}

float EchoDisplay::targetSpan() const
{
    // Assez large pour voir au moins 4 repetitions (et toujours la premiere).
    const float t = maxTimeMs();
    const float want = juce::jmax (juce::jmin (t * 4.5f, spans[6]), t * 1.12f);
    for (float s : spans)
        if (s >= want) return s;
    return spans[6];
}

void EchoDisplay::advance (float seconds)
{
    clock += seconds;
    settings = Dly::settingsFrom (state);
    bpm = delay.getTempo();
    inLevel  = juce::jmax (delay.getInputLevel(), inLevel * 0.85f);
    echoLevel = juce::jmax (delay.getEchoLevel(), echoLevel * 0.85f);

    if (dragging == Target::none)
        spanGoal = targetSpan();
    span += (spanGoal - span) * (seconds > 0.0f ? 0.22f : 1.0f);

    Dly::computeEchoes (settings, bpm, span * 1.02f, echoes);
    repaint();
}

//==============================================================================
juce::Rectangle<float> EchoDisplay::plotArea() const
{
    return getLocalBounds().toFloat().reduced (14.0f).withTrimmedTop (34.0f).withTrimmedBottom (18.0f);
}

juce::Rectangle<float> EchoDisplay::timeLabelArea() const
{
    return { 14.0f, 10.0f, 190.0f, 26.0f };
}

float EchoDisplay::timeToX (float ms) const
{
    const auto p = plotArea();
    const float x0 = p.getX() + 30.0f;                 // le signal sec
    return x0 + ms / juce::jmax (1.0f, span) * (p.getRight() - 12.0f - x0);
}

float EchoDisplay::fbToY (float fb) const
{
    const auto p = plotArea();
    return p.getBottom() - fb / levelTop * p.getHeight();
}

juce::Point<float> EchoDisplay::mainHandle() const
{
    return { timeToX ((float) Dly::baseTimeMs (settings, bpm)), fbToY (settings.feedback) };
}

bool EchoDisplay::hasOffsetHandle() const
{
    return std::abs (settings.offset) > 0.004f && settings.mode != Dly::Mode::pingPong;
}

juce::Point<float> EchoDisplay::offsetHandle() const
{
    const float t1 = (float) Dly::baseTimeMs (settings, bpm);
    const auto p = plotArea();
    return { timeToX (t1 * (1.0f + settings.offset)), p.getBottom() - 0.12f * p.getHeight() };
}

EchoDisplay::Target EchoDisplay::hitTest (juce::Point<float> pos) const
{
    if (timeLabelArea().contains (pos)) return Target::timeLabel;
    if (pos.getDistanceFrom (mainHandle()) < handleRadius + 7.0f) return Target::main;
    if (hasOffsetHandle() && pos.getDistanceFrom (offsetHandle()) < handleRadius + 5.0f) return Target::offset;
    return Target::none;
}

juce::String EchoDisplay::timeText() const
{
    if (settings.sync)
        return Dly::divisions()[(size_t) settings.division].name;
    return msText (settings.timeMs);
}

//==============================================================================
void EchoDisplay::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto plot = plotArea();
    const float x0 = plot.getX() + 30.0f;
    const bool pingPong = settings.mode == Dly::Mode::pingPong;
    const bool midSide = settings.mode == Dly::Mode::midSide;
    const bool bypassed = settings.bypass;

    // --- Ecran : fond, cadre, lignes de balayage --------------------------
    g.setColour (col::background.withAlpha (0.86f));
    g.fillRoundedRectangle (bounds, 6.0f);
    {
        juce::ColourGradient glow (accent.withAlpha (0.07f), bounds.getCentreX(), bounds.getBottom(),
                                   juce::Colours::transparentBlack, bounds.getCentreX(), bounds.getY(), false);
        g.setGradientFill (glow);
        g.fillRoundedRectangle (bounds, 6.0f);
    }
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    for (float y = bounds.getY() + 2.0f; y < bounds.getBottom(); y += 3.0f)
        g.fillRect (bounds.getX() + 2.0f, y, bounds.getWidth() - 4.0f, 1.0f);

    // --- Grille de temps --------------------------------------------------
    g.setFont (L::monoFont (11.0f));
    if (settings.sync)
    {
        const float beat = (float) (60000.0 / bpm);
        const float sixteenth = beat * 0.25f;
        const float pxPerMs = (timeToX (1000.0f) - x0) / 1000.0f;
        const bool showSixteenths = sixteenth * pxPerMs > 9.0f;
        const float step = showSixteenths ? sixteenth : (beat * pxPerMs > 7.0f ? beat : beat * 4.0f);
        int k = 0;
        for (float t = 0.0f; t <= span * 1.001f; t += step, ++k)
        {
            const float x = timeToX (t);
            const bool isBeat = std::abs (std::fmod (t + 0.01f * beat, beat)) < 0.02f * beat;
            const bool isBar = std::abs (std::fmod (t + 0.01f * beat, 4.0f * beat)) < 0.02f * beat;
            g.setColour (col::line.withAlpha (isBar ? 0.95f : isBeat ? 0.6f : 0.28f));
            g.fillRect (x - 0.5f, plot.getY(), isBar ? 1.5f : 1.0f, plot.getHeight());
            if (isBar && t > 0.0f)
            {
                g.setColour (col::dim.withAlpha (0.8f));
                g.drawText (juce::String (juce::roundToInt (t / (4.0f * beat)) + 1), juce::Rectangle<float> (x + 3.0f, plot.getBottom() + 2.0f, 30.0f, 14.0f),
                            juce::Justification::centredLeft);
            }
        }
    }
    else
    {
        float step = 10.0f;
        for (float s : { 10.0f, 25.0f, 50.0f, 100.0f, 250.0f, 500.0f, 1000.0f })
            if (span / s <= 10.0f) { step = s; break; }
        for (float t = step; t <= span * 1.001f; t += step)
        {
            const float x = timeToX (t);
            g.setColour (col::line.withAlpha (0.45f));
            g.fillRect (x - 0.5f, plot.getY(), 1.0f, plot.getHeight());
            g.setColour (col::dim.withAlpha (0.8f));
            g.drawText (msText (t), juce::Rectangle<float> (x - 40.0f, plot.getBottom() + 2.0f, 80.0f, 14.0f),
                        juce::Justification::centred);
        }
    }

    // --- Lignes de base ----------------------------------------------------
    const float baseY = pingPong ? plot.getCentreY() : plot.getBottom();
    const float fullH = pingPong ? plot.getHeight() * 0.5f : plot.getHeight();
    g.setColour (col::line);
    g.fillRect (plot.getX(), baseY - 0.5f, plot.getWidth(), 1.0f);
    if (pingPong)
    {
        g.setColour (col::dim.withAlpha (0.8f));
        g.setFont (L::titleFont (12.0f));
        g.drawText ("L", juce::Rectangle<float> (plot.getRight() - 18.0f, plot.getY(), 16.0f, 16.0f), juce::Justification::centred);
        g.drawText ("R", juce::Rectangle<float> (plot.getRight() - 18.0f, plot.getBottom() - 16.0f, 16.0f, 16.0f), juce::Justification::centred);
    }

    // --- Couleurs selon Tone ---------------------------------------------
    const float tone = settings.tone, age = settings.age;
    auto barColour = [&] (Dly::EchoSide side)
    {
        juce::Colour c = accent;
        if (side == Dly::EchoSide::side)  c = col::cyan;
        if (side == Dly::EchoSide::right && ! pingPong) c = accent.interpolatedWith (col::coralThin, 0.45f);
        if (tone < 0.0f) c = c.interpolatedWith (col::coralWarm, -tone * 0.85f).darker (-tone * 0.35f);
        else             c = c.interpolatedWith (col::coralThin, tone * 0.7f).brighter (tone * 0.15f);
        return c;
    };
    const float barW = juce::jmap (tone, -1.0f, 1.0f, 9.0f, 3.0f);
    const float pulse = juce::jlimit (0.0f, 1.0f, echoLevel * 2.0f);

    // --- Signal sec ----------------------------------------------------------
    {
        const float h = juce::jmax (3.0f, juce::jmin (1.0f, 0.25f + inLevel) / levelTop * fullH);
        auto r = juce::Rectangle<float> (x0 - 4.0f, baseY - h, 8.0f, h);
        g.setColour (col::text.withAlpha (0.12f + 0.25f * juce::jmin (1.0f, inLevel * 2.0f)));
        g.fillRect (r.expanded (4.0f, 0.0f));
        g.setColour (col::text.withAlpha (0.85f));
        g.fillRect (r);
        if (pingPong)
        {
            g.setColour (col::text.withAlpha (0.5f));
            g.fillRect (juce::Rectangle<float> (x0 - 4.0f, baseY, 8.0f, h));
        }
        g.setColour (col::dim);
        g.setFont (L::titleFont (11.0f));
        g.drawText ("DRY", juce::Rectangle<float> (x0 - 20.0f, plot.getBottom() + 2.0f, 40.0f, 14.0f), juce::Justification::centred);
    }

    // --- Repetitions ---------------------------------------------------------
    const int blurPasses = 1 + juce::roundToInt (age * 3.0f);
    for (const auto& e : echoes)
    {
        const float progress = juce::jlimit (0.0f, 1.0f, e.timeMs / span);
        const float fadeRight = 1.0f - 0.55f * progress;
        const float shake = age * age * (1.2f + 0.9f * std::pow ((float) e.index, 0.8f));
        const float jx = shake * wobble (clock, (float) e.index + (float) e.side * 3.0f);
        const float x = timeToX (e.timeMs) + jx;
        const float h = juce::jmax (2.0f, e.level * (1.0f + 0.06f * pulse) / levelTop * fullH);
        const bool down = pingPong && e.side == Dly::EchoSide::right;
        const auto c = barColour (e.side);
        const float alpha = juce::jlimit (0.15f, 1.0f, (0.45f + 0.55f * e.level) * fadeRight) * (bypassed ? 0.35f : 1.0f);
        const float w = barW * (e.side == Dly::EchoSide::side ? 0.7f : 1.0f);

        auto barRect = [&] (float extraW, float dx)
        {
            return down ? juce::Rectangle<float> (x - (w + extraW) * 0.5f + dx, baseY, w + extraW, h)
                        : juce::Rectangle<float> (x - (w + extraW) * 0.5f + dx, baseY - h, w + extraW, h);
        };

        // Halo (plus large et plus flou avec Age)
        for (int b = blurPasses; b >= 1; --b)
        {
            const float spread = (float) b * (2.0f + 3.0f * age * (1.0f + 0.15f * (float) e.index));
            const float dx = age * 1.5f * (float) b * wobble (clock * 1.3f, (float) (e.index * 7 + b));
            g.setColour (c.withAlpha (alpha * (0.10f + 0.12f * pulse) / (float) b));
            g.fillRoundedRectangle (barRect (spread, dx), 2.0f);
        }
        g.setColour (c.withAlpha (alpha));
        g.fillRoundedRectangle (barRect (0.0f, 0.0f), 1.5f);
        // Tete lumineuse
        g.setColour (c.brighter (0.6f).withAlpha (alpha));
        const float capY = down ? baseY + h - 2.0f : baseY - h;
        g.fillRect (x - w * 0.5f, capY, w, 2.0f);

        // Ping-Pong + largeur reduite : un fantome de l'autre cote
        if (pingPong && settings.width < 0.98f)
        {
            const float gh = h * (1.0f - settings.width) / (1.0f + settings.width);
            g.setColour (c.withAlpha (alpha * 0.4f));
            g.fillRect (down ? juce::Rectangle<float> (x - w * 0.5f, baseY - gh, w, gh)
                             : juce::Rectangle<float> (x - w * 0.5f, baseY, w, gh));
        }
    }

    // --- Legende Mid-Side ----------------------------------------------------
    if (midSide)
    {
        g.setFont (L::titleFont (12.0f));
        g.setColour (accent);
        g.drawText ("MID", juce::Rectangle<float> (plot.getRight() - 110.0f, plot.getY() + 2.0f, 50.0f, 14.0f), juce::Justification::centredRight);
        g.setColour (col::cyan);
        g.drawText ("SIDE", juce::Rectangle<float> (plot.getRight() - 56.0f, plot.getY() + 2.0f, 50.0f, 14.0f), juce::Justification::centredRight);
    }

    // --- Poignees ------------------------------------------------------------
    const auto h1 = mainHandle();
    {
        // Guide horizontal : la hauteur de la poignee = niveau relatif de la repetition suivante
        g.setColour (accent.withAlpha (0.35f));
        const float dashes[] = { 4.0f, 4.0f };
        g.drawDashedLine (juce::Line<float> (h1.x, h1.y, plot.getRight(), h1.y), dashes, 2, 1.0f);
        g.setColour (accent.withAlpha (0.25f));
        g.fillRect (h1.x - 0.5f, h1.y, 1.0f, plot.getBottom() - h1.y);
    }
    if (hasOffsetHandle())
    {
        const auto h2 = offsetHandle();
        const bool hot = hover == Target::offset || dragging == Target::offset;
        juce::Path d;
        d.addRectangle (-5.0f, -5.0f, 10.0f, 10.0f);
        d.applyTransform (juce::AffineTransform::rotation (juce::MathConstants<float>::pi * 0.25f).translated (h2));
        const auto c2 = midSide ? col::cyan : accent.interpolatedWith (col::coralThin, 0.45f);
        g.setColour (col::background);
        g.fillPath (d);
        L::strokeGlow (g, d, c2, hot ? 2.0f : 1.5f, hot ? 1.0f : 0.5f);
        g.setFont (L::monoFont (11.0f));
        const auto lr = juce::Rectangle<float> (h2.x + 10.0f, h2.y - 7.0f, 46.0f, 14.0f);
        g.setColour (col::background.withAlpha (0.8f));
        g.fillRoundedRectangle (lr.expanded (2.0f, 1.0f), 3.0f);
        g.setColour (c2);
        g.drawText ((settings.offset > 0 ? "+" : "") + juce::String (juce::roundToInt (settings.offset * 100.0f)) + " %",
                    lr, juce::Justification::centredLeft);
    }
    {
        const bool hot = hover == Target::main || dragging == Target::main;
        juce::Path ring;
        ring.addEllipse (h1.x - handleRadius, h1.y - handleRadius, handleRadius * 2.0f, handleRadius * 2.0f);
        g.setColour (col::background);
        g.fillPath (ring);
        L::strokeGlow (g, ring, accent, hot ? 2.5f : 2.0f, hot ? 1.2f : 0.7f);
        g.setColour (accent.withAlpha (hot ? 1.0f : 0.8f));
        g.fillEllipse (h1.x - 3.0f, h1.y - 3.0f, 6.0f, 6.0f);

        // Etiquette de la poignee
        const juce::String txt = timeText() + "  //  FB " + juce::String (juce::roundToInt (settings.feedback * 100.0f)) + " %";
        g.setFont (L::monoFont (hot ? 14.0f : 12.5f));
        const float tw = 190.0f;
        float lx = h1.x + 14.0f;
        if (lx + tw > plot.getRight()) lx = h1.x - 14.0f - tw;
        const float ly = juce::jlimit (plot.getY(), plot.getBottom() - 18.0f, h1.y - 24.0f);
        const auto just = lx > h1.x ? juce::Justification::centredLeft : juce::Justification::centredRight;
        const float textW = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), txt) + 10.0f;
        auto back = juce::Rectangle<float> (lx > h1.x ? lx - 5.0f : lx + tw - textW + 5.0f, ly, textW, 18.0f);
        g.setColour (col::background.withAlpha (0.82f));
        g.fillRoundedRectangle (back, 3.0f);
        g.setColour (hot ? accent : col::text.withAlpha (0.8f));
        g.drawText (txt, juce::Rectangle<float> (lx, ly, tw, 18.0f), just);
        if (settings.feedback > 1.0f)
        {
            g.setColour (col::magenta);
            g.setFont (L::titleFont (11.0f));
            g.drawText ("SELF-OSC", juce::Rectangle<float> (lx, ly - 15.0f, tw, 14.0f),
                        lx > h1.x ? juce::Justification::centredLeft : juce::Justification::centredRight);
        }
    }

    // --- Etiquette de temps (clic = Sync / ms) et tempo ----------------------
    {
        const auto r = timeLabelArea();
        const bool hot = hover == Target::timeLabel;
        g.setColour (col::panel.brighter (hot ? 0.15f : 0.0f));
        g.fillRoundedRectangle (r, 4.0f);
        juce::Path frame;
        frame.addRoundedRectangle (r, 4.0f);
        L::strokeGlow (g, frame, settings.sync ? accent : col::cyan, 1.0f, hot ? 0.8f : 0.3f);
        g.setFont (L::titleFont (12.0f));
        g.setColour (settings.sync ? accent : col::cyan);
        g.drawText (settings.sync ? "SYNC" : "FREE", r.withWidth (54.0f), juce::Justification::centred);
        g.setFont (L::monoFont (15.0f));
        g.setColour (col::text);
        g.drawText (timeText(), r.withTrimmedLeft (54.0f), juce::Justification::centred);

        g.setFont (L::monoFont (12.0f));
        g.setColour (col::dim);
        juce::String tempo = juce::String (bpm, 1) + " BPM";
        if (! (hasHostTempo && hasHostTempo())) tempo << fr (" (défaut)");
        const float tms = (float) Dly::baseTimeMs (settings, bpm);
        if (settings.sync) tempo << "  =  " << msText (tms);
        g.drawText (tempo, juce::Rectangle<float> (r.getRight() + 12.0f, r.getY(), 260.0f, r.getHeight()), juce::Justification::centredLeft);
    }

    if (bypassed)
    {
        g.setFont (L::titleFont (22.0f));
        g.setColour (col::magenta.withAlpha (0.8f));
        g.drawText ("BYPASS", plot, juce::Justification::centred);
    }
}

//==============================================================================
void EchoDisplay::setParam (juce::RangedAudioParameter* p, float realValue)
{
    if (p != nullptr)
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
}

void EchoDisplay::beginGesture (Target t)
{
    dragging = t;
    if (t == Target::main)
    {
        (settings.sync ? pDiv : pTime)->beginChangeGesture();
        pFeedback->beginChangeGesture();
    }
    else if (t == Target::offset)
        pOffset->beginChangeGesture();
}

void EchoDisplay::endGesture()
{
    if (dragging == Target::main)
    {
        pDiv->endChangeGesture();
        pTime->endChangeGesture();
        pFeedback->endChangeGesture();
    }
    else if (dragging == Target::offset)
        pOffset->endChangeGesture();
    dragging = Target::none;
}

void EchoDisplay::reAnchor (const juce::MouseEvent& e)
{
    anchorPos = e.position;
    anchorMs = (float) Dly::baseTimeMs (settings, bpm);
    anchorFb = settings.feedback;
    anchorOffset = settings.offset;
    anchorFine = e.mods.isShiftDown();
}

void EchoDisplay::mouseDown (const juce::MouseEvent& e)
{
    settings = Dly::settingsFrom (state);
    auto t = hitTest (e.position);

    if (t == Target::timeLabel)
    {
        // Bascule Sync <-> ms en gardant le meme temps
        const float ms = (float) Dly::baseTimeMs (settings, bpm);
        pSync->beginChangeGesture();
        if (settings.sync)
        {
            pTime->beginChangeGesture();
            setParam (pTime, juce::jlimit (Dly::minTimeMs, Dly::maxFreeTimeMs, ms));
            pTime->endChangeGesture();
            setParam (pSync, 0.0f);
        }
        else
        {
            pDiv->beginChangeGesture();
            setParam (pDiv, (float) Dly::nearestDivision (ms, bpm));
            pDiv->endChangeGesture();
            setParam (pSync, 1.0f);
        }
        pSync->endChangeGesture();
        advance (0.0f);
        return;
    }

    if (t == Target::none && plotArea().contains (e.position))
        t = Target::main;   // clic dans le vide : la poignee vient sous la souris
    if (t == Target::none)
        return;

    beginGesture (t);
    reAnchor (e);
    if (t == Target::main && hitTest (e.position) != Target::main)
    {
        // Saut direct a la position cliquee
        anchorPos = mainHandle();
        mouseDrag (e);
    }
}

void EchoDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging == Target::none)
        return;
    if (e.mods.isShiftDown() != anchorFine)
        reAnchor (e);       // passage en reglage fin sans saut

    const auto plot = plotArea();
    const float fine = anchorFine ? 0.15f : 1.0f;
    const float msPerPx = span / (plot.getRight() - 12.0f - (plot.getX() + 30.0f));
    const float dx = (e.position.x - anchorPos.x) * fine;

    if (dragging == Target::main)
    {
        const float maxMs = settings.sync ? Dly::maxDelaySeconds * 1000.0f : Dly::maxFreeTimeMs;
        const float ms = juce::jlimit (Dly::minTimeMs, maxMs, anchorMs + dx * msPerPx);
        if (settings.sync)
            setParam (pDiv, (float) Dly::nearestDivision (ms, bpm));   // aimante sur la grille
        else
            setParam (pTime, ms);

        const float fb = juce::jlimit (0.0f, Dly::maxFeedback,
                                       anchorFb + (anchorPos.y - e.position.y) * fine / plot.getHeight() * levelTop);
        setParam (pFeedback, fb * 100.0f);

        // Bord droit atteint : l'echelle s'elargit, on repart de la position actuelle
        const float x = timeToX (ms);
        if ((x > plot.getRight() - 30.0f && spanGoal < spans[6]) || (ms * 4.5f < spanGoal * 0.5f && spanGoal > spans[0] && x < plot.getX() + 60.0f))
        {
            for (float s : spans)
                if (s >= juce::jmax (ms * (x > plot.getRight() - 30.0f ? 2.2f : 4.5f), spans[0])) { spanGoal = s; break; }
            span = spanGoal;
            settings = Dly::settingsFrom (state);
            reAnchor (e);
        }
    }
    else if (dragging == Target::offset)
    {
        const float t1 = (float) Dly::baseTimeMs (settings, bpm);
        const float off = juce::jlimit (-0.5f, 0.5f, anchorOffset + dx * msPerPx / t1);
        setParam (pOffset, off * 100.0f);
    }
    advance (0.0f);
}

void EchoDisplay::mouseUp (const juce::MouseEvent&)
{
    endGesture();
}

void EchoDisplay::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto t = hitTest (e.position);
    auto reset = [] (juce::RangedAudioParameter* p)
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    };
    if (t == Target::main)
    {
        reset (settings.sync ? pDiv : pTime);
        reset (pFeedback);
    }
    else if (t == Target::offset)
        reset (pOffset);
}

void EchoDisplay::mouseMove (const juce::MouseEvent& e)
{
    const auto t = hitTest (e.position);
    if (t != hover)
    {
        hover = t;
        setMouseCursor (t == Target::none ? juce::MouseCursor::NormalCursor
                        : t == Target::timeLabel ? juce::MouseCursor::PointingHandCursor
                        : juce::MouseCursor::DraggingHandCursor);
        repaint();
    }
}

void EchoDisplay::mouseExit (const juce::MouseEvent&)
{
    hover = Target::none;
    repaint();
}
