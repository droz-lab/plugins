#include "RackUtilities.h"

namespace ccb
{

namespace
{
    namespace col = colours;
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    juce::String eqPrefix (RackSlot s) { return s == RackSlot::eq1 ? "eq1_" : "eq2_"; }

    void drawPopupFrame (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, juce::Colour accent)
    {
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (r.translated (4.0f, 6.0f), 8.0f);
        g.setColour (col::background.withAlpha (0.98f));
        g.fillRoundedRectangle (r, 8.0f);
        juce::Path frame;
        frame.addRoundedRectangle (r.reduced (0.5f), 8.0f);
        CCBLookAndFeel::strokeGlow (g, frame, accent.withAlpha (0.8f), 1.2f, 0.6f);
        g.setColour (accent);
        g.setFont (CCBLookAndFeel::titleFont (16.0f));
        g.drawText (title, r.reduced (16.0f, 10.0f).removeFromTop (20.0f).withTrimmedLeft (50.0f), juce::Justification::centredLeft);
    }
}

//==============================================================================
RackInsertChip::RackInsertChip (RackSlot s, RackUiContext& c)
    : slot (s), ctx (c), power (c.controller, s, s == RackSlot::multiband ? colours::magenta : colours::cyan)
{
    addAndMakeVisible (power);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip (s == RackSlot::multiband
                    ? fr ("Multiband (3 bandes, Classic <-> OTT). Interrupteur en haut = marche / arrêt, clic = déplier, glisser = déplacer dans la chaîne.")
                    : fr ("EQ 4 bandes (couleur console). Interrupteur en haut = marche / arrêt, clic = déplier, glisser = déplacer dans la chaîne."));
}

void RackInsertChip::resized()
{
    // Interrupteur vertical, en haut de la pastille
    power.setBounds (getLocalBounds().withHeight (40).reduced (3, 6));
}

void RackInsertChip::tick()
{
    const bool nowOn = ctx.controller.isSlotOn (slot);
    if (nowOn != on) { on = nowOn; repaint(); }
    power.repaint();
}

void RackInsertChip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f, 0.0f);
    const auto accent = slot == RackSlot::multiband ? col::magenta : col::cyan;
    const bool hot = isMouseOver() || open || dragging;
    g.setColour (col::panel.withAlpha (hot ? 0.95f : 0.7f));
    g.fillRoundedRectangle (r, 5.0f);
    // Contour : de la couleur de l'utilitaire quand il est allume (comme les tranches)
    juce::Path frame;
    frame.addRoundedRectangle (r.reduced (0.5f), 5.0f);
    if (on)
        CCBLookAndFeel::strokeGlow (g, frame, accent.withAlpha (open ? 1.0f : 0.75f), open ? 1.4f : 1.1f, open ? 0.9f : 0.45f);
    else
    {
        g.setColour (open ? accent.withAlpha (0.6f) : (hot ? col::text.withAlpha (0.5f) : col::panelEdge));
        g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.0f);
    }

    // Libelle vertical, sous l'interrupteur
    juce::Graphics::ScopedSaveState s (g);
    r = r.withTrimmedTop (40.0f);
    const auto c = r.getCentre();
    g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, c.x, c.y));
    g.setColour (on ? accent : (hot ? col::text : col::dim));
    g.setFont (CCBLookAndFeel::titleFont (13.0f));
    const juce::String label = slot == RackSlot::multiband ? "MULTIBAND" : (slot == RackSlot::eq1 ? "EQ 1" : "EQ 2");
    g.drawText (label + (open ? fr ("  ▾") : fr ("  ▸")), juce::Rectangle<float> (r.getHeight(), r.getWidth()).withCentre (c),
                juce::Justification::centred);
}

void RackInsertChip::mouseDown (const juce::MouseEvent&) { dragging = false; }

void RackInsertChip::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging && e.getDistanceFromDragStart() > 5)
    {
        dragging = true;
        toFront (false);
        if (drag.start) drag.start (slot, e);
    }
    if (dragging && drag.move) drag.move (slot, e);
}

void RackInsertChip::mouseUp (const juce::MouseEvent& e)
{
    if (dragging)
    {
        dragging = false;
        repaint();
        if (drag.end) drag.end (slot, e);
        return;
    }
    if (getLocalBounds().contains (e.getPosition()) && onClick)
        onClick (slot);
}

//==============================================================================
RackUtilityPanel::RackUtilityPanel (RackSlot s, RackUiContext& c)
    : slot (s), ctx (c), power (c.controller, s, s == RackSlot::multiband ? col::magenta : col::cyan)
{
    addAndMakeVisible (power);
    addAndMakeVisible (close);
    close.setTooltip (fr ("Replier"));
    close.onClick = [this] { if (onClose) onClose(); };
    // Toucher un reglage allume l'utilitaire (sauf l'interrupteur et le bouton fermer)
    addMouseListener (this, true);
}

void RackUtilityPanel::layoutHeader()
{
    power.setBounds (16, 12, 36, 20);
    close.setBounds (getWidth() - 40, 10, 28, 22);
}

void RackUtilityPanel::mouseDown (const juce::MouseEvent& e)
{
    if (e.eventComponent == &power || e.eventComponent == &close || e.eventComponent == this)
        return;
    if (! ctx.controller.isSlotOn (slot))
    {
        ctx.controller.setSlotOn (slot, true);
        power.repaint();
    }
}

void RackUtilityPanel::paint (juce::Graphics& g)
{
    const auto accent = slot == RackSlot::multiband ? col::magenta : col::cyan;
    drawPopupFrame (g, getLocalBounds().toFloat(), rackSlotInfo (slot).name, accent);
}

//==============================================================================
RackEqPanel::RackEqPanel (RackSlot s, RackUiContext& c)
    : RackUtilityPanel (s, c),
      screen (c.state, eqPrefix (s), s == RackSlot::eq1 ? c.engine.eq1Tap : c.engine.eq2Tap, c.hostRate),
      lcSlope (c.state, EqProcessor::IDs::forPrefix (eqPrefix (s)).lcSlope, "Low Cut", juce::StringArray { "12", "24" },
               fr ("Pente du coupe-bas (dB/oct)."), col::cyan),
      hcSlope (c.state, EqProcessor::IDs::forPrefix (eqPrefix (s)).hcSlope, "High Cut", juce::StringArray { "12", "24" },
               fr ("Pente du coupe-haut (dB/oct)."), col::cyan),
      q1 (c.state, EqProcessor::IDs::forPrefix (eqPrefix (s)).b1Q, "Q 1", fr ("Largeur de la cloche 1 (proportionnelle au gain, façon console)."), col::cyan),
      q2 (c.state, EqProcessor::IDs::forPrefix (eqPrefix (s)).b2Q, "Q 2", fr ("Largeur de la cloche 2."), col::cyan),
      output (c.state, EqProcessor::IDs::forPrefix (eqPrefix (s)).output, "Output", fr ("Gain de sortie de l'EQ."), col::cyan, true)
{
    screen.textScale = 1.2f;
    for (auto* comp : std::initializer_list<juce::Component*> { &screen, &lcSlope, &hcSlope, &q1, &q2, &output })
        addAndMakeVisible (comp);
    setSize (600, 360);
}

void RackEqPanel::resized()
{
    layoutHeader();
    auto r = content();
    screen.setBounds (r.removeFromTop (200));
    r.removeFromTop (12);
    const int w = r.getWidth() / 5;
    lcSlope.setBounds (r.removeFromLeft (w).withHeight (48).reduced (4, 0));
    q1.setBounds (r.removeFromLeft (w).reduced (8, 0));
    q2.setBounds (r.removeFromLeft (w).reduced (8, 0));
    hcSlope.setBounds (r.removeFromLeft (w).withHeight (48).reduced (4, 0));
    output.setBounds (r.reduced (8, 0));
}

//==============================================================================
RackMultibandPanel::RackMultibandPanel (RackUiContext& c)
    : RackUtilityPanel (RackSlot::multiband, c),
      amount (c.state, MultibandProcessor::IDs::amount, "Amount", fr ("Dosage de la compression (en parallèle, en phase)."), col::magenta),
      style  (c.state, MultibandProcessor::IDs::style, "Style", fr ("0 = compression multibande classique, douce. 100 % = façon OTT : "
                                                                   "tout est écrasé et les détails faibles remontent fort."), col::magenta),
      time   (c.state, MultibandProcessor::IDs::time, "Time", fr ("Vitesse : à gauche très rapide, à droite lent."), col::magenta),
      input  (c.state, MultibandProcessor::IDs::input, "Input", fr ("Gain d'entrée : pousse le compresseur."), col::magenta, true),
      output (c.state, MultibandProcessor::IDs::output, "Output", fr ("Gain de sortie."), col::magenta, true)
{
    for (auto* k : { &amount, &style, &time, &input, &output })
        addAndMakeVisible (k);
    setSize (520, 300);
}

void RackMultibandPanel::resized()
{
    layoutHeader();
    auto r = content();
    meters = r.removeFromTop (100);
    r.removeFromTop (14);
    const int w = r.getWidth() / 5;
    for (auto* k : { &amount, &style, &time, &input, &output })
        k->setBounds (r.removeFromLeft (w).reduced (6, 0));
}

void RackMultibandPanel::tick()
{
    bool changed = false;
    for (int b = 0; b < 3; ++b)
    {
        const float v = ctx.engine.multiband.getBandGainDb (b);
        const float n = shown[b] + (v - shown[b]) * 0.4f;
        changed |= std::abs (n - shown[b]) > 0.02f;
        shown[b] = n;
    }
    if (changed) repaint (meters);
}

void RackMultibandPanel::paint (juce::Graphics& g)
{
    RackUtilityPanel::paint (g);
    auto r = meters.toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (r, 4.0f);
    const float mid = r.getCentreY();
    g.setColour (col::line);
    g.fillRect (r.getX() + 6.0f, mid, r.getWidth() - 12.0f, 1.0f);
    const char* names[] = { "LOW", "MID", "HIGH" };
    const float bw = (r.getWidth() - 24.0f) / 3.0f;
    for (int b = 0; b < 3; ++b)
    {
        auto col3 = juce::Rectangle<float> (r.getX() + 12.0f + bw * (float) b, r.getY() + 6.0f, bw, r.getHeight() - 12.0f).reduced (14.0f, 0.0f);
        const float db = juce::jlimit (-24.0f, 24.0f, shown[b]);
        const float h = std::abs (db) / 24.0f * (col3.getHeight() * 0.5f - 8.0f);
        g.setColour ((db >= 0.0f ? col::cyan : col::magenta).withAlpha (0.8f));
        if (db >= 0.0f) g.fillRect (col3.getX(), mid - h, col3.getWidth(), h);
        else            g.fillRect (col3.getX(), mid, col3.getWidth(), h);
        g.setColour (col::dim);
        g.setFont (CCBLookAndFeel::monoFont (11.0f));
        g.drawText (names[b] + juce::String ("  ") + juce::String (db, 1), col3.withTrimmedTop (col3.getHeight() - 12.0f).expanded (20.0f, 0.0f),
                    juce::Justification::centred);
    }
    g.setColour (col::dim);
    g.setFont (CCBLookAndFeel::monoFont (11.0f));
    g.drawText (fr ("cyan = remonté   rose = réduit"), r.reduced (8.0f, 4.0f), juce::Justification::topRight);
}

//==============================================================================
RackXyColumn::RackXyColumn (RackUiContext& c)
    : pad (c.state, false),
      analyzer (c.engine.outputTap, c.hostRate),
      width (c.state, RackEngine::IDs::width, "Width", fr ("Largeur stéréo de la sortie : 0 = mono, 100 % = telle quelle, 200 % = élargie."), col::fogBlue),
      monoBass (c.state, RackEngine::IDs::monoBass, "Basse Mono", fr ("Basse mono : sous cette fréquence, le grave est remis au centre (OFF tout à gauche)."), col::fogBlue),
      tilt (c.state, RackEngine::IDs::tilt)
{
    for (auto* comp : std::initializer_list<juce::Component*> { &pad, &analyzer, &width, &monoBass, &tilt })
        addAndMakeVisible (comp);
    width.setTextSizes (10.5f, 13.0f);
    monoBass.setTextSizes (10.0f, 13.0f);
    for (int i = 0; i < RackLfo::numLfos; ++i)
    {
        lfoStrips[(size_t) i] = std::make_unique<RackLfoStrip> (c, i);
        addAndMakeVisible (*lfoStrips[(size_t) i]);
    }
}

void RackXyColumn::tick()
{
    pad.refresh();
    analyzer.tick();
    for (auto& l : lfoStrips) l->tick();
}

void RackXyColumn::resized()
{
    auto r = getLocalBounds().reduced (6, 0);
    r.removeFromTop (24);
    pad.setBounds (r.removeFromTop (100));
    r.removeFromTop (6);
    outputTitle = r.removeFromTop (16);
    analyzer.setBounds (r.removeFromTop (78));
    r.removeFromTop (8);
    // Bas de colonne : Width et Basse Mono cote a cote, Tilt (compact) ; le reste pour les LFO
    auto bottom = r.removeFromBottom (68 + 6 + 48 + 6);
    bottom.removeFromBottom (6);
    tilt.setBounds (bottom.removeFromBottom (48));
    bottom.removeFromBottom (6);
    auto knobs = bottom.removeFromBottom (68);
    width.setBounds (knobs.removeFromLeft (knobs.getWidth() / 2));
    monoBass.setBounds (knobs);
    r.removeFromBottom (6);
    const int lfoH = (r.getHeight() - 2 * 5) / RackLfo::numLfos;
    for (auto& l : lfoStrips)
    {
        l->setBounds (r.removeFromTop (lfoH));
        r.removeFromTop (5);
    }
}

void RackXyColumn::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::panel.withAlpha (0.88f));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    g.setFont (CCBLookAndFeel::titleFont (13.0f));
    g.setColour (col::magenta);
    g.drawText ("XY PAD", r.reduced (8.0f, 6.0f).removeFromTop (18.0f), juce::Justification::centredLeft);
    g.setColour (col::fogBlue);
    g.drawText ("OUTPUT", outputTitle.toFloat().withTrimmedLeft (2.0f), juce::Justification::centredLeft);
}

} // namespace ccb
