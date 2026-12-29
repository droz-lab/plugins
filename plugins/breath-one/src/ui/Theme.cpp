#include "Theme.h"

namespace breath::ui
{
    // Une seule graisse dans l'habillage Droz (Hanken Grotesk Medium) : le poids est gardé pour les appels existants.
    juce::Font font (float height, Weight)
    {
        return droz::ui::body (height);
    }

    float textWidth (const juce::Font& f, const juce::String& text)
    {
        return juce::GlyphArrangement::getStringWidth (f, text);
    }

    juce::Colour heat (float db)
    {
        // Du gris à l'orange : plus c'est vif, plus la piste est creusée (0 à 9 dB).
        return colours::panel2.interpolatedWith (colours::accent, juce::jlimit (0.0f, 1.0f, db / 9.0f));
    }

    void drawCard (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour (colours::panel);
        g.fillRoundedRectangle (r, corner);
    }

    void drawCaption (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, juce::Justification j)
    {
        g.setFont (droz::ui::caps (9.0f));
        g.setColour (colours::text3);
        g.drawText (droz::ui::upper (text), r, j, false);
    }

    LookAndFeel::LookAndFeel()
    {
        setColour (juce::Label::textWhenEditingColourId, colours::text);
        setColour (juce::Label::backgroundWhenEditingColourId, colours::panel2);
        setColour (juce::Label::outlineWhenEditingColourId, colours::accent);
    }
}
