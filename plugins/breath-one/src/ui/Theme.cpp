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

    void drawClash (juce::Graphics& g, juce::Rectangle<float> area, const std::array<float, kNumBands>& own,
                    const std::array<float, kNumBands>& other,
                    const std::function<float (int)>& xOf, const std::function<float (float)>& yOf)
    {
        const auto low = [&] (int b) { return juce::jmin (own[(size_t) b], other[(size_t) b]); };
        juce::Path p;
        juce::ColourGradient grad (colours::clash.withAlpha (0.0f), area.getX(), 0.0f, colours::clash.withAlpha (0.0f), area.getRight(), 0.0f, false);
        bool any = false;
        p.startNewSubPath (area.getX(), yOf (low (0)));
        for (int b = 0; b < kNumBands; ++b)
        {
            const float x = xOf (b), c = clashAmount (own[(size_t) b], other[(size_t) b]);
            p.lineTo (x, yOf (low (b)));
            grad.addColour (juce::jlimit (0.0, 1.0, (double) ((x - area.getX()) / area.getWidth())), colours::clash.withAlpha (0.42f * c));
            any = any || c > 0.01f;
        }
        if (! any) return;
        p.lineTo (area.getRight(), yOf (low (kNumBands - 1)));
        p.lineTo (area.getRight(), area.getBottom());
        p.lineTo (area.getX(), area.getBottom());
        p.closeSubPath();
        g.setGradientFill (grad);
        g.fillPath (p);
    }
}
