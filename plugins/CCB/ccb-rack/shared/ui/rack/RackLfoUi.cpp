#include "RackLfoUi.h"

namespace ccb
{

namespace
{
    namespace col = colours;
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

    /** Une main stylisee (paume et quatre doigts), pour la poignee de glisser-deposer. */
    juce::Path handPath (juce::Rectangle<float> r)
    {
        juce::Path p;
        const float w = r.getWidth(), h = r.getHeight();
        const float fw = w * 0.16f;
        for (int i = 0; i < 4; ++i)
        {
            const float x = r.getX() + w * 0.14f + (float) i * fw * 1.15f;
            const float top = r.getY() + h * (i == 0 || i == 3 ? 0.16f : 0.04f);
            p.addRoundedRectangle (x, top, fw, h * 0.55f, fw * 0.5f);
        }
        p.addRoundedRectangle (r.getX() + w * 0.12f, r.getY() + h * 0.42f, w * 0.68f, h * 0.52f, w * 0.16f);
        // pouce
        juce::Path thumb;
        thumb.addRoundedRectangle (r.getX() + w * 0.7f, r.getY() + h * 0.42f, fw * 1.1f, h * 0.36f, fw * 0.5f);
        thumb.applyTransform (juce::AffineTransform::rotation (-0.6f, r.getX() + w * 0.75f, r.getY() + h * 0.7f));
        p.addPath (thumb);
        return p;
    }

    void drawFrame (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, juce::Colour accent)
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
        g.drawText (title, r.reduced (16.0f, 10.0f).removeFromTop (20.0f), juce::Justification::centredLeft);
    }
}

juce::Colour lfoColour (int lfo)
{
    switch (lfo)
    {
        case 0:  return col::acid;
        case 1:  return col::fringeBlue;
        default: return col::coralWarm;
    }
}

void drawAssignRing (juce::Graphics& g, juce::Rectangle<float> rr, float amount, bool bipolar, juce::Colour colour, bool hot)
{
    const auto ctr = rr.getCentre();
    const float rad = rr.getWidth() * 0.5f - 1.5f;
    g.setColour (col::background.withAlpha (0.85f));
    g.fillEllipse (rr.reduced (0.5f));
    g.setColour (col::line);
    g.drawEllipse (rr.reduced (1.5f), 1.2f);
    // Arc : longueur = plage, sens = direction ; bipolaire = des deux cotes
    const float span = juce::MathConstants<float>::twoPi * 0.85f * amount;
    juce::Path arc;
    if (bipolar) arc.addCentredArc (ctr.x, ctr.y, rad, rad, 0.0f, -span * 0.5f, span * 0.5f, true);
    else         arc.addCentredArc (ctr.x, ctr.y, rad, rad, 0.0f, 0.0f, span, true);
    g.setColour (colour.withAlpha (hot ? 1.0f : 0.85f));
    g.strokePath (arc, juce::PathStrokeType (hot ? 2.6f : 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.fillEllipse (juce::Rectangle<float> (3.0f, 3.0f).withCentre (ctr));
}

//==============================================================================
RackModRing::RackModRing (RackUiContext& c) : ctx (c)
{
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

void RackModRing::setAssignment (int i)
{
    if (i == index) return;
    index = i;
    updateTooltip();
    repaint();
}

void RackModRing::updateTooltip()
{
    const auto& all = ctx.controller.getAssignments();
    if (index < 0 || index >= (int) all.size()) return;
    const auto& a = all[(size_t) index];
    setTooltip ("LFO " + juce::String (a.lfo + 1) + " : " + (a.amount >= 0.0f ? "+" : "")
                + juce::String (juce::roundToInt (a.amount * 100.0f)) + " %" + (a.bipolar ? fr (" (bipolaire)") : fr (" (unipolaire)"))
                + fr (". Glisser haut / bas ou molette = plage et direction, double-clic = supprimer l'affectation."));
}

void RackModRing::paint (juce::Graphics& g)
{
    const auto& all = ctx.controller.getAssignments();
    if (index < 0 || index >= (int) all.size()) return;
    const auto& a = all[(size_t) index];
    drawAssignRing (g, getLocalBounds().toFloat(), a.amount, a.bipolar, lfoColour (a.lfo), isMouseOver() || dragging);
}

void RackModRing::mouseDown (const juce::MouseEvent& e)
{
    const auto& all = ctx.controller.getAssignments();
    if (index < 0 || index >= (int) all.size()) return;
    dragging = true;
    amount = all[(size_t) index].amount;
    lastY = e.position.y;
}

void RackModRing::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return;
    const float sens = e.mods.isShiftDown() ? 600.0f : 120.0f;
    amount = juce::jlimit (-1.0f, 1.0f, amount - (e.position.y - lastY) / sens);
    lastY = e.position.y;
    ctx.controller.setAssignmentAmount (index, amount);
    updateTooltip();
    repaint();
}

void RackModRing::mouseDoubleClick (const juce::MouseEvent&)
{
    dragging = false;
    if (index >= 0 && index < (int) ctx.controller.getAssignments().size())
        ctx.controller.removeAssignment (index);
    index = -1;
    setVisible (false);
}

void RackModRing::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const auto& all = ctx.controller.getAssignments();
    if (index < 0 || index >= (int) all.size()) return;
    const float d = (w.isReversed ? -1.0f : 1.0f) * w.deltaY * (e.mods.isShiftDown() ? 0.02f : 0.08f);
    ctx.controller.setAssignmentAmount (index, all[(size_t) index].amount + d);
    updateTooltip();
    repaint();
}

//==============================================================================
RackDiceButton::RackDiceButton (int l) : juce::Button ("dice"), lfo (l)
{
    setTooltip (fr ("Dé : une nouvelle forme au hasard pour ce LFO (surtout des pas : Gate, Pluck, Euclide). "
                    "Annulable dans l'éditeur (Ctrl+Z)."));
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void RackDiceButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    const auto c = lfoColour (lfo);
    auto r = getLocalBounds().toFloat().reduced (2.5f);
    r = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight()), juce::jmin (r.getWidth(), r.getHeight()));
    if (down) r = r.reduced (0.8f);
    g.setColour (c.withAlpha (over ? 0.25f : 0.1f));
    g.fillRoundedRectangle (r, r.getWidth() * 0.22f);
    g.setColour (c.withAlpha (over ? 1.0f : 0.75f));
    g.drawRoundedRectangle (r, r.getWidth() * 0.22f, 1.2f);
    // Cinq points (face 5)
    const float d = r.getWidth() * 0.17f;
    const auto ctr = r.getCentre();
    const float o = r.getWidth() * 0.25f;
    for (auto p : { juce::Point<float> (0, 0), { -o, -o }, { o, -o }, { -o, o }, { o, o } })
        g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (ctr + p));
}

//==============================================================================
RackLfoHand::RackLfoHand (int l) : lfo (l)
{
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    setTooltip (fr ("Glisser la main sur un potard pour lui affecter ce LFO. Pendant le survol : molette = plage et direction, "
                    "Maj en lâchant = bipolaire (de part et d'autre du réglage)."));
}

void RackLfoHand::paint (juce::Graphics& g)
{
    const auto c = lfoColour (lfo);
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    if (isMouseOver() || dragging)
    {
        g.setColour (c.withAlpha (0.18f));
        g.fillRoundedRectangle (r, 4.0f);
    }
    g.setColour (c.withAlpha (isMouseOver() || dragging ? 1.0f : 0.75f));
    g.fillPath (handPath (r.reduced (2.0f)));
}

void RackLfoHand::mouseDown (const juce::MouseEvent&) { dragging = false; }

void RackLfoHand::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging && e.getDistanceFromDragStart() > 3)
    {
        dragging = true;
        repaint();
        if (onDragStart) onDragStart (lfo, e);
    }
    if (dragging && onDragMove) onDragMove (lfo, e);
}

void RackLfoHand::mouseUp (const juce::MouseEvent& e)
{
    if (dragging && onDragEnd) onDragEnd (lfo, e);
    dragging = false;
    repaint();
}

void RackLfoHand::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    // Pendant un glisser, la molette arrive ici (la main garde la souris) : plage et direction
    if (dragging && onWheel)
        onWheel (lfo, (w.isReversed ? -1.0f : 1.0f) * w.deltaY * (e.mods.isShiftDown() ? 0.25f : 1.0f));
}

//==============================================================================
RackLfoStrip::RackLfoStrip (RackUiContext& c, int l) : hand (l), dice (l), ctx (c), lfo (l), colour (lfoColour (l))
{
    // L'editeur du LFO prend sa couleur (au lieu du rose de CCB Shaper)
    c.engine.lfos[(size_t) l]->accent = colour;
    addAndMakeVisible (hand);
    addAndMakeVisible (dice);
    dice.onClick = [this] { ctx.engine.lfos[(size_t) lfo]->randomShape(); repaint(); };
    setTooltip (fr ("LFO ") + juce::String (l + 1) + fr (" (CCB Shaper) : clic sur la forme = éditeur complet. "
                                                       "La main se glisse sur n'importe quel potard du rack."));
}

void RackLfoStrip::resized()
{
    hand.setBounds (getWidth() - 26, 1, 24, 20);
    dice.setBounds (getWidth() - 50, 1, 22, 20);
}

juce::Rectangle<float> RackLfoStrip::curveArea() const
{
    return getLocalBounds().toFloat().withTrimmedTop (22.0f).withTrimmedBottom (20.0f).reduced (2.0f, 0.0f);
}

std::vector<std::pair<int, juce::Rectangle<float>>> RackLfoStrip::rings() const
{
    std::vector<std::pair<int, juce::Rectangle<float>>> list;
    const auto& all = ctx.controller.getAssignments();
    float x = 3.0f;
    const float y = (float) getHeight() - 17.0f, d = 15.0f;
    for (int i = 0; i < (int) all.size(); ++i)
        if (all[(size_t) i].lfo == lfo && x + d <= (float) getWidth())
        {
            list.push_back ({ i, { x, y, d, d } });
            x += d + 4.0f;
        }
    return list;
}

int RackLfoStrip::ringAt (juce::Point<float> p) const
{
    for (const auto& [i, r] : rings())
        if (r.expanded (2.0f).contains (p)) return i;
    return -1;
}

juce::String RackLfoStrip::targetName (const juce::String& id) const
{
    if (auto* p = ctx.state.getParameter (id))
        return p->getName (40);
    return id;
}

void RackLfoStrip::tick()
{
    repaint();
}

void RackLfoStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff070910));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (expanded ? colour : col::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, expanded ? 1.3f : 1.0f);

    auto& lfoObj = *ctx.engine.lfos[(size_t) lfo];
    const auto& pat = lfoObj.getStore().get (lfoObj.getActiveSlot());

    // En-tete : nom et resolution
    g.setFont (CCBLookAndFeel::titleFont (12.0f));
    g.setColour (colour);
    g.drawText ("LFO " + juce::String (lfo + 1), juce::Rectangle<float> (6.0f, 3.0f, 50.0f, 16.0f), juce::Justification::centredLeft);
    g.setFont (CCBLookAndFeel::monoFont (10.0f));
    g.setColour (col::dim);
    g.drawText (shaper::rateName (pat.rate) + " x" + juce::String (pat.numSteps),
                juce::Rectangle<float> (48.0f, 3.0f, (float) getWidth() - 100.0f, 16.0f), juce::Justification::centredLeft);

    // La forme, en petit, et la tete de lecture
    const auto c = curveArea();
    g.setColour (col::line.withAlpha (0.4f));
    g.drawRect (c, 1.0f);
    juce::Path p;
    const int n = juce::jmax (40, (int) c.getWidth());
    for (int i = 0; i <= n; ++i)
    {
        const double ph = (double) i / (double) n;
        const float y = c.getBottom() - 2.0f - pat.evaluate (ph) * (c.getHeight() - 4.0f);
        const float x = c.getX() + (float) ph * c.getWidth();
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    juce::Path fill (p);
    fill.lineTo (c.getRight(), c.getBottom());
    fill.lineTo (c.getX(), c.getBottom());
    fill.closeSubPath();
    g.setColour (colour.withAlpha (0.10f));
    g.fillPath (fill);
    CCBLookAndFeel::strokeGlow (g, p, colour, 1.3f, 0.5f);
    const float head = lfoObj.getEngine().playhead.load();
    if (head >= 0.0f)
    {
        const float x = c.getX() + head * c.getWidth();
        const float v = lfoObj.getCurrentValue();
        g.setColour (col::text.withAlpha (0.35f));
        g.fillRect (x, c.getY(), 1.0f, c.getHeight());
        g.setColour (col::text);
        g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ x, c.getBottom() - 2.0f - v * (c.getHeight() - 4.0f) }));
    }

    // Anneaux d'affectation
    const auto& all = ctx.controller.getAssignments();
    const auto list = rings();
    if (list.empty())
    {
        g.setColour (col::dim.withAlpha (0.7f));
        g.setFont (CCBLookAndFeel::monoFont (9.5f));
        g.drawText (fr ("main → potard"), juce::Rectangle<float> (4.0f, (float) getHeight() - 18.0f, (float) getWidth() - 8.0f, 16.0f),
                    juce::Justification::centredLeft);
    }
    for (const auto& [i, rr] : list)
    {
        const auto& a = all[(size_t) i];
        drawAssignRing (g, rr, a.amount, a.bipolar, colour, i == hoverRing || i == dragRing);
    }
}

void RackLfoStrip::mouseMove (const juce::MouseEvent& e)
{
    const int r = ringAt (e.position);
    if (r != hoverRing)
    {
        hoverRing = r;
        if (r >= 0)
        {
            const auto& a = ctx.controller.getAssignments()[(size_t) r];
            setTooltip ("LFO " + juce::String (lfo + 1) + fr (" → ") + targetName (a.paramID) + " : "
                        + (a.amount >= 0.0f ? "+" : "") + juce::String (juce::roundToInt (a.amount * 100.0f)) + " %"
                        + (a.bipolar ? fr (" (bipolaire)") : fr (" (unipolaire)"))
                        + fr (". Glisser / molette = plage et direction, double-clic = supprimer l'affectation."));
        }
        else
            setTooltip (fr ("LFO ") + juce::String (lfo + 1) + fr (" (CCB Shaper) : clic sur la forme = éditeur complet. "
                                                                   "La main se glisse sur n'importe quel potard du rack."));
        setMouseCursor (r >= 0 ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::PointingHandCursor);
        repaint();
    }
}

void RackLfoStrip::mouseExit (const juce::MouseEvent&)
{
    if (hoverRing >= 0) { hoverRing = -1; repaint(); }
}

void RackLfoStrip::mouseDown (const juce::MouseEvent& e)
{
    dragRing = ringAt (e.position);
    if (dragRing >= 0)
    {
        dragStartAmount = ctx.controller.getAssignments()[(size_t) dragRing].amount;
        lastY = e.position.y;
    }
}

void RackLfoStrip::mouseDrag (const juce::MouseEvent& e)
{
    if (dragRing < 0) return;
    const float sens = e.mods.isShiftDown() ? 600.0f : 120.0f;
    dragStartAmount = juce::jlimit (-1.0f, 1.0f, dragStartAmount - (e.position.y - lastY) / sens);
    lastY = e.position.y;
    ctx.controller.setAssignmentAmount (dragRing, dragStartAmount);
    repaint();
}

void RackLfoStrip::mouseUp (const juce::MouseEvent& e)
{
    const bool wasRing = dragRing >= 0;
    dragRing = -1;
    if (! wasRing && e.getNumberOfClicks() == 1 && e.mouseWasClicked() && curveArea().contains (e.position) && onExpand)
        onExpand (lfo);
}

void RackLfoStrip::mouseDoubleClick (const juce::MouseEvent& e)
{
    // Double-clic sur un anneau : supprime l'affectation (le potard vise ne bouge pas)
    const int r = ringAt (e.position);
    if (r >= 0)
    {
        ctx.controller.removeAssignment (r);
        hoverRing = -1;
        repaint();
    }
}

void RackLfoStrip::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int r = ringAt (e.position);
    if (r < 0) { juce::Component::mouseWheelMove (e, w); return; }
    const float d = (w.isReversed ? -1.0f : 1.0f) * w.deltaY * (e.mods.isShiftDown() ? 0.02f : 0.08f);
    ctx.controller.setAssignmentAmount (r, ctx.controller.getAssignments()[(size_t) r].amount + d);
    repaint();
}

//==============================================================================
RackLfoPanel::RackLfoPanel (RackUiContext& c, int l)
    : ctx (c), lfo (l),
      slots (*c.engine.lfos[(size_t) l]),
      screen (*c.engine.lfos[(size_t) l], c.state),
      dice (l),
      smooth  (c.state, c.engine.lfos[(size_t) l]->getIDs().smooth, "Smooth",
               fr ("Lissage du LFO : petit = marches nettes, grand = mouvement moelleux."), lfoColour (l)),
      swing   (c.state, c.engine.lfos[(size_t) l]->getIDs().swing, "Swing",
               fr ("Retarde un pas sur deux : 0 % = droit, 100 % = swing maximal."), lfoColour (l)),
      chaos   (c.state, c.engine.lfos[(size_t) l]->getIDs().chaos, "Chaos",
               fr ("Générateur : faible = légère variation du pattern actuel, 100 % = pattern tout neuf."), col::cyan),
      density (c.state, c.engine.lfos[(size_t) l]->getIDs().density, "Density",
               fr ("Générateur : pattern aéré à haché."), col::cyan)
{
    for (auto* comp : std::initializer_list<juce::Component*> { &slots, &screen, &generate, &close, &dice, &smooth, &swing, &chaos, &density })
        addAndMakeVisible (comp);
    generate.setButtonText (fr ("GÉNÉRER"));
    generate.setColour (juce::TextButton::buttonOnColourId, lfoColour (l));
    dice.onClick = [this]
    {
        ctx.engine.lfos[(size_t) lfo]->randomShape();
        screen.grid.clearSelection();
        screen.refresh();
    };
    generate.setTooltip (fr ("Génère un pattern musical dans la zone d'édition, selon le style, Chaos, Densité et les verrous "
                             "(annulable avec Ctrl+Z)."));
    generate.onClick = [this]
    {
        ctx.engine.lfos[(size_t) lfo]->generate();
        screen.grid.clearSelection();
        screen.refresh();
    };
    close.setTooltip (fr ("Replier"));
    close.onClick = [this] { if (onClose) onClose(); };
    setSize (1060, 600);
}

void RackLfoPanel::tick()
{
    slots.update();
}

void RackLfoPanel::resized()
{
    close.setBounds (getWidth() - 40, 10, 28, 22);
    dice.setBounds (getWidth() - 74, 9, 26, 24);
    auto r = getLocalBounds().reduced (16).withTrimmedTop (32);
    auto top = r.removeFromTop (34);
    slots.setBounds (top.removeFromRight (juce::jmin (top.getWidth(), shaper::SlotBar::preferredWidth)));
    r.removeFromTop (8);
    auto bottom = r.removeFromBottom (96);
    screen.setBounds (r);
    generate.setBounds (screen.generateArea().translated (screen.getX(), screen.getY()));
    const int w = 110;
    auto knobs = bottom.withSizeKeepingCentre (w * 4, bottom.getHeight());
    for (auto* k : { &smooth, &swing, &chaos, &density })
        k->setBounds (knobs.removeFromLeft (w).reduced (8, 4));
}

void RackLfoPanel::paint (juce::Graphics& g)
{
    drawFrame (g, getLocalBounds().toFloat(), "LFO " + juce::String (lfo + 1) + fr ("  ·  CCB Shaper"), lfoColour (lfo));
}

} // namespace ccb
