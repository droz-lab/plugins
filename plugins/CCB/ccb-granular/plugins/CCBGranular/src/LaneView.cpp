#include "LaneView.h"

namespace ccbgran
{

using namespace ccb;
using namespace ccb::granular;
using juce::CharPointer_UTF8;

namespace
{
    juce::Image makeGlow (juce::Colour c)
    {
        constexpr int size = 96;
        juce::Image img (juce::Image::ARGB, size, size, true);
        juce::Graphics g (img);
        juce::ColourGradient grad (c.withAlpha (0.95f), size * 0.5f, size * 0.5f, c.withAlpha (0.0f), size * 0.5f, 0.0f, true);
        grad.addColour (0.3, c.withAlpha (0.42f));
        grad.addColour (0.6, c.withAlpha (0.1f));
        g.setGradientFill (grad);
        g.fillEllipse (0.0f, 0.0f, (float) size, (float) size);
        return img;
    }

    float paramValue (juce::RangedAudioParameter* p) { return p->convertFrom0to1 (p->getValue()); }
    juce::String u8 (const char* s) { return juce::String (CharPointer_UTF8 (s)); }

    constexpr float markerStrip = 16.0f, zoneStrip = 18.0f;
}

//==============================================================================
LaneScreen::LaneScreen (CCBGranularProcessor& p, int l)
    : proc (p), engine (p.getEngine()), lane (l),
      colour (palette::lane (l)), alt (palette::laneAlt (l)),
      glow (makeGlow (palette::lane (l))), glowAlt (makeGlow (palette::laneAlt (l)))
{
    auto& s = p.getState();
    auto get = [&s, l] (const char* id) { return s.getParameter (ids::lane (l, id)); };
    position = get (ids::position);  freeze = get (ids::freeze);  scan = get (ids::scan);  key = get (ids::key);
    window = get (ids::window);  shape = get (ids::shape);  sync = get (ids::sync);
    zoneStart = get (ids::zoneStart);  zoneEnd = get (ids::zoneEnd);
    warp = get (ids::warp);  warpMode = get (ids::warpMode);  bpm = get (ids::bpm);  grid = get (ids::grid);
    trim = get (ids::trim);  tonal = get (ids::tonal);
    grains.reserve (512);
    setTooltip (u8 ("Glisse sur la forme d'onde : les grains suivent la t\xc3\xaate de lecture. Crochets du bas : zone des grains "
                    "(double-clic : tout le sample). Warp : triangles du haut = marqueurs (Alt = aimant, clic droit = retirer), "
                    "double-clic = nouveau marqueur."));
}

juce::Rectangle<float> LaneScreen::waveArea() const
{
    return getLocalBounds().toFloat().reduced (1.0f).withTrimmedBottom ((float) footH);
}

bool LaneScreen::warpOn() const
{
    return paramValue (warp) > 0.5f && engine.getBank().getShared (lane) != nullptr;
}

double LaneScreen::gridBeats() const
{
    return gridDivisions()[(size_t) juce::jlimit (0, (int) gridDivisions().size() - 1, juce::roundToInt (paramValue (grid)))].beats;
}

float LaneScreen::xOfBeat (double beat, double total) const
{
    const auto w = waveArea();
    return w.getX() + (float) (beat / juce::jmax (1.0e-6, total)) * w.getWidth();
}

void LaneScreen::addGrain (const GranularEngine::GrainEvent& e)
{
    if (grains.size() >= 400)
        grains.erase (grains.begin());
    grains.push_back ({ e.position, 0.0f, juce::jmax (0.05f, e.duration), e.speed, e.amp, e.pan, e.octave, e.colour });
}

void LaneScreen::advance (float dt)
{
    for (auto& g : grains)
        g.age += dt;
    grains.erase (std::remove_if (grains.begin(), grains.end(), [] (const VisualGrain& g) { return g.age >= g.dur; }),
                  grains.end());
    repaint();
}

juce::String LaneScreen::stateText() const
{
    if (drag == Drag::head)
        return u8 ("SCRUB \xc2\xb7 LES GRAINS SUIVENT LA SOURIS");
    if (drag == Drag::marker)
        return snapping ? u8 ("AIMANT SUR LA GRILLE") : u8 ("ALT = AIMANT SUR LA GRILLE");
    if (drag == Drag::zoneStart || drag == Drag::zoneEnd)
        return "ZONE " + zoneStart->getCurrentValueAsText() + u8 (" \xe2\x86\x92 ") + zoneEnd->getCurrentValueAsText();
    if (warpOn())
    {
        const auto modeName = juce::StringArray { "BEATS", "TONES", "TEXTURE", "COMPLEX" }[juce::roundToInt (paramValue (warpMode))];
        if (proc.isWarpPending (lane))
            return "WARP " + modeName + u8 (" \xc2\xb7 CALCUL\xe2\x80\xa6");
        return "WARP " + modeName + u8 (" \xc2\xb7 ") + juce::String (paramValue (bpm), 1) + u8 (" \xe2\x86\x92 ")
             + juce::String (engine.getHostBpm(), 1) + " BPM";
    }
    if (paramValue (freeze) > 0.5f)
        return u8 ("FREEZE \xc2\xb7 SCAN EN PAUSE");
    const bool synced = paramValue (sync) > 0.5f;
    const float sc = synced ? syncScanMultiple (paramValue (scan)) : scanSpeed (paramValue (scan));
    if (std::abs (sc) < 1.0e-6f)
        return u8 ("SCAN ARR\xc3\x8aT\xc3\x89");
    if (synced)
        return u8 ("SYNC \xc2\xb7 ") + juce::String (engine.getHostBpm(), 1) + " BPM";
    return paramValue (key) > 0.5f ? juce::String ("SUIT LE CLAVIER") : u8 ("HAUTEUR FIXE \xc2\xb7 1 NUAGE");
}

void LaneScreen::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff06070a));
    g.fillRoundedRectangle (bounds, 6.0f);

    auto sample = engine.getBank().getShared (lane);
    const auto wave = waveArea();
    const float mid = wave.getCentreY(), amp = wave.getHeight() * 0.40f;

    juce::ColourGradient fog (colour.withAlpha (0.06f), 0.0f, wave.getY(), colour.withAlpha (0.07f), 0.0f, wave.getBottom(), false);
    fog.addColour (0.5, colour.withAlpha (0.015f));
    g.setGradientFill (fog);
    g.fillRect (wave);

    const float head = engine.getPlayhead (lane);
    const bool warped = warpOn();
    const auto markers = warped ? (drag == Drag::marker ? dragMarkers : proc.getMarkers (lane)) : std::vector<WarpMarker> {};
    const WarpMap map (markers);
    const double totalBeats = map.totalBeats();

    if (sample == nullptr)
    {
        g.setFont (CCBLookAndFeel::titleFont (17.0f));
        g.setColour (dragHover ? colour : colours::text.withAlpha (0.8f));
        const auto err = proc.getLoadError (lane);
        const juce::String main = proc.isLoading (lane) ? u8 ("CHARGEMENT\xe2\x80\xa6")
                                : dragHover ? juce::String ("POSE LE SAMPLE ICI") : juce::String ("GLISSE UN SAMPLE OU UNE LOOP ICI");
        g.drawText (main, wave.withTrimmedBottom (wave.getHeight() * 0.25f), juce::Justification::centred);
        g.setFont (CCBLookAndFeel::monoFont (14.0f));
        g.setColour (err.isNotEmpty() ? colours::ember : colours::dim);
        g.drawText (err.isNotEmpty() ? err : u8 ("WAV \xc2\xb7 AIFF \xc2\xb7 FLAC \xc2\xb7 MP3  \xe2\x80\x94  ou clique pour choisir un fichier"),
                    wave.withTrimmedTop (wave.getHeight() * 0.45f), juce::Justification::centredTop);
    }
    else
    {
        const double len = sample->lengthSeconds();

        // Grille des temps (warp) : mesures, temps, sous-divisions
        if (warped && totalBeats > 0.0)
        {
            const double div = gridBeats();
            const int count = (int) std::floor (totalBeats / div + 1.0e-6);
            for (int k = 0; k <= count && k < 2048; ++k)
            {
                const double b = k * div;
                const bool bar = std::abs (b / 4.0 - std::round (b / 4.0)) < 1.0e-6;
                const bool beatLine = std::abs (b - std::round (b)) < 1.0e-6;
                g.setColour (colours::text.withAlpha (bar ? 0.18f : (beatLine ? 0.08f : 0.035f)));
                const float x = xOfBeat (b, totalBeats);
                g.fillRect (x, wave.getY(), 1.0f, wave.getHeight());
                if (bar && b < totalBeats - 0.01)
                {
                    g.setFont (CCBLookAndFeel::monoFont (11.0f));
                    g.setColour (colours::dim);
                    g.drawText (juce::String ((int) std::round (b / 4.0) + 1), juce::Rectangle<float> (x + 3.0f, wave.getBottom() - zoneStrip - 14.0f, 30.0f, 12.0f),
                                juce::Justification::centredLeft);
                }
            }
        }

        // Forme d'onde (en warp : deformee par les marqueurs, axe = temps musical)
        const int cols = juce::jmax (1, (int) (wave.getWidth() / 2.0f));
        const auto& peaks = sample->peaks;
        const int np = (int) peaks.size() / 2;
        // Trim : la forme d'onde grossit avec le volume du sample
        const float trimGain = juce::Decibels::decibelsToGain (paramValue (trim));
        // Tonal : forme d'onde de la couche gardee, melangee selon le reglage
        const float tv = paramValue (tonal) * 0.01f;
        auto layers = engine.getBank().getSharedLayers (lane);
        auto warpedSample = engine.getBank().getSharedWarped (lane);
        const bool layersOnOriginal = layers != nullptr && layers->source == sample.get();
        const bool layersOnWarped = layers != nullptr && warped && warpedSample != nullptr && layers->source == warpedSample.get();
        const std::vector<float>* layerPeaks = (layersOnOriginal || layersOnWarped) && std::abs (tv) > 0.005f
                                                 ? (tv > 0.0f ? &layers->tonalPeaks : &layers->transientPeaks) : nullptr;
        const int nlp = layerPeaks != nullptr ? (int) layerPeaks->size() / 2 : 0;
        const float z0 = juce::jmin (paramValue (zoneStart), paramValue (zoneEnd)) * 0.01f;
        const float z1 = juce::jmax (paramValue (zoneStart), paramValue (zoneEnd)) * 0.01f;
        for (int i = 0; i < cols; ++i)
        {
            const float t0 = (float) i / (float) cols, t1 = (float) (i + 1) / (float) cols;
            double s0 = t0, s1 = t1;   // fraction du sample d'origine
            if (warped && totalBeats > 0.0)
            {
                s0 = map.srcAtBeat (t0 * totalBeats) / len;
                s1 = map.srcAtBeat (t1 * totalBeats) / len;
            }
            const int a = juce::jlimit (0, np - 1, (int) (s0 * np));
            const int b = juce::jlimit (a + 1, np, (int) (s1 * np) + 1);
            float lo = 0.0f, hi = 0.0f;
            for (int k = a; k < b; ++k)
            {
                lo = juce::jmin (lo, peaks[(size_t) k * 2]);
                hi = juce::jmax (hi, peaks[(size_t) k * 2 + 1]);
            }
            if (layerPeaks != nullptr && nlp > 0)
            {
                // Couche calculee sur la version warpee : meme axe que l'ecran (temps musical)
                const double l0 = layersOnWarped ? t0 : s0, l1 = layersOnWarped ? t1 : s1;
                const int la = juce::jlimit (0, nlp - 1, (int) (l0 * nlp));
                const int lb = juce::jlimit (la + 1, nlp, (int) (l1 * nlp) + 1);
                float llo = 0.0f, lhi = 0.0f;
                for (int k = la; k < lb; ++k)
                {
                    llo = juce::jmin (llo, (*layerPeaks)[(size_t) k * 2]);
                    lhi = juce::jmax (lhi, (*layerPeaks)[(size_t) k * 2 + 1]);
                }
                const float m = std::abs (tv);
                lo += (llo - lo) * m;
                hi += (lhi - hi) * m;
            }
            lo *= trimGain;
            hi *= trimGain;
            float d = std::abs (t0 - head);
            d = juce::jmin (d, 1.0f - d);
            const float near = std::exp (-d * d * 144.0f);
            const bool inZone = t0 >= z0 - 0.001f && t0 <= z1 + 0.001f;
            g.setColour (inZone ? colour.withAlpha (0.18f + 0.34f * near) : colours::dim.withAlpha (0.18f));
            const float x = wave.getX() + t0 * wave.getWidth();
            const float y1 = mid - juce::jmin (1.0f, hi * 1.4f) * amp, y2 = mid - juce::jmax (-1.0f, lo * 1.4f) * amp;
            g.fillRect (x, y1, juce::jmax (1.0f, wave.getWidth() / (float) cols - 0.6f), juce::jmax (1.0f, y2 - y1));
        }

        // Hors zone : assombri
        const float zx0 = wave.getX() + z0 * wave.getWidth(), zx1 = wave.getX() + z1 * wave.getWidth();
        g.setColour (juce::Colour (0xff06070a).withAlpha (0.55f));
        g.fillRect (juce::Rectangle<float> (wave.getX(), wave.getY(), zx0 - wave.getX(), wave.getHeight()));
        g.fillRect (juce::Rectangle<float> (zx1, wave.getY(), wave.getRight() - zx1, wave.getHeight()));

        // Attaques detectees (warp) : petits traits en bas
        if (warped && totalBeats > 0.0)
        {
            g.setColour (colours::frost.withAlpha (0.25f));
            for (double t : proc.getTransients (lane))
            {
                const float x = xOfBeat (map.beatAtSrc (t), totalBeats);
                g.fillRect (x, wave.getBottom() - zoneStrip - 6.0f, 1.0f, 5.0f);
            }
        }

        // Grains : lueurs (taille = duree, teinte decalee = colore, anneau = octave)
        const int win = juce::roundToInt (paramValue (window));
        const float sh = paramValue (shape) * 0.01f;
        for (const auto& gr : grains)
        {
            const float e = GranularEngine::windowValue (win, gr.age / gr.dur, sh) * gr.amp;
            if (e < 0.02f)
                continue;
            float pos = gr.pos + gr.speed * gr.age;
            pos -= std::floor (pos);
            const float x = wave.getX() + pos * wave.getWidth();
            const float y = mid + gr.pan * wave.getHeight() * 0.3f;
            const float r = juce::jlimit (12.0f, 52.0f, gr.dur * 70.0f) * (gr.oct > 0 ? 0.7f : (gr.oct < 0 ? 1.35f : 1.0f));
            g.setOpacity (juce::jmin (1.0f, e));
            g.drawImage (gr.colour >= 0 ? glowAlt : glow, juce::Rectangle<float> (x - r, y - r * 0.75f, r * 2.0f, r * 1.5f));
            g.setColour (colours::frost.withAlpha (juce::jmin (1.0f, 0.75f * e)));
            const float core = gr.colour >= 0 ? 1.9f : 1.4f;
            g.fillEllipse (x - core, y - core, core * 2.0f, core * 2.0f);
            if (gr.oct != 0)
            {
                g.setColour (colours::frost.withAlpha (0.45f * e));
                g.drawEllipse (x - r * 0.35f, y - r * 0.35f, r * 0.7f, r * 0.7f, 1.0f);
            }
        }
        g.setOpacity (1.0f);

        // Zone : crochets en bas
        {
            juce::Path br;
            const float yb = wave.getBottom() - 4.0f, yt = wave.getBottom() - zoneStrip + 2.0f;
            br.startNewSubPath (zx0 + 7.0f, yb); br.lineTo (zx0 + 1.0f, yb); br.lineTo (zx0 + 1.0f, yt);
            br.startNewSubPath (zx1 - 7.0f, yb); br.lineTo (zx1 - 1.0f, yb); br.lineTo (zx1 - 1.0f, yt);
            CCBLookAndFeel::strokeGlow (g, br, colour, 2.0f, drag == Drag::zoneStart || drag == Drag::zoneEnd ? 1.4f : 0.7f);
            g.setColour (colour.withAlpha (0.25f));
            g.fillRect (zx0 + 1.0f, wave.getBottom() - 5.0f, juce::jmax (0.0f, zx1 - zx0 - 2.0f), 1.0f);
        }

        // Tete de lecture
        const bool frozen = paramValue (freeze) > 0.5f;
        const float px = wave.getX() + head * wave.getWidth();
        const auto hc = frozen ? colours::frost : colour;
        for (int k = 3; k >= 1; --k)
        {
            g.setColour (hc.withAlpha (0.08f * (drag == Drag::head ? 1.6f : 1.0f)));
            g.fillRect (px - (float) k * 2.0f, wave.getY(), (float) k * 4.0f, wave.getHeight());
        }
        g.setColour (hc);
        g.fillRect (px - 1.0f, wave.getY(), 2.0f, wave.getHeight());
        if (! warped)
        {
            juce::Path tri;
            tri.addTriangle (px - 7.0f, wave.getY(), px + 7.0f, wave.getY(), px, wave.getY() + 9.0f);
            g.fillPath (tri);
        }
        if (frozen)
        {
            g.setFont (CCBLookAndFeel::monoFont (12.0f));
            g.drawText ("FREEZE", juce::Rectangle<float> (px + 6.0f, wave.getY() + markerStrip, 80.0f, 14.0f), juce::Justification::centredLeft);
        }

        // Marqueurs de warp
        if (warped)
            for (size_t k = 1; k + 1 < markers.size(); ++k)
            {
                const float x = xOfBeat (markers[k].beat, totalBeats);
                const bool active = drag == Drag::marker && dragMarker == (int) k;
                const auto mc = active && snapping ? colours::acid : colours::frost;
                juce::Path tri;
                tri.addTriangle (x - 6.0f, wave.getY() + 1.0f, x + 6.0f, wave.getY() + 1.0f, x, wave.getY() + 11.0f);
                g.setColour (mc.withAlpha (active ? 1.0f : 0.85f));
                g.fillPath (tri);
                g.setColour (mc.withAlpha (active ? 0.6f : 0.18f));
                g.fillRect (x, wave.getY() + 11.0f, 1.0f, wave.getHeight() - 11.0f);
            }
    }

    // Pied d'ecran : etat (entre les boutons poses par la lane)
    const auto foot = bounds.withTop (bounds.getBottom() - (float) footH);
    g.setColour (colours::line.withAlpha (0.6f));
    g.fillRect (bounds.getX() + 1.0f, foot.getY(), bounds.getWidth() - 2.0f, 1.0f);
    if (! stateArea.isEmpty())
    {
        g.setFont (CCBLookAndFeel::monoFont (12.5f));
        g.setColour (colour);
        g.drawFittedText (stateText(), stateArea, juce::Justification::centred, 1, 0.7f);
    }

    g.setColour (dragHover ? colour : colours::line);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, dragHover ? 2.0f : 1.0f);
}

int LaneScreen::markerAt (juce::Point<float> p, const std::vector<WarpMarker>& markers) const
{
    const auto wave = waveArea();
    if (p.y > wave.getY() + markerStrip + 2.0f)
        return -1;
    const double total = WarpMap (markers).totalBeats();
    int best = -1;
    float bd = 8.0f;
    for (size_t k = 1; k + 1 < markers.size(); ++k)
    {
        const float d = std::abs (xOfBeat (markers[k].beat, total) - p.x);
        if (d < bd) { bd = d; best = (int) k; }
    }
    return best;
}

void LaneScreen::setPositionFromX (float x)
{
    const auto wave = waveArea();
    const float z0 = juce::jmin (paramValue (zoneStart), paramValue (zoneEnd)) * 0.01f;
    const float z1 = juce::jmax (paramValue (zoneStart), paramValue (zoneEnd)) * 0.01f;
    const float t = juce::jlimit (z0, z1, (x - wave.getX()) / wave.getWidth());
    float p = t - engine.getScanOffset (lane);   // tete = Position + decalage du Scan
    p -= std::floor (p);
    position->setValueNotifyingHost (position->convertTo0to1 (p * 100.0f));
}

void LaneScreen::mouseDown (const juce::MouseEvent& e)
{
    if (engine.getBank().getShared (lane) == nullptr)
    {
        if (onEmptyClick) onEmptyClick();
        return;
    }
    const auto wave = waveArea();
    if (e.position.y > wave.getBottom())
        return;   // pied d'ecran

    if (warpOn())
    {
        auto markers = proc.getMarkers (lane);
        const int m = markerAt (e.position, markers);
        if (m >= 0)
        {
            if (e.mods.isPopupMenu())
            {
                markers.erase (markers.begin() + m);
                proc.setMarkers (lane, markers);
                return;
            }
            drag = Drag::marker;
            dragMarker = m;
            dragMarkers = markers;
            return;
        }
    }
    if (e.mods.isPopupMenu())
        return;

    // Crochets de la zone
    if (e.position.y > wave.getBottom() - zoneStrip)
    {
        const float zx0 = wave.getX() + paramValue (zoneStart) * 0.01f * wave.getWidth();
        const float zx1 = wave.getX() + paramValue (zoneEnd) * 0.01f * wave.getWidth();
        if (std::abs (e.position.x - zx0) < 10.0f || std::abs (e.position.x - zx1) < 10.0f)
        {
            drag = std::abs (e.position.x - zx0) <= std::abs (e.position.x - zx1) ? Drag::zoneStart : Drag::zoneEnd;
            (drag == Drag::zoneStart ? zoneStart : zoneEnd)->beginChangeGesture();
            return;
        }
    }

    drag = Drag::head;
    engine.setPlayheadHeld (lane, true);
    position->beginChangeGesture();
    setPositionFromX (e.position.x);
}

void LaneScreen::mouseDrag (const juce::MouseEvent& e)
{
    const auto wave = waveArea();
    const float t = juce::jlimit (0.0f, 1.0f, (e.position.x - wave.getX()) / wave.getWidth());
    switch (drag)
    {
        case Drag::head: setPositionFromX (e.position.x); break;
        case Drag::zoneStart:
            zoneStart->setValueNotifyingHost (zoneStart->convertTo0to1 (juce::jmin (t * 100.0f, paramValue (zoneEnd) - 1.0f)));
            break;
        case Drag::zoneEnd:
            zoneEnd->setValueNotifyingHost (zoneEnd->convertTo0to1 (juce::jmax (t * 100.0f, paramValue (zoneStart) + 1.0f)));
            break;
        case Drag::marker:
        {
            auto& m = dragMarkers;
            if (dragMarker <= 0 || dragMarker >= (int) m.size() - 1)
                break;
            const double total = WarpMap (m).totalBeats();
            double beat = t * total;
            snapping = e.mods.isAltDown();
            if (snapping)
            {
                const double div = gridBeats();
                beat = std::round (beat / div) * div;
            }
            const double lo = m[(size_t) dragMarker - 1].beat + 0.01, hi = m[(size_t) dragMarker + 1].beat - 0.01;
            m[(size_t) dragMarker].beat = juce::jlimit (lo, juce::jmax (lo, hi), beat);
            proc.setMarkers (lane, m);
            break;
        }
        case Drag::none: default: break;
    }
}

void LaneScreen::mouseUp (const juce::MouseEvent&)
{
    if (drag == Drag::head)
    {
        position->endChangeGesture();
        engine.setPlayheadHeld (lane, false);
    }
    else if (drag == Drag::zoneStart) zoneStart->endChangeGesture();
    else if (drag == Drag::zoneEnd) zoneEnd->endChangeGesture();
    drag = Drag::none;
    dragMarker = -1;
    snapping = false;
}

void LaneScreen::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto wave = waveArea();
    if (engine.getBank().getShared (lane) == nullptr || e.position.y > wave.getBottom())
        return;

    if (e.position.y > wave.getBottom() - zoneStrip)
    {
        setParam (zoneStart, 0.0f);
        setParam (zoneEnd, 100.0f);
        return;
    }
    if (! warpOn())
        return;

    // Nouveau marqueur : cale sur l'attaque la plus proche (8 px), Alt = sur la grille
    auto markers = proc.getMarkers (lane);
    const WarpMap map (markers);
    const double total = map.totalBeats();
    double beat = juce::jlimit (0.0, total, (double) ((e.position.x - wave.getX()) / wave.getWidth()) * total);
    double src = map.srcAtBeat (beat);
    if (e.mods.isAltDown())
    {
        const double div = gridBeats();
        beat = std::round (beat / div) * div;
    }
    else
        for (double tr : proc.getTransients (lane))
            if (std::abs (xOfBeat (map.beatAtSrc (tr), total) - e.position.x) < 8.0f)
            {
                src = tr;
                beat = map.beatAtSrc (tr);
                break;
            }
    markers.push_back ({ src, beat });
    proc.setMarkers (lane, markers);
}

void LaneScreen::mouseMove (const juce::MouseEvent& e)
{
    if (engine.getBank().getShared (lane) == nullptr)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        return;
    }
    const auto wave = waveArea();
    const bool onMarker = warpOn() && markerAt (e.position, proc.getMarkers (lane)) >= 0;
    const bool onZone = e.position.y > wave.getBottom() - zoneStrip && e.position.y <= wave.getBottom();
    setMouseCursor (onMarker || onZone ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::LeftRightResizeCursor);
}

//==============================================================================
LaneView::LaneView (CCBGranularProcessor& p, int l)
    : screen (p, l), proc (p), lane (l), colour (palette::lane (l)),
      tuneSt (p.getState(), ids::lane (l, ids::tuneSt), "Acc.",
              u8 ("Accord du sample en demi-tons, pour le remettre dans la bonne tonalit\xc3\xa9 (glisser, molette)."), colour,
              [] (float v) { const int s = juce::roundToInt (v); return (s > 0 ? "+" : "") + juce::String (s) + " st"; }),
      tuneCt (p.getState(), ids::lane (l, ids::tuneCt), "", u8 ("Accord fin du sample en centi\xc3\xa8mes."), colour,
              [] (float v) { const int s = juce::roundToInt (v); return (s > 0 ? "+" : "") + juce::String (s) + " ct"; }),
      mute (p.getState(), ids::lane (l, ids::mute), "M", "Mute", colour),
      solo (p.getState(), ids::lane (l, ids::solo), "S", "Solo", colour),
      volume (p.getState(), ids::lane (l, ids::volume), "Vol", "Volume de la lane", colour, 30, 62),
      panKnob (p.getState(), ids::lane (l, ids::pan), "Panoramique de la lane (double-clic : centre).", colour, true),
      laneFilter (p.getState(), ids::lane (l, ids::lowCut), ids::lane (l, ids::highCut), colour),
      key (p.getState(), ids::lane (l, ids::key), "Key",
           u8 ("Allum\xc3\xa9 : la note jou\xc3\xa9""e transpose les grains. \xc3\x89teint : hauteur fixe, un seul nuage tant qu'une touche est tenue."), colour),
      sync (p.getState(), ids::lane (l, ids::sync), "Sync",
            u8 ("Synchro au tempo : Taille et Densit\xc3\xa9 en divisions, Scan en multiples du tempo."), colour),
      freeze (p.getState(), ids::lane (l, ids::freeze), "Freeze",
              u8 ("Fige la t\xc3\xaate de lecture sans toucher au r\xc3\xa9glage du Scan."), colour),
      warp (p.getState(), ids::lane (l, ids::warp), "Warp",
            u8 ("Cale le sample sur le tempo du projet avec des marqueurs (triangles en haut de l'\xc3\xa9""cran)."), colour),
      cloud (p.getState(), ids::lane (l, ids::cloud), "Nuage", "Synchrone",
             u8 ("Nuage : grains \xc3\xa0 des instants al\xc3\xa9""atoires. Synchrone : grains r\xc3\xa9guliers (son plus tonal)."), colour),
      warpMode (p.getState(), ids::lane (l, ids::warpMode), "",
                u8 ("Algorithme de warp. Beats : batteries. Tones : sons m\xc3\xa9lodiques. Texture : nappes. Complex : morceaux complets."), colour),
      grid (p.getState(), ids::lane (l, ids::grid), "", u8 ("Sous-division de la grille (aimant : Alt en tirant un marqueur)."), colour),
      bpm (p.getState(), ids::lane (l, ids::bpm), "BPM", u8 ("Tempo d'origine du sample (d\xc3\xa9tect\xc3\xa9 au chargement)."), colour,
           [] (float v) { return juce::String (v, 2); }),
      position (p.getState(), ids::lane (l, ids::position), "Position", u8 ("O\xc3\xb9 les grains sont pris dans le sample."), colour),
      scan (p.getState(), ids::lane (l, ids::scan), "Scan",
            u8 ("D\xc3\xa9""filement de la t\xc3\xaate. Midi : arr\xc3\xaat. Droite : \xc3\xa0 l'endroit, gauche : \xc3\xa0 l'envers. Sync : multiples du tempo."), colour, true),
      spray (p.getState(), ids::lane (l, ids::spray), "Spray", u8 ("Al\xc3\xa9""a sur la position de chaque grain (dans la zone)."), colour),
      size (p.getState(), ids::lane (l, ids::size), "Taille", u8 ("Dur\xc3\xa9""e d'un grain."), colour),
      sizeDiv (p.getState(), ids::lane (l, ids::sizeDiv), "Taille", u8 ("Dur\xc3\xa9""e d'un grain, en division du tempo."), colour),
      density (p.getState(), ids::lane (l, ids::density), u8 ("Densit\xc3\xa9"), "Grains par seconde.", colour),
      densDiv (p.getState(), ids::lane (l, ids::densDiv), u8 ("Densit\xc3\xa9"), "Un grain par division du tempo.", colour),
      window (p.getState(), ids::lane (l, ids::window), u8 ("Fen\xc3\xaatre"), u8 ("Forme d'un grain : Hann, Gauss, Triangle, Trap\xc3\xa8ze, Percu."), colour),
      shape (p.getState(), ids::lane (l, ids::shape), "Forme",
             u8 ("D\xc3\xa9place le sommet du grain : \xc3\xa0 gauche attaque s\xc3\xa8""che, \xc3\xa0 droite attaque lente."), colour),
      random (p.getState(), ids::lane (l, ids::random), u8 ("Al\xc3\xa9""a"),
              u8 ("D\xc3\xa9""saccord al\xc3\xa9""atoire de chaque grain, en centi\xc3\xa8mes. Avec Q : arrondi sur la gamme."), colour),
      octave (p.getState(), ids::lane (l, ids::octave), "Octave",
              u8 ("Midi : rien. Gauche : chance qu'un grain sorte une octave plus bas. Droite : une octave plus haut."), colour, true),
      reverse (p.getState(), ids::lane (l, ids::reverse), "Reverse", u8 ("Probabilit\xc3\xa9 qu'un grain soit lu \xc3\xa0 l'envers."), colour),
      spread (p.getState(), ids::lane (l, ids::spread), "Spread", u8 ("Panoramique al\xc3\xa9""atoire de chaque grain."), colour),
      colorDose (p.getState(), ids::lane (l, ids::colorDose), "Dose", u8 ("Probabilit\xc3\xa9 qu'un grain passe par une couleur CCB."), colour),
      colorInt (p.getState(), ids::lane (l, ids::colorInt), u8 ("Intensit\xc3\xa9"), "Force de la couleur sur les grains choisis.", colour),
      quant (p.getState(), ids::lane (l, ids::quant), "Q", u8 ("Q : l'al\xc3\xa9""a tombe sur les notes de la gamme (choisie en haut)."), colour),
      colorTape (p.getState(), ids::lane (l, ids::colorTape), "Tape", u8 ("Pleurage, saturation douce, aigus \xc3\xa9mouss\xc3\xa9s."), colour),
      colorCrush (p.getState(), ids::lane (l, ids::colorCrush), "Crush", u8 ("Bits et fr\xc3\xa9quence d'\xc3\xa9""chantillonnage r\xc3\xa9""duits."), colour),
      colorDrive (p.getState(), ids::lane (l, ids::colorDrive), "Drive", "Saturation.", colour),
      colorFilter (p.getState(), ids::lane (l, ids::colorFilter), "Filter", u8 ("Passe-bas r\xc3\xa9sonant \xc3\xa0 une fr\xc3\xa9quence tir\xc3\xa9""e au sort."), colour),
      tonalKnob (p.getState(), ids::lane (l, ids::tonal), colour),
      trimKnob (p.getState(), ids::lane (l, ids::trim), u8 ("Trim : volume du sample (remonte aussi sa forme d'onde). Double-clic : 0 dB."), colour)
{
    for (auto* c : std::initializer_list<juce::Component*> { &screen, &fileButton, &clearButton, &tuneSt, &tuneCt, &volume, &mute, &solo,
                                                             &panKnob, &laneFilter, &foldButton,
                                                             &key, &sync, &cloud, &freeze, &warp, &warpMode, &bpm, &grid })
        addAndMakeVisible (c);

    groups = {
        { "Lecture", { &position, &scan, &spray } },
        { "Grain", { &size, &density, &window, &shape } },
        { "Hauteur", { &random, &quant, &octave, &reverse } },
        { "Espace", { &spread } },
        { u8 ("Grains color\xc3\xa9s"), { &colorDose, &colorInt, &colorTape } },
        { "", { &tonalKnob } },
    };
    addAndMakeVisible (trimKnob);
    trimText.setFont (CCBLookAndFeel::titleFont (11.0f));
    trimText.setColour (juce::Label::textColourId, colours::dim);
    trimText.setJustificationType (juce::Justification::centredRight);
    trimText.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (trimText);
    tonalKnob.isBusy = [this] { return proc.isSeparating (lane); };
    for (auto& gr : groups)
        for (auto* c : gr.items)
            addAndMakeVisible (c);
    for (auto* c : std::initializer_list<juce::Component*> { &sizeDiv, &densDiv, &colorCrush, &colorDrive, &colorFilter })
        addAndMakeVisible (c);

    // En Sync, le Scan s'affiche en multiples du tempo
    scan.textOverride = [this]() -> juce::String
    {
        auto& st = proc.getState();
        if (st.getRawParameterValue (ids::lane (lane, ids::sync))->load() < 0.5f)
            return {};
        const float m = syncScanMultiple (st.getRawParameterValue (ids::lane (lane, ids::scan))->load());
        if (std::abs (m) < 1.0e-6f)
            return u8 ("Arr\xc3\xaat");
        const float a = std::abs (m);
        const juce::String txt = a >= 1.0f ? u8 ("\xc3\x97") + juce::String ((int) a) : u8 ("\xc3\x97") + "1/" + juce::String (juce::roundToInt (1.0f / a));
        return (m < 0 ? u8 ("\xe2\x97\x82 ") : juce::String()) + txt;
    };

    foldButton.setColour (juce::TextButton::buttonOnColourId, colour);
    foldButton.setTooltip (u8 ("Replier / d\xc3\xa9plier la lane"));
    foldButton.onClick = [this]
    {
        if (auto* f = proc.getState().getParameter (ids::lane (lane, ids::fold)))
            setParam (f, isFolded() ? 0.0f : 1.0f);
    };

    fileButton.setColour (juce::TextButton::buttonOnColourId, colour);
    fileButton.onClick = [this] { chooseFile(); };
    clearButton.setTooltip ("Vider la lane");
    clearButton.onClick = [this] { proc.clearSample (lane); };
    screen.onEmptyClick = [this] { chooseFile(); };
    updateFileButton();
    updateVisibility();
}

void LaneView::updateFileButton()
{
    auto s = proc.getEngine().getBank().getShared (lane);
    fileButton.setButtonText (s != nullptr ? u8 ("\xe2\x97\x87  ") + s->name : u8 ("+  Charger un sample"));
    fileButton.setTooltip (s != nullptr
        ? s->name + "  " + u8 ("\xc2\xb7") + "  " + juce::String (s->lengthSeconds(), 2) + " s  " + u8 ("\xc2\xb7") + "  "
              + juce::String (s->sampleRate / 1000.0, 1) + " kHz  " + u8 ("\xc2\xb7") + "  "
              + (s->audio.getNumChannels() > 1 ? u8 ("st\xc3\xa9r\xc3\xa9o") : juce::String ("mono"))
              + u8 ("\nClic : remplacer (WAV, AIFF, FLAC, MP3). On peut aussi glisser un fichier sur la lane.")
        : u8 ("Charger un sample ou une loop (WAV, AIFF, FLAC, MP3). On peut aussi glisser un fichier sur la lane."));
    clearButton.setVisible (s != nullptr);
}

bool LaneView::isFolded() const
{
    return proc.getState().getRawParameterValue (ids::lane (lane, ids::fold))->load() > 0.5f;
}

void LaneView::updateVisibility()
{
    auto& st = proc.getState();
    shownFold = isFolded();
    foldButton.setButtonText (shownFold ? juce::String (CharPointer_UTF8 ("\xe2\x96\xb8")) : juce::String (CharPointer_UTF8 ("\xe2\x96\xbe")));
    shownSync = st.getRawParameterValue (ids::lane (lane, ids::sync))->load() > 0.5f;
    shownWarp = st.getRawParameterValue (ids::lane (lane, ids::warp))->load() > 0.5f;
    // Lane repliee : seul l'en-tete reste
    const bool open = ! shownFold;
    for (auto* c : std::initializer_list<juce::Component*> { &screen, &key, &sync, &cloud, &freeze, &warp, &bpm, &trimKnob, &trimText })
        c->setVisible (open);
    for (auto& gr : groups)
        for (auto* c : gr.items)
            c->setVisible (open);
    for (auto* c : std::initializer_list<juce::Component*> { &colorCrush, &colorDrive, &colorFilter })
        c->setVisible (open);
    size.setVisible (open && ! shownSync);
    sizeDiv.setVisible (open && shownSync);
    density.setVisible (open && ! shownSync);
    densDiv.setVisible (open && shownSync);
    warpMode.setVisible (open && shownWarp);
    grid.setVisible (open && shownWarp);
}

void LaneView::chooseFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Choisir un sample pour la lane " + juce::String (lane + 1),
                                                   juce::File(), supportedWildcard());
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f.existsAsFile())
                                  proc.loadSampleAsync (lane, f);
                          });
}

bool LaneView::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (isSupportedFile (juce::File (f)))
            return true;
    return false;
}

void LaneView::filesDropped (const juce::StringArray& files, int, int)
{
    screen.dragHover = false;
    for (auto& f : files)
        if (isSupportedFile (juce::File (f)))
        {
            proc.loadSampleAsync (lane, juce::File (f));
            break;
        }
    repaint();
}

void LaneView::tick (float seconds)
{
    const int v = proc.getEngine().getBank().getVersion (lane);
    auto& st = proc.getState();
    const bool syncNow = st.getRawParameterValue (ids::lane (lane, ids::sync))->load() > 0.5f;
    const bool warpNow = st.getRawParameterValue (ids::lane (lane, ids::warp))->load() > 0.5f;
    const bool foldNow = isFolded();
    if (v != shownVersion || syncNow != shownSync || warpNow != shownWarp || foldNow != shownFold)
    {
        const bool foldChanged = foldNow != shownFold;
        shownVersion = v;
        updateFileButton();
        updateVisibility();
        resized();
        if (foldChanged && onFoldChanged)
            onFoldChanged();
    }
    if (! shownFold)
        screen.advance (seconds);
}

void LaneView::paint (juce::Graphics& g)
{
    const float barTop = shownFold ? 8.0f : 14.0f, barH = (float) getHeight() - (shownFold ? 16.0f : 28.0f);
    g.setColour (colour.withAlpha (0.8f));
    g.fillRect (0.0f, barTop, 2.0f, barH);
    g.setColour (colour.withAlpha (0.18f));
    g.fillRect (0.0f, barTop, 6.0f, barH);

    g.setFont (CCBLookAndFeel::titleFont (17.0f));
    g.setColour (colour);
    g.drawText ("LANE " + juce::String (lane + 1), juce::Rectangle<int> (46, 6, 80, 28), juce::Justification::centredLeft);

    g.setFont (CCBLookAndFeel::titleFont (11.5f));
    g.setColour (colours::dim);
    for (size_t i = 0; i < groups.size() && i < groupLabels.size(); ++i)
        g.drawText (CCBLookAndFeel::upper (groups[i].name), groupLabels[i], juce::Justification::centredLeft);

    g.setColour (colours::panelEdge);
    g.fillRect (0, getHeight() - 1, getWidth(), 1);
}

void LaneView::resized()
{
    auto area = getLocalBounds().withTrimmedLeft (18).withTrimmedRight (14);

    // En-tete : repli, sample, accord / filtre de lane, pan, volume, M, S
    auto head = area.removeFromTop (headerH).withTrimmedTop (6).withTrimmedBottom (6);
    foldButton.setBounds (head.removeFromLeft (24));
    head.removeFromLeft (96);
    const int fileW = juce::jlimit (150, 280, juce::GlyphArrangement::getStringWidthInt (CCBLookAndFeel::titleFont (14.0f), fileButton.getButtonText()) + 34);
    fileButton.setBounds (head.removeFromLeft (fileW));
    head.removeFromLeft (4);
    if (clearButton.isVisible())
        clearButton.setBounds (head.removeFromLeft (28));
    else
        head.removeFromLeft (28);
    head.removeFromLeft (14);
    tuneSt.setBounds (head.removeFromLeft (100));
    head.removeFromLeft (3);
    tuneCt.setBounds (head.removeFromLeft (58));

    solo.setBounds (head.removeFromRight (28));
    head.removeFromRight (4);
    mute.setBounds (head.removeFromRight (28));
    head.removeFromRight (12);
    volume.setBounds (head.removeFromRight (176));
    head.removeFromRight (6);
    panKnob.setBounds (head.removeFromRight (30).withSizeKeepingCentre (30, 30));
    head.removeFromRight (10);
    laneFilter.setBounds (head.removeFromRight (150));

    if (shownFold)
    {
        groupLabels.clear();
        return;
    }

    // Potards en bas, ecran au milieu
    auto knobs = area.removeFromBottom (108);
    area.removeFromBottom (4);
    screen.setBounds (area);

    // Pied de l'ecran : boutons a gauche et a droite, etat au milieu
    auto foot = area.removeFromBottom (LaneScreen::footH).reduced (6, 4);
    for (auto* b : { (juce::Component*) &key, (juce::Component*) &sync, (juce::Component*) &cloud, (juce::Component*) &freeze })
    {
        const int w = b == &cloud ? 96 : (b == &freeze ? 68 : 54);
        b->setBounds (foot.removeFromLeft (w));
        foot.removeFromLeft (4);
    }
    trimText.setBounds (foot.removeFromLeft (40));
    trimKnob.setBounds (foot.removeFromLeft (26).withSizeKeepingCentre (26, 26));
    foot.removeFromLeft (8);
    if (shownWarp)
    {
        grid.setBounds (foot.removeFromRight (104));
        foot.removeFromRight (6);
    }
    bpm.setBounds (foot.removeFromRight (118));
    foot.removeFromRight (6);
    if (shownWarp)
    {
        warpMode.setBounds (foot.removeFromRight (112));
        foot.removeFromRight (4);
    }
    warp.setBounds (foot.removeFromRight (58));
    foot.removeFromRight (8);
    screen.setStateTextArea (foot.translated (-screen.getX(), -screen.getY()));

    // Rangee de potards
    groupLabels.clear();
    auto row = knobs.withTrimmedTop (2);
    constexpr int knobW = 58, gap = 14, qW = 28, togglesW = 108, tonalW = 96;
    for (auto& gr : groups)
    {
        int w = 0;
        for (auto* c : gr.items)
            w += c == &quant ? qW : (c == &colorTape ? togglesW : (c == &tonalKnob ? tonalW : knobW));
        auto block = row.removeFromLeft (w);
        row.removeFromLeft (gap);
        groupLabels.push_back (block.removeFromTop (18));
        for (auto* c : gr.items)
        {
            if (c == &quant)
                c->setBounds (block.removeFromLeft (qW).withSizeKeepingCentre (26, 24).translated (0, -14));
            else if (c == &tonalKnob)
                tonalKnob.setBounds (block.removeFromLeft (tonalW).withTrimmedTop (-16));
            else if (c == &colorTape)
            {
                auto t = block.removeFromLeft (togglesW).withTrimmedTop (6).withHeight (58);
                auto r1 = t.removeFromTop (27), r2 = t.withTrimmedTop (4);
                colorTape.setBounds (r1.removeFromLeft (52));
                colorCrush.setBounds (r1.withTrimmedLeft (4));
                colorDrive.setBounds (r2.removeFromLeft (52));
                colorFilter.setBounds (r2.withTrimmedLeft (4));
            }
            else
            {
                const auto b = block.removeFromLeft (knobW);
                c->setBounds (b);
                if (c == &size) sizeDiv.setBounds (b);
                if (c == &density) densDiv.setBounds (b);
            }
        }
    }
}

} // namespace ccbgran
