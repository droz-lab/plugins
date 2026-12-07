#include "CCBComponents.h"

namespace ccb
{

//==============================================================================
CCBKnob::CCBKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                  const juce::String& labelText, const juce::String& tooltip,
                  juce::Colour accentColour, bool bipolar, Style s)
    : param (state.getParameter (paramID)), label (labelText), accent (accentColour), style (s)
{
    jassert (param != nullptr);

    slider.setSliderStyle (style == Style::rotary ? juce::Slider::RotaryHorizontalVerticalDrag
                                                  : juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    slider.setVelocityBasedMode (false);
    slider.setMouseDragSensitivity (220);
    slider.getProperties().set ("bipolar", bipolar);
    slider.setTooltip (tooltip);
    slider.addMouseListener (this, false);
    slider.onValueChange = [this] { repaint(); };
    slider.onDragStart   = [this] { repaint(); };
    slider.onDragEnd     = [this] { repaint(); };
    addAndMakeVisible (slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);

    // Double-clic : retour a la valeur par defaut du parametre
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

juce::String CCBKnob::valueText() const
{
    auto t = param->getCurrentValueAsText();
    const auto unit = param->getLabel();
    return unit.isEmpty() ? t : t + " " + unit;
}

void CCBKnob::paint (juce::Graphics& g)
{
    const bool showValue = slider.isMouseOverOrDragging();
    auto area = getLocalBounds().toFloat();
    auto text = style == Style::rotary ? area.removeFromBottom (20.0f) : area.removeFromTop (18.0f);

    if (showValue)
    {
        g.setColour (accent);
        g.setFont (CCBLookAndFeel::monoFont (valueFont));
        g.drawText (valueText(), text, style == Style::rotary ? juce::Justification::centred
                                                               : juce::Justification::centredLeft);
    }
    else
    {
        g.setColour (colours::dim);
        g.setFont (CCBLookAndFeel::titleFont (labelFont));
        g.drawText (CCBLookAndFeel::upper (label), text, style == Style::rotary ? juce::Justification::centred
                                                                      : juce::Justification::centredLeft);
    }
}

void CCBKnob::resized()
{
    auto area = getLocalBounds();
    if (style == Style::rotary)
    {
        area.removeFromBottom (20);
        const int size = juce::jmin (area.getWidth(), area.getHeight());
        slider.setBounds (area.withSizeKeepingCentre (size, size));
    }
    else
    {
        area.removeFromTop (18);
        slider.setBounds (area);
    }
}

//==============================================================================
CCBToggle::CCBToggle (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                      const juce::String& buttonText, const juce::String& tooltip, juce::Colour accent)
    : juce::TextButton (buttonText)
{
    setClickingTogglesState (true);
    setColour (juce::TextButton::buttonOnColourId, accent);
    setTooltip (tooltip);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, paramID, *this);
}

//==============================================================================
CCBChoice::CCBChoice (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                      const juce::String& labelText, const juce::StringArray& names,
                      const juce::String& tooltip, juce::Colour accent)
    : label (labelText)
{
    auto* p = state.getParameter (paramID);
    jassert (p != nullptr);

    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (names[i]));
        b->setColour (juce::TextButton::buttonOnColourId, accent);
        b->setTooltip (tooltip);
        b->setConnectedEdges ((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i < names.size() - 1 ? juce::Button::ConnectedOnRight : 0));
        b->onClick = [this, i] { if (attachment != nullptr) attachment->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }

    attachment = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v) { select (juce::roundToInt (v)); });
    attachment->sendInitialUpdate();
}

void CCBChoice::select (int index)
{
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState (i == index, juce::dontSendNotification);
}

void CCBChoice::paint (juce::Graphics& g)
{
    g.setColour (colours::dim);
    g.setFont (CCBLookAndFeel::titleFont (12.5f));
    g.drawText (CCBLookAndFeel::upper (label), getLocalBounds().removeFromTop (18), juce::Justification::centredLeft);
}

void CCBChoice::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (20);
    const int w = area.getWidth() / juce::jmax (1, buttons.size());
    for (auto* b : buttons)
        b->setBounds (area.removeFromLeft (w).reduced (2, 0));
}

//==============================================================================
CCBSelector::CCBSelector (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                          const juce::String& labelText, const juce::String& tooltip, juce::Colour accentColour)
    : label (labelText), accent (accentColour)
{
    auto* p = state.getParameter (paramID);
    jassert (p != nullptr);
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p))
        names = choice->choices;
    setTooltip (tooltip);
    setRepaintsOnMouseActivity (true);

    attachment = std::make_unique<juce::ParameterAttachment> (*p, [this] (float v)
    {
        index = juce::roundToInt (v);
        repaint();
        if (onChange) onChange (index);
    });
    attachment->sendInitialUpdate();
}

juce::Rectangle<float> CCBSelector::boxArea() const
{
    return getLocalBounds().toFloat().withTrimmedTop (label.isEmpty() ? 0.0f : 20.0f).reduced (1.0f);
}

void CCBSelector::step (int delta)
{
    if (names.isEmpty()) return;
    choose ((index + delta + names.size()) % names.size());
}

void CCBSelector::choose (int newIndex)
{
    if (attachment != nullptr)
        attachment->setValueAsCompleteGesture ((float) newIndex);
}

void CCBSelector::paint (juce::Graphics& g)
{
    using namespace colours;
    if (label.isNotEmpty())
    {
        g.setColour (dim);
        g.setFont (CCBLookAndFeel::titleFont (12.5f));
        g.drawText (label.toUpperCase(), getLocalBounds().removeFromTop (18), juce::Justification::centredLeft);
    }

    const auto box = boxArea();
    const bool over = isMouseOver (true);
    g.setColour (panel.brighter (over ? 0.12f : 0.0f));
    g.fillRoundedRectangle (box, metrics::corner);
    juce::Path frame;
    frame.addRoundedRectangle (box, metrics::corner);
    CCBLookAndFeel::strokeGlow (g, frame, over ? accent : accent.withAlpha (0.55f), 1.0f, over ? 0.8f : 0.3f);

    // Fleches
    const float aw = box.getHeight() * 0.8f;
    auto arrow = [&] (juce::Rectangle<float> r, bool left)
    {
        const auto c = r.getCentre();
        const float s = r.getHeight() * 0.18f;
        juce::Path t;
        if (left) t.addTriangle (c.x + s * 0.6f, c.y - s, c.x + s * 0.6f, c.y + s, c.x - s * 0.8f, c.y);
        else      t.addTriangle (c.x - s * 0.6f, c.y - s, c.x - s * 0.6f, c.y + s, c.x + s * 0.8f, c.y);
        g.setColour (over ? text : dim);
        g.fillPath (t);
    };
    arrow (box.withWidth (aw), true);
    arrow (box.withTrimmedLeft (box.getWidth() - aw), false);

    g.setColour (accent);
    g.setFont (CCBLookAndFeel::titleFont (juce::jmin (16.0f, box.getHeight() * 0.55f)));
    g.drawText (names[index].toUpperCase(), box.reduced (aw, 0.0f), juce::Justification::centred);
}

void CCBSelector::mouseDown (const juce::MouseEvent& e)
{
    const auto box = boxArea();
    if (! box.contains (e.position)) return;
    const float aw = box.getHeight() * 0.8f;
    if (e.position.x < box.getX() + aw)      { step (-1); return; }
    if (e.position.x > box.getRight() - aw)  { step (+1); return; }

    juce::PopupMenu menu;
    for (int i = 0; i < names.size(); ++i)
        menu.addItem (i + 1, names[i], true, i == index);
    juce::Component::SafePointer<CCBSelector> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()),
                        [safe] (int r) { if (safe != nullptr && r > 0) safe->choose (r - 1); });
}

void CCBSelector::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) > 0.0f)
        step (w.deltaY > 0.0f ? -1 : 1);
}

} // namespace ccb
