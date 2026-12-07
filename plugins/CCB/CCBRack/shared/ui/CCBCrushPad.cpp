#include "CCBCrushPad.h"

namespace ccb
{

namespace
{
    constexpr float minRate = 200.0f;
    constexpr float minBits = 1.0f, maxBits = 24.0f;

    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    juce::String rateLabel (float hz)
    {
        if (hz >= 1000.0f)
        {
            const float k = hz / 1000.0f;
            return std::abs (k - std::round (k)) < 0.05f ? juce::String (juce::roundToInt (k)) + "k" : juce::String (k, 1) + "k";
        }
        return juce::String (juce::roundToInt (hz));
    }

    juce::String rateValue (float hz)
    {
        return hz >= 1000.0f ? juce::String (hz / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz";
    }
}

//==============================================================================
CCBCrushPad::CCBCrushPad (Source s, juce::AudioProcessorValueTreeState& state,
                          const juce::String& bitsID, const juce::String& rateID)
    : source (std::move (s))
{
    histIn.assign ((size_t) historySize, 0.0f);
    histOut.assign ((size_t) historySize, 0.0f);
    tmpIn.assign (4096, 0.0f);
    tmpOut.assign (4096, 0.0f);

    bitsParam = state.getParameter (bitsID);
    rateParam = state.getParameter (rateID);
    jassert (bitsParam != nullptr && rateParam != nullptr);
    bitsAttachment = std::make_unique<juce::ParameterAttachment> (*bitsParam, [this] (float v) { bits = v; repaint(); });
    rateAttachment = std::make_unique<juce::ParameterAttachment> (*rateParam, [this] (float v) { rate = v; repaint(); });
    bitsAttachment->sendInitialUpdate();
    rateAttachment->sendInitialUpdate();
    effBits = bits;
    effRate = rate;

    setOpaque (true);
    setMouseCursor (juce::MouseCursor::CrosshairCursor);
    startTimerHz (30);
}

CCBCrushPad::~CCBCrushPad() { stopTimer(); }

void CCBCrushPad::visibilityChanged()
{
    startTimerHz (isVisible() ? 30 : 8);
}

float CCBCrushPad::maxRate() const
{
    return host > 1000.0f ? host : 48000.0f;
}

juce::Rectangle<float> CCBCrushPad::plot() const
{
    return getLocalBounds().toFloat().reduced (2.0f);
}

float CCBCrushPad::rateToX (float hz) const
{
    const auto p = plot();
    const float t = std::log (juce::jlimit (minRate, maxRate(), hz) / minRate) / std::log (maxRate() / minRate);
    return p.getX() + t * p.getWidth();
}

float CCBCrushPad::xToRate (float x) const
{
    const auto p = plot();
    const float t = juce::jlimit (0.0f, 1.0f, (x - p.getX()) / p.getWidth());
    return minRate * std::pow (maxRate() / minRate, t);
}

float CCBCrushPad::bitsToY (float b) const
{
    const auto p = plot();
    const float t = (juce::jlimit (minBits, maxBits, b) - minBits) / (maxBits - minBits);
    return p.getBottom() - t * p.getHeight();
}

float CCBCrushPad::yToBits (float y) const
{
    const auto p = plot();
    return juce::jlimit (minBits, maxBits, minBits + (p.getBottom() - y) / p.getHeight() * (maxBits - minBits));
}

//==============================================================================
void CCBCrushPad::timerCallback()
{
    if (source.effectiveBits) effBits = source.effectiveBits();
    if (source.effectiveRate) effRate = source.effectiveRate();
    if (source.hostRate)      { const float h = source.hostRate(); if (h > 1000.0f) host = h; }
    jitter = source.jitter ? juce::jlimit (0.0f, 1.0f, source.jitter()) : 0.0f;
    wander = source.wander ? juce::jlimit (0.0f, 1.0f, source.wander()) : 0.0f;
    bypassed = source.bypassed && source.bypassed();

    // Vide le FIFO du processeur dans l'historique circulaire
    if (source.readScope)
    {
        for (int guard = 0; guard < 16; ++guard)
        {
            const int got = source.readScope (tmpIn.data(), tmpOut.data(), (int) tmpIn.size());
            if (got <= 0)
                break;
            for (int i = 0; i < got; ++i)
            {
                histIn[(size_t) writePos] = tmpIn[(size_t) i];
                histOut[(size_t) writePos] = tmpOut[(size_t) i];
                writePos = (writePos + 1) % historySize;
            }
        }
    }

    // Fenetre d'environ 14 ms, calee sur un passage par zero montant de l'entree
    const int n = juce::jlimit (256, historySize / 2, (int) (0.014f * maxRate()));
    auto at = [this] (int i) { return ((i % historySize) + historySize) % historySize; };
    int start = writePos - n - 1;
    for (int k = 0; k < historySize - n - 4; ++k)
    {
        const int j = start - k;
        if (histIn[(size_t) at (j - 1)] < 0.0f && histIn[(size_t) at (j)] >= 0.0f)
        {
            start = j;
            break;
        }
    }
    viewIn.resize ((size_t) n);
    viewOut.resize ((size_t) n);
    float peak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        viewIn[(size_t) i] = histIn[(size_t) at (start + i)];
        viewOut[(size_t) i] = histOut[(size_t) at (start + i)];
        peak = juce::jmax (peak, std::abs (viewIn[(size_t) i]), std::abs (viewOut[(size_t) i]));
    }
    const float target = juce::jmin (20.0f, 0.82f / juce::jmax (peak, 0.03f));
    viewScale += (target < viewScale ? 0.5f : 0.08f) * (target - viewScale);

    tremble = { (rng.nextFloat() * 2.0f - 1.0f) * jitter * 3.0f, (rng.nextFloat() * 2.0f - 1.0f) * jitter * 3.0f };
    repaint();
}

//==============================================================================
void CCBCrushPad::renderLayer (float physScale)
{
    using namespace colours;
    const auto p = plot();

    // Degradation de l'ecran : Rate -> pixels, Bits -> paliers de couleur, Jitter -> glitch
    const float degRate = juce::jlimit (0.0f, 1.0f, std::log (16000.0f / juce::jmax (minRate, effRate)) / std::log (16000.0f / minRate));
    const int px = 1 + juce::roundToInt (7.0f * std::pow (degRate, 1.3f));
    const int levels = juce::jlimit (4, 256, juce::roundToInt (std::exp2 (effBits * 0.5f)));
    const bool posterize = levels < 48;
    const bool glitch = jitter > 0.02f;
    const bool post = posterize || glitch;

    const float layerScale = (post ? juce::jmin (physScale, 1.25f) : physScale) / (float) px;
    const int lw = juce::jmax (8, (int) std::ceil (p.getWidth() * layerScale));
    const int lh = juce::jmax (8, (int) std::ceil (p.getHeight() * layerScale));
    if (! layer.isValid() || layer.getWidth() != lw || layer.getHeight() != lh)
        layer = juce::Image (juce::Image::ARGB, lw, lh, true);

    // Epaisseur minimale des traits : un trait doit couvrir au moins un "gros pixel"
    const float thick = 1.1f / layerScale;

    const float w = p.getWidth(), h = p.getHeight();
    const float gridAlpha = posterize ? juce::jmap ((float) levels, 4.0f, 48.0f, 0.2f, 0.55f) : 0.55f;

    // Fond + grille : mis en cache, redessine seulement si la taille ou l'etat change
    const juce::String key = juce::String (lw) + "x" + juce::String (lh) + (posterize ? "p" : "c")
                           + juce::String (gridAlpha, 2) + "/" + juce::String (maxRate()) + "/" + juce::String (layerScale, 4);
    if (key != baseKey)
    {
        baseKey = key;
        base = juce::Image (juce::Image::ARGB, lw, lh, true);
        juce::Graphics bg (base);
        bg.fillAll (juce::Colour (0xff04060a));
        bg.addTransform (juce::AffineTransform::scale (layerScale));
        if (! posterize)
        {
            juce::ColourGradient glow (electric.withAlpha (0.07f), w * 0.5f, h * 0.45f, juce::Colours::transparentBlack, 0.0f, 0.0f, true);
            bg.setGradientFill (glow);
            bg.fillRect (juce::Rectangle<float> (0.0f, 0.0f, w, h));
        }
        auto xr = [&] (float hz) { return std::log (hz / minRate) / std::log (maxRate() / minRate) * w; };
        auto yb = [&] (float bb) { return h - (bb - minBits) / (maxBits - minBits) * h; };
        const float gw = juce::jmax (1.0f, thick);
        bg.setColour (line.withAlpha (gridAlpha));
        for (float hz : { 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f, 50000.0f, 100000.0f })
            if (hz < maxRate() * 0.98f)
                bg.fillRect (xr (hz), 0.0f, gw, h);
        for (float bb : { 4.0f, 8.0f, 12.0f, 16.0f, 20.0f })
            bg.fillRect (0.0f, yb (bb), w, gw);
        bg.setColour (line.withAlpha (gridAlpha * 1.6f));
        bg.fillRect (0.0f, h * 0.5f - 0.5f * gw, w, gw);   // axe zero de l'oscilloscope
    }

    {
        juce::Graphics lg (layer);
        lg.drawImageAt (base, 0, 0);
        lg.addTransform (juce::AffineTransform::scale (layerScale));

        // Oscilloscope
        const int n = (int) viewIn.size();
        if (n > 1)
        {
            const float mid = h * 0.5f, amp = h * 0.5f * viewScale;
            juce::Path in, out;
            // Au plus un point par pixel et demi du calque (192 kHz : fenetre plus longue)
            const int step = juce::jmax (1, (int) ((float) n * 1.5f / (float) lw));
            for (int i = 0; i < n; i += step)
            {
                const float x = (float) i / (float) (n - 1) * w;
                const float yi = mid - juce::jlimit (-1.2f, 1.2f, viewIn[(size_t) i] * amp / (h * 0.5f)) * h * 0.5f;
                const float yo = mid - juce::jlimit (-1.2f, 1.2f, viewOut[(size_t) i] * amp / (h * 0.5f)) * h * 0.5f;
                if (i == 0) { in.startNewSubPath (x, yi); out.startNewSubPath (x, yo); }
                else        { in.lineTo (x, yi);          out.lineTo (x, yo); }
            }
            // Entree : fantome pale
            lg.setColour (dim.withAlpha (0.45f));
            lg.strokePath (in, juce::PathStrokeType (juce::jmax (1.6f, thick)));

            // Sortie : neon blanc electrique, franges RVB decalees
            const float sw = juce::jmax (2.0f, thick * 1.2f);
            const float fr = juce::jmax (1.4f + jitter * 2.5f, thick * 0.8f);
            lg.setColour (fringeRed.withAlpha (0.55f));
            lg.strokePath (out, juce::PathStrokeType (sw * 0.9f), juce::AffineTransform::translation (-fr, 0.0f));
            lg.setColour (fringeBlue.withAlpha (0.55f));
            lg.strokePath (out, juce::PathStrokeType (sw * 0.9f), juce::AffineTransform::translation (fr, 0.0f));
            const auto core = bypassed ? dim : electric;
            lg.setColour (core.withAlpha (0.16f));
            lg.strokePath (out, juce::PathStrokeType (sw + 5.0f));
            lg.setColour (core);
            lg.strokePath (out, juce::PathStrokeType (sw));
        }
    }

    if (! post)
        return;

    // Post-traitement en pixels : paliers de couleur avec tramage ordonne (Bayer 4x4,
    // comme un vieil ecran 8 bits) + decalage RVB (glitch)
    static const int bayer[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    uint8_t lut[16][256];
    for (int b = 0; b < 16; ++b)
    {
        const float t = (((float) b + 0.5f) / 16.0f - 0.5f) * 0.6f;   // tramage partiel : le tres sombre reste noir
        for (int v = 0; v < 256; ++v)
        {
            if (! posterize) { lut[b][v] = (uint8_t) v; continue; }
            const float q = juce::jlimit (0.0f, (float) (levels - 1), std::floor ((float) v / 255.0f * (float) (levels - 1) + 0.5f + t));
            lut[b][v] = (uint8_t) juce::roundToInt (q / (float) (levels - 1) * 255.0f);
        }
    }

    const int shift = glitch ? juce::jmax (1, juce::roundToInt (jitter * 3.0f)) : 0;
    juce::Image::BitmapData bd (layer, juce::Image::BitmapData::readWrite);
    std::vector<juce::PixelARGB> row ((size_t) lw);
    for (int y = 0; y < lh; ++y)
    {
        for (int x = 0; x < lw; ++x)
            row[(size_t) x] = *reinterpret_cast<juce::PixelARGB*> (bd.getPixelPointer (x, y));

        // Quelques lignes "dechirees" quand le Jitter est fort
        const int tear = glitch && rng.nextFloat() < jitter * 0.03f ? rng.nextInt ({ -1, 2 }) * juce::roundToInt (jitter * 10.0f) : 0;
        for (int x = 0; x < lw; ++x)
        {
            const int xs = juce::jlimit (0, lw - 1, x + tear);
            const auto& c  = row[(size_t) xs];
            const auto& cr = row[(size_t) juce::jlimit (0, lw - 1, xs + shift)];
            const auto& cb = row[(size_t) juce::jlimit (0, lw - 1, xs - shift)];
            auto* d = reinterpret_cast<juce::PixelARGB*> (bd.getPixelPointer (x, y));
            const auto* l = lut[bayer[y & 3][x & 3]];
            d->setARGB (255, l[cr.getRed()], l[c.getGreen()], l[cb.getBlue()]);
        }
    }
}

void CCBCrushPad::paint (juce::Graphics& g)
{
    using namespace colours;
    const auto p = plot();
    g.fillAll (background);

    const float physScale = juce::jmax (0.5f, g.getInternalContext().getPhysicalPixelScaleFactor());
    renderLayer (physScale);

    const float degRate = juce::jlimit (0.0f, 1.0f, std::log (16000.0f / juce::jmax (minRate, effRate)) / std::log (16000.0f / minRate));
    const float degBits = juce::jlimit (0.0f, 1.0f, (16.0f - effBits) / 15.0f);
    const bool pixelated = layer.getWidth() < (int) (p.getWidth() * physScale * 0.9f);
    g.setImageResamplingQuality (pixelated ? juce::Graphics::lowResamplingQuality : juce::Graphics::mediumResamplingQuality);
    g.drawImage (layer, p, juce::RectanglePlacement::stretchToFit);

    // Lignes de balayage (plus marquees quand l'ecran se degrade) et vignettage :
    // un voile mis en cache, redessine seulement si la taille ou l'intensite change
    {
        const float scan = 0.10f + 0.32f * juce::jmax (degRate, degBits);
        const int ow = juce::roundToInt (p.getWidth() * physScale), oh = juce::roundToInt (p.getHeight() * physScale);
        const juce::String key = juce::String (ow) + "x" + juce::String (oh) + "/" + juce::String (juce::roundToInt (scan * 50.0f));
        if (key != overlayKey && ow > 0 && oh > 0)
        {
            overlayKey = key;
            overlay = juce::Image (juce::Image::ARGB, ow, oh, true);
            juce::Graphics og (overlay);
            og.addTransform (juce::AffineTransform::scale (physScale));
            const juce::Rectangle<float> r (0.0f, 0.0f, p.getWidth(), p.getHeight());
            og.setColour (juce::Colours::black.withAlpha ((float) juce::roundToInt (scan * 50.0f) / 50.0f));
            for (float y = 0.0f; y < r.getBottom(); y += 3.0f)
                og.fillRect (0.0f, y, r.getWidth(), 1.0f);
            juce::ColourGradient vig (juce::Colours::transparentBlack, r.getCentreX(), r.getCentreY(),
                                      juce::Colours::black.withAlpha (0.45f), 0.0f, 0.0f, true);
            og.setGradientFill (vig);
            og.fillRect (r);
        }
        g.drawImage (overlay, p);
    }

    // Graduations discretes sur les bords
    g.setFont (CCBLookAndFeel::monoFont (12.0f));
    g.setColour (dim.withAlpha (0.85f));
    for (float hz : { 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f, 50000.0f, 100000.0f })
        if (hz < maxRate() * 0.9f)
            g.drawText (rateLabel (hz), juce::Rectangle<float> (rateToX (hz) - 30.0f, p.getBottom() - 18.0f, 60.0f, 14.0f),
                        juce::Justification::centred);
    g.drawText (rateLabel (maxRate()) + " max", juce::Rectangle<float> (p.getRight() - 96.0f, p.getBottom() - 18.0f, 90.0f, 14.0f),
                juce::Justification::centredRight);
    g.drawText ("200", juce::Rectangle<float> (p.getX() + 6.0f, p.getBottom() - 18.0f, 40.0f, 14.0f), juce::Justification::centredLeft);
    for (float b : { 4.0f, 8.0f, 12.0f, 16.0f, 20.0f, 24.0f })
        g.drawText (juce::String ((int) b) + " bit", juce::Rectangle<float> (p.getX() + 6.0f, bitsToY (b) - (b >= 24.0f ? 0.0f : 15.0f) + 2.0f, 60.0f, 13.0f),
                    juce::Justification::centredLeft);
    g.setColour (dim.withAlpha (0.6f));
    g.drawText ("RATE  >", juce::Rectangle<float> (p.getCentreX() - 60.0f, p.getBottom() - 34.0f, 120.0f, 14.0f), juce::Justification::centred);

    // Point regle, point fantome (position effective) et fil neon
    const juce::Point<float> set (rateToX (juce::jmin (rate, maxRate())), bitsToY (bits));
    const juce::Point<float> eff (rateToX (effRate), bitsToY (effBits));
    const auto setT = set + tremble;
    const auto effT = eff + tremble * 1.6f;
    const bool showGhost = wander > 0.001f && set.getDistanceFrom (eff) > 0.8f;
    const juce::Colour core = bypassed ? dim : electric;

    // Reticule tres discret
    g.setColour (core.withAlpha (0.08f));
    g.fillRect (p.getX(), setT.y, p.getWidth(), 1.0f);
    g.fillRect (setT.x, p.getY(), 1.0f, p.getHeight());

    if (showGhost)
    {
        juce::Path wire;
        wire.startNewSubPath (setT);
        wire.lineTo (effT);
        CCBLookAndFeel::strokeGlow (g, wire, core.withAlpha (0.8f), 1.0f, 0.6f);
        g.setColour (fringeRed.withAlpha (0.6f));
        g.drawEllipse (effT.x - 6.5f - 1.2f, effT.y - 6.5f, 13.0f, 13.0f, 1.2f);
        g.setColour (fringeBlue.withAlpha (0.6f));
        g.drawEllipse (effT.x - 6.5f + 1.2f, effT.y - 6.5f, 13.0f, 13.0f, 1.2f);
        g.setColour (core.withAlpha (0.85f));
        g.drawEllipse (effT.x - 6.5f, effT.y - 6.5f, 13.0f, 13.0f, 1.2f);
    }

    const bool active = dragging || hovering;
    for (int i = 4; i >= 1; --i)
    {
        const float rr = 9.0f + (float) i * (active ? 5.0f : 4.0f);
        g.setColour (core.withAlpha (0.045f * (float) (5 - i)));
        g.fillEllipse (setT.x - rr, setT.y - rr, rr * 2.0f, rr * 2.0f);
    }
    g.setColour (fringeRed.withAlpha (0.7f));
    g.drawEllipse (setT.x - 9.0f - 1.5f, setT.y - 9.0f, 18.0f, 18.0f, 1.6f);
    g.setColour (fringeBlue.withAlpha (0.7f));
    g.drawEllipse (setT.x - 9.0f + 1.5f, setT.y - 9.0f, 18.0f, 18.0f, 1.6f);
    g.setColour (core);
    g.drawEllipse (setT.x - 9.0f, setT.y - 9.0f, 18.0f, 18.0f, 2.0f);
    g.fillEllipse (setT.x - 3.5f, setT.y - 3.5f, 7.0f, 7.0f);

    // Valeur au survol et pendant le reglage
    auto bubble = [&] (juce::Point<float> at, const juce::String& txt, juce::Colour c)
    {
        g.setFont (CCBLookAndFeel::monoFont (15.0f));
        const float tw = (float) juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), txt) + 16.0f;
        auto box = juce::Rectangle<float> (at.x + 16.0f, at.y - 34.0f, tw, 22.0f);
        if (box.getRight() > p.getRight() - 4.0f) box.setX (at.x - 16.0f - tw);
        if (box.getY() < p.getY() + 4.0f) box.setY (at.y + 14.0f);
        g.setColour (juce::Colour (0xe0090a0e));
        g.fillRoundedRectangle (box, 3.0f);
        g.setColour (c.withAlpha (0.5f));
        g.drawRoundedRectangle (box, 3.0f, 1.0f);
        g.setColour (c);
        g.drawText (txt, box, juce::Justification::centred);
    };
    const auto rateTxt = [this] (float hz) { return hz >= maxRate() * 0.999f ? juce::String ("MAX") : rateValue (hz); };
    if (dragging)
        bubble (set, juce::String (bits, 1) + " bit  " + fr ("\xc2\xb7") + "  " + rateTxt (juce::jmin (rate, maxRate())) + (fine ? "  (fin)" : ""), electric);
    else if (hovering && hoverPos.getDistanceFrom (set) > 14.0f)
        bubble (hoverPos, juce::String (yToBits (hoverPos.y), 1) + " bit  " + fr ("\xc2\xb7") + "  " + rateTxt (xToRate (hoverPos.x)), dim);
    else if (hovering)
        bubble (set, juce::String (bits, 1) + " bit  " + fr ("\xc2\xb7") + "  " + rateTxt (juce::jmin (rate, maxRate())), electric);

    if (bypassed)
    {
        g.setColour (magenta);
        g.setFont (CCBLookAndFeel::titleFont (16.0f));
        g.drawText ("BYPASS", p.reduced (14.0f).removeFromTop (20.0f), juce::Justification::centredLeft);
    }

    // Cadre
    g.setColour (panelEdge);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), metrics::corner, 1.0f);
}

//==============================================================================
void CCBCrushPad::setFromPoint (juce::Point<float> pos)
{
    bitsAttachment->setValueAsPartOfGesture (yToBits (pos.y));
    rateAttachment->setValueAsPartOfGesture (xToRate (pos.x));
}

void CCBCrushPad::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        return;
    dragging = true;
    fine = e.mods.isShiftDown();
    bitsAttachment->beginGesture();
    rateAttachment->beginGesture();
    if (! fine)
        setFromPoint (e.position);
    dragStart = e.position;
    dragStartBits = bits;
    dragStartLogRate = std::log (juce::jlimit (minRate, maxRate(), rate));
    repaint();
}

void CCBCrushPad::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging)
        return;
    const bool f = e.mods.isShiftDown();
    if (f != fine)
    {
        // Changement de precision en cours de geste : on repart d'ici, sans saut
        fine = f;
        dragStart = e.position;
        dragStartBits = bits;
        dragStartLogRate = std::log (juce::jlimit (minRate, maxRate(), rate));
    }
    const auto p = plot();
    const float k = fine ? 0.12f : 1.0f;
    const float b = juce::jlimit (minBits, maxBits, dragStartBits + (dragStart.y - e.position.y) / p.getHeight() * (maxBits - minBits) * k);
    const float lr = juce::jlimit (std::log (minRate), std::log (maxRate()),
                                   dragStartLogRate + (e.position.x - dragStart.x) / p.getWidth() * std::log (maxRate() / minRate) * k);
    bitsAttachment->setValueAsPartOfGesture (b);
    rateAttachment->setValueAsPartOfGesture (std::exp (lr));
    hoverPos = e.position;
}

void CCBCrushPad::mouseUp (const juce::MouseEvent&)
{
    if (! dragging)
        return;
    dragging = false;
    bitsAttachment->endGesture();
    rateAttachment->endGesture();
    repaint();
}

void CCBCrushPad::mouseDoubleClick (const juce::MouseEvent&)
{
    bitsAttachment->setValueAsCompleteGesture (bitsParam->convertFrom0to1 (bitsParam->getDefaultValue()));
    rateAttachment->setValueAsCompleteGesture (rateParam->convertFrom0to1 (rateParam->getDefaultValue()));
}

void CCBCrushPad::mouseMove (const juce::MouseEvent& e)
{
    hovering = true;
    hoverPos = e.position;
}

void CCBCrushPad::mouseExit (const juce::MouseEvent&)
{
    hovering = false;
    repaint();
}

//==============================================================================
void drawCrushModeIcon (juce::Graphics& g, int i, juce::Rectangle<float> r, juce::Colour c)
{
    juce::Path p;
    if (i == 0)
    {
        // Escalier regulier
        const int steps = 5;
        const float sw = r.getWidth() / (float) steps, sh = r.getHeight() / (float) steps;
        p.startNewSubPath (r.getX(), r.getBottom());
        for (int s = 0; s < steps; ++s)
        {
            const float y = r.getBottom() - sh * (float) (s + 1);
            p.lineTo (r.getX() + sw * (float) s, y);
            p.lineTo (r.getX() + sw * (float) (s + 1), y);
        }
    }
    else if (i == 1)
    {
        // Courbe logarithmique en paliers : fins pres du centre, larges aux bords
        const float cx = r.getCentreX(), cy = r.getCentreY();
        p.startNewSubPath (r.getX(), r.getBottom());
        const int steps = 10;
        for (int s = 0; s <= steps; ++s)
        {
            const float t = -1.0f + 2.0f * (float) s / (float) steps;
            const float yv = (t < 0.0f ? -1.0f : 1.0f) * std::log1p (40.0f * std::abs (t)) / std::log1p (40.0f);
            const float x = cx + t * r.getWidth() * 0.5f;
            const float y = cy - yv * r.getHeight() * 0.5f;
            p.lineTo (x, p.getCurrentPosition().y);
            p.lineTo (x, y);
        }
    }
    else
    {
        // Cartouche de vieux sampler : boitier a encoches et "12"
        auto b = r.reduced (r.getWidth() * 0.08f, r.getHeight() * 0.05f);
        p.addRoundedRectangle (b, 2.5f);
        for (int k = 0; k < 4; ++k)
        {
            const float x = b.getX() + b.getWidth() * (0.2f + 0.2f * (float) k);
            p.startNewSubPath (x, b.getBottom());
            p.lineTo (x, b.getBottom() - b.getHeight() * 0.18f);
        }
        CCBLookAndFeel::strokeGlow (g, p, c, 1.6f, 0.7f);
        g.setColour (c);
        g.setFont (CCBLookAndFeel::titleFont (r.getHeight() * 0.48f));
        g.drawText ("12", b.withTrimmedBottom (b.getHeight() * 0.2f), juce::Justification::centred);
        return;
    }
    CCBLookAndFeel::strokeGlow (g, p, c, 1.6f, 0.7f);
}

} // namespace ccb
