#include "DistortionScreen.h"

namespace ccb
{

using Dist = DistortionProcessor;
namespace col = colours;

namespace
{
    constexpr int curvePoints = 200;
    constexpr int historySize = 8192, scopeSamples = 1600;
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
}

DistortionScreen::DistortionScreen (juce::AudioProcessorValueTreeState& state, Dist& d,
                                    std::function<int (float*, int)> read, juce::Colour acc)
    : CCBScreen (acc, 30), dsp (d), readOutput (std::move (read)),
      pDrive (state.getRawParameterValue (Dist::IDs::drive)),
      pMode  (state.getRawParameterValue (Dist::IDs::mode)),
      pChar  (state.getRawParameterValue (Dist::IDs::character)),
      pBias  (state.getRawParameterValue (Dist::IDs::bias)),
      history ((size_t) historySize, 0.0f), pull (4096, 0.0f)
{
    setDragAxes ({ state.getParameter (Dist::IDs::drive), 520.0f, "Drive" },
                 { state.getParameter (Dist::IDs::character), 300.0f, "Character" },
                 { state.getParameter (Dist::IDs::bias), 300.0f, "Bias" });
    setOpaque (false);
}

juce::Point<float> DistortionScreen::toScreen (float x, float y) const
{
    // domaine affiche : entree -1..1, sortie -1.15..1.15
    constexpr float yr = 1.15f;
    return { plot.getX() + (x + 1.0f) * 0.5f * plot.getWidth(),
             plot.getCentreY() - juce::jlimit (-yr, yr, y) / yr * plot.getHeight() * 0.5f };
}

void DistortionScreen::rebuild()
{
    // Courbe carree au centre de l'ecran (l'oscilloscope occupe toute la largeur)
    auto r = getLocalBounds().toFloat().reduced (12.0f, 26.0f);
    plot = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight() * 1.6f), r.getHeight());

    lastDrive = pDrive->load(); lastMode = pMode->load(); lastChar = pChar->load(); lastBias = pBias->load();
    const auto mode = static_cast<Dist::Mode> (juce::jlimit (0, Dist::numModes - 1, (int) lastMode));
    const float g   = Dist::driveToGain (lastDrive * 0.01f);
    const float c   = lastChar * 0.01f;
    const float off = Dist::biasToOffset (lastBias * 0.01f);

    float ys[curvePoints + 1];
    float peak = 0.0f;
    for (int i = 0; i <= curvePoints; ++i)
    {
        const float x = -1.0f + 2.0f * (float) i / (float) curvePoints;
        ys[i] = Dist::transfer (mode, c, g, off, x);
        peak = juce::jmax (peak, std::abs (ys[i]));
    }
    // la forme compte plus que le niveau (l'auto gain s'en charge) : la courbe tient dans l'ecran
    displayScale = peak > 1.05f ? 1.05f / peak : 1.0f;

    ghost = curve;
    curve.clear();
    for (int i = 0; i <= curvePoints; ++i)
    {
        const auto p = toScreen (-1.0f + 2.0f * (float) i / (float) curvePoints, ys[i] * displayScale);
        if (i == 0) curve.startNewSubPath (p); else curve.lineTo (p);
    }
    if (ghost.isEmpty()) ghost = curve;
}

void DistortionScreen::advance (float)
{
    const bool changed = ! juce::exactlyEqual (lastDrive, pDrive->load()) || ! juce::exactlyEqual (lastMode, pMode->load())
                      || ! juce::exactlyEqual (lastChar, pChar->load()) || ! juce::exactlyEqual (lastBias, pBias->load());
    if (changed)
        rebuild();
    else if (! ghost.isEmpty())
        ghost = curve; // la remanence s'eteint

    level = juce::jmax (juce::jmin (1.0f, dsp.takeInputLevel()), level * 0.86f);
    flicker = 0.88f + 0.12f * rng.nextFloat();

    if (readOutput)
    {
        int got;
        while ((got = readOutput (pull.data(), (int) pull.size())) > 0)
            for (int i = 0; i < got; ++i)
            {
                history[(size_t) writePos] = pull[(size_t) i];
                writePos = (writePos + 1) % historySize;
            }
    }
    repaint();
}

void DistortionScreen::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();

    // ecran
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0a0810), r.getCentreX(), r.getCentreY(),
                                             juce::Colour (0xff030205), r.getX(), r.getY(), true));
    g.fillRoundedRectangle (r, 5.0f);

    // Oscilloscope de la sortie, en fond sur toute la largeur (declenche sur un passage par zero)
    {
        int start = (writePos - scopeSamples - 400 + historySize) % historySize;
        for (int k = 0; k < 400; ++k)
        {
            const int i0 = (start + k) % historySize, i1 = (i0 + 1) % historySize;
            if (history[(size_t) i0] <= 0.0f && history[(size_t) i1] > 0.0f) { start = i1; break; }
        }
        juce::Path scope;
        const float midY = r.getCentreY(), amp = r.getHeight() * 0.42f;
        for (int k = 0; k < scopeSamples; k += 2)
        {
            const float v = juce::jlimit (-1.2f, 1.2f, history[(size_t) ((start + k) % historySize)]);
            const float x = r.getX() + 6.0f + (r.getWidth() - 12.0f) * (float) k / (float) scopeSamples;
            if (k == 0) scope.startNewSubPath (x, midY - v * amp); else scope.lineTo (x, midY - v * amp);
        }
        g.setColour (col::magenta.withAlpha (0.10f));
        g.strokePath (scope, juce::PathStrokeType (3.0f));
        g.setColour (col::magenta.withAlpha (0.28f));
        g.strokePath (scope, juce::PathStrokeType (1.0f));
    }

    // grille
    g.setColour (accent.withAlpha (0.07f));
    for (float v : { -0.5f, 0.5f })
    {
        g.drawLine ({ toScreen (v, -1.15f), toScreen (v, 1.15f) }, 1.0f);
        g.drawLine ({ toScreen (-1.0f, v), toScreen (1.0f, v) }, 1.0f);
    }
    g.setColour (accent.withAlpha (0.14f));
    g.drawLine ({ toScreen (0.0f, -1.15f), toScreen (0.0f, 1.15f) }, 1.0f);
    g.drawLine ({ toScreen (-1.0f, 0.0f), toScreen (1.0f, 0.0f) }, 1.0f);

    // diagonale de reference : le signal propre
    {
        juce::Path diag;
        diag.startNewSubPath (toScreen (-1.0f, -1.0f));
        diag.lineTo (toScreen (1.0f, 1.0f));
        juce::Path dashed;
        const float dashes[] = { 3.0f, 5.0f };
        juce::PathStrokeType (1.0f).createDashedStroke (dashed, diag, dashes, 2);
        g.setColour (col::dim.withAlpha (0.3f));
        g.fillPath (dashed);
    }

    // remanence du phosphore + aberration chromatique
    g.setColour (accent.withAlpha (0.12f * flicker));
    g.strokePath (ghost, juce::PathStrokeType (2.0f));
    g.setColour (col::magenta.withAlpha (0.28f * flicker));
    g.strokePath (curve, juce::PathStrokeType (1.4f), juce::AffineTransform::translation (1.6f, 0.8f));

    // courbe neon
    const float hot = isDraggingAxes() ? 1.3f : 1.0f;
    g.setColour (accent.withAlpha (0.10f * flicker * hot));
    g.strokePath (curve, juce::PathStrokeType (11.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent.withAlpha (0.28f * flicker * hot));
    g.strokePath (curve, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent.interpolatedWith (juce::Colours::white, 0.35f).withAlpha (flicker));
    g.strokePath (curve, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // le signal reel : deux points sur la courbe, aux cretes du niveau d'entree
    if (level > 0.003f)
    {
        const auto mode = static_cast<Dist::Mode> (juce::jlimit (0, Dist::numModes - 1, (int) lastMode));
        const float gain = Dist::driveToGain (lastDrive * 0.01f), off = Dist::biasToOffset (lastBias * 0.01f);
        for (float x : { -level, level })
        {
            const auto p = toScreen (x, Dist::transfer (mode, lastChar * 0.01f, gain, off, x) * displayScale);
            g.setColour (accent.withAlpha (0.25f));
            g.fillEllipse (juce::Rectangle<float> (16.0f, 16.0f).withCentre (p));
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (p));
        }
    }

    // lignes de balayage + bord
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    for (float y = r.getY() + 1.0f; y < r.getBottom(); y += 2.0f)
        g.fillRect (r.getX(), y, r.getWidth(), 0.8f);
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);

    // legendes
    g.setFont (CCBLookAndFeel::monoFont (13.0f));
    g.setColour (accent.withAlpha (0.75f));
    const auto modeName = Dist::modeNames()[juce::jlimit (0, Dist::numModes - 1, (int) lastMode)].toUpperCase();
    g.drawText (modeName, r.reduced (12.0f, 8.0f), juce::Justification::topLeft, false);
    g.setColour (col::dim.withAlpha (0.8f));
    g.drawText (fr ("ENTRÉE → SORTIE"), r.reduced (90.0f, 8.0f), juce::Justification::topRight, false);

    drawHint (g, fr ("glisser : ↔ Drive  ↕ Character  //  Alt + glisser : Bias  //  Maj = fin  //  double-clic = défaut"));
    drawAxesInfo (g);
}

} // namespace ccb
