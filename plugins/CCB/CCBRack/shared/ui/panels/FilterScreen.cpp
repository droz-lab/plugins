#include "FilterScreen.h"
#include "dsp/FilterProcessor.h"

namespace ccb
{

namespace
{
    using IDs = FilterProcessor::IDs;
    constexpr float resDbSpan = 36.0f;   // hauteur du noeud : -3 dB (res 0) a +33 dB (res 100 %)
}

FilterScreen::FilterScreen (juce::AudioProcessorValueTreeState& s, Source src)
    : CCBScreen (colours::violet, 30), state (s), source (std::move (src))
{
    auto get = [this] (const char* id) { auto* p = state.getParameter (id); jassert (p != nullptr); return p; };
    nodes[0] = { "HP", get (IDs::hpOn), get (IDs::hpFreq), get (IDs::hpRes), get (IDs::hpSlope), true };
    nodes[1] = { "LP", get (IDs::lpOn), get (IDs::lpFreq), get (IDs::lpRes), get (IDs::lpSlope), false };
    resComp = get (IDs::resComp);
    spread = get (IDs::spread);
    if (source.analyzerParamID.isNotEmpty())
        analyzerOn = state.getParameter (source.analyzerParamID);

    ring.assign ((size_t) fftSize, 0.0f);
    fftData.assign ((size_t) fftSize * 2, 0.0f);
    pull.assign ((size_t) fftSize, 0.0f);
    spectrumDb.assign ((size_t) fftSize / 2, -120.0f);

    setTooltip (juce::String::fromUTF8 ("Nœuds HP / LP : glisser = fréquence (gauche-droite) et résonance (haut-bas), "
                                        "molette = pente, double-clic = défaut, clic droit = marche / arrêt."));

    // Frequences en texte neon pres de chaque noeud : cliquer pour taper, glisser pour regler
    const char* freqIDs[2] = { IDs::hpFreq, IDs::lpFreq };
    for (int i = 0; i < 2; ++i)
    {
        auto& v = freqValue[(size_t) i];
        v = std::make_unique<CCBValueReadout> (state, freqIDs[i], std::function<juce::String (float)>(),
                                               i == 0 ? colours::violet : colours::magenta);
        v->fontHeight = 22.0f;
        v->setTooltip (juce::String::fromUTF8 (i == 0 ? "Fréquence du coupe-bas : cliquer pour la taper (ex. 120, 2k), glisser pour la régler."
                                                      : "Fréquence du coupe-haut : cliquer pour la taper (ex. 8k), glisser pour la régler."));
        addAndMakeVisible (*v);
    }
}

FilterScreen::~FilterScreen() = default;

void FilterScreen::resized()
{
    plot = getLocalBounds().toFloat().reduced (2.0f).withTrimmedLeft (34.0f).withTrimmedBottom (18.0f);
    placeReadouts();
}

void FilterScreen::placeReadouts()
{
    // Sous chaque noeud (le cartouche detaille s'affiche au-dessus) ; si les deux
    // valeurs se touchent, celle du LP descend d'un cran.
    juce::Rectangle<int> r[2];
    for (int i = 0; i < 2; ++i)
    {
        const auto p = nodePosition (nodes[(size_t) i]);
        auto b = juce::Rectangle<float> (120.0f, 26.0f).withCentre ({ p.x, p.y + 30.0f });
        b = b.constrainedWithin (plot.reduced (2.0f));
        r[i] = b.toNearestInt();
    }
    if (r[0].intersects (r[1]))
        r[1] = r[1].withY (juce::jmin ((int) plot.getBottom() - 28, r[0].getBottom() + 2));
    for (int i = 0; i < 2; ++i)
    {
        freqValue[(size_t) i]->setBounds (r[i]);
        freqValue[(size_t) i]->setAlpha (value (nodes[(size_t) i].on) > 0.5f ? 1.0f : 0.35f);
    }
}

//==============================================================================
float FilterScreen::freqToX (double f) const noexcept
{
    const double t = std::log (juce::jlimit (1.0, 100000.0, f) / minHz) / std::log ((double) maxHz / minHz);
    return plot.getX() + (float) t * plot.getWidth();
}

double FilterScreen::xToFreq (float x) const noexcept
{
    const double t = (x - plot.getX()) / juce::jmax (1.0f, plot.getWidth());
    return minHz * std::pow ((double) maxHz / minHz, t);
}

float FilterScreen::dbToY (double db) const noexcept
{
    const double t = (dbTop - db) / (dbTop - dbBottom);
    return plot.getY() + (float) t * plot.getHeight();
}

double FilterScreen::yToDb (float y) const noexcept
{
    return dbTop - (y - plot.getY()) / juce::jmax (1.0f, plot.getHeight()) * (dbTop - dbBottom);
}

juce::Point<float> FilterScreen::nodePosition (const Node& n) const
{
    return { freqToX (value (n.freq)), dbToY (-3.0 + resDbSpan * value (n.res) * 0.01) };
}

int FilterScreen::hitNode (juce::Point<float> p) const
{
    int best = -1;
    float bestD = 20.0f;
    for (int i = 0; i < 2; ++i)
    {
        const float d = nodePosition (nodes[(size_t) i]).getDistanceFrom (p);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

void FilterScreen::setValue (juce::RangedAudioParameter* p, float v)
{
    p->setValueNotifyingHost (p->convertTo0to1 (v));
}

double FilterScreen::curveDb (double f, float driftHp, float driftLp, double rate) const
{
    double mag = 1.0;
    const double rc = value (resComp) * 0.01;
    // Dans CCB Rack, l'Amount du module aplatit le filtre : on dessine le son reel
    const float k = source.intensity ? juce::jlimit (0.0f, 1.0f, source.intensity()) : 1.0f;
    if (k < 0.001f)
        return 0.0;
    FilterProcessor::Settings eff;
    eff.hpFreq = value (nodes[0].freq); eff.hpRes = value (nodes[0].res) * 0.01f; eff.hpSlope = value (nodes[0].slope);
    eff.lpFreq = value (nodes[1].freq); eff.lpRes = value (nodes[1].res) * 0.01f; eff.lpSlope = value (nodes[1].slope);
    if (k < 0.9999f)
        FilterProcessor::applyIntensity (eff, k);
    for (int i = 0; i < 2; ++i)
    {
        const auto& n = nodes[(size_t) i];
        if (value (n.on) < 0.5f) continue;
        const double fc = (i == 0 ? eff.hpFreq : eff.lpFreq) * std::exp2 (i == 0 ? driftHp : driftLp);
        mag *= filtermath::magnitude (n.highPass, f, fc, i == 0 ? eff.hpSlope : eff.lpSlope,
                                      i == 0 ? eff.hpRes : eff.lpRes, rc, rate);
    }
    return 20.0 * std::log10 (juce::jmax (1.0e-9, mag));
}

//==============================================================================
void FilterScreen::advance (float)
{
    const bool analyze = analyzerOn == nullptr || value (analyzerOn) > 0.5f;
    if (analyze && source.readAnalyzer)
    {
        int got;
        while ((got = source.readAnalyzer (pull.data(), (int) pull.size())) > 0)
        {
            for (int i = 0; i < got; ++i)
            {
                ring[(size_t) ringPos] = pull[(size_t) i];
                ringPos = (ringPos + 1) & (fftSize - 1);
            }
            analyzerHasData = true;
        }

        for (int i = 0; i < fftSize; ++i)
            fftData[(size_t) i] = ring[(size_t) ((ringPos + i) & (fftSize - 1))];
        std::fill (fftData.begin() + fftSize, fftData.end(), 0.0f);
        window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
        fft.performFrequencyOnlyForwardTransform (fftData.data());

        // Persistance phosphore : monte vite, retombe lentement
        const float norm = 4.0f / fftSize;
        for (size_t b = 1; b < spectrumDb.size(); ++b)
        {
            const float db = juce::Decibels::gainToDecibels (fftData[b] * norm, -120.0f);
            auto& s = spectrumDb[b];
            s = db > s ? db : s + (db - s) * 0.18f;
        }
    }
    else if (! analyze && analyzerHasData)
    {
        // Analyseur coupe : on vide la FIFO pour qu'elle ne sature pas
        if (source.readAnalyzer) while (source.readAnalyzer (pull.data(), (int) pull.size()) > 0) {}
        std::fill (spectrumDb.begin(), spectrumDb.end(), -120.0f);
        analyzerHasData = false;
    }
    placeReadouts();
    repaint();
}

//==============================================================================
void FilterScreen::drawGrid (juce::Graphics& g)
{
    using namespace colours;
    g.setFont (CCBLookAndFeel::monoFont (12.0f));
    for (double f : { 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 })
    {
        const float x = freqToX (f);
        g.setColour (line.withAlpha (0.55f));
        g.fillRect (x, plot.getY(), 1.0f, plot.getHeight());
        g.setColour (dim);
        const juce::String t = f >= 1000.0 ? juce::String ((int) (f / 1000.0)) + "k" : juce::String ((int) f);
        const bool last = f >= 20000.0;
        g.drawText (t, juce::Rectangle<float> (last ? x - 40.0f : x - 20.0f, plot.getBottom() + 2.0f, 40.0f, 14.0f),
                    last ? juce::Justification::centredRight : juce::Justification::centred);
    }
    for (int db = 24; db >= -36; db -= 12)
    {
        const float y = dbToY (db);
        g.setColour (db == 0 ? panelEdge.brighter (0.3f) : line.withAlpha (0.45f));
        g.fillRect (plot.getX(), y, plot.getWidth(), 1.0f);
        g.setColour (dim);
        g.drawText ((db > 0 ? "+" : "") + juce::String (db), juce::Rectangle<float> (plot.getX() - 34.0f, y - 7.0f, 30.0f, 14.0f),
                    juce::Justification::centredRight);
    }
}

void FilterScreen::drawAnalyzer (juce::Graphics& g)
{
    if (! analyzerHasData || source.hostRate == nullptr)
        return;
    const double fs = source.hostRate();
    if (fs <= 0.0)
        return;

    // Une colonne tous les 3 px, maximum des bandes de la colonne
    juce::Path p;
    bool started = false;
    const float floorDb = -100.0f, topDb = 12.0f;
    for (float x = plot.getX(); x <= plot.getRight(); x += 3.0f)
    {
        const double f0 = xToFreq (x), f1 = xToFreq (x + 3.0f);
        int b0 = juce::jmax (1, (int) (f0 / fs * fftSize)), b1 = juce::jmax (b0, (int) (f1 / fs * fftSize));
        b1 = juce::jmin (b1, (int) spectrumDb.size() - 1);
        float v = -120.0f;
        for (int b = b0; b <= b1; ++b) v = juce::jmax (v, spectrumDb[(size_t) b]);
        // pente de +3 dB/oct : un bruit rose parait plat, comme sur les analyseurs de studio
        v += 3.0f * (float) std::log2 (f0 / 1000.0);
        const float t = juce::jlimit (0.0f, 1.0f, (v - floorDb) / (topDb - floorDb));
        const float y = plot.getBottom() - t * plot.getHeight();
        if (! started) { p.startNewSubPath (x, plot.getBottom()); started = true; }
        p.lineTo (x, y);
    }
    p.lineTo (plot.getRight(), plot.getBottom());
    p.closeSubPath();

    const auto green = colours::acid;
    g.setColour (green.withAlpha (0.07f));
    g.fillPath (p);
    g.setColour (green.withAlpha (0.22f));
    g.strokePath (p, juce::PathStrokeType (1.0f));
}

void FilterScreen::drawNodeInfo (juce::Graphics& g, const Node& n)
{
    using namespace colours;
    const auto pos = nodePosition (n);
    juce::String line1 = juce::String (n.name) + "  " + n.freq->getCurrentValueAsText();
    juce::String line2 = juce::String (value (n.slope), 1) + " dB/oct  " + juce::String::fromUTF8 ("·")
                       + "  res " + juce::String (juce::roundToInt (value (n.res))) + " %";
    if (value (n.on) < 0.5f) line2 = "OFF  (clic droit)";

    const float w = 168.0f, h = 40.0f;
    float x = pos.x + 14.0f, y = pos.y - h - 10.0f;
    if (x + w > plot.getRight()) x = pos.x - w - 14.0f;
    if (y < plot.getY()) y = pos.y + 14.0f;
    const juce::Rectangle<float> box (x, y, w, h);
    g.setColour (panel.withAlpha (0.92f));
    g.fillRect (box);
    g.setColour (violet.withAlpha (0.8f));
    g.drawRect (box, 1.0f);
    g.setFont (CCBLookAndFeel::monoFont (14.0f));
    g.setColour (text);
    g.drawText (line1, box.withHeight (20.0f).reduced (8.0f, 0.0f).translated (0.0f, 1.0f), juce::Justification::centredLeft);
    g.setColour (violet);
    g.drawText (line2, box.withTrimmedTop (19.0f).reduced (8.0f, 0.0f), juce::Justification::centredLeft);
}

void FilterScreen::paint (juce::Graphics& g)
{
    using namespace colours;
    const auto area = getLocalBounds().toFloat();

    // Ecran : fond plus sombre que les panneaux, coins arrondis
    g.setColour (juce::Colour (0xff06070a));
    g.fillRoundedRectangle (area, metrics::corner);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (area.reduced (0.5f), metrics::corner, 1.0f);

    drawGrid (g);

    g.saveState();
    g.reduceClipRegion (plot.toNearestInt());

    drawAnalyzer (g);

    // Courbe de reponse (+ courbes L et R quand Spread / Drift les separent)
    const double rate = source.processingRate ? source.processingRate() : 0.0;
    const float dHL = source.drift ? source.drift (0, 0) : 0.0f, dHR = source.drift ? source.drift (0, 1) : 0.0f;
    const float dLL = source.drift ? source.drift (1, 0) : 0.0f, dLR = source.drift ? source.drift (1, 1) : 0.0f;
    const float sp = value (spread) * 0.01f * 0.5f;

    auto makeCurve = [&] (float offHp, float offLp)
    {
        juce::Path p;
        bool first = true;
        for (float x = plot.getX(); x <= plot.getRight() + 2.0f; x += 2.0f)
        {
            const double db = curveDb (xToFreq (x), offHp, offLp, rate);
            const float y = juce::jlimit (plot.getY() - 10.0f, plot.getBottom() + 10.0f, dbToY (db));
            if (first) p.startNewSubPath (x, y); else p.lineTo (x, y);
            first = false;
        }
        return p;
    };

    if (std::abs (sp) > 0.001f || std::abs (dHL - dHR) + std::abs (dLL - dLR) > 0.002f)
    {
        g.setColour (violet.withAlpha (0.28f));
        g.strokePath (makeCurve (dHL - sp, dLL - sp), juce::PathStrokeType (1.0f));
        g.setColour (magenta.withAlpha (0.22f));
        g.strokePath (makeCurve (dHR + sp, dLR + sp), juce::PathStrokeType (1.0f));
    }

    const auto curve = makeCurve (0.5f * (dHL + dHR), 0.5f * (dLL + dLR));
    juce::Path fill (curve);
    fill.lineTo (plot.getRight() + 2.0f, plot.getBottom() + 10.0f);
    fill.lineTo (plot.getX(), plot.getBottom() + 10.0f);
    fill.closeSubPath();
    juce::ColourGradient grad (violet.withAlpha (0.16f), 0.0f, dbToY (0.0), violet.withAlpha (0.0f), 0.0f, plot.getBottom(), false);
    g.setGradientFill (grad);
    g.fillPath (fill);

    // Trait neon "baveux" : halos larges tres transparents, puis le trait
    g.setColour (violet.withAlpha (0.035f));
    g.strokePath (curve, juce::PathStrokeType (16.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    CCBLookAndFeel::strokeGlow (g, curve, violet, 2.2f, 1.4f);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.strokePath (curve, juce::PathStrokeType (0.8f));

    // Lignes de balayage du moniteur
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    for (float y = plot.getY(); y < plot.getBottom(); y += 3.0f)
        g.fillRect (plot.getX(), y, plot.getWidth(), 1.0f);

    g.restoreState();

    // Noeuds
    for (int i = 0; i < 2; ++i)
    {
        const auto& n = nodes[(size_t) i];
        const auto pos = nodePosition (n);
        const bool on = value (n.on) > 0.5f;
        const bool active = hover == i || dragging == i;
        const float r = active ? 9.0f : 7.5f;
        const auto c = on ? (i == 0 ? violet : magenta) : dim;
        if (on)
        {
            g.setColour (c.withAlpha (active ? 0.25f : 0.12f));
            g.fillEllipse (pos.x - r * 2.0f, pos.y - r * 2.0f, r * 4.0f, r * 4.0f);
        }
        g.setColour (juce::Colour (0xff06070a));
        g.fillEllipse (pos.x - r, pos.y - r, r * 2.0f, r * 2.0f);
        g.setColour (c);
        g.drawEllipse (pos.x - r, pos.y - r, r * 2.0f, r * 2.0f, active ? 2.2f : 1.6f);
        g.setFont (CCBLookAndFeel::titleFont (10.0f));
        g.drawText (n.name, juce::Rectangle<float> (pos.x - r, pos.y - r, r * 2.0f, r * 2.0f), juce::Justification::centred);
    }

    const bool wheelShown = wheelNode >= 0 && juce::Time::getMillisecondCounterHiRes() < wheelUntil;
    const int info = dragging >= 0 ? dragging : (wheelShown ? wheelNode : hover);
    if (info >= 0)
        drawNodeInfo (g, nodes[(size_t) info]);
}

//==============================================================================
void FilterScreen::mouseMove (const juce::MouseEvent& e)
{
    const int h = hitNode (e.position);
    if (h != hover) { hover = h; repaint(); }
    setMouseCursor (h >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
}

void FilterScreen::mouseExit (const juce::MouseEvent&)
{
    hover = -1;
    repaint();
}

void FilterScreen::mouseDown (const juce::MouseEvent& e)
{
    const int h = hitNode (e.position);
    if (h < 0)
        return;
    auto& n = nodes[(size_t) h];

    if (e.mods.isPopupMenu())
    {
        n.on->beginChangeGesture();
        setValue (n.on, value (n.on) > 0.5f ? 0.0f : 1.0f);
        n.on->endChangeGesture();
        repaint();
        return;
    }

    dragging = h;
    dragStart = e.position;
    dragFreqStart = value (n.freq);
    dragResStart = value (n.res);
    n.freq->beginChangeGesture();
    n.res->beginChangeGesture();
}

void FilterScreen::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0)
        return;
    auto& n = nodes[(size_t) dragging];
    const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
    const auto d = (e.position - dragStart) * fine;

    const float x0 = freqToX (dragFreqStart);
    setValue (n.freq, (float) xToFreq (x0 + d.x));
    const float resDb = (float) yToDb (dbToY (-3.0 + resDbSpan * dragResStart * 0.01) + d.y);
    setValue (n.res, juce::jlimit (0.0f, 100.0f, (resDb + 3.0f) / resDbSpan * 100.0f));
    repaint();
}

void FilterScreen::mouseUp (const juce::MouseEvent&)
{
    if (dragging < 0)
        return;
    auto& n = nodes[(size_t) dragging];
    n.freq->endChangeGesture();
    n.res->endChangeGesture();
    dragging = -1;
    repaint();
}

void FilterScreen::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int h = hitNode (e.position);
    if (h < 0)
        return;
    auto& n = nodes[(size_t) h];
    for (auto* p : { n.freq, n.res, n.slope })
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    }
    repaint();
}

void FilterScreen::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    int h = hitNode (e.position);
    if (h < 0)
    {
        // Pas sur un noeud : le plus proche horizontalement
        const float dh = std::abs (e.position.x - freqToX (value (nodes[0].freq)));
        const float dl = std::abs (e.position.x - freqToX (value (nodes[1].freq)));
        h = dh <= dl ? 0 : 1;
    }
    auto& n = nodes[(size_t) h];
    const float step = (e.mods.isShiftDown() ? 0.5f : 3.0f) * (w.deltaY > 0 ? 1.0f : (w.deltaY < 0 ? -1.0f : 0.0f));
    if (juce::exactlyEqual (step, 0.0f))
        return;
    n.slope->beginChangeGesture();
    setValue (n.slope, juce::jlimit (6.0f, 72.0f, value (n.slope) + step));
    n.slope->endChangeGesture();
    wheelNode = h;
    wheelUntil = juce::Time::getMillisecondCounterHiRes() + 1200.0;
    repaint();
}

} // namespace ccb
