#include "RackScreens.h"
#include "ui/panels/CompScreen.h"

namespace ccb
{

namespace
{
    namespace col = colours;
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    float raw (juce::AudioProcessorValueTreeState& s, const juce::String& id)
    {
        if (auto* v = s.getRawParameterValue (id)) return v->load();
        return 0.0f;
    }
    juce::RangedAudioParameter* prm (juce::AudioProcessorValueTreeState& s, const juce::String& id) { return s.getParameter (id); }

    constexpr float fLo = 20.0f, fHi = 20000.0f;
    constexpr float filtLo = 10.0f, filtHi = 22000.0f;    // axe du Filter : le coupe-bas descend a 10 Hz
    float freqUnit (float hz) { return std::log (juce::jmax (1.0f, hz) / fLo) / std::log (fHi / fLo); }
    float unitFreq (float u)  { return fLo * std::pow (fHi / fLo, u); }

    /** Grille discrete : quelques lignes verticales et horizontales. */
    void grid (juce::Graphics& g, juce::Rectangle<float> p, int nx, int ny)
    {
        g.setColour (col::line.withAlpha (0.35f));
        for (int i = 1; i < nx; ++i) g.fillRect (p.getX() + p.getWidth() * (float) i / (float) nx, p.getY(), 1.0f, p.getHeight());
        for (int i = 1; i < ny; ++i) g.fillRect (p.getX(), p.getY() + p.getHeight() * (float) i / (float) ny, p.getWidth(), 1.0f);
    }

    void frequencyGrid (juce::Graphics& g, juce::Rectangle<float> p, float lo = fLo, float hi = fHi)
    {
        g.setColour (col::line.withAlpha (0.35f));
        for (float f : { 100.0f, 1000.0f, 10000.0f })
            g.fillRect (p.getX() + std::log (f / lo) / std::log (hi / lo) * p.getWidth(), p.getY(), 1.0f, p.getHeight());
    }

    /** Spectre en fond : voile tres discret + contour fin. */
    void drawSpectrum (juce::Graphics& g, const RackSpectrum& sp, juce::Rectangle<float> p, float lo, float hi, juce::Colour c)
    {
        if (! sp.hasData()) return;
        auto line = sp.path (p, lo, hi, -96.0f, 6.0f, false, 2.0f);
        juce::Path fill (line);
        fill.lineTo (p.getRight(), p.getBottom());
        fill.lineTo (p.getX(), p.getBottom());
        fill.closeSubPath();
        g.setColour (c.withAlpha (0.09f));
        g.fillPath (fill);
        g.setColour (c.withAlpha (0.28f));
        g.strokePath (line, juce::PathStrokeType (1.0f));
    }

    void fillUnder (juce::Graphics& g, const juce::Path& curve, juce::Rectangle<float> p, juce::Colour c)
    {
        juce::Path fill (curve);
        fill.lineTo (p.getRight(), p.getBottom());
        fill.lineTo (p.getX(), p.getBottom());
        fill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (c.withAlpha (0.22f), 0.0f, p.getY(), c.withAlpha (0.0f), 0.0f, p.getBottom(), false));
        g.fillPath (fill);
    }
}

//==============================================================================
FilterMiniScreen::FilterMiniScreen (juce::AudioProcessorValueTreeState& s, FilterProcessor& f, std::function<double()> hostRate)
    : RackScreen (rackAccent (RackSlot::filter)), state (s),
      spectrum ([&f] (float* d, int n) { return f.readAnalyzer (d, n); }, std::move (hostRate))
{
    using IDs = FilterProcessor::IDs;
    Handle hp;
    hp.x = logAxis (prm (s, IDs::hpFreq), filtLo, filtHi, "HP");
    hp.y = linearAxis (prm (s, IDs::hpRes), "Res");
    hp.wheel = linearAxis (prm (s, IDs::hpSlope), "Pente");
    hp.label = "HP";
    hp.enabled = [&s] { return raw (s, IDs::hpOn) > 0.5f; };
    addHandle (hp);
    Handle lp;
    lp.x = logAxis (prm (s, IDs::lpFreq), filtLo, filtHi, "LP");
    lp.y = linearAxis (prm (s, IDs::lpRes), "Res");
    lp.wheel = linearAxis (prm (s, IDs::lpSlope), "Pente");
    lp.label = "LP";
    lp.enabled = [&s] { return raw (s, IDs::lpOn) > 0.5f; };
    addHandle (lp);
    setTooltip (fr ("Points HP et LP : gauche / droite = fréquence, haut / bas = résonance, molette ou Alt + haut / bas = pente. "
                    "Maj = fin, double-clic = défaut. En fond : le spectre de la sortie."));
}

void FilterMiniScreen::paintContent (juce::Graphics& g, juce::Rectangle<float> p)
{
    using IDs = FilterProcessor::IDs;
    frequencyGrid (g, p, filtLo, filtHi);
    drawSpectrum (g, spectrum, p, filtLo, filtHi, col::acid);
    const bool hpOn = raw (state, IDs::hpOn) > 0.5f, lpOn = raw (state, IDs::lpOn) > 0.5f;
    // Courbe reelle : l'Amount du module (et l'Amount general) aplatit les pentes
    const float k = juce::jlimit (0.0f, 1.0f, raw (state, RackEngine::moduleAmountID (RackSlot::filter)) * 0.01f)
                  * juce::jlimit (0.0f, 1.0f, raw (state, RackEngine::IDs::amount) * 0.01f);
    FilterProcessor::Settings eff;
    eff.hpFreq = raw (state, IDs::hpFreq); eff.hpRes = raw (state, IDs::hpRes) * 0.01f; eff.hpSlope = raw (state, IDs::hpSlope);
    eff.lpFreq = raw (state, IDs::lpFreq); eff.lpRes = raw (state, IDs::lpRes) * 0.01f; eff.lpSlope = raw (state, IDs::lpSlope);
    if (k < 0.9999f) FilterProcessor::applyIntensity (eff, k);
    const bool flat = k < 0.001f;
    const double hpF = eff.hpFreq, lpF = eff.lpFreq, hpR = eff.hpRes, lpR = eff.lpRes;
    const double hpS = eff.hpSlope, lpS = eff.lpSlope, rc = raw (state, IDs::resComp) * 0.01;
    auto yOf = [p] (double db) { return p.getY() + (float) (12.0 - juce::jlimit (-48.0, 12.0, db)) / 48.0f * p.getHeight(); };
    juce::Path c;
    const int n = juce::jmax (40, (int) p.getWidth());
    for (int i = 0; i <= n; ++i)
    {
        const float u = (float) i / (float) n;
        const double f = filtLo * std::pow (filtHi / filtLo, u);
        double mag = 1.0;
        if (hpOn && ! flat) mag *= filtermath::magnitude (true, f, hpF, hpS, hpR, rc, 0.0);
        if (lpOn && ! flat) mag *= filtermath::magnitude (false, f, lpF, lpS, lpR, rc, 0.0);
        const float y = yOf (20.0 * std::log10 (juce::jmax (1.0e-6, mag)));
        if (i == 0) c.startNewSubPath (p.getX(), y); else c.lineTo (p.getX() + u * p.getWidth(), y);
    }
    fillUnder (g, c, p, accent);
    CCBLookAndFeel::strokeGlow (g, c, accent, 1.8f, 0.6f);
}

//==============================================================================
CompMiniScreen::CompMiniScreen (juce::AudioProcessorValueTreeState& s, const CompProcessor& c)
    : RackScreen (rackAccent (RackSlot::comp)), state (s), comp (c)
{
    using IDs = CompProcessor::IDs;
    // Point du coude : gauche / droite = Threshold (axe d'entree de l'ecran, -60..0 dB)
    Handle thrH;
    thrH.x = linearAxis (prm (s, IDs::threshold), "Thr");
    addHandle (thrH);
    // Point au bout de la courbe : haut / bas = Ratio. L'axe est la sortie a 0 dB d'entree,
    // le point suit donc la souris (vers le bas = plus de compression).
    Handle ratH;
    auto* ratio = prm (s, IDs::ratio);
    ratH.y.param = ratio;
    ratH.y.name = "Ratio";
    auto* st = &s;
    auto settings = [st] (int& mode, float& thr, float& knee, bool& abm)
    {
        mode = juce::roundToInt (raw (*st, IDs::mode));
        thr = raw (*st, IDs::threshold);
        knee = raw (*st, IDs::knee);
        abm = mode == 2 && raw (*st, IDs::allButtons) > 0.5f;
    };
    ratH.y.toUnit = [settings] (float r)
    {
        int mode; float thr, knee; bool abm;
        settings (mode, thr, knee, abm);
        return (CompScreen::staticOut (mode, 0.0f, thr, r, knee, abm) + 60.0f) / 60.0f;
    };
    ratH.y.fromUnit = [settings, ratio] (float u)
    {
        int mode; float thr, knee; bool abm;
        settings (mode, thr, knee, abm);
        const float v = CompScreen::ratioForOutput (*ratio, mode, 0.0f, u * 60.0f - 60.0f, thr, knee, abm);
        return mode == 2 ? comp::fetRatioStep (v) : v;
    };
    addHandle (ratH);
    setTooltip (fr ("Point du coude : gauche / droite = Threshold. Point au bout de la courbe : haut / bas = Ratio "
                    "(vers le bas = plus de compression). Le point blanc glisse sur la courbe au niveau du signal ; "
                    "la barre de droite montre la réduction de gain."));
}

juce::Rectangle<float> CompMiniScreen::plotArea() const
{
    return getLocalBounds().toFloat().reduced (8.0f).withTrimmedRight (14.0f);
}

void CompMiniScreen::refresh()
{
    const float gr = comp.getGainReductionDb();
    grShown = gr > grShown ? gr : grShown + (gr - grShown) * 0.25f;
    levelShown = CompScreen::smoothLevel (levelShown, comp.getInputLevelDb());
    repaint();
}

void CompMiniScreen::paintContent (juce::Graphics& g, juce::Rectangle<float> p)
{
    using IDs = CompProcessor::IDs;
    grid (g, p, 4, 4);
    const int mode = juce::roundToInt (raw (state, IDs::mode));
    const float thr = raw (state, IDs::threshold), ratio = raw (state, IDs::ratio), knee = raw (state, IDs::knee);
    const bool abm = mode == 2 && raw (state, IDs::allButtons) > 0.5f;
    auto xOf = [p] (float db) { return p.getX() + (db + 60.0f) / 60.0f * p.getWidth(); };
    auto yOf = [p] (float db) { return p.getBottom() - (juce::jlimit (-66.0f, 0.0f, db) + 60.0f) / 60.0f * p.getHeight(); };
    g.setColour (col::dim.withAlpha (0.35f));
    g.drawLine (p.getX(), p.getBottom(), p.getRight(), p.getY(), 1.0f);
    juce::Path c;
    for (int i = 0; i <= 60; ++i)
    {
        const float in = -60.0f + (float) i;
        const float out = CompScreen::staticOut (mode, in, thr, ratio, knee, abm);
        if (i == 0) c.startNewSubPath (xOf (in), yOf (out)); else c.lineTo (xOf (in), yOf (out));
    }
    CCBLookAndFeel::strokeGlow (g, c, accent, 1.8f, 0.7f);

    // Point lumineux : le niveau d'entree (lisse), pose sur la courbe
    if (levelShown > -59.0f)
    {
        const float x = juce::jmin (levelShown, 0.0f);
        const juce::Point<float> lp (xOf (x), yOf (CompScreen::staticOut (mode, x, thr, ratio, knee, abm)));
        g.setColour (juce::Colours::white.withAlpha (0.3f));
        g.fillEllipse (juce::Rectangle<float> (12.0f, 12.0f).withCentre (lp));
        g.setColour (juce::Colours::white);
        g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (lp));
    }

    // Reduction de gain (0 a 20 dB), barre a droite
    auto bar = juce::Rectangle<float> (p.getRight() + 5.0f, p.getY(), 6.0f, p.getHeight());
    g.setColour (col::line.withAlpha (0.6f));
    g.fillRect (bar);
    const float h = juce::jlimit (0.0f, 1.0f, grShown / 20.0f) * bar.getHeight();
    g.setColour (accent);
    g.fillRect (bar.withHeight (h));
}

juce::Point<float> CompMiniScreen::handlePosition (int i, juce::Rectangle<float> p) const
{
    using IDs = CompProcessor::IDs;
    const float thr = raw (state, IDs::threshold);
    if (i == 0)
        return { p.getX() + (thr + 60.0f) / 60.0f * p.getWidth(), p.getBottom() - (thr + 60.0f) / 60.0f * p.getHeight() };
    const int mode = juce::roundToInt (raw (state, IDs::mode));
    const float out = CompScreen::staticOut (mode, 0.0f, thr, raw (state, IDs::ratio), raw (state, IDs::knee),
                                             mode == 2 && raw (state, IDs::allButtons) > 0.5f);
    return { p.getRight() - 4.0f, p.getBottom() - (juce::jlimit (-60.0f, 0.0f, out) + 60.0f) / 60.0f * p.getHeight() };
}

void CompMiniScreen::paintHandles (juce::Graphics& g, juce::Rectangle<float> p)
{
    RackScreen::paintHandles (g, p);
    // Ratio affiche pres de son point
    const int mode = juce::roundToInt (raw (state, CompProcessor::IDs::mode));
    const float r = raw (state, CompProcessor::IDs::ratio);
    const float shown = mode == 0 ? comp::optoRatio (r) : (mode == 2 ? comp::fetRatioStep (r) : r);
    const auto hp = handlePosition (1, p);
    g.setFont (CCBLookAndFeel::monoFont (11.0f * textScale));
    g.setColour (col::text.withAlpha (0.8f));
    g.drawText (juce::String (shown, shown < 10.0f ? 1 : 0) + ":1", juce::Rectangle<float> (hp.x - 52.0f, hp.y + 5.0f, 44.0f, 14.0f),
                juce::Justification::centredRight);
}

//==============================================================================
CrushMiniScreen::CrushMiniScreen (juce::AudioProcessorValueTreeState& s) : RackScreen (rackAccent (RackSlot::crush)), state (s)
{
    using IDs = CrushProcessor::IDs;
    Handle h;
    h.x = logAxis (prm (s, IDs::rate), 400.0f, 48000.0f, "Rate");
    h.y = linearAxis (prm (s, IDs::bits), "Bits");
    addHandle (h);
    setGrabAnywhere (true);
    setTooltip (fr ("Pad : gauche / droite = fréquence d'échantillonnage, haut / bas = bits. Glisser n'importe où."));
}

void CrushMiniScreen::paintContent (juce::Graphics& g, juce::Rectangle<float> p)
{
    using IDs = CrushProcessor::IDs;
    grid (g, p, 4, 4);
    const float bits = raw (state, IDs::bits), rate = raw (state, IDs::rate);
    // Une sinusoide quantifiee : marches d'autant plus grosses que bits et rate sont bas
    const float steps = std::pow (2.0f, juce::jlimit (1.0f, 10.0f, bits - 1.0f));
    const int holds = juce::jlimit (2, 200, (int) (rate / 300.0f));
    juce::Path c;
    const auto mid = p.getCentreY();
    float y = mid;
    for (int i = 0; i <= holds; ++i)
    {
        const float u = (float) i / (float) holds;
        const float v = std::round (std::sin (u * juce::MathConstants<float>::twoPi * 1.5f) * steps) / steps;
        const float x = p.getX() + u * p.getWidth();
        const float ny = mid - v * p.getHeight() * 0.38f;
        if (i == 0) c.startNewSubPath (x, ny); else { c.lineTo (x, y); c.lineTo (x, ny); }
        y = ny;
    }
    c.lineTo (p.getRight(), y);
    CCBLookAndFeel::strokeGlow (g, c, accent.withAlpha (0.85f), 1.5f, 0.5f);
}

//==============================================================================
DelayMiniScreen::DelayMiniScreen (juce::AudioProcessorValueTreeState& s, const DelayProcessor& d)
    : RackScreen (rackAccent (RackSlot::delay)), state (s), delay (d)
{
    Handle h;
    h.y = linearAxis (prm (s, DelayProcessor::IDs::feedback), "Fb");
    addHandle (h);
    synced = ! (raw (s, DelayProcessor::IDs::sync) > 0.5f);   // force la mise a jour
    updateAxis();
    setTooltip (fr ("Premier écho : gauche / droite = temps (division en mode Sync), haut / bas = feedback."));
}

void DelayMiniScreen::updateAxis()
{
    const bool s = raw (state, DelayProcessor::IDs::sync) > 0.5f;
    if (s == synced) return;
    synced = s;
    handles[0].x = s ? stepAxis (prm (state, DelayProcessor::IDs::division), "Div")
                     : logAxis (prm (state, DelayProcessor::IDs::time), 20.0f, 2000.0f, "Time");
}

void DelayMiniScreen::refresh()
{
    updateAxis();
    repaint();
}

void DelayMiniScreen::paintContent (juce::Graphics& g, juce::Rectangle<float> p)
{
    using IDs = DelayProcessor::IDs;
    grid (g, p, 4, 4);
    const float fb = juce::jlimit (0.0f, 1.1f, raw (state, IDs::feedback) * 0.01f);
    const float hx = handlePosition (0, p).x;
    const float spacing = juce::jmax (6.0f, hx - p.getX());
    const bool pingPong = juce::roundToInt (raw (state, IDs::mode)) == 1;
    float amp = 1.0f;
    for (int k = 1; k < 64; ++k)
    {
        const float x = p.getX() + spacing * (float) k;
        if (x > p.getRight() + 2.0f || amp < 0.03f) break;
        const float h = amp * p.getHeight() * 0.9f;
        const float xo = pingPong ? (k % 2 == 0 ? 2.0f : -2.0f) : 0.0f;
        g.setColour (accent.withAlpha (0.25f + 0.6f * amp));
        g.fillRoundedRectangle (juce::Rectangle<float> (x - 1.5f + xo, p.getBottom() - h, 3.0f, h), 1.5f);
        amp *= juce::jmax (0.05f, fb);
    }
    // Activite (niveau des echos)
    const float lvl = juce::jlimit (0.0f, 1.0f, delay.getEchoLevel() * 2.0f);
    g.setColour (accent.withAlpha (0.5f));
    g.fillRect (p.getX(), p.getBottom() - 2.0f, p.getWidth() * lvl, 2.0f);
}

//==============================================================================
ReverbMiniScreen::ReverbMiniScreen (juce::AudioProcessorValueTreeState& s, const ReverbProcessor& r)
    : RackScreen (rackAccent (RackSlot::reverb)), state (s), reverb (r)
{
    using IDs = ReverbProcessor::IDs;
    Handle h;
    h.x = logAxis (prm (s, IDs::decay), 0.2f, 20.0f, "Decay");
    h.y = linearAxis (prm (s, IDs::size), "Size");
    addHandle (h);
    setTooltip (fr ("Fin de la queue : gauche / droite = Decay, haut / bas = Size."));
}

void ReverbMiniScreen::paintContent (juce::Graphics& g, juce::Rectangle<float> p)
{
    grid (g, p, 4, 4);
    const auto hp = handlePosition (0, p);
    const float pre = juce::jlimit (0.0f, 0.25f, raw (state, ReverbProcessor::IDs::predelay) / 2000.0f) * p.getWidth();
    const float top = hp.y;
    // Enveloppe : montee apres le predelay, puis decroissance jusqu'au point
    juce::Path c;
    const float x0 = p.getX() + pre;
    c.startNewSubPath (p.getX(), p.getBottom());
    c.lineTo (x0, p.getBottom());
    c.lineTo (x0 + 4.0f, top);
    const float len = juce::jmax (8.0f, hp.x - x0 - 4.0f);
    for (int i = 1; i <= 30; ++i)
    {
        const float u = (float) i / 30.0f;
        c.lineTo (x0 + 4.0f + u * len, top + (p.getBottom() - top) * (1.0f - std::exp (-4.0f * u)) / (1.0f - std::exp (-4.0f)));
    }
    fillUnder (g, c, p, accent);
    CCBLookAndFeel::strokeGlow (g, c, accent, 1.6f, 0.5f);
}

//==============================================================================
DistortionMiniScreen::DistortionMiniScreen (juce::AudioProcessorValueTreeState& s) : RackScreen (rackAccent (RackSlot::distortion)), state (s)
{
    setInterceptsMouseClicks (false, false);
}

void DistortionMiniScreen::paintContent (juce::Graphics& g, juce::Rectangle<float> p)
{
    using D = DistortionProcessor;
    grid (g, p, 2, 2);
    const auto mode = static_cast<D::Mode> (juce::jlimit (0, 4, juce::roundToInt (raw (state, D::IDs::mode))));
    const float gain = D::driveToGain (raw (state, D::IDs::drive) * 0.01f);
    const float off = D::biasToOffset (raw (state, D::IDs::bias) * 0.01f);
    const float ch = raw (state, D::IDs::character) * 0.01f;
    float ys[65], peak = 0.0f;
    for (int i = 0; i <= 64; ++i)
    {
        ys[i] = D::transfer (mode, ch, gain, off, -1.0f + 2.0f * (float) i / 64.0f);
        peak = juce::jmax (peak, std::abs (ys[i]));
    }
    const float k = peak > 1.0f ? 1.0f / peak : 1.0f;
    juce::Path c;
    for (int i = 0; i <= 64; ++i)
    {
        const float x = p.getX() + p.getWidth() * (float) i / 64.0f;
        const float y = p.getCentreY() - ys[i] * k * p.getHeight() * 0.45f;
        if (i == 0) c.startNewSubPath (x, y); else c.lineTo (x, y);
    }
    CCBLookAndFeel::strokeGlow (g, c, accent, 1.6f, 0.6f);
}

//==============================================================================
TapeMiniScreen::TapeMiniScreen (juce::AudioProcessorValueTreeState& s, const TapeProcessor& t, const RackEngine& e)
    : RackScreen (rackAccent (RackSlot::tape)), state (s), tape (t), engine (e)
{
    setInterceptsMouseClicks (false, false);
}

void TapeMiniScreen::refresh()
{
    const int sp = juce::roundToInt (raw (state, TapeProcessor::IDs::speed));
    phase += (sp == 0 ? 0.04f : (sp == 2 ? 0.16f : 0.08f));
    for (size_t i = trail.size() - 1; i > 0; --i) trail[i] = trail[i - 1];
    trail[0] = tape.getWowDisplay();
    const float l = engine.getSlotLevel (RackSlot::tape);
    level = l > level ? l : level * 0.9f;
    repaint();
}

void TapeMiniScreen::paintContent (juce::Graphics& g, juce::Rectangle<float> p)
{
    // Deux bobines qui tournent, et la trace du wow entre elles
    const float r = juce::jmin (p.getHeight() * 0.32f, p.getWidth() * 0.2f);
    const juce::Point<float> a (p.getX() + r + 2.0f, p.getY() + r + 2.0f), b (p.getRight() - r - 2.0f, p.getY() + r + 2.0f);
    const bool on = raw (state, TapeProcessor::IDs::bypass) < 0.5f;
    for (auto c : { a, b })
    {
        g.setColour (accent.withAlpha (on ? 0.7f : 0.3f));
        g.drawEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c), 1.2f);
        for (int k = 0; k < 3; ++k)
        {
            const float ang = phase + (float) k * juce::MathConstants<float>::twoPi / 3.0f;
            g.drawLine (c.x, c.y, c.x + std::cos (ang) * r * 0.8f, c.y + std::sin (ang) * r * 0.8f, 1.0f);
        }
    }
    juce::Path w;
    const float y0 = p.getBottom() - p.getHeight() * 0.18f;
    for (size_t i = 0; i < trail.size(); ++i)
    {
        const float x = p.getX() + p.getWidth() * (float) i / (float) (trail.size() - 1);
        const float y = y0 - trail[i] * p.getHeight() * 0.12f;
        if (i == 0) w.startNewSubPath (x, y); else w.lineTo (x, y);
    }
    CCBLookAndFeel::strokeGlow (g, w, accent, 1.2f, 0.4f);
    g.setColour (accent.withAlpha (0.6f));
    g.fillRect (p.getX(), p.getBottom() - 2.0f, p.getWidth() * juce::jlimit (0.0f, 1.0f, level), 2.0f);
}

//==============================================================================
NoiseMiniScreen::NoiseMiniScreen (juce::AudioProcessorValueTreeState& s, const NoiseProcessor& n)
    : RackScreen (rackAccent (RackSlot::noise)), state (s), noise (n)
{
    setInterceptsMouseClicks (false, false);
}

void NoiseMiniScreen::refresh()
{
    auto toUnit = [] (float db) { return juce::jlimit (0.0f, 1.0f, (db + 72.0f) / 72.0f); };
    env += (toUnit (noise.getInputEnvelopeDb()) - env) * 0.5f;
    nz  += (toUnit (noise.getNoiseLevelDb()) - nz) * 0.5f;
    repaint();
}

void NoiseMiniScreen::paintContent (juce::Graphics& g, juce::Rectangle<float> p)
{
    grid (g, p, 1, 4);
    const float thr = juce::jlimit (0.0f, 1.0f, (raw (state, NoiseProcessor::IDs::threshold) + 72.0f) / 72.0f);
    const float w = p.getWidth() * 0.3f;
    auto barIn = juce::Rectangle<float> (p.getX() + p.getWidth() * 0.12f, p.getY(), w, p.getHeight());
    auto barNz = juce::Rectangle<float> (p.getRight() - p.getWidth() * 0.12f - w, p.getY(), w, p.getHeight());
    g.setColour (col::cyan.withAlpha (0.75f));
    g.fillRect (barIn.withTop (barIn.getBottom() - env * barIn.getHeight()));
    g.setColour (accent.withAlpha (0.85f));
    g.fillRect (barNz.withTop (barNz.getBottom() - nz * barNz.getHeight()));
    g.setColour (col::magenta.withAlpha (0.8f));
    g.fillRect (p.getX(), p.getBottom() - thr * p.getHeight(), p.getWidth(), 1.0f);
}

//==============================================================================
EqScreen::EqScreen (juce::AudioProcessorValueTreeState& s, const juce::String& prefix, ScopeTap& tap, std::function<double()> hostRate)
    : RackScreen (colours::text), state (s), ids (EqProcessor::IDs::forPrefix (prefix)),
      spectrum ([&tap] (float* d, int n) { return tap.read (d, n); }, std::move (hostRate))
{
    Handle lc; lc.x = logAxis (prm (s, ids.lcFreq), fLo, fHi, "Low Cut"); lc.label = "LC"; lc.fixedY = 0.5f;
    lc.wheel = stepAxis (prm (s, ids.lcSlope), "Pente"); addHandle (lc);
    Handle b1; b1.x = logAxis (prm (s, ids.b1Freq), fLo, fHi, "Freq"); b1.y = linearAxis (prm (s, ids.b1Gain), "Gain"); b1.label = "1";
    b1.wheel = logAxis (prm (s, ids.b1Q), 0.3f, 6.0f, "Q"); addHandle (b1);
    Handle b2; b2.x = logAxis (prm (s, ids.b2Freq), fLo, fHi, "Freq"); b2.y = linearAxis (prm (s, ids.b2Gain), "Gain"); b2.label = "2";
    b2.wheel = logAxis (prm (s, ids.b2Q), 0.3f, 6.0f, "Q"); addHandle (b2);
    Handle hc; hc.x = logAxis (prm (s, ids.hcFreq), fLo, fHi, "High Cut"); hc.label = "HC"; hc.fixedY = 0.5f;
    hc.wheel = stepAxis (prm (s, ids.hcSlope), "Pente"); addHandle (hc);
    setTooltip (fr ("LC / HC : gauche / droite = fréquence (tout à gauche / à droite = coupé), molette = pente 12 / 24. "
                    "Cloches 1 et 2 : fréquence et gain, molette ou Alt + haut / bas = Q. Maj = fin, double-clic = défaut."));
}

void EqScreen::paintContent (juce::Graphics& g, juce::Rectangle<float> p)
{
    frequencyGrid (g, p);
    drawSpectrum (g, spectrum, p, fLo, fHi, col::fogBlue);
    g.setColour (col::line.withAlpha (0.7f));
    g.fillRect (p.getX(), p.getCentreY(), p.getWidth(), 1.0f);
    EqProcessor::Settings s;
    s.on = true;
    s.lcHz = raw (state, ids.lcFreq); s.lcSteep = raw (state, ids.lcSlope) > 0.5f;
    s.b1Hz = raw (state, ids.b1Freq); s.b1Db = raw (state, ids.b1Gain); s.b1Q = raw (state, ids.b1Q);
    s.b2Hz = raw (state, ids.b2Freq); s.b2Db = raw (state, ids.b2Gain); s.b2Q = raw (state, ids.b2Q);
    s.hcHz = raw (state, ids.hcFreq); s.hcSteep = raw (state, ids.hcSlope) > 0.5f;
    s.outputDb = 0.0f;
    const bool on = raw (state, ids.on) > 0.5f;
    juce::Path c;
    const int n = juce::jmax (60, (int) p.getWidth() / 2);
    for (int i = 0; i <= n; ++i)
    {
        const float u = (float) i / (float) n;
        const float db = juce::jlimit (-16.0f, 16.0f, EqProcessor::responseDb (s, unitFreq (u)));
        const float y = p.getCentreY() - db / 30.0f * p.getHeight();
        if (i == 0) c.startNewSubPath (p.getX(), y); else c.lineTo (p.getX() + u * p.getWidth(), y);
    }
    CCBLookAndFeel::strokeGlow (g, c, on ? col::cyan : col::dim, 1.8f, on ? 0.6f : 0.0f);
}

//==============================================================================
XyPadScreen::XyPadScreen (juce::AudioProcessorValueTreeState& s, bool big) : RackScreen (colours::magenta), state (s), large (big)
{
    Handle h;
    h.x = linearAxis (prm (s, XyProcessor::IDs::x), "X");
    h.y = linearAxis (prm (s, XyProcessor::IDs::y), "Y");
    addHandle (h);
    setGrabAnywhere (true);
    textScale = large ? 1.4f : 0.9f;
    setTooltip (fr ("Pad XY, couche finale : Warm (haut gauche), Vintage (haut droite), Thin (bas droite), "
                    "Clean (bas gauche, aucun effet). La distance au coin Clean dose l'effet. Double-clic = Clean."));
}

juce::Rectangle<float> XyPadScreen::plotArea() const
{
    return getLocalBounds().toFloat().reduced (large ? 34.0f : 12.0f);
}

void XyPadScreen::paintContent (juce::Graphics& g, juce::Rectangle<float> p)
{
    const float x = raw (state, XyProcessor::IDs::x), y = raw (state, XyProcessor::IDs::y);
    const auto w = XyProcessor::weightsFor (x, y);
    // Quatre lueurs, une par coin, selon le poids
    struct Corner { juce::Point<float> pos; juce::Colour c; float weight; const char* name; };
    const Corner corners[] = {
        { p.getTopLeft(),     col::amber,    w.warm,    "WARM" },
        { p.getTopRight(),    col::coralWarm, w.vintage, "VINTAGE" },
        { p.getBottomRight(), col::cyan,     w.thin,    "THIN" },
        { p.getBottomLeft(),  col::dim,      w.clean,   "CLEAN" },
    };
    for (const auto& c : corners)
    {
        const float rad = p.getWidth() * 0.8f;
        g.setGradientFill (juce::ColourGradient (c.c.withAlpha (0.08f + 0.3f * c.weight), c.pos.x, c.pos.y,
                                                 c.c.withAlpha (0.0f), c.pos.x + (c.pos.x < p.getCentreX() ? rad : -rad), c.pos.y, true));
        g.fillRect (p);
    }
    grid (g, p, 2, 2);
    g.setColour (col::panelEdge);
    g.drawRect (p, 1.0f);
    const float fs = large ? 15.0f : 9.0f;
    g.setFont (CCBLookAndFeel::titleFont (fs));
    auto area = getLocalBounds().toFloat().reduced (large ? 8.0f : 2.0f);
    for (const auto& c : corners)
    {
        g.setColour (c.c.withAlpha (0.45f + 0.55f * c.weight));
        const bool top = c.pos.y < p.getCentreY(), left = c.pos.x < p.getCentreX();
        auto box = area.withHeight (fs + 2.0f);
        if (! top) box = box.withY (area.getBottom() - fs - 2.0f);
        g.drawText (c.name, box, left ? juce::Justification::centredLeft : juce::Justification::centredRight);
    }
}

} // namespace ccb
