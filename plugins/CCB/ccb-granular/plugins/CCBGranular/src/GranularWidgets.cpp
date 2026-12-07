#include "GranularWidgets.h"
#include "dsp/granular/GranularParams.h"

namespace ccbgran
{

using namespace ccb;

void setParam (juce::RangedAudioParameter* p, float realValue)
{
    if (p == nullptr)
        return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (realValue));
    p->endChangeGesture();
}

namespace
{
    juce::String paramText (juce::RangedAudioParameter* p)
    {
        auto t = p->getCurrentValueAsText();
        const auto unit = p->getLabel();
        return unit.isEmpty() || t.endsWith (unit) ? t : t + " " + unit;
    }
}

//==============================================================================
ParamKnob::ParamKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& l,
                      const juce::String& tooltip, juce::Colour a, bool bipolar)
    : param (state.getParameter (paramID)), label (l), accent (a)
{
    jassert (param != nullptr);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    slider.setMouseDragSensitivity (CCBFineSlider::normalSensitivity);
    slider.getProperties().set ("bipolar", bipolar);
    slider.setTooltip (tooltip);
    slider.onValueChange = [this] { repaint(); };
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void ParamKnob::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const bool active = slider.isMouseOverOrDragging();
    g.setFont (CCBLookAndFeel::monoFont (13.5f));
    g.setColour (active ? accent : colours::text);
    const auto custom = textOverride ? textOverride() : juce::String();
    g.drawFittedText (custom.isNotEmpty() ? custom : paramText (param), area.removeFromBottom (34.0f).removeFromTop (17.0f).toNearestInt(),
                      juce::Justification::centred, 1, 0.75f);
    g.setFont (CCBLookAndFeel::titleFont (11.5f));
    g.setColour (colours::dim);
    g.drawText (CCBLookAndFeel::upper (label), getLocalBounds().toFloat().removeFromBottom (16.0f), juce::Justification::centred);
}

void ParamKnob::resized()
{
    auto area = getLocalBounds();
    area.removeFromBottom (34);
    const int size = juce::jmin (area.getWidth(), area.getHeight());
    slider.setBounds (area.withSizeKeepingCentre (size, size));
}

//==============================================================================
ParamSlider::ParamSlider (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& l,
                          const juce::String& tooltip, juce::Colour a, int lw, int vw)
    : param (state.getParameter (paramID)), label (l), accent (a), labelW (lw), valueW (vw)
{
    jassert (param != nullptr);
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setTooltip (tooltip);
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void ParamSlider::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    g.setFont (CCBLookAndFeel::titleFont (12.0f));
    g.setColour (colours::dim);
    g.drawText (CCBLookAndFeel::upper (label), area.removeFromLeft ((float) labelW), juce::Justification::centredLeft);
    g.setFont (CCBLookAndFeel::monoFont (14.0f));
    g.setColour (slider.isMouseOverOrDragging() ? accent : colours::text);
    g.drawText (paramText (param), area.removeFromRight ((float) valueW), juce::Justification::centredRight);
}

void ParamSlider::resized()
{
    auto area = getLocalBounds();
    area.removeFromLeft (labelW);
    area.removeFromRight (valueW + 6);
    slider.setBounds (area);
}

//==============================================================================
ParamNumber::ParamNumber (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& l,
                          const juce::String& tooltip, juce::Colour a, std::function<juce::String (float)> f)
    : param (state.getParameter (paramID)), label (l), accent (a), format (std::move (f))
{
    jassert (param != nullptr);
    setTooltip (tooltip);
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    attachment = std::make_unique<juce::ParameterAttachment> (*param, [this] (float v) { value = v; repaint(); });
    attachment->sendInitialUpdate();
}

void ParamNumber::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const bool hot = dragging || isMouseOver();
    if (label.isNotEmpty())
    {
        g.setFont (CCBLookAndFeel::titleFont (12.0f));
        g.setColour (colours::dim);
        const float lw = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), CCBLookAndFeel::upper (label)) + 6.0f;
        g.drawText (CCBLookAndFeel::upper (label), area.removeFromLeft (lw), juce::Justification::centredLeft);
    }
    g.setColour (hot ? accent.withAlpha (0.15f) : colours::panel);
    g.fillRoundedRectangle (area.reduced (0.5f), 3.0f);
    g.setColour (hot ? accent : colours::line);
    g.drawRoundedRectangle (area.reduced (0.5f), 3.0f, 1.0f);
    g.setFont (CCBLookAndFeel::monoFont (14.0f));
    g.setColour (hot ? accent : colours::text);
    const auto text = format ? format (value) : paramText (param);
    g.drawText (text, area, juce::Justification::centred);
}

void ParamNumber::mouseDown (const juce::MouseEvent&)
{
    dragStart = value;
    dragging = true;
    attachment->beginGesture();
}

void ParamNumber::mouseDrag (const juce::MouseEvent& e)
{
    const auto range = param->getNormalisableRange();
    const float span = range.end - range.start;
    const float pixelsForRange = e.mods.isShiftDown() ? 1200.0f : 300.0f;
    const float v = range.snapToLegalValue (juce::jlimit (range.start, range.end,
                                                           dragStart - (float) e.getDistanceFromDragStartY() * span / pixelsForRange));
    attachment->setValueAsPartOfGesture (v);
}

void ParamNumber::mouseUp (const juce::MouseEvent&)
{
    dragging = false;
    attachment->endGesture();
    repaint();
}

void ParamNumber::mouseDoubleClick (const juce::MouseEvent&)
{
    attachment->setValueAsCompleteGesture (param->convertFrom0to1 (param->getDefaultValue()));
}

void ParamNumber::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const auto range = param->getNormalisableRange();
    const float step = range.interval > 0.0f ? range.interval : (range.end - range.start) / 100.0f;
    const float d = std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : w.deltaX;
    const float dir = d > 0.0f ? 1.0f : -1.0f;
    attachment->setValueAsCompleteGesture (juce::jlimit (range.start, range.end, value + dir * step));
}

//==============================================================================
ParamTwoState::ParamTwoState (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                              const juce::String& on, const juce::String& off,
                              const juce::String& tooltip, juce::Colour accent)
    : onText (on), offText (off)
{
    auto* p = state.getParameter (paramID);
    jassert (p != nullptr);
    setColour (juce::TextButton::buttonOnColourId, accent);
    setToggleState (true, juce::dontSendNotification);
    setTooltip (tooltip);
    attachment = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v)
    {
        isOn = v > 0.5f;
        setButtonText (isOn ? onText : offText);
    });
    attachment->sendInitialUpdate();
    onClick = [this]
    {
        setToggleState (true, juce::dontSendNotification);
        attachment->setValueAsCompleteGesture (isOn ? 0.0f : 1.0f);
    };
}

//==============================================================================
MiniKnob::MiniKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& tooltip,
                    juce::Colour accent, bool bipolar)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    slider.setMouseDragSensitivity (CCBFineSlider::normalSensitivity);
    slider.getProperties().set ("bipolar", bipolar);
    slider.setTooltip (tooltip);
    slider.setPopupDisplayEnabled (true, true, nullptr);
    slider.setAlpha (0.0f);   // invisible mais cliquable : le potard est dessine par MiniKnob::paint
    slider.onValueChange = [this] { repaint(); };
    addAndMakeVisible (slider);
    colour = accent;
    isBipolar = bipolar;
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);
    if (auto* p = state.getParameter (paramID))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void MiniKnob::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (1.5f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float a0 = juce::degreesToRadians (225.0f), a1 = juce::degreesToRadians (495.0f);
    const float pos = (float) slider.valueToProportionOfLength (slider.getValue());
    const float ang = a0 + pos * (a1 - a0);
    juce::Path track;
    track.addCentredArc (c.x, c.y, r - 1.5f, r - 1.5f, 0.0f, a0, a1, true);
    g.setColour (ccb::colours::line);
    g.strokePath (track, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float from = isBipolar ? (a0 + a1) * 0.5f : a0;
    if (std::abs (ang - from) > 0.02f)
    {
        juce::Path v;
        v.addCentredArc (c.x, c.y, r - 1.5f, r - 1.5f, 0.0f, juce::jmin (from, ang), juce::jmax (from, ang), true);
        ccb::CCBLookAndFeel::strokeGlow (g, v, colour, 2.0f, slider.isMouseOverOrDragging() ? 1.2f : 0.6f);
    }
    g.setColour (juce::Colour (0xff151821));
    g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.55f, r * 1.1f, r * 1.1f);
    juce::Path needle;
    needle.startNewSubPath (c.getPointOnCircumference (r * 0.1f, ang));
    needle.lineTo (c.getPointOnCircumference (r * 0.55f, ang));
    g.setColour (slider.isMouseOverOrDragging() ? colour : ccb::colours::frost);
    g.strokePath (needle, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

//==============================================================================
TonalKnob::TonalKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, juce::Colour c)
    : param (state.getParameter (paramID)), colour (c)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    slider.setMouseDragSensitivity (CCBFineSlider::normalSensitivity);
    slider.setAlpha (0.0f);   // cliquable, dessine par TonalKnob::paint
    slider.setTooltip (juce::CharPointer_UTF8 ("Tonal : \xc3\xa0 droite, il ne reste que la partie tonale du sample (attaques, clics et bruits "
                                               "retir\xc3\xa9s) : des grains lisses, tr\xc3\xa8s pad. \xc3\x80 gauche, il ne reste que les transitoires. "
                                               "Au centre : le sample d'origine. Double-clic : centre."));
    slider.onValueChange = [this] { repaint(); };
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);
    slider.setDoubleClickReturnValue (true, 0.0);
}

void TonalKnob::resized()
{
    auto r = getLocalBounds().withTrimmedBottom (34);
    const int size = juce::jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (size, size));
}

void TonalKnob::paint (juce::Graphics& g)
{
    using namespace ccb;
    const auto knobArea = slider.getBounds().toFloat().reduced (3.0f);
    const auto c = knobArea.getCentre();
    const float r = knobArea.getWidth() * 0.5f;
    const float a0 = juce::degreesToRadians (225.0f), a1 = juce::degreesToRadians (495.0f), mid = (a0 + a1) * 0.5f;
    const float v = (float) slider.valueToProportionOfLength (slider.getValue()) * 2.0f - 1.0f;   // -1..+1
    const float ang = mid + v * (a1 - a0) * 0.5f;
    const auto warm = colours::ember;
    const auto valueColour = v >= 0.0f ? colour : warm;
    const bool hot = slider.isMouseOverOrDragging();

    // Halo qui grandit avec le reglage
    if (std::abs (v) > 0.01f)
    {
        const float hr = r * (1.05f + 0.35f * std::abs (v));
        juce::ColourGradient halo (valueColour.withAlpha (0.28f * std::abs (v) + 0.05f), c.x, c.y,
                                   valueColour.withAlpha (0.0f), c.x + hr, c.y, true);
        g.setGradientFill (halo);
        g.fillEllipse (c.x - hr, c.y - hr, hr * 2.0f, hr * 2.0f);
    }

    // Piste : moitie gauche orange (attaques), moitie droite couleur de lane (tonal)
    auto arc = [&] (float from, float to, float radius)
    {
        juce::Path p;
        p.addCentredArc (c.x, c.y, radius, radius, 0.0f, juce::jmin (from, to), juce::jmax (from, to), true);
        return p;
    };
    g.setColour (warm.withAlpha (0.22f));
    g.strokePath (arc (a0, mid, r - 3.0f), juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (colour.withAlpha (0.22f));
    g.strokePath (arc (mid, a1, r - 3.0f), juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs (ang - mid) > 0.01f)
        CCBLookAndFeel::strokeGlow (g, arc (mid, ang, r - 3.0f), valueColour, 4.0f, hot ? 1.8f : 1.2f);
    // Repere central
    g.setColour (colours::frost.withAlpha (0.7f));
    g.fillEllipse (c.getPointOnCircumference (r - 3.0f, mid).x - 1.5f, c.getPointOnCircumference (r - 3.0f, mid).y - 1.5f, 3.0f, 3.0f);

    // Corps : anneau double, facon bouton de console
    const float kr = r * 0.66f;
    juce::ColourGradient body (juce::Colour (0xff252a37), c.x, c.y - kr, juce::Colour (0xff0b0d12), c.x, c.y + kr, false);
    g.setGradientFill (body);
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
    g.setColour (valueColour.withAlpha (hot ? 0.9f : 0.5f));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.4f);
    g.setColour (colours::panelEdge);
    g.drawEllipse (c.x - kr * 0.72f, c.y - kr * 0.72f, kr * 1.44f, kr * 1.44f, 1.0f);
    juce::Path needle;
    needle.startNewSubPath (c.getPointOnCircumference (kr * 0.3f, ang));
    needle.lineTo (c.getPointOnCircumference (kr * 0.92f, ang));
    CCBLookAndFeel::strokeGlow (g, needle, hot ? valueColour : colours::frost, 2.2f, 0.8f);

    // Extremites
    g.setFont (CCBLookAndFeel::titleFont (9.5f));
    g.setColour (warm.withAlpha (0.8f));
    const auto pl = c.getPointOnCircumference (r + 2.0f, a0);
    g.drawText ("ATT", juce::Rectangle<float> (pl.x - 22.0f, pl.y - 2.0f, 24.0f, 11.0f), juce::Justification::centredRight);
    g.setColour (colour.withAlpha (0.8f));
    const auto pr = c.getPointOnCircumference (r + 2.0f, a1);
    g.drawText ("TON", juce::Rectangle<float> (pr.x - 2.0f, pr.y - 2.0f, 24.0f, 11.0f), juce::Justification::centredLeft);

    // Valeur puis libelle
    auto text = getLocalBounds().toFloat().removeFromBottom (34.0f);
    const bool busy = isBusy && isBusy();
    g.setFont (CCBLookAndFeel::monoFont (13.5f));
    g.setColour (busy ? colours::frost.withAlpha (0.6f) : (std::abs (v) > 0.01f ? valueColour : colours::text));
    g.drawFittedText (busy ? juce::String (juce::CharPointer_UTF8 ("calcul\xe2\x80\xa6")) : param->getCurrentValueAsText(),
                      text.removeFromTop (17.0f).toNearestInt(), juce::Justification::centred, 1, 0.75f);
    g.setFont (CCBLookAndFeel::titleFont (11.5f));
    g.setColour (colours::dim);
    g.drawText ("TONAL", text, juce::Justification::centred);
}

//==============================================================================
LaneFilterMini::LaneFilterMini (juce::AudioProcessorValueTreeState& state, const juce::String& lowID, const juce::String& highID,
                                juce::Colour a)
    : low (state.getParameter (lowID)), high (state.getParameter (highID)), accent (a)
{
    setTooltip (juce::CharPointer_UTF8 ("Filtre de la lane : tire le n\xc5\x93ud de gauche (coupe-bas) ou de droite (coupe-haut). "
                                        "Double-clic : grand ouvert."));
    lowAtt = std::make_unique<juce::ParameterAttachment> (*low, [this] (float) { repaint(); });
    highAtt = std::make_unique<juce::ParameterAttachment> (*high, [this] (float) { repaint(); });
}

float LaneFilterMini::xOf (float hz) const
{
    return 4.0f + (float) (getWidth() - 8) * std::log (juce::jlimit (20.0f, 20000.0f, hz) / 20.0f) / std::log (1000.0f);
}

float LaneFilterMini::hzOf (float x) const
{
    return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, (x - 4.0f) / (float) (getWidth() - 8)));
}

int LaneFilterMini::nodeAt (juce::Point<float> p) const
{
    const float lx = xOf (low->convertFrom0to1 (low->getValue())), hx = xOf (high->convertFrom0to1 (high->getValue()));
    const float dl = std::abs (p.x - lx), dh = std::abs (p.x - hx);
    if (juce::jmin (dl, dh) > 14.0f)
        return p.x < (lx + hx) * 0.5f ? 0 : 1;   // ailleurs : le noeud le plus proche du cote clique
    return dl <= dh ? 0 : 1;
}

void LaneFilterMini::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff06070a));
    g.fillRoundedRectangle (b, 4.0f);
    const float lo = low->convertFrom0to1 (low->getValue()), hi = high->convertFrom0to1 (high->getValue());
    const float top = 6.0f, bottom = b.getHeight() - 3.0f;

    // Courbe : coupe-bas et coupe-haut 24 dB/oct, ecrasee sur ~ 36 dB
    juce::Path p;
    for (int x = 2; x <= getWidth() - 2; ++x)
    {
        const float f = hzOf ((float) x);
        const float rl = f / juce::jmax (1.0f, lo), rh = juce::jmax (1.0f, hi) / f;
        const float db = -10.0f * std::log10 (1.0f + std::pow (rl, -8.0f)) - 10.0f * std::log10 (1.0f + std::pow (rh, -8.0f));
        const float y = juce::jlimit (top, bottom, top + (-db / 36.0f) * (bottom - top));
        if (x == 2) p.startNewSubPath ((float) x, y); else p.lineTo ((float) x, y);
    }
    auto fill = p;
    fill.lineTo ((float) getWidth() - 2.0f, bottom);
    fill.lineTo (2.0f, bottom);
    fill.closeSubPath();
    g.setColour (accent.withAlpha (0.12f));
    g.fillPath (fill);
    ccb::CCBLookAndFeel::strokeGlow (g, p, accent, 1.3f, 0.6f);

    for (int n = 0; n < 2; ++n)
    {
        const float x = xOf (n == 0 ? lo : hi);
        const bool on = hover == n || dragging == n;
        g.setColour (on ? accent : juce::Colour (0xff06070a));
        g.fillEllipse (x - 4.0f, top - 2.0f, 8.0f, 8.0f);
        g.setColour (accent);
        g.drawEllipse (x - 4.0f, top - 2.0f, 8.0f, 8.0f, 1.2f);
    }

    const int shown = dragging >= 0 ? dragging : hover;
    if (shown >= 0)
    {
        g.setFont (ccb::CCBLookAndFeel::monoFont (11.0f));
        g.setColour (ccb::colours::frost);
        const auto* prm = shown == 0 ? low : high;
        g.drawText ((shown == 0 ? "LC " : "HC ") + prm->getCurrentValueAsText(), b.reduced (4.0f, 1.0f),
                    shown == 0 ? juce::Justification::bottomRight : juce::Justification::bottomLeft);
    }
    g.setColour (hover >= 0 ? accent.withAlpha (0.6f) : ccb::colours::line);
    g.drawRoundedRectangle (b.reduced (0.5f), 4.0f, 1.0f);
}

void LaneFilterMini::mouseMove (const juce::MouseEvent& e) { hover = nodeAt (e.position); setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); repaint(); }
void LaneFilterMini::mouseExit (const juce::MouseEvent&) { hover = -1; repaint(); }

void LaneFilterMini::mouseDown (const juce::MouseEvent& e)
{
    dragging = nodeAt (e.position);
    (dragging == 0 ? lowAtt : highAtt)->beginGesture();
    mouseDrag (e);
}

void LaneFilterMini::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    float hz = hzOf (e.position.x);
    if (dragging == 0) hz = juce::jmin (hz, high->convertFrom0to1 (high->getValue()));
    else hz = juce::jmax (hz, low->convertFrom0to1 (low->getValue()));
    (dragging == 0 ? lowAtt : highAtt)->setValueAsPartOfGesture (hz);
}

void LaneFilterMini::mouseUp (const juce::MouseEvent&)
{
    if (dragging >= 0)
        (dragging == 0 ? lowAtt : highAtt)->endGesture();
    dragging = -1;
}

void LaneFilterMini::mouseDoubleClick (const juce::MouseEvent&)
{
    lowAtt->setValueAsCompleteGesture (20.0f);
    highAtt->setValueAsCompleteGesture (20000.0f);
}

//==============================================================================
PresetBar::PresetBar (std::function<juce::String()> n, std::function<juce::Array<juce::File>()> l,
                      std::function<void (const juce::File&)> ld, std::function<bool (const juce::File&)> sv,
                      std::function<void (int)> st, std::function<juce::File()> cur, std::function<juce::File()> fold)
    : getName (std::move (n)), getList (std::move (l)), load (std::move (ld)), save (std::move (sv)),
      step (std::move (st)), current (std::move (cur)), folder (std::move (fold))
{
    for (auto* b : { &prev, &next, &nameButton, &saveButton, &saveAsButton })
    {
        b->setColour (juce::TextButton::buttonOnColourId, ccb::colours::frost);
        addAndMakeVisible (b);
    }
    prev.setTooltip (juce::CharPointer_UTF8 ("Preset pr\xc3\xa9""c\xc3\xa9""dent"));
    next.setTooltip ("Preset suivant");
    nameButton.setTooltip ("Choisir un preset");
    saveButton.setTooltip (juce::CharPointer_UTF8 ("Enregistrer le preset (samples compris). Nouveau preset : demande un nom."));
    saveAsButton.setTooltip ("Enregistrer sous un nouveau nom");
    prev.onClick = [this] { step (-1); refresh(); };
    next.onClick = [this] { step (1); refresh(); };
    nameButton.onClick = [this] { showMenu(); };
    saveButton.onClick = [this]
    {
        const auto f = current();
        if (f.existsAsFile()) { save (f); refresh(); }
        else saveAs();
    };
    saveAsButton.onClick = [this] { saveAs(); };
    refresh();
}

void PresetBar::paint (juce::Graphics& g)
{
    g.setFont (ccb::CCBLookAndFeel::titleFont (11.5f));
    g.setColour (ccb::colours::dim);
    g.drawText ("PRESET", getLocalBounds().removeFromLeft (52), juce::Justification::centredLeft);
}

void PresetBar::resized()
{
    auto r = getLocalBounds();
    r.removeFromLeft (52);
    prev.setBounds (r.removeFromLeft (28));
    r.removeFromLeft (3);
    saveAsButton.setBounds (r.removeFromRight (96));
    r.removeFromRight (4);
    saveButton.setBounds (r.removeFromRight (70));
    r.removeFromRight (8);
    next.setBounds (r.removeFromRight (28));
    r.removeFromRight (3);
    nameButton.setBounds (r);
}

void PresetBar::showMenu()
{
    juce::PopupMenu m;
    const auto list = getList();
    const auto base = folder();
    const auto cur = current();
    juce::String lastDir;
    for (int i = 0; i < list.size(); ++i)
    {
        const auto dir = list[i].getParentDirectory().getRelativePathFrom (base);
        if (dir != "." && dir != lastDir)
        {
            m.addSectionHeader (dir);
            lastDir = dir;
        }
        m.addItem (i + 1, list[i].getFileNameWithoutExtension(), true, list[i] == cur);
    }
    if (list.isEmpty())
        m.addItem (-1, juce::CharPointer_UTF8 ("Aucun preset : \xc2\xab Sauver sous \xc2\xbb pour en cr\xc3\xa9""er un"), false);
    m.addSeparator();
    m.addItem (10000, "Ouvrir le dossier des presets");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (nameButton), [this, list, base] (int r)
    {
        if (r == 10000) base.startAsProcess();
        else if (r >= 1 && r <= list.size()) { load (list[r - 1]); refresh(); }
    });
}

void PresetBar::saveAs()
{
    chooser = std::make_unique<juce::FileChooser> ("Enregistrer le preset", folder().getChildFile (getName() + ".ccbgran"), "*.ccbgran");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f != juce::File())
                              {
                                  save (f);
                                  refresh();
                              }
                          });
}

//==============================================================================
ScaleKeys::ScaleKeys (juce::AudioProcessorValueTreeState& s)
    : state (s),
      root (s.getParameter (ccb::granular::ids::scaleRoot)),
      type (s.getParameter (ccb::granular::ids::scaleType)),
      mask (s.getParameter (ccb::granular::ids::scaleMask))
{
    setTooltip (juce::CharPointer_UTF8 ("Notes de la gamme. Clic : ajouter ou retirer une note (la gamme passe en Perso). "
                                        "Vert = tonique."));
    startTimerHz (10);
}

juce::Rectangle<float> ScaleKeys::keyRect (int note) const
{
    const float w = (float) getWidth() / 12.0f;
    const bool black = juce::String ("010100101010")[note] == '1';
    auto r = juce::Rectangle<float> (note * w, 0.0f, w, (float) getHeight()).reduced (1.0f, 0.0f);
    return black ? r.withHeight (r.getHeight() * 0.68f) : r;
}

int ScaleKeys::keyAt (juce::Point<float> p) const
{
    return juce::jlimit (0, 11, (int) (p.x / ((float) getWidth() / 12.0f)));
}

void ScaleKeys::paint (juce::Graphics& g)
{
    using namespace ccb::granular;
    const int r = juce::roundToInt (root->convertFrom0to1 (root->getValue()));
    const int t = juce::roundToInt (type->convertFrom0to1 (type->getValue()));
    const int m = effectiveScaleMask (t, juce::roundToInt (mask->convertFrom0to1 (mask->getValue())));
    for (int n = 0; n < 12; ++n)
    {
        const auto k = keyRect (n);
        const int degree = ((n - r) % 12 + 12) % 12;
        const bool on = (m >> degree) & 1;
        const bool isRoot = degree == 0;
        const auto c = isRoot ? colours::acid : colours::frost;
        if (on)
        {
            g.setColour (c.withAlpha (0.25f));
            g.fillRoundedRectangle (k.expanded (1.5f), 3.0f);
            g.setColour (c);
            g.fillRoundedRectangle (k, 2.0f);
        }
        else
        {
            g.setColour (k.getHeight() < (float) getHeight() ? juce::Colour (0xff07080b) : colours::panel);
            g.fillRoundedRectangle (k, 2.0f);
            g.setColour (colours::line);
            g.drawRoundedRectangle (k, 2.0f, 1.0f);
        }
    }
}

void ScaleKeys::mouseDown (const juce::MouseEvent& e)
{
    using namespace ccb::granular;
    const int n = keyAt (e.position);
    const int r = juce::roundToInt (root->convertFrom0to1 (root->getValue()));
    const int t = juce::roundToInt (type->convertFrom0to1 (type->getValue()));
    const int degree = ((n - r) % 12 + 12) % 12;
    if (degree == 0)
        return;   // la tonique reste toujours
    int m = effectiveScaleMask (t, juce::roundToInt (mask->convertFrom0to1 (mask->getValue())));
    m ^= 1 << degree;
    setParam (mask, (float) (m | 1));
    setParam (type, (float) persoScaleIndex());
    repaint();
}

} // namespace ccbgran
