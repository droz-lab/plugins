#include "Widgets.h"

namespace pf::ui
{
namespace c = pf::look::colours;

void traitNeon (juce::Graphics& g, const juce::Path& p, juce::Colour col, float epaisseur, float halo)
{
    const auto bout = juce::PathStrokeType::rounded;
    if (halo > 0.0f)
    {
        g.setColour (col.withAlpha (0.07f * halo));
        g.strokePath (p, juce::PathStrokeType (epaisseur + 8.0f, juce::PathStrokeType::curved, bout));
        g.setColour (col.withAlpha (0.14f * halo));
        g.strokePath (p, juce::PathStrokeType (epaisseur + 4.0f, juce::PathStrokeType::curved, bout));
    }
    g.setColour (col);
    g.strokePath (p, juce::PathStrokeType (epaisseur, juce::PathStrokeType::curved, bout));
}

//==============================================================================
Arc::Arc (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& l, const juce::String& aide, juce::Colour col, bool bip)
    : libelle (pf::look::upper (l))
{
    bouton.teinte = col;
    bouton.bipolaire = bip;
    bouton.setTooltip (aide + u8 ("\nDouble-clic : valeur par défaut."));
    bouton.setRepaintsOnMouseActivity (true);
    addAndMakeVisible (bouton);
    attache = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, bouton);
    if (auto* prm = s.getParameter (id))
        bouton.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    bouton.onValueChange = [this] { repaint(); };
    setRepaintsOnMouseActivity (true);
}

void Arc::resized()
{
    bouton.setBounds (getLocalBounds().withTrimmedBottom (14));
}

void Arc::paint (juce::Graphics& g)
{
    const auto bas = getLocalBounds().removeFromBottom (14);
    if (bouton.isMouseOverOrDragging())
    {
        g.setColour (bouton.teinte);
        g.setFont (pf::look::body (11.0f));
        g.drawText (bouton.getTextFromValue (bouton.getValue()), bas.expanded (10, 0), juce::Justification::centred, false);
    }
    else
    {
        g.setColour (c::dim);
        g.setFont (pf::look::caps (8.5f));
        g.drawText (libelle, bas.expanded (10, 0), juce::Justification::centred, false);
    }
}

void Arc::Bouton::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (3.0f);
    const float r = std::min (b.getWidth(), b.getHeight()) * 0.5f;
    const auto ctr = b.getCentre();
    const float debut = -2.35f, fin = 2.35f;
    const float pos = static_cast<float> (valueToProportionOfLength (getValue()));
    const float angle = debut + pos * (fin - debut);
    const bool actif = isMouseOverOrDragging();
    const float rayonArc = r - 4.0f;

    g.setColour (c::line);
    for (int i = 0; i <= 10; ++i)
    {
        const float a = debut + (fin - debut) * static_cast<float> (i) / 10.0f;
        g.drawLine ({ ctr.getPointOnCircumference (r + 0.5f, a), ctr.getPointOnCircumference (r - 2.0f, a) }, i % 5 == 0 ? 1.4f : 0.9f);
    }
    juce::Path piste;
    piste.addCentredArc (ctr.x, ctr.y, rayonArc - 3.0f, rayonArc - 3.0f, 0.0f, debut, fin, true);
    g.setColour (c::line);
    g.strokePath (piste, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float de = bipolaire ? 0.0f : debut;
    if (std::abs (angle - de) > 0.01f)
    {
        juce::Path v;
        v.addCentredArc (ctr.x, ctr.y, rayonArc - 3.0f, rayonArc - 3.0f, 0.0f, std::min (de, angle), std::max (de, angle), true);
        traitNeon (g, v, teinte, 2.0f, actif ? 1.6f : 0.8f);
    }
    const float kr = rayonArc * 0.62f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1b2340), ctr.x, ctr.y - kr, juce::Colour (0xff070b1a), ctr.x, ctr.y + kr, false));
    g.fillEllipse (ctr.x - kr, ctr.y - kr, kr * 2.0f, kr * 2.0f);
    g.setColour (actif ? teinte.withAlpha (0.5f) : c::line);
    g.drawEllipse (ctr.x - kr, ctr.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);
    juce::Path aiguille;
    aiguille.startNewSubPath (ctr.getPointOnCircumference (kr * 0.25f, angle));
    aiguille.lineTo (ctr.getPointOnCircumference (kr * 0.92f, angle));
    traitNeon (g, aiguille, actif ? teinte : c::text, 2.0f, actif ? 1.0f : 0.0f);
}

//==============================================================================
Rail::Rail (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& l, const juce::String& aide, juce::Colour col)
    : libelle (pf::look::upper (l))
{
    glissiere.teinte = col;
    glissiere.setTooltip (aide + u8 ("\nDouble-clic : valeur par défaut."));
    addAndMakeVisible (glissiere);
    attache = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, glissiere);
    if (auto* prm = s.getParameter (id))
        glissiere.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    glissiere.onValueChange = [this] { repaint(); };
}

void Rail::paint (juce::Graphics& g)
{
    g.setColour (c::dim);
    g.setFont (pf::look::caps (8.5f));
    g.drawText (libelle, getLocalBounds().withWidth (74), juce::Justification::centredLeft);
    g.setColour (glissiere.teinte);
    g.setFont (pf::look::body (12.0f));
    g.drawText (glissiere.getTextFromValue (glissiere.getValue()), getLocalBounds().removeFromRight (50), juce::Justification::centredRight);
}

void Rail::Glissiere::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (8.0f, 0.0f);
    const float y = b.getCentreY();
    const float x = b.getX() + b.getWidth() * static_cast<float> (valueToProportionOfLength (getValue()));
    juce::Path piste;
    piste.startNewSubPath (b.getX(), y);
    piste.lineTo (b.getRight(), y);
    g.setColour (c::line);
    g.strokePath (piste, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // Graduations : une par quart.
    for (int i = 0; i <= 4; ++i)
        g.fillRect (b.getX() + b.getWidth() * static_cast<float> (i) / 4.0f - 0.5f, y + 4.0f, 1.0f, 3.0f);
    juce::Path v;
    v.startNewSubPath (b.getX(), y);
    v.lineTo (x, y);
    traitNeon (g, v, teinte, 2.0f, isMouseOverOrDragging() ? 1.6f : 0.8f);
    g.setColour (c::background);
    g.fillEllipse (x - 6.0f, y - 6.0f, 12.0f, 12.0f);
    g.setColour (teinte);
    g.drawEllipse (x - 6.0f, y - 6.0f, 12.0f, 12.0f, 1.8f);
}

//==============================================================================
PadXY::PadXY (juce::AudioProcessorValueTreeState& s, const char* idX, const char* idY, const juce::String& nx, const juce::String& ny, juce::Colour col)
    : px (s.getParameter (idX)), py (s.getParameter (idY)), nomX (pf::look::upper (nx)), nomY (pf::look::upper (ny)), teinte (col)
{
    ax = std::make_unique<juce::ParameterAttachment> (*px, [this] (float) { repaint(); });
    ay = std::make_unique<juce::ParameterAttachment> (*py, [this] (float) { repaint(); });
    ax->sendInitialUpdate();
    ay->sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::CrosshairCursor);
}

void PadXY::paint (juce::Graphics& g)
{
    const auto z = zone();
    g.setColour (c::background.withAlpha (0.6f));
    g.fillRoundedRectangle (z, 6.0f);
    // Lueur qui grandit vers le haut a droite : plus dense, plus complexe.
    const float ux = px->getValue(), uy = py->getValue();
    const juce::Point<float> p (z.getX() + ux * z.getWidth(), z.getBottom() - uy * z.getHeight());
    g.setGradientFill (juce::ColourGradient (teinte.withAlpha (0.28f), p.x, p.y, teinte.withAlpha (0.0f), p.x + z.getWidth() * 0.55f, p.y, true));
    g.fillRoundedRectangle (z, 6.0f);
    g.setColour (c::line.withAlpha (0.5f));
    for (int i = 1; i < 4; ++i)
    {
        g.fillRect (z.getX() + z.getWidth() * static_cast<float> (i) / 4.0f, z.getY(), 1.0f, z.getHeight());
        g.fillRect (z.getX(), z.getY() + z.getHeight() * static_cast<float> (i) / 4.0f, z.getWidth(), 1.0f);
    }
    g.setColour (c::line);
    g.drawRoundedRectangle (z, 6.0f, 1.0f);
    // Trace du geste.
    if (trace.size() > 1)
    {
        juce::Path t;
        t.startNewSubPath (trace.front());
        for (size_t i = 1; i < trace.size(); ++i)
            t.lineTo (trace[i]);
        g.setColour (teinte.withAlpha (0.35f));
        g.strokePath (t, juce::PathStrokeType (1.2f));
    }
    g.setColour (teinte.withAlpha (0.25f));
    g.fillEllipse (juce::Rectangle<float> (26.0f, 26.0f).withCentre (p));
    g.setColour (c::background);
    g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (p));
    g.setColour (teinte);
    g.drawEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (p), 2.0f);
    // Fleches dorees discretes : vers la droite la densite, vers le haut la complexite.
    {
        const auto or_ = c::accent.withAlpha (0.55f);
        juce::Path fx, fy;
        const float yb = z.getBottom() + 5.0f, xg = z.getX() - 5.0f;
        fx.addArrow ({ z.getRight() - 34.0f, yb, z.getRight(), yb }, 1.0f, 5.0f, 5.0f);
        fy.addArrow ({ xg, z.getY() + 34.0f, xg, z.getY() }, 1.0f, 5.0f, 5.0f);
        g.setColour (or_.withMultipliedAlpha (0.35f));
        g.strokePath (fx, juce::PathStrokeType (2.5f));
        g.strokePath (fy, juce::PathStrokeType (2.5f));
        g.setColour (or_);
        g.fillPath (fx);
        g.fillPath (fy);
    }
    // Axes et valeurs.
    g.setFont (pf::look::caps (8.5f));
    g.setColour (c::dim);
    g.drawText (nomX + "  " + px->getCurrentValueAsText(), getLocalBounds().toFloat().removeFromBottom (14.0f).withTrimmedLeft (18.0f), juce::Justification::centredLeft);
    {
        juce::Graphics::ScopedSaveState sv (g);
        g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, 9.0f, z.getBottom()));
        g.drawText (nomY + "  " + py->getCurrentValueAsText(), juce::Rectangle<float> (9.0f, z.getBottom() - 6.0f, z.getHeight(), 12.0f), juce::Justification::centredLeft);
    }
}

void PadXY::mouseDown (const juce::MouseEvent& e)
{
    glisse = true;
    trace.clear();
    ax->beginGesture();
    ay->beginGesture();
    mouseDrag (e);
}

void PadXY::mouseDrag (const juce::MouseEvent& e)
{
    if (! glisse)
        return;
    const auto z = zone();
    const float ux = juce::jlimit (0.0f, 1.0f, (e.position.x - z.getX()) / z.getWidth());
    const float uy = juce::jlimit (0.0f, 1.0f, (z.getBottom() - e.position.y) / z.getHeight());
    ax->setValueAsPartOfGesture (px->convertFrom0to1 (ux));
    ay->setValueAsPartOfGesture (py->convertFrom0to1 (uy));
    trace.push_back ({ z.getX() + ux * z.getWidth(), z.getBottom() - uy * z.getHeight() });
    if (trace.size() > 40)
        trace.erase (trace.begin());
}

void PadXY::mouseUp (const juce::MouseEvent&)
{
    if (glisse)
    {
        ax->endGesture();
        ay->endGesture();
    }
    glisse = false;
    trace.clear();
    repaint();
}

void PadXY::mouseDoubleClick (const juce::MouseEvent&)
{
    ax->setValueAsCompleteGesture (px->convertFrom0to1 (px->getDefaultValue()));
    ay->setValueAsCompleteGesture (py->convertFrom0to1 (py->getDefaultValue()));
}

//==============================================================================
Segments::Segments (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& l, const juce::String& aide, juce::Colour col,
                    juce::StringArray t)
    : p (s.getParameter (id)), libelle (pf::look::upper (l)), textes (std::move (t)), teinte (col)
{
    if (textes.isEmpty())
        if (auto* ch = dynamic_cast<juce::AudioParameterChoice*> (p))
            textes = ch->choices;
    if (auto* en = dynamic_cast<juce::AudioParameterInt*> (p))
    {
        decalage = en->getRange().getStart();
        if (textes.isEmpty())
            for (int v = en->getRange().getStart(); v <= en->getRange().getEnd(); ++v)
                textes.add (juce::String (v));
    }
    setTooltip (aide);
    a = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v) {
        choix = juce::roundToInt (v) - decalage;
        repaint();
    });
    a->sendInitialUpdate();
}

void Segments::paint (juce::Graphics& g)
{
    if (libelle.isNotEmpty())
    {
        g.setColour (c::dim);
        g.setFont (pf::look::caps (8.5f));
        g.drawText (libelle, getLocalBounds().removeFromTop (12), juce::Justification::centredLeft);
    }
    auto r = cases().toFloat();
    const int n = std::max (1, textes.size());
    const float w = r.getWidth() / static_cast<float> (n);
    for (int i = 0; i < n; ++i)
    {
        const auto cs = juce::Rectangle<float> (r.getX() + w * static_cast<float> (i), r.getY(), w, r.getHeight()).reduced (1.5f, 0.0f);
        const bool on = i == choix;
        g.setColour (on ? teinte.withAlpha (0.9f) : c::background.withAlpha (0.55f));
        g.fillRoundedRectangle (cs, 4.0f);
        g.setColour (on ? teinte : c::line);
        g.drawRoundedRectangle (cs.reduced (0.5f), 4.0f, 1.0f);
        g.setColour (on ? c::background : c::dim);
        g.setFont (pf::look::body (11.5f));
        g.drawText (textes[i], cs, juce::Justification::centred, false);
    }
}

void Segments::mouseDown (const juce::MouseEvent& e)
{
    const auto r = cases();
    if (! r.contains (e.getPosition()))
        return;
    const int n = std::max (1, textes.size());
    const int i = juce::jlimit (0, n - 1, (e.x - r.getX()) * n / std::max (1, r.getWidth()));
    a->setValueAsCompleteGesture (static_cast<float> (i + decalage));
}
} // namespace pf::ui
