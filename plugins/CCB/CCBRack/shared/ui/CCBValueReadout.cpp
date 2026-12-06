#include "CCBValueReadout.h"

namespace ccb
{

CCBValueReadout::CCBValueReadout (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                                  std::function<juce::String (float)> f, juce::Colour a)
    : accent (a), param (state.getParameter (paramID)), format (std::move (f))
{
    jassert (param != nullptr);
    attachment = std::make_unique<juce::ParameterAttachment> (*param, [this] (float v) { value = v; repaint(); });
    attachment->sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::IBeamCursor);
}

juce::String CCBValueReadout::getText() const
{
    if (format)
        return format (value);
    const auto unit = param->getLabel();
    const auto t = param->getCurrentValueAsText();
    return unit.isEmpty() ? t : t + " " + unit;
}

void CCBValueReadout::paint (juce::Graphics& g)
{
    using namespace colours;
    auto r = getLocalBounds().toFloat();
    if (caption.isNotEmpty())
    {
        g.setColour (dim);
        g.setFont (CCBLookAndFeel::titleFont (juce::jmax (10.0f, fontHeight * 0.32f)));
        g.drawText (caption.toUpperCase(), r.removeFromTop (fontHeight * 0.42f), justification);
    }
    if (editor != nullptr)
        return;

    const auto txt = getText();
    g.setFont (CCBLookAndFeel::titleFont (fontHeight));
    if (rgbFringe)
    {
        g.setColour (fringeRed.withAlpha (0.55f));
        g.drawText (txt, r.translated (-2.0f, 0.0f), justification);
        g.setColour (fringeBlue.withAlpha (0.55f));
        g.drawText (txt, r.translated (2.0f, 0.0f), justification);
    }
    g.setColour (accent.withAlpha (rgbFringe ? 0.12f : 0.16f));
    for (auto d : { juce::Point<float> (0, 2), juce::Point<float> (0, -2), juce::Point<float> (1.5f, 1.5f), juce::Point<float> (-1.5f, -1.5f) })
        g.drawText (txt, r.translated (d.x, d.y), justification);
    g.setColour (accent);
    g.drawText (txt, r, justification);

    if (isMouseOver())
    {
        const float tw = (float) juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), txt);
        float x0 = r.getCentreX() - tw * 0.5f;
        if (justification.testFlags (juce::Justification::right)) x0 = r.getRight() - tw;
        if (justification.testFlags (juce::Justification::left))  x0 = r.getX();
        const float y = r.getCentreY() + fontHeight * 0.42f;
        g.setColour (dim);
        for (float x = x0; x < x0 + tw; x += 6.0f)
            g.fillRect (x, juce::jmin (y, r.getBottom() - 2.0f), 3.0f, 1.0f);
    }
}

void CCBValueReadout::resized()
{
    if (editor != nullptr)
        editor->setBounds (getLocalBounds().withTrimmedTop (caption.isNotEmpty() ? (int) (fontHeight * 0.42f) : 0));
}

void CCBValueReadout::mouseDown (const juce::MouseEvent& e)
{
    dragged = false;
    dragStartNorm = param->getValue();
    lastY = e.position.y;
}

void CCBValueReadout::mouseDrag (const juce::MouseEvent& e)
{
    if (editor != nullptr || e.getDistanceFromDragStart() < 3)
        return;
    if (! dragged)
    {
        dragged = true;
        param->beginChangeGesture();
    }
    const float sens = e.mods.isShiftDown() ? 1250.0f : 250.0f;
    const float dy = e.position.y - lastY;
    lastY = e.position.y;
    dragStartNorm = juce::jlimit (0.0f, 1.0f, dragStartNorm - dy / sens);
    param->setValueNotifyingHost (dragStartNorm);
}

void CCBValueReadout::mouseUp (const juce::MouseEvent& e)
{
    if (dragged)
    {
        param->endChangeGesture();
        dragged = false;
        return;
    }
    if (editor != nullptr || e.mouseWasDraggedSinceMouseDown() || e.getNumberOfClicks() > 1)
        return;

    editor = std::make_unique<juce::TextEditor>();
    auto& ed = *editor;
    ed.setFont (CCBLookAndFeel::titleFont (fontHeight * 0.8f));
    ed.setJustification (justification);
    ed.setColour (juce::TextEditor::backgroundColourId, colours::panel);
    ed.setColour (juce::TextEditor::textColourId, accent);
    ed.setColour (juce::TextEditor::outlineColourId, accent.withAlpha (0.5f));
    ed.setColour (juce::TextEditor::focusedOutlineColourId, accent);
    ed.setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.3f));
    ed.setColour (juce::CaretComponent::caretColourId, accent);
    ed.setText (param->getCurrentValueAsText(), false);
    ed.onReturnKey = [this] { closeEditor (true); };
    ed.onEscapeKey = [this] { closeEditor (false); };
    ed.onFocusLost = [this] { closeEditor (true); };
    addAndMakeVisible (ed);
    resized();
    ed.selectAll();
    ed.grabKeyboardFocus();
    repaint();
}

void CCBValueReadout::mouseDoubleClick (const juce::MouseEvent&)
{
    if (editor != nullptr)
        closeEditor (false);
    param->beginChangeGesture();
    param->setValueNotifyingHost (param->getDefaultValue());
    param->endChangeGesture();
}

void CCBValueReadout::closeEditor (bool apply)
{
    if (editor == nullptr)
        return;
    if (apply)
    {
        // Accepte "8k", "8 kHz", "8000", "-6", "12,5"...
        auto t = editor->getText().trim().replaceCharacter (',', '.');
        if (t.isNotEmpty())
        {
            float v = param->convertFrom0to1 (param->getValueForText (t));
            const float num = t.retainCharacters ("0123456789.-").getFloatValue();
            if (t.containsAnyOf ("kK") && ! t.containsIgnoreCase ("ms") && num < 1000.0f)
                v = juce::jlimit (param->getNormalisableRange().start, param->getNormalisableRange().end, num * 1000.0f);
            attachment->setValueAsCompleteGesture (v);
        }
    }
    // Detruire l'editeur hors de son propre rappel
    juce::Component::SafePointer<CCBValueReadout> safe (this);
    juce::MessageManager::callAsync ([safe]
    {
        if (safe != nullptr)
        {
            safe->editor.reset();
            safe->repaint();
        }
    });
    editor->onFocusLost = nullptr;
    editor->onReturnKey = nullptr;
    editor->onEscapeKey = nullptr;
    editor->setVisible (false);
}

} // namespace ccb
