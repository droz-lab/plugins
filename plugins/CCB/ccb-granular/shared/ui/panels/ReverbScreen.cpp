#include "ReverbScreen.h"

namespace ccb
{

namespace
{
    using IDs = ReverbProcessor::IDs;
    namespace col = colours;
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    constexpr float handleRadius = 8.0f, handleHit = 16.0f;
    constexpr float minRatio = 1.25f;    // Focus High toujours au moins 1.25 x Focus Low

    juce::String hzShort (float f)
    {
        if (f >= 1000.0f) return juce::String (f / 1000.0f, f >= 10000.0f ? 1 : 2) + " kHz";
        return juce::String (juce::roundToInt (f)) + " Hz";
    }

    juce::Image makeBlob (juce::Colour c)
    {
        constexpr int s = 64;
        juce::Image img (juce::Image::ARGB, s, s, true);
        juce::Graphics g (img);
        juce::ColourGradient grad (c.withAlpha (1.0f), s * 0.5f, s * 0.5f, c.withAlpha (0.0f), s * 0.5f, 0.0f, true);
        grad.addColour (0.35, c.withAlpha (0.55f));
        grad.addColour (0.7, c.withAlpha (0.12f));
        g.setGradientFill (grad);
        g.fillEllipse (0.0f, 0.0f, (float) s, (float) s);
        return img;
    }
}

ReverbScreen::ReverbScreen (juce::AudioProcessorValueTreeState& s, const ReverbProcessor& r, std::function<double()> t)
    : CCBScreen (col::fogBlue, 30), state (s), reverb (r), tempo (std::move (t))
{
    auto get = [this] (const char* id) { auto* p = state.getParameter (id); jassert (p != nullptr); return p; };
    focusLow = get (IDs::focusLow);
    focusHigh = get (IDs::focusHigh);
    decay = get (IDs::decay);
    size = get (IDs::size);
    predelay = get (IDs::predelay);
    predelaySync = get (IDs::predelaySync);
    predelayDiv = get (IDs::predelayDiv);
    character = get (IDs::character);
    freeze = get (IDs::freeze);
    width = get (IDs::width);
    mix = get (IDs::mix);

    blob = makeBlob (col::fogBlue);
    blobFrost = makeBlob (col::frost);

    setTooltip (fr ("Focus : seule la bande éclairée alimente la reverb. Poignées = coupe-bas / coupe-haut "
                    "(glisser, Maj = fin, double-clic = défaut). Glisser dans la bande : la déplacer entière."));

    for (auto& p : particles)
        spawn (p, true);
}

//==============================================================================
void ReverbScreen::resized()
{
    plot = getLocalBounds().toFloat().reduced (2.0f).withTrimmedTop (26.0f).withTrimmedBottom (18.0f).reduced (10.0f, 0.0f);
}

float ReverbScreen::freqToX (float f) const noexcept
{
    const float t = std::log (juce::jlimit (1.0f, 100000.0f, f) / minHz) / std::log (maxHz / minHz);
    return plot.getX() + t * plot.getWidth();
}

float ReverbScreen::xToFreq (float x) const noexcept
{
    const float t = (x - plot.getX()) / juce::jmax (1.0f, plot.getWidth());
    return minHz * std::pow (maxHz / minHz, t);
}

float ReverbScreen::dbToY (float db) const noexcept
{
    const float t = (dbTop - juce::jlimit (dbBottom, dbTop, db)) / (dbTop - dbBottom);
    return plot.getY() + t * plot.getHeight();
}

juce::Point<float> ReverbScreen::handlePosition (int h) const
{
    const float f = value (h == 0 ? focusLow : focusHigh);
    return { freqToX (f), dbToY (-3.0f) };
}

ReverbScreen::Target ReverbScreen::hit (juce::Point<float> p) const
{
    const float dl = p.getDistanceFrom (handlePosition (0));
    const float dh = p.getDistanceFrom (handlePosition (1));
    if (dl < handleHit || dh < handleHit)
        return dl <= dh ? lowHandle : highHandle;
    // Poignees aussi attrapables sur toute la hauteur, au plus pres de leur trait
    const float xl = freqToX (value (focusLow)), xh = freqToX (value (focusHigh));
    if (plot.contains (p))
    {
        if (std::abs (p.x - xl) < 7.0f) return lowHandle;
        if (std::abs (p.x - xh) < 7.0f) return highHandle;
        if (p.x > xl && p.x < xh) return band;
    }
    return none;
}

void ReverbScreen::setFreq (juce::RangedAudioParameter* p, float hz)
{
    p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (p->getNormalisableRange().start,
                                                              p->getNormalisableRange().end, hz)));
}

//==============================================================================
void ReverbScreen::mouseMove (const juce::MouseEvent& e)
{
    mousePos = e.position;
    const auto h = hit (e.position);
    if (h != hover)
    {
        hover = h;
        setMouseCursor (h == band ? juce::MouseCursor::DraggingHandCursor
                                  : h == none ? juce::MouseCursor::NormalCursor
                                              : juce::MouseCursor::LeftRightResizeCursor);
        repaint();
    }
}

void ReverbScreen::mouseExit (const juce::MouseEvent&)
{
    if (dragging == none) { hover = none; repaint(); }
}

void ReverbScreen::mouseDown (const juce::MouseEvent& e)
{
    dragging = hit (e.position);
    if (dragging == none)
        return;
    dragStart = e.position;
    dragStartLow = value (focusLow);
    dragStartHigh = value (focusHigh);
    if (dragging != highHandle) focusLow->beginChangeGesture();
    if (dragging != lowHandle)  focusHigh->beginChangeGesture();
    repaint();
}

void ReverbScreen::mouseDrag (const juce::MouseEvent& e)
{
    mousePos = e.position;
    if (dragging == none)
        return;
    const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
    const float dx = (e.position.x - dragStart.x) * fine;
    const float lowMin = focusLow->getNormalisableRange().start, lowMax = focusLow->getNormalisableRange().end;
    const float highMin = focusHigh->getNormalisableRange().start, highMax = focusHigh->getNormalisableRange().end;

    if (dragging == lowHandle)
    {
        float f = xToFreq (freqToX (dragStartLow) + dx);
        f = juce::jmin (f, value (focusHigh) / minRatio);
        setFreq (focusLow, juce::jlimit (lowMin, lowMax, f));
    }
    else if (dragging == highHandle)
    {
        float f = xToFreq (freqToX (dragStartHigh) + dx);
        f = juce::jmax (f, value (focusLow) * minRatio);
        setFreq (focusHigh, juce::jlimit (highMin, highMax, f));
    }
    else
    {
        // Toute la bande : meme rapport, dans les limites des deux parametres
        float k = std::pow (maxHz / minHz, dx / juce::jmax (1.0f, plot.getWidth()));
        k = juce::jlimit (juce::jmax (lowMin / dragStartLow, highMin / dragStartHigh),
                          juce::jmin (lowMax / dragStartLow, highMax / dragStartHigh), k);
        setFreq (focusLow, dragStartLow * k);
        setFreq (focusHigh, dragStartHigh * k);
    }
    repaint();
}

void ReverbScreen::mouseUp (const juce::MouseEvent& e)
{
    if (dragging != none)
    {
        if (dragging != highHandle) focusLow->endChangeGesture();
        if (dragging != lowHandle)  focusHigh->endChangeGesture();
    }
    dragging = none;
    hover = hit (e.position);
    repaint();
}

void ReverbScreen::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto h = hit (e.position);
    auto reset = [] (juce::RangedAudioParameter* p)
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    };
    if (h == lowHandle || h == band)  reset (focusLow);
    if (h == highHandle || h == band) reset (focusHigh);
    repaint();
}

//==============================================================================
void ReverbScreen::spawn (Particle& p, bool initial)
{
    // Ne nait que dans la bande eclairee, plus dense au centre (en echelle log)
    const float lo = (freqToX (value (focusLow)) - plot.getX()) / juce::jmax (1.0f, plot.getWidth());
    const float hi = (freqToX (value (focusHigh)) - plot.getX()) / juce::jmax (1.0f, plot.getWidth());
    const float c = 0.5f * (rng.nextFloat() + rng.nextFloat());
    const float dNorm = std::log (value (decay) / ReverbProcessor::minDecay) / std::log (ReverbProcessor::maxDecay / ReverbProcessor::minDecay);
    const float sz = value (size) * 0.01f;

    p.x = juce::jlimit (0.0f, 1.0f, lo + (hi - lo) * c);
    p.y = rng.nextFloat() * 0.08f;
    p.life = (1.4f + 5.5f * dNorm) * (0.7f + 0.6f * rng.nextFloat());
    p.vy = (0.25f + 0.7f * dNorm) / p.life * (0.6f + 0.8f * rng.nextFloat());
    p.vx = (rng.nextFloat() * 2.0f - 1.0f) * (0.008f + 0.035f * sz);
    p.radius = (0.6f + 0.7f * rng.nextFloat());
    p.glow = 0.6f + 0.8f * rng.nextFloat();
    p.age = initial ? rng.nextFloat() * p.life : 0.0f;
    if (initial) p.y += p.vy * p.age;
    p.alive = true;
}

void ReverbScreen::advance (float dt)
{
    time += dt;
    // Niveau du wet en dB -> 0..1, attaque rapide, retombee lente (une brume qui s'eteint)
    const float wet = reverb.getWetLevel();
    const float target = juce::jlimit (0.0f, 1.0f, (20.0f * std::log10 (wet + 1.0e-7f) + 60.0f) / 54.0f);
    const float k = target > level ? 1.0f - std::exp (-dt / 0.12f) : 1.0f - std::exp (-dt / 0.9f);
    level += (target - level) * k;
    frozen += (reverb.getFreezeAmount() - frozen) * (1.0f - std::exp (-dt / 0.1f));

    // Gel : le mouvement et le vieillissement s'arretent
    const float motion = 1.0f - frozen;
    const float mdt = dt * motion;
    for (auto& p : particles)
    {
        if (! p.alive) continue;
        p.age += mdt;
        p.x += p.vx * mdt;
        p.y += p.vy * mdt;
        // Lent tourbillon, comme un air qui bouge a peine
        p.vx += (rng.nextFloat() * 2.0f - 1.0f) * 0.004f * mdt;
        if (p.age >= p.life || p.x < -0.05f || p.x > 1.05f)
            p.alive = false;
    }
    if (motion > 0.01f)
        for (auto& p : particles)
            if (! p.alive)
                spawn (p, false);
    repaint();
}

//==============================================================================
void ReverbScreen::drawGrid (juce::Graphics& g)
{
    g.setFont (CCBLookAndFeel::monoFont (12.0f));
    for (float f : { 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f })
    {
        const float x = freqToX (f);
        g.setColour (col::line.withAlpha (0.45f));
        g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());
        g.setColour (col::dim.withAlpha (0.8f));
        const auto label = f >= 1000.0f ? juce::String ((int) (f / 1000.0f)) + "k" : juce::String ((int) f);
        g.drawText (label, juce::Rectangle<float> (x - 22.0f, plot.getBottom() + 2.0f, 44.0f, 14.0f), juce::Justification::centred);
    }
    for (float d : { 0.0f, -12.0f, -24.0f, -36.0f })
    {
        g.setColour (col::line.withAlpha (d > -1.0f ? 0.5f : 0.25f));
        g.drawHorizontalLine (juce::roundToInt (dbToY (d)), plot.getX(), plot.getRight());
    }
}

void ReverbScreen::drawMist (juce::Graphics& g)
{
    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (plot.toNearestInt());
    const float sz = value (size) * 0.01f;
    const float base = (18.0f + 52.0f * sz) * (plot.getHeight() / 260.0f);
    const float bright = 0.05f + 0.55f * level;
    const float wid = juce::jlimit (0.0f, 1.5f, value (width) * 0.01f);

    for (const auto& p : particles)
    {
        if (! p.alive) continue;
        const float t = p.age / p.life;
        const float env = std::sin (juce::MathConstants<float>::pi * juce::jlimit (0.0f, 1.0f, t));
        const float alpha = juce::jlimit (0.0f, 1.0f, env * bright * p.glow * 0.55f);
        if (alpha < 0.004f) continue;
        // Width : la brume s'etale (ou se resserre) autour du centre de la bande
        const float r = base * p.radius * (1.0f + 0.9f * t) * (0.75f + 0.25f * wid);
        const float px = plot.getX() + p.x * plot.getWidth();
        const float py = plot.getBottom() - p.y * plot.getHeight();
        g.setOpacity (alpha);
        g.drawImage (frozen > 0.5f ? blobFrost : blob, juce::Rectangle<float> (px - r, py - r, 2.0f * r, 2.0f * r),
                     juce::RectanglePlacement::stretchToFit);
    }
    g.setOpacity (1.0f);
}

void ReverbScreen::drawBand (juce::Graphics& g)
{
    const float lo = value (focusLow), hi = value (focusHigh);
    const juce::Colour c = col::fogBlue.interpolatedWith (col::frost, frozen * 0.7f);

    // Hors de la bande : voile sombre (cette partie du spectre reste seche)
    const float xl = freqToX (lo), xh = freqToX (hi);
    g.setColour (col::background.withAlpha (0.45f));
    g.fillRect (juce::Rectangle<float> (plot.getX(), plot.getY(), juce::jmax (0.0f, xl - plot.getX()), plot.getHeight()));
    g.fillRect (juce::Rectangle<float> (xh, plot.getY(), juce::jmax (0.0f, plot.getRight() - xh), plot.getHeight()));

    // Courbe reelle des filtres Focus
    juce::Path curve, fill;
    bool first = true;
    for (float x = plot.getX(); x <= plot.getRight() + 0.5f; x += 2.0f)
    {
        const float y = dbToY (ReverbProcessor::focusResponseDb (xToFreq (x), lo, hi));
        if (first) { curve.startNewSubPath (x, y); first = false; }
        else       curve.lineTo (x, y);
    }
    fill = curve;
    fill.lineTo (plot.getRight(), plot.getBottom());
    fill.lineTo (plot.getX(), plot.getBottom());
    fill.closeSubPath();
    juce::ColourGradient grad (c.withAlpha (0.10f + 0.22f * level), 0.0f, dbToY (0.0f),
                               c.withAlpha (0.015f), 0.0f, plot.getBottom(), false);
    g.setGradientFill (grad);
    g.fillPath (fill);
    CCBLookAndFeel::strokeGlow (g, curve, c, 2.0f, 0.6f + 0.6f * level);

    // Poignees
    g.setFont (CCBLookAndFeel::monoFont (14.0f));
    for (int h = 0; h < 2; ++h)
    {
        const auto pos = handlePosition (h);
        const bool active = hover == h || dragging == h || dragging == band;
        g.setColour (c.withAlpha (active ? 0.5f : 0.22f));
        for (float y = plot.getY(); y < plot.getBottom(); y += 6.0f)
            g.drawVerticalLine (juce::roundToInt (pos.x), y, juce::jmin (plot.getBottom(), y + 3.0f));

        const float r = active ? handleRadius + 2.0f : handleRadius;
        g.setColour (col::background);
        g.fillEllipse (pos.x - r, pos.y - r, 2.0f * r, 2.0f * r);
        juce::Path ring;
        ring.addEllipse (pos.x - r, pos.y - r, 2.0f * r, 2.0f * r);
        CCBLookAndFeel::strokeGlow (g, ring, active ? col::frost : c, 2.0f, active ? 1.0f : 0.6f);

        const auto txt = juce::String (h == 0 ? "LOW " : "HIGH ") + hzShort (h == 0 ? lo : hi);
        const float tw = 110.0f;
        auto box = juce::Rectangle<float> (tw, 18.0f).withCentre ({ pos.x, pos.y + (h == 0 ? 22.0f : -22.0f) });
        box = box.withX (h == 0 ? pos.x - tw - 6.0f : pos.x + 6.0f).constrainedWithin (plot);
        g.setColour (active ? col::frost : col::text.withAlpha (0.75f));
        g.drawText (txt, box, h == 0 ? juce::Justification::centredRight : juce::Justification::centredLeft);
    }
}

void ReverbScreen::drawInfo (juce::Graphics& g)
{
    auto top = getLocalBounds().toFloat().reduced (12.0f, 4.0f).withHeight (22.0f);
    const auto s = ReverbProcessor::settingsFrom (state);
    juce::String pre;
    if (s.predelaySync)
        pre << ReverbProcessor::divisions()[(size_t) s.predelayDiv].name << " ("
            << juce::roundToInt (ReverbProcessor::predelayMsFor (s, tempo ? tempo() : 120.0)) << " ms)";
    else
        pre << juce::roundToInt (s.predelayMs) << " ms";

    g.setFont (CCBLookAndFeel::monoFont (14.0f));
    g.setColour (col::text.withAlpha (0.8f));
    g.drawText ("DECAY " + decay->getCurrentValueAsText() + "  //  SIZE " + size->getCurrentValueAsText()
                    + " %  //  PRE " + pre + "  //  MIX " + mix->getCurrentValueAsText() + " %",
                top, juce::Justification::centredLeft);

    // A droite : caractere et gel
    auto right = top.removeFromRight (250.0f);
    const bool vintage = s.character == ReverbProcessor::Character::vintage;
    g.setColour (vintage ? col::coralWarm.withAlpha (0.9f) : col::fogBlue.withAlpha (0.85f));
    g.setFont (CCBLookAndFeel::titleFont (14.0f));
    g.drawText (vintage ? "VINTAGE // 24 kHz" : "MODERN", right.removeFromRight (150.0f), juce::Justification::centredRight);
    if (frozen > 0.02f)
    {
        auto badge = right.removeFromRight (84.0f).reduced (4.0f, 1.0f);
        juce::Path p;
        p.addRoundedRectangle (badge, 4.0f);
        g.setColour (col::frost.withAlpha (0.12f * frozen));
        g.fillPath (p);
        CCBLookAndFeel::strokeGlow (g, p, col::frost.withAlpha (frozen), 1.2f, frozen);
        g.setColour (col::frost.withAlpha (frozen));
        g.drawText ("FREEZE", badge, juce::Justification::centred);
    }
}

void ReverbScreen::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (col::background.withAlpha (0.92f));
    g.fillRoundedRectangle (r, 6.0f);
    // Lueur bleu nuit au bas de l'ecran
    juce::ColourGradient night (col::nightBlue.withAlpha (0.0f), 0.0f, r.getY(), col::nightBlue.withAlpha (0.28f), 0.0f, r.getBottom(), false);
    g.setGradientFill (night);
    g.fillRoundedRectangle (r, 6.0f);

    drawGrid (g);
    drawMist (g);
    drawBand (g);
    drawInfo (g);

    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
}

} // namespace ccb
