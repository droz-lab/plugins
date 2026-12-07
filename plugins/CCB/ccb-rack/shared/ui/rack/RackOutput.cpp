#include "RackOutput.h"

namespace ccb
{

namespace
{
    namespace col = colours;
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    // Palette "liminale" : bleu brouillard, givre, lilas pale et un rose lointain
    const juce::Colour haze  { 0xff8ccaff };   // = fogBlue
    const juce::Colour frost { 0xffe2f3ff };
    const juce::Colour lilac { 0xffc9b8ff };   // = coralThin
    const juce::Colour dusk  { 0xffff7fbf };
    const juce::Colour night { 0xff05070d };

    void nightBackground (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0a0e1c), r.getX(), r.getY(),
                                                 night, r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.0f);
        // lignes de balayage tres discretes
        g.setColour (juce::Colours::white.withAlpha (0.018f));
        for (float y = r.getY() + 1.0f; y < r.getBottom(); y += 3.0f)
            g.fillRect (r.getX() + 2.0f, y, r.getWidth() - 4.0f, 1.0f);
        g.setColour (col::panelEdge.withAlpha (0.8f));
        g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
    }
}

//==============================================================================
RackOutputAnalyzer::RackOutputAnalyzer (StereoTap& t, std::function<double()> hostRate)
    : tap (t),
      spectrum ([this] (float* d, int n)
                {
                    const int k = juce::jmin (n, monoReady);
                    std::copy (mono.begin(), mono.begin() + k, d);
                    monoReady = 0;
                    return k;
                }, std::move (hostRate))
{
    left.assign (1 << 14, 0.0f);
    right.assign (1 << 14, 0.0f);
    mono.assign (1 << 14, 0.0f);
    setInterceptsMouseClicks (true, false);
    setTooltip (fr ("Sortie du rack : le spectre (et la trace lente des pics), puis la corrélation stéréo "
                    "(+1 = mono, 0 = très large, en dessous de 0 = problème de phase, ça vire au rose)."));
}

void RackOutputAnalyzer::resized()
{
}

juce::Rectangle<float> RackOutputAnalyzer::spectrumArea() const
{
    // Le spectre occupe tout, sauf la barre de correlation en bas (plus de goniometre)
    return getLocalBounds().toFloat().withTrimmedBottom (16.0f);
}

juce::Rectangle<float> RackOutputAnalyzer::scopeArea() const
{
    return {};
}

juce::Rectangle<float> RackOutputAnalyzer::barArea() const
{
    return getLocalBounds().toFloat().removeFromBottom (12.0f);
}

void RackOutputAnalyzer::tick()
{
    const int n = tap.read (left.data(), right.data(), (int) left.size());
    drift += 0.004f;
    if (n > 0)
    {
        for (int i = 0; i < n; ++i) mono[(size_t) i] = 0.5f * (left[(size_t) i] + right[(size_t) i]);
        monoReady = n;

        double lr = 0.0, ll = 0.0, rr = 0.0;
        float pk = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float l = left[(size_t) i], r = right[(size_t) i];
            lr += l * r; ll += l * l; rr += r * r;
            pk = juce::jmax (pk, std::abs (l), std::abs (r));
        }
        if (ll + rr > 1.0e-9)
        {
            const float c = (float) (lr / std::sqrt (juce::jmax (1.0e-12, ll * rr)));
            correlation += (juce::jlimit (-1.0f, 1.0f, c) - correlation) * 0.15f;
        }
        // Echelle automatique lente : le nuage occupe l'ecran sans sauter
        const float target = pk > 1.0e-4f ? 0.9f / pk : 4.0f;
        scale += (juce::jlimit (0.7f, 60.0f, target) - scale) * 0.05f;

        // Goniometre : fondu des traces anciennes, puis les nouveaux points
        if (trails.isValid())
        {
            juce::Graphics g (trails);
            g.setColour (night.withAlpha (0.08f));
            g.fillAll();
            const float w = (float) trails.getWidth(), h = (float) trails.getHeight();
            const float cx = w * 0.5f, cy = h * 0.5f, k = juce::jmin (w, h) * 0.5f * scale * 0.7071f;
            const int stride = juce::jmax (1, n / 900);
            for (int i = 0; i < n; i += stride)
            {
                const float l = left[(size_t) i], r = right[(size_t) i];
                const float x = cx + (r - l) * k, y = cy - (l + r) * k;
                const float tone = juce::jlimit (0.0f, 1.0f, std::abs (r - l) / (std::abs (l + r) + 1.0e-4f));
                const auto c = haze.interpolatedWith (lilac, tone);
                g.setColour (c.withAlpha (0.16f));
                g.fillEllipse (x - 2.5f, y - 2.5f, 5.0f, 5.0f);
                g.setColour (c.interpolatedWith (frost, 0.3f).withAlpha (0.85f));
                g.fillRect (x - 0.7f, y - 0.7f, 1.4f, 1.4f);
            }
        }
    }
    else
    {
        if (trails.isValid())
        {
            juce::Graphics g (trails);
            g.setColour (night.withAlpha (0.08f));
            g.fillAll();
        }
    }
    spectrum.update();
    repaint();
}

void RackOutputAnalyzer::paint (juce::Graphics& g)
{
    paintSpectrum (g, spectrumArea());
    paintBar (g, barArea());
}

void RackOutputAnalyzer::paintSpectrum (juce::Graphics& g, juce::Rectangle<float> r)
{
    nightBackground (g, r);
    auto p = r.reduced (4.0f, 6.0f);
    constexpr float lo = 30.0f, hi = 18000.0f, floorDb = -90.0f, topDb = 0.0f;

    // horizon : une ligne a -30 dB, a peine la
    g.setColour (lilac.withAlpha (0.06f));
    g.fillRect (p.getX(), p.getY() + p.getHeight() * 0.33f, p.getWidth(), 1.0f);

    if (! spectrum.hasData())
        return;

    // Trainee des pics : un fil tres pale qui s'efface lentement
    auto peaks = spectrum.path (p, lo, hi, floorDb, topDb, true, 2.0f);
    g.setColour (lilac.withAlpha (0.22f));
    g.strokePath (peaks, juce::PathStrokeType (0.8f));

    // Le spectre : brume en dessous, trait neon en degrade bleu -> rose lointain
    auto line = spectrum.path (p, lo, hi, floorDb, topDb, false, 2.0f);
    juce::Path fill (line);
    fill.lineTo (p.getRight(), p.getBottom());
    fill.lineTo (p.getX(), p.getBottom());
    fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (haze.withAlpha (0.20f), 0.0f, p.getY(), haze.withAlpha (0.0f), 0.0f, p.getBottom(), false));
    g.fillPath (fill);

    juce::ColourGradient neon (haze, p.getX(), 0.0f, dusk.withMultipliedSaturation (0.7f), p.getRight(), 0.0f, false);
    neon.addColour (0.55, lilac);
    for (auto [w, a] : { std::pair<float, float> { 6.0f, 0.06f }, { 3.0f, 0.14f }, { 1.2f, 0.95f } })
    {
        auto grad = neon;
        for (int i = 0; i < grad.getNumColours(); ++i) grad.setColour (i, grad.getColour (i).withAlpha (a));
        g.setGradientFill (grad);
        g.strokePath (line, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (frost.withAlpha (0.35f));
    g.setFont (CCBLookAndFeel::monoFont (9.5f));
    g.drawText ("OUT", r.reduced (5.0f, 3.0f), juce::Justification::topLeft);
}

void RackOutputAnalyzer::paintScope (juce::Graphics& g, juce::Rectangle<float> r)
{
    nightBackground (g, r);
    // croix tres discrete (L / R en diagonale, centre)
    const auto c = r.getCentre();
    const float k = juce::jmin (r.getWidth(), r.getHeight()) * 0.45f;
    g.setColour (lilac.withAlpha (0.08f));
    g.drawLine (c.x - k, c.y - k, c.x + k, c.y + k, 1.0f);
    g.drawLine (c.x + k, c.y - k, c.x - k, c.y + k, 1.0f);
    g.setColour (haze.withAlpha (0.05f));
    g.drawEllipse (juce::Rectangle<float> (k * 1.6f, k * 1.6f).withCentre (c), 1.0f);
    if (trails.isValid())
        g.drawImage (trails, r, juce::RectanglePlacement::stretchToFit);
    // un halo qui respire tres lentement : l'ecran "vit" meme dans le silence
    const float breath = 0.03f + 0.02f * std::sin (drift * 6.2832f);
    g.setGradientFill (juce::ColourGradient (haze.withAlpha (breath), c.x, c.y, haze.withAlpha (0.0f), c.x + k, c.y, true));
    g.fillEllipse (juce::Rectangle<float> (k * 2.0f, k * 2.0f).withCentre (c));
    g.setColour (frost.withAlpha (0.35f));
    g.setFont (CCBLookAndFeel::monoFont (9.5f));
    g.drawText ("L", r.reduced (5.0f, 3.0f), juce::Justification::topLeft);
    g.drawText ("R", r.reduced (5.0f, 3.0f), juce::Justification::topRight);
}

void RackOutputAnalyzer::paintBar (juce::Graphics& g, juce::Rectangle<float> r)
{
    auto track = r.reduced (2.0f, 4.0f);
    g.setColour (col::line.withAlpha (0.5f));
    g.fillRoundedRectangle (track, 2.0f);
    g.setColour (lilac.withAlpha (0.25f));
    g.fillRect (track.getCentreX() - 0.5f, r.getY(), 1.0f, r.getHeight());
    const float x = track.getCentreX() + correlation * track.getWidth() * 0.5f;
    const auto c = correlation < 0.0f ? dusk : haze.interpolatedWith (frost, juce::jmax (0.0f, correlation));
    const float from = juce::jmin (x, track.getCentreX()), to = juce::jmax (x, track.getCentreX());
    g.setColour (c.withAlpha (0.35f));
    g.fillRoundedRectangle (juce::Rectangle<float> (from, track.getY(), juce::jmax (1.0f, to - from), track.getHeight()), 2.0f);
    g.setColour (c.withAlpha (0.25f));
    g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ x, r.getCentreY() }));
    g.setColour (c);
    g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ x, r.getCentreY() }));
}

//==============================================================================
RackTiltPad::RackTiltPad (juce::AudioProcessorValueTreeState& state, const juce::String& id) : param (state.getParameter (id))
{
    jassert (param != nullptr);
    attachment = std::make_unique<juce::ParameterAttachment> (*param, [this] (float) { repaint(); });
    attachment->sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    setTooltip (fr ("Tilt de sortie : glisser vers le haut = plus brillant, vers le bas = plus sombre (±6 dB, pivot 800 Hz). "
                    "Molette aussi, Maj = fin, double-clic = 0."));
}

void RackTiltPad::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    nightBackground (g, r);
    const float v = param->convertFrom0to1 (param->getValue());          // -6..+6
    const float t = v / 6.0f;
    const auto c = r.getCentre();
    const float half = r.getWidth() * 0.38f;
    const float ang = t * 0.42f;
    const juce::Point<float> a (c.x - half * std::cos (ang), c.y + half * std::sin (ang));
    const juce::Point<float> b (c.x + half * std::cos (ang), c.y - half * std::sin (ang));

    // repere horizontal fantome
    g.setColour (lilac.withAlpha (0.10f));
    g.drawLine (c.x - half, c.y, c.x + half, c.y, 1.0f);
    // le trait qui pivote, sombre a gauche (graves), lumineux a droite (aigus)
    juce::Path p;
    p.startNewSubPath (a);
    p.lineTo (b);
    const bool hot = isMouseOverOrDragging();
    const auto warm = haze.interpolatedWith (dusk, juce::jmax (0.0f, -t));
    const auto cool = haze.interpolatedWith (frost, juce::jmax (0.0f, t));
    juce::ColourGradient grad (warm, a.x, a.y, cool, b.x, b.y, false);
    for (auto [w, al] : { std::pair<float, float> { 6.0f, 0.08f }, { 3.0f, 0.18f }, { 1.4f, hot ? 1.0f : 0.85f } })
    {
        auto gg = grad;
        for (int i = 0; i < gg.getNumColours(); ++i) gg.setColour (i, gg.getColour (i).withAlpha (al));
        g.setGradientFill (gg);
        g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (frost);
    g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (c));

    g.setFont (CCBLookAndFeel::monoFont (9.5f));
    g.setColour (frost.withAlpha (0.35f));
    g.drawText ("TILT", r.reduced (5.0f, 3.0f), juce::Justification::topLeft);
    g.setColour (std::abs (v) < 0.05f ? frost.withAlpha (0.35f) : cool.interpolatedWith (warm, 0.5f));
    g.drawText (param->getCurrentValueAsText(), r.reduced (5.0f, 3.0f), juce::Justification::bottomRight);
}

void RackTiltPad::mouseDown (const juce::MouseEvent& e)
{
    dragging = true;
    startValue = param->getValue();
    lastY = e.position.y;
    param->beginChangeGesture();
}

void RackTiltPad::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const float sens = e.mods.isShiftDown() ? 700.0f : 140.0f;
    startValue = juce::jlimit (0.0f, 1.0f, startValue - (e.position.y - lastY) / sens);
    lastY = e.position.y;
    param->setValueNotifyingHost (startValue);
}

void RackTiltPad::mouseUp (const juce::MouseEvent&)
{
    if (dragging) param->endChangeGesture();
    dragging = false;
}

void RackTiltPad::mouseDoubleClick (const juce::MouseEvent&)
{
    param->beginChangeGesture();
    param->setValueNotifyingHost (param->getDefaultValue());
    param->endChangeGesture();
}

void RackTiltPad::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const float d = (w.isReversed ? -1.0f : 1.0f) * w.deltaY * (e.mods.isShiftDown() ? 0.02f : 0.08f);
    param->beginChangeGesture();
    param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, param->getValue() + d));
    param->endChangeGesture();
}

} // namespace ccb
