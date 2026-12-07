#include "CCBNoiseScope.h"
#include "CCBLookAndFeel.h"

namespace ccb
{

CCBNoiseScope::CCBNoiseScope (Source s, juce::AudioProcessorValueTreeState& state, const juce::String& thresholdID,
                              juce::Colour inputColour, juce::Colour noiseCol)
    : source (std::move (s)), inColour (inputColour), noiseColour (noiseCol)
{
    inHistory.assign ((size_t) historySize, minDb - 10.0f);
    noiseHistory.assign ((size_t) historySize, minDb - 10.0f);

    thresholdParam = state.getParameter (thresholdID);
    jassert (thresholdParam != nullptr);
    thresholdAttachment = std::make_unique<juce::ParameterAttachment> (*thresholdParam, [this] (float v)
    {
        thresholdDb = v;
        repaint();
    });
    thresholdAttachment->sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::NormalCursor);
    startTimerHz (60);
}

CCBNoiseScope::~CCBNoiseScope() { stopTimer(); }

void CCBNoiseScope::visibilityChanged()
{
    // Cache : on arrete de rafraichir (on continue d'enregistrer a cadence reduite)
    startTimerHz (isVisible() ? 60 : 10);
}

void CCBNoiseScope::timerCallback()
{
    const float in = source.inputDb ? source.inputDb() : minDb - 10.0f;
    const float nz = source.noiseDb ? source.noiseDb() : minDb - 10.0f;
    // Leger lissage du niveau de bruit (les crackles sautent beaucoup)
    smoothNoise = nz > smoothNoise ? smoothNoise + 0.6f * (nz - smoothNoise) : smoothNoise + 0.25f * (nz - smoothNoise);
    inHistory[(size_t) writePos] = juce::jlimit (minDb - 10.0f, maxDb + 6.0f, in);
    noiseHistory[(size_t) writePos] = juce::jlimit (minDb - 10.0f, maxDb + 6.0f, smoothNoise);
    writePos = (writePos + 1) % historySize;
    repaint();
}

juce::Rectangle<float> CCBNoiseScope::plotArea() const
{
    return getLocalBounds().toFloat().reduced (10.0f, 10.0f).withTrimmedRight (34.0f).withTrimmedTop (16.0f);
}

float CCBNoiseScope::dbToY (float db) const
{
    const auto a = plotArea();
    const float t = (juce::jlimit (minDb, maxDb, db) - minDb) / (maxDb - minDb);
    return a.getBottom() - t * a.getHeight();
}

float CCBNoiseScope::yToDb (float y) const
{
    const auto a = plotArea();
    return minDb + (a.getBottom() - y) / a.getHeight() * (maxDb - minDb);
}

bool CCBNoiseScope::nearThreshold (float y) const { return std::abs (y - dbToY (thresholdDb)) < 8.0f; }

void CCBNoiseScope::paint (juce::Graphics& g)
{
    using namespace colours;
    auto bounds = getLocalBounds().toFloat();

    // Ecran : fond plus sombre, cadre, legere lueur verte
    g.setColour (juce::Colour (0xff05070a));
    g.fillRoundedRectangle (bounds, metrics::corner);
    juce::ColourGradient glow (noiseColour.withAlpha (0.06f), bounds.getCentreX(), bounds.getCentreY(),
                               juce::Colours::transparentBlack, bounds.getX(), bounds.getY(), true);
    g.setGradientFill (glow);
    g.fillRoundedRectangle (bounds, metrics::corner);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), metrics::corner, 1.0f);

    const auto a = plotArea();

    // Grille (tous les 12 dB) et graduations
    g.setFont (CCBLookAndFeel::monoFont (12.0f));
    for (float db = minDb; db <= maxDb + 0.1f; db += 12.0f)
    {
        const float y = dbToY (db);
        g.setColour (line.withAlpha (0.55f));
        for (float x = a.getX(); x < a.getRight(); x += 6.0f)
            g.fillRect (x, y, 2.0f, 1.0f);
        g.setColour (dim);
        g.drawText (juce::String ((int) db), juce::Rectangle<float> (a.getRight() + 4.0f, y - 8.0f, 32.0f, 16.0f),
                    juce::Justification::centredLeft);
    }
    for (int k = 1; k < 7; ++k)
    {
        const float x = a.getX() + a.getWidth() * (float) k / 7.0f;
        g.setColour (line.withAlpha (0.35f));
        for (float y = a.getY(); y < a.getBottom(); y += 6.0f)
            g.fillRect (x, y, 1.0f, 2.0f);
    }

    // Courbes (la plus ancienne a gauche, la plus recente a droite)
    auto buildPath = [&] (const std::vector<float>& h, bool closed)
    {
        juce::Path p;
        for (int k = 0; k < historySize; ++k)
        {
            const int idx = (writePos + k) % historySize;
            const float x = a.getX() + a.getWidth() * (float) k / (float) (historySize - 1);
            const float y = dbToY (h[(size_t) idx]);
            if (k == 0) p.startNewSubPath (x, y);
            else        p.lineTo (x, y);
        }
        if (closed)
        {
            p.lineTo (a.getRight(), a.getBottom());
            p.lineTo (a.getX(), a.getBottom());
            p.closeSubPath();
        }
        return p;
    };

    {
        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (a.toNearestInt());
        auto fill = buildPath (inHistory, true);
        juce::ColourGradient fg (inColour.withAlpha (0.22f), 0.0f, a.getY(), inColour.withAlpha (0.02f), 0.0f, a.getBottom(), false);
        g.setGradientFill (fg);
        g.fillPath (fill);
        CCBLookAndFeel::strokeGlow (g, buildPath (inHistory, false), inColour.withAlpha (0.8f), 1.3f, 0.6f);
        CCBLookAndFeel::strokeGlow (g, buildPath (noiseHistory, false), noiseColour, 2.0f, 1.4f);
    }

    // Seuil : ligne deplacable
    const float ty = dbToY (thresholdDb);
    const bool active = dragging || hoverLine;
    juce::Path tl;
    tl.startNewSubPath (a.getX(), ty);
    tl.lineTo (a.getRight(), ty);
    juce::Path dashed;
    const float dashes[] = { 7.0f, 5.0f };
    juce::PathStrokeType (1.0f).createDashedStroke (dashed, tl, dashes, 2);
    g.setColour (active ? magenta : magenta.withAlpha (0.7f));
    g.fillPath (dashed);
    g.fillRect (a.getX() - 6.0f, ty - 4.0f, 6.0f, 8.0f);
    g.setFont (CCBLookAndFeel::monoFont (13.0f));
    g.drawText ((active ? juce::String ("THRESHOLD ") : juce::String ("THR ")) + juce::String (thresholdDb, 1) + " dB",
                juce::Rectangle<float> (a.getX() + 6.0f, ty - 17.0f, 220.0f, 15.0f), juce::Justification::centredLeft);

    // Legende
    g.setFont (CCBLookAndFeel::titleFont (12.5f));
    auto legend = juce::Rectangle<float> (a.getX(), bounds.getY() + 6.0f, 400.0f, 16.0f);
    g.setColour (inColour);
    g.fillRect (legend.getX(), legend.getCentreY() - 1.0f, 14.0f, 2.0f);
    g.drawText ("INPUT ENV", legend.withTrimmedLeft (20.0f), juce::Justification::centredLeft);
    g.setColour (noiseColour);
    g.fillRect (legend.getX() + 110.0f, legend.getCentreY() - 1.0f, 14.0f, 2.0f);
    g.drawText ("NOISE LEVEL", legend.withTrimmedLeft (130.0f), juce::Justification::centredLeft);

    const auto status = source.status ? source.status() : juce::String();
    if (status.isNotEmpty())
    {
        g.setColour (magenta);
        g.drawText (status, juce::Rectangle<float> (a.getRight() - 300.0f, bounds.getY() + 6.0f, 300.0f, 16.0f),
                    juce::Justification::centredRight);
    }
}

void CCBNoiseScope::mouseMove (const juce::MouseEvent& e)
{
    const bool h = nearThreshold (e.position.y);
    if (h != hoverLine)
    {
        hoverLine = h;
        setMouseCursor (h ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void CCBNoiseScope::mouseExit (const juce::MouseEvent&)
{
    hoverLine = false;
    repaint();
}

void CCBNoiseScope::mouseDown (const juce::MouseEvent& e)
{
    // On attrape la ligne, ou on clique n'importe ou dans l'ecran pour la placer.
    if (! plotArea().expanded (0.0f, 8.0f).contains (e.position))
        return;
    dragging = true;
    thresholdAttachment->beginGesture();
    mouseDrag (e);
}

void CCBNoiseScope::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const float db = juce::jlimit (minDb, maxDb, yToDb (e.position.y));
    thresholdAttachment->setValueAsPartOfGesture (std::round (db * 2.0f) * 0.5f);
}

void CCBNoiseScope::mouseUp (const juce::MouseEvent&)
{
    if (! dragging) return;
    dragging = false;
    thresholdAttachment->endGesture();
    repaint();
}

void CCBNoiseScope::mouseDoubleClick (const juce::MouseEvent&)
{
    if (thresholdParam != nullptr)
        thresholdAttachment->setValueAsCompleteGesture (thresholdParam->convertFrom0to1 (thresholdParam->getDefaultValue()));
}

} // namespace ccb
