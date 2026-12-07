#include "CompScreen.h"

namespace ccb
{

namespace
{
    using IDs = CompProcessor::IDs;
    namespace col = colours;
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
    constexpr float fetSteps[] = { 4.0f, 8.0f, 12.0f, 20.0f };
}

CompScreen::CompScreen (juce::AudioProcessorValueTreeState& s, const CompProcessor& c, const juce::String& meterSourceID,
                        juce::Colour a)
    : CCBScreen (a, 30), state (s), comp (c),
      vu ({ [&c] { return c.getGainReductionDb(); },
            [&c] { return c.getInputLevelDb(); },
            [&c] { return c.getOutputLevelDb(); },
            [&s, meterSourceID] { return (int) s.getRawParameterValue (meterSourceID)->load(); },
            [&s] { return s.getRawParameterValue (IDs::bypass)->load() < 0.5f; } }, a),
      meterSource (s, meterSourceID, fr ("Aiguille"), { "GR", "IN", "OUT" },
                   fr ("Ce que montre l'aiguille : réduction de gain, niveau d'entrée ou de sortie."), a),
      history ({ [&c] { return c.getGainReductionDb(); },
                 [&c] { return c.getInputLevelDb(); } }, a),
      curve (*this)
{
    addAndMakeVisible (vu);
    addAndMakeVisible (meterSource);
    addAndMakeVisible (history);
    addAndMakeVisible (curve);
    history.setInterceptsMouseClicks (false, false);
    history.setAlpha (0.3f);   // en fond, discret : la courbe reste au premier plan
    curve.setTooltip (fr ("Courbe entrée -> sortie. Point du coude : gauche / droite = Threshold. "
                          "Point au bout de la courbe : haut / bas = Ratio (vers le bas = plus de compression, cranté en FET). "
                          "Maj = réglage fin, double-clic sur un point = défaut. Le point lumineux glisse sur la courbe au niveau du signal."));
}

float CompScreen::param (const char* id) const { return state.getRawParameterValue (id)->load(); }

float CompScreen::staticOut (int mode, float in, float thr, float ratio, float knee, bool abm)
{
    float r = ratio, k = knee;
    if (mode == 0)      { r = comp::optoRatio (ratio); k = 12.0f; }
    else if (mode == 2)
    {
        const float R = comp::fetRatioStep (ratio);
        r = R; k = 2.0f + 4.0f * (20.0f - R) / 16.0f;
        if (abm) { r = 41.0f; k = 14.0f; thr -= 4.0f; }
    }
    const float slope = 1.0f - 1.0f / juce::jmax (1.0f, r);
    return in - comp::kneeCurve (in - thr, slope, k);
}

float CompScreen::ratioForOutput (const juce::RangedAudioParameter& p, int mode, float inDb, float outDb,
                                  float thr, float knee, bool abm)
{
    // La sortie baisse quand le ratio monte : on cherche la valeur la plus proche
    float best = p.convertFrom0to1 (0.0f), bestErr = 1.0e9f;
    for (int i = 0; i <= 400; ++i)
    {
        const float v = p.convertFrom0to1 ((float) i / 400.0f);
        const float err = std::abs (staticOut (mode, inDb, thr, v, knee, abm) - outDb);
        if (err < bestErr - 1.0e-4f) { bestErr = err; best = v; }
    }
    return best;
}

void CompScreen::resized()
{
    auto r = getLocalBounds();
    auto left = r.removeFromLeft (380);
    meterSource.setBounds (left.removeFromBottom (54).reduced (70, 4));
    vu.setBounds (left.reduced (6, 6));
    r.removeFromLeft (8);
    history.setBounds (r.reduced (4));
    curve.setBounds (r);
}

void CompScreen::advance (float)
{
    // Le vu-metre et l'historique ont leur propre horloge (60 images/s)
    levelDb = smoothLevel (levelDb, comp.getInputLevelDb());
    curve.repaint();
}

void CompScreen::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r, metrics::corner);
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), metrics::corner, 1.0f);
}

void CompScreen::setRatioForOutput (float outAtTop)
{
    auto* p = state.getParameter (IDs::ratio);
    const int mode = juce::roundToInt (param (IDs::mode));
    float v = ratioForOutput (*p, mode, Curve::topDb(), outAtTop, param (IDs::threshold), param (IDs::knee),
                              mode == 2 && param (IDs::allButtons) > 0.5f);
    if (mode == 2)
        v = comp::fetRatioStep (v);   // FET : crans 4 / 8 / 12 / 20
    p->setValueNotifyingHost (p->convertTo0to1 (v));
}

//==============================================================================
float CompScreen::Curve::dbToX (float db) const
{
    const auto p = plot();
    return p.getX() + (db - minDb) / (maxDb - minDb) * p.getWidth();
}

float CompScreen::Curve::dbToY (float db) const
{
    const auto p = plot();
    return p.getBottom() - (juce::jlimit (minDb - 6.0f, maxDb, db) - minDb) / (maxDb - minDb) * p.getHeight();
}

juce::Point<float> CompScreen::Curve::thresholdPoint() const
{
    const float thr = owner.param (IDs::threshold);
    return { dbToX (thr), dbToY (thr) };
}

juce::Point<float> CompScreen::Curve::ratioPoint() const
{
    const int mode = juce::roundToInt (owner.param (IDs::mode));
    const float out = staticOut (mode, topDb(), owner.param (IDs::threshold), owner.param (IDs::ratio), owner.param (IDs::knee),
                                 mode == 2 && owner.param (IDs::allButtons) > 0.5f);
    return { dbToX (topDb()), dbToY (out) };
}

CompScreen::Curve::Target CompScreen::Curve::hitTest (juce::Point<float> pt) const
{
    const float dt = pt.getDistanceFrom (thresholdPoint()), dr = pt.getDistanceFrom (ratioPoint());
    if (juce::jmin (dt, dr) >= 20.0f) return Target::none;
    return dt <= dr ? Target::threshold : Target::ratio;
}

void CompScreen::Curve::paint (juce::Graphics& g)
{
    const auto p = plot();
    const auto accent = owner.accent;
    const int mode = juce::roundToInt (owner.param (IDs::mode));
    const float thr = owner.param (IDs::threshold), ratio = owner.param (IDs::ratio), knee = owner.param (IDs::knee);
    const bool abm = mode == 2 && owner.param (IDs::allButtons) > 0.5f;

    // grille
    g.setFont (CCBLookAndFeel::monoFont (11.0f));
    for (float db = -60.0f; db <= 0.0f; db += 12.0f)
    {
        g.setColour (col::line.withAlpha (0.45f));
        g.fillRect (dbToX (db), p.getY(), 1.0f, p.getHeight());
        g.fillRect (p.getX(), dbToY (db), p.getWidth(), 1.0f);
        g.setColour (col::dim);
        g.drawText (juce::String ((int) db), juce::Rectangle<float> (p.getX() - 34.0f, dbToY (db) - 7.0f, 30.0f, 14.0f),
                    juce::Justification::centredRight);
    }
    g.setColour (col::dim);
    g.drawText (fr ("ENTRÉE (dB) →"), p.withTrimmedTop (p.getHeight() - 14.0f), juce::Justification::centredRight);

    // diagonale 1:1
    g.setColour (col::dim.withAlpha (0.35f));
    g.drawLine (dbToX (minDb), dbToY (minDb), dbToX (maxDb), dbToY (maxDb), 1.0f);

    // courbe
    juce::Path c;
    for (int i = 0; i <= 160; ++i)
    {
        const float in = minDb + (maxDb - minDb) * (float) i / 160.0f;
        const float out = staticOut (mode, in, thr, ratio, knee, abm);
        if (i == 0) c.startNewSubPath (dbToX (in), dbToY (out)); else c.lineTo (dbToX (in), dbToY (out));
    }
    const bool hot = dragging != Target::none;
    g.setColour (accent.withAlpha (0.08f));
    g.strokePath (c, juce::PathStrokeType (12.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    CCBLookAndFeel::strokeGlow (g, c, accent, hot ? 2.6f : 2.0f, hot ? 1.5f : 1.0f);

    // niveau courant : point lumineux qui glisse sur la courbe (entree lissee comme un vu-metre)
    const float in = owner.levelDb;
    if (in > minDb + 1.0f)
    {
        const float x = juce::jmin (in, maxDb);
        const juce::Point<float> lp (dbToX (x), dbToY (staticOut (mode, x, thr, ratio, knee, abm)));
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.fillEllipse (juce::Rectangle<float> (18.0f, 18.0f).withCentre (lp));
        g.setColour (juce::Colours::white);
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (lp));
    }

    // points de reglage : seuil (coude) et ratio (bout de la courbe)
    auto drawPoint = [&] (juce::Point<float> pt, bool isHot)
    {
        g.setColour (accent.withAlpha (isHot ? 0.3f : 0.15f));
        g.fillEllipse (juce::Rectangle<float> (30.0f, 30.0f).withCentre (pt));
        g.setColour (juce::Colour (0xff06070a));
        g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (pt));
        g.setColour (accent);
        g.drawEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (pt), isHot ? 2.2f : 1.6f);
    };
    const auto tp = thresholdPoint(), rp = ratioPoint();
    const bool thrHot = hover == Target::threshold || dragging == Target::threshold;
    const bool ratHot = hover == Target::ratio || dragging == Target::ratio;
    drawPoint (tp, thrHot);
    drawPoint (rp, ratHot);

    // valeurs pres de la courbe
    g.setFont (CCBLookAndFeel::monoFont (14.0f));
    g.setColour (thrHot ? accent : col::text);
    g.drawText (juce::String (thr, 1) + " dB", juce::Rectangle<float> (tp.x - 90.0f, tp.y - 30.0f, 84.0f, 18.0f),
                juce::Justification::centredRight);
    const float shownRatio = mode == 0 ? comp::optoRatio (ratio) : (mode == 2 ? comp::fetRatioStep (ratio) : ratio);
    const juce::String rt = abm ? "ALL" : (mode == 0 ? fr ("≈") : juce::String()) + juce::String (shownRatio, shownRatio < 10.0f ? 1 : 0) + ":1";
    g.setColour (ratHot ? accent : col::text);
    g.drawText ("RATIO " + rt, juce::Rectangle<float> (rp.x - 140.0f, rp.y + 10.0f, 130.0f, 18.0f), juce::Justification::centredRight);
}

void CompScreen::Curve::mouseMove (const juce::MouseEvent& e)
{
    const auto t = hitTest (e.position);
    if (t != hover)
    {
        hover = t;
        setMouseCursor (t == Target::threshold ? juce::MouseCursor::LeftRightResizeCursor
                      : t == Target::ratio     ? juce::MouseCursor::UpDownResizeCursor
                                               : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void CompScreen::Curve::mouseDown (const juce::MouseEvent& e)
{
    dragging = hitTest (e.position);
    last = e.position;
    if (dragging == Target::threshold)
    {
        auto* thr = owner.state.getParameter (IDs::threshold);
        accumThr = thr->getValue();
        thr->beginChangeGesture();
    }
    else if (dragging == Target::ratio)
    {
        const int mode = juce::roundToInt (owner.param (IDs::mode));
        accumOut = staticOut (mode, topDb(), owner.param (IDs::threshold), owner.param (IDs::ratio), owner.param (IDs::knee),
                              mode == 2 && owner.param (IDs::allButtons) > 0.5f);
        owner.state.getParameter (IDs::ratio)->beginChangeGesture();
    }
}

void CompScreen::Curve::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging == Target::none)
        return;
    const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
    const auto d = (e.position - last) * fine;
    last = e.position;
    const auto p = plot();

    if (dragging == Target::threshold)
    {
        // Gauche / droite = Threshold : le coude suit la souris sur l'axe d'entree
        auto* thr = owner.state.getParameter (IDs::threshold);
        const auto range = thr->getNormalisableRange();
        const float dbPerPx = (maxDb - minDb) / juce::jmax (1.0f, p.getWidth());
        accumThr = juce::jlimit (0.0f, 1.0f, accumThr + d.x * dbPerPx / (range.end - range.start));
        thr->setValueNotifyingHost (accumThr);
    }
    else
    {
        // Haut / bas = Ratio : le bout de la courbe suit la souris (vers le bas = plus de compression)
        const float dbPerPx = (maxDb - minDb) / juce::jmax (1.0f, p.getHeight());
        accumOut = juce::jlimit (minDb, topDb(), accumOut - d.y * dbPerPx);
        owner.setRatioForOutput (accumOut);
    }
    repaint();
}

void CompScreen::Curve::mouseUp (const juce::MouseEvent&)
{
    if (dragging == Target::threshold) owner.state.getParameter (IDs::threshold)->endChangeGesture();
    if (dragging == Target::ratio)     owner.state.getParameter (IDs::ratio)->endChangeGesture();
    dragging = Target::none;
    repaint();
}

void CompScreen::Curve::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto t = hitTest (e.position);
    if (t == Target::none) return;
    auto* p = owner.state.getParameter (t == Target::threshold ? IDs::threshold : IDs::ratio);
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->getDefaultValue());
    p->endChangeGesture();
}

} // namespace ccb
