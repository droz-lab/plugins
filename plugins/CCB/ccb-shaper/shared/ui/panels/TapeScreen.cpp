#include "TapeScreen.h"

namespace ccb
{

namespace
{
    constexpr float columnPx = 2.0f;          // largeur d'une colonne imprimee
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
}

TapeScreen::TapeScreen (Source s, juce::AudioProcessorValueTreeState& state, const juce::String& driveID,
                        const juce::String& wowID, juce::Colour a)
    : CCBScreen (a, 30), source (std::move (s)), pull (4096, 0.0f), columns ((size_t) numColumns)
{
    setDragAxes ({ state.getParameter (driveID), 520.0f, "Drive" },
                 { state.getParameter (wowID), 300.0f, "Wow" });
    setOpaque (false);
}

void TapeScreen::advance (float dt)
{
    const bool run = source.running ? source.running() : true;
    motion += ((run ? 1.0f : 0.0f) - motion) * juce::jmin (1.0f, dt * 2.5f);   // demarrage / arret doux
    clock += dt;

    const float ips = source.ips ? source.ips() : 15.0f;
    const float wowSig = source.wowSignal ? source.wowSignal() : 0.0f;
    const float wow = source.wow ? source.wow() : 0.0f;
    const float flutter = source.flutter ? source.flutter() : 0.0f;
    lastWow = wowSig * wow;

    // Bobines : la vitesse suit Speed, le wow et le flutter la rendent irreguliere
    const float flutterWobble = 0.12f * flutter * std::sin (clock * 2.0f * juce::MathConstants<float>::pi * 9.0f);
    const float wobble = 1.0f + 0.35f * wow * wowSig + flutterWobble;
    const float omegaR = juce::MathConstants<float>::twoPi * 0.04f * ips * wobble * motion;
    const float omegaL = omegaR * (0.55f / 0.86f);   // la bobine pleine tourne moins vite
    angleL = std::fmod (angleL + omegaL * dt, juce::MathConstants<float>::twoPi);
    angleR = std::fmod (angleR + omegaR * dt, juce::MathConstants<float>::twoPi);
    counter = std::fmod (counter + dt * ips * 0.1f * motion, 10000.0f);

    // Forme d'onde : une colonne par tranche de temps, plus serree quand la bande va vite
    const double fs = source.hostRate ? juce::jmax (8000.0, source.hostRate()) : 48000.0;
    const float colsPerSecond = 5.0f * ips * juce::jmax (0.05f, motion);
    const int perColumn = juce::jmax (1, (int) (fs / colsPerSecond));
    const float drive = source.drive ? source.drive() : 0.0f;

    int got = 0;
    if (source.readOutput)
    {
        while ((got = source.readOutput (pull.data(), (int) pull.size())) > 0)
        {
            for (int i = 0; i < got; ++i)
            {
                accLo = juce::jmin (accLo, pull[(size_t) i]);
                accHi = juce::jmax (accHi, pull[(size_t) i]);
                if (++accCount >= perColumn)
                {
                    newest = (newest + 1) % numColumns;
                    auto& c = columns[(size_t) newest];
                    c.lo = accLo; c.hi = accHi;
                    c.wow = lastWow + flutterWobble * 0.6f;
                    c.heat = juce::jlimit (0.0f, 1.0f, drive * (0.35f + 0.9f * juce::jmax (accHi, -accLo)));
                    accLo = accHi = 0.0f;
                    accCount = 0;
                }
            }
        }
    }
    repaint();
}

void TapeScreen::drawReel (juce::Graphics& g, juce::Point<float> c, float flangeR, float packR, float angle, bool lit) const
{
    using namespace colours;
    g.setColour (juce::Colour (0xff15161c));
    g.fillEllipse (juce::Rectangle<float> (packR * 2.0f, packR * 2.0f).withCentre (c));
    g.setColour (juce::Colour (0xff1f212a));
    for (float r = flangeR * 0.26f; r < packR; r += 3.0f)
        g.drawEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c), 0.6f);

    g.setColour (line);
    g.drawEllipse (juce::Rectangle<float> (flangeR * 2.0f, flangeR * 2.0f).withCentre (c), 1.5f);
    for (int i = 0; i < 3; ++i)
    {
        const float a = angle + (float) i * juce::MathConstants<float>::twoPi / 3.0f;
        juce::Path win;
        win.addCentredArc (c.x, c.y, flangeR * 0.62f, flangeR * 0.62f, 0.0f, a - 0.55f, a + 0.55f, true);
        win.addCentredArc (c.x, c.y, flangeR * 0.92f, flangeR * 0.92f, 0.0f, a + 0.42f, a - 0.42f, false);
        win.closeSubPath();
        g.setColour (accent.withAlpha (lit ? 0.06f : 0.03f));
        g.fillPath (win);
        CCBLookAndFeel::strokeGlow (g, win, accent.withAlpha (lit ? 0.55f : 0.25f), 1.2f, lit ? 0.6f : 0.0f);
    }

    const float hubR = flangeR * 0.2f;
    g.setColour (juce::Colour (0xff0b0c10));
    g.fillEllipse (juce::Rectangle<float> (hubR * 2.0f, hubR * 2.0f).withCentre (c));
    g.setColour (text.withAlpha (0.75f));
    g.drawEllipse (juce::Rectangle<float> (hubR * 2.0f, hubR * 2.0f).withCentre (c), 1.5f);
    for (int i = 0; i < 3; ++i)
    {
        const float a = angle + (float) i * juce::MathConstants<float>::twoPi / 3.0f;
        g.drawLine ({ c.getPointOnCircumference (hubR * 0.35f, a), c.getPointOnCircumference (hubR * 0.95f, a) }, 2.0f);
    }
}

void TapeScreen::paint (juce::Graphics& g)
{
    using namespace colours;
    auto area = getLocalBounds().toFloat();
    const bool lit = motion > 0.5f;
    const float drive = source.drive ? source.drive() : 0.0f;

    // Fenetre de la platine
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (area, metrics::corner);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (area.reduced (0.5f), metrics::corner, 1.0f);

    const float h = area.getHeight();
    const float flangeR = h * 0.33f;
    const auto cl = juce::Point<float> (area.getX() + area.getWidth() * 0.17f, area.getY() + h * 0.40f);
    const auto cr = juce::Point<float> (area.getX() + area.getWidth() * 0.83f, area.getY() + h * 0.40f);
    const float packL = flangeR * 0.86f, packR = flangeR * 0.55f;

    // Bande : sous les bobines, une large piste ou la sortie s'imprime
    const float bandY = area.getY() + h * 0.80f, bandH = h * 0.17f;
    const float headX = area.getCentreX() - 150.0f;
    const auto band = juce::Rectangle<float> (cl.x, bandY - bandH * 0.5f, cr.x - cl.x, bandH);

    juce::Path path;
    path.startNewSubPath (cl.x - packL, cl.y);
    path.quadraticTo (cl.x - packL, bandY, cl.x, bandY);
    path.lineTo (cr.x, bandY);
    path.quadraticTo (cr.x + packR, bandY, cr.x + packR, cr.y);
    g.setColour (juce::Colour (0xff2a2420));
    g.strokePath (path, juce::PathStrokeType (3.0f));

    g.setColour (juce::Colour (0xff17130f));
    g.fillRect (band);
    g.setColour (juce::Colour (0xff2a2420));
    g.drawRect (band, 1.0f);

    // Forme d'onde imprimee : de la tete vers la bobine de droite
    {
        g.saveState();
        g.reduceClipRegion (band.withLeft (headX).toNearestInt());
        const float amp = bandH * 0.45f * 2.2f;   // affichage seulement : la forme d'onde remplit la bande
        const auto cool = accent, hot = juce::Colour (0xffff5a2c);
        for (int k = 0; k < numColumns; ++k)
        {
            const auto& c = columns[(size_t) ((newest - k + numColumns) % numColumns)];
            const float x = headX + (float) k * columnPx;
            if (x > band.getRight()) break;
            const float yMid = band.getCentreY() + c.wow * bandH * 0.22f;
            const float fade = 1.0f - 0.65f * (float) k / (float) numColumns;
            const auto col = cool.interpolatedWith (hot, c.heat);
            const float lim = bandH * 0.46f;
            const float y1 = yMid - juce::jmin (lim, c.hi * amp), y2 = yMid + juce::jmin (lim, -c.lo * amp);
            if (c.heat > 0.05f)
            {
                g.setColour (col.withAlpha (0.18f * c.heat * fade));
                g.fillRect (x - 1.0f, y1 - 3.0f, columnPx + 2.0f, (y2 - y1) + 6.0f);
            }
            g.setColour (col.withAlpha (0.85f * fade));
            g.fillRect (x, y1, columnPx * 0.8f, juce::jmax (1.0f, y2 - y1));
        }
        g.restoreState();
    }

    // Bande vierge avant la tete
    g.setColour (dim.withAlpha (0.12f));
    for (float x = band.getX() + 4.0f; x < headX - 4.0f; x += 9.0f)
        g.fillRect (x, band.getCentreY(), 4.0f, 1.0f);

    // Tete de lecture : s'allume quand la bande defile, chauffe avec le drive
    const auto headRect = juce::Rectangle<float> (18.0f, bandH + 16.0f).withCentre ({ headX - 9.0f, band.getCentreY() });
    g.setColour (juce::Colour (0xff1a1c24));
    g.fillRoundedRectangle (headRect, 2.0f);
    juce::Path hp;
    hp.addRoundedRectangle (headRect, 2.0f);
    CCBLookAndFeel::strokeGlow (g, hp, lit ? magenta.interpolatedWith (juce::Colour (0xffff5a2c), drive) : line,
                                1.2f, lit ? motion * (0.6f + drive) : 0.0f);

    drawReel (g, cl, flangeR, packL, angleL, lit);
    drawReel (g, cr, flangeR, packR, angleR, lit);

    // Afficheur central : vitesse et compteur
    const float ips = source.ips ? source.ips() : 15.0f;
    auto mid = juce::Rectangle<float> (240.0f, 100.0f).withCentre ({ area.getCentreX(), area.getY() + h * 0.30f });
    g.setColour (dim);
    g.setFont (CCBLookAndFeel::titleFont (12.0f));
    g.drawText ("TAPE SPEED", mid.removeFromTop (18.0f), juce::Justification::centred);
    g.setColour (lit ? accent : dim);
    g.setFont (CCBLookAndFeel::monoFont (34.0f));
    g.drawText (juce::String (ips, ips < 10.0f ? 1 : 0) + " ips", mid.removeFromTop (40.0f), juce::Justification::centred);
    g.setColour (text.withAlpha (0.55f));
    g.setFont (CCBLookAndFeel::monoFont (15.0f));
    g.drawText (juce::String (counter, 1).paddedLeft ('0', 6), mid.removeFromTop (22.0f), juce::Justification::centred);

    // Voyant de lecture
    const auto dot = juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ area.getX() + 18.0f, area.getY() + 18.0f });
    g.setColour (lit ? magenta : line);
    g.fillEllipse (dot);
    g.setColour (dim);
    g.setFont (CCBLookAndFeel::titleFont (11.0f));
    g.drawText (lit ? "PLAY" : "BYPASS", juce::Rectangle<float> (80.0f, 16.0f).withPosition (area.getX() + 28.0f, area.getY() + 10.0f),
                juce::Justification::centredLeft);

    drawHint (g, fr ("glisser : ↔ Drive  ↕ Wow  //  Maj = fin  //  double-clic = défaut"));
    drawAxesInfo (g);
}

} // namespace ccb
