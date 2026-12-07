#include "CCBLookAndFeel.h"
#include "BinaryData.h"

namespace ccb
{

namespace
{
    juce::Typeface::Ptr titleTypeface()
    {
        static auto t = juce::Typeface::createSystemTypefaceFor (ccb_binary::ChakraPetchSemiBold_ttf,
                                                                 (size_t) ccb_binary::ChakraPetchSemiBold_ttfSize);
        return t;
    }

    juce::Typeface::Ptr monoTypeface()
    {
        static auto t = juce::Typeface::createSystemTypefaceFor (ccb_binary::ShareTechMonoRegular_ttf,
                                                                 (size_t) ccb_binary::ShareTechMonoRegular_ttfSize);
        return t;
    }
}

CCBLookAndFeel::CCBLookAndFeel()
{
    using namespace colours;
    setColour (juce::ResizableWindow::backgroundColourId, background);
    setColour (juce::Slider::rotarySliderFillColourId, cyan);
    setColour (juce::Slider::rotarySliderOutlineColourId, line);
    setColour (juce::Slider::thumbColourId, text);
    setColour (juce::TextButton::buttonColourId, panel);
    setColour (juce::TextButton::buttonOnColourId, cyan);
    setColour (juce::TextButton::textColourOffId, dim);
    setColour (juce::TextButton::textColourOnId, cyan);
    setColour (juce::TooltipWindow::backgroundColourId, panel);
    setColour (juce::TooltipWindow::textColourId, text);
    setColour (juce::TooltipWindow::outlineColourId, cyan);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::headerTextColourId, dim);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, panelEdge);
    setColour (juce::PopupMenu::highlightedTextColourId, cyan);
    setDefaultSansSerifTypeface (monoTypeface());
}

juce::Font CCBLookAndFeel::titleFont (float height)
{
    return juce::Font (juce::FontOptions (titleTypeface()).withHeight (height));
}

juce::Font CCBLookAndFeel::monoFont (float height)
{
    return juce::Font (juce::FontOptions (monoTypeface()).withHeight (height));
}

juce::String CCBLookAndFeel::upper (const juce::String& s)
{
    auto out = s.toUpperCase();
    const auto lower = juce::String::fromUTF8 ("àâäçéèêëîïôöùûüÿ");
    const auto upperChars = juce::String::fromUTF8 ("ÀÂÄÇÉÈÊËÎÏÔÖÙÛÜŸ");
    return out.replaceCharacters (lower, upperChars);
}

//==============================================================================
juce::Image& CCBLookAndFeel::grain()
{
    // Texture de grain calculee une fois (graine fixe : identique a chaque ouverture)
    static juce::Image img = []
    {
        constexpr int size = 256;
        juce::Image im (juce::Image::ARGB, size, size, true);
        juce::Random rng (0xCCB);
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x)
            {
                const auto v = (juce::uint8) rng.nextInt (256);
                const auto a = (juce::uint8) (rng.nextInt (18));
                im.setPixelAt (x, y, juce::Colour (v, v, v, a));
            }
        return im;
    }();
    return img;
}

void CCBLookAndFeel::drawBackground (juce::Graphics& g, juce::Rectangle<float> area)
{
    using namespace colours;
    g.setColour (background);
    g.fillRect (area);

    // Halo tres sombre, comme un vieil ecran encore tiede au centre
    juce::ColourGradient glow (juce::Colour (0xff141724), area.getCentreX(), area.getY() + area.getHeight() * 0.35f,
                               background, area.getX(), area.getBottom(), true);
    g.setGradientFill (glow);
    g.fillRect (area);

    // Grain
    g.setTiledImageFill (grain(), 0, 0, 1.0f);
    g.fillRect (area);

    // Lignes de balayage
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    for (float y = area.getY(); y < area.getBottom(); y += 3.0f)
        g.fillRect (area.getX(), y, area.getWidth(), 1.0f);

    // Vignettage
    juce::ColourGradient vig (juce::Colours::transparentBlack, area.getCentreX(), area.getCentreY(),
                              juce::Colours::black.withAlpha (0.55f), area.getX(), area.getY(), true);
    g.setGradientFill (vig);
    g.fillRect (area);
}

void CCBLookAndFeel::drawPanel (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& title,
                                juce::Colour accent)
{
    using namespace colours;
    g.setColour (panel.withAlpha (0.82f));
    g.fillRoundedRectangle (area, metrics::corner);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (area.reduced (0.5f), metrics::corner, 1.0f);

    // Titre et petit repere neon
    auto head = area.removeFromTop (30.0f).reduced (14.0f, 0.0f);
    g.setColour (accent);
    g.fillRect (head.getX(), head.getCentreY() - 4.0f, 3.0f, 8.0f);
    g.setColour (text.withAlpha (0.9f));
    g.setFont (titleFont (14.0f));
    g.drawText (upper (title), head.withTrimmedLeft (10.0f), juce::Justification::centredLeft);

    // Filet sous le titre, qui s'efface
    juce::ColourGradient rule (panelEdge, area.getX(), area.getY(), panelEdge.withAlpha (0.0f), area.getRight(), area.getY(), false);
    g.setGradientFill (rule);
    g.fillRect (area.getX() + 14.0f, area.getY(), area.getWidth() - 28.0f, 1.0f);
}

void CCBLookAndFeel::strokeGlow (juce::Graphics& g, const juce::Path& p, juce::Colour c, float width, float glow)
{
    const juce::PathStrokeType::EndCapStyle cap = juce::PathStrokeType::rounded;
    if (glow > 0.0f)
    {
        g.setColour (c.withAlpha (0.07f * glow));
        g.strokePath (p, juce::PathStrokeType (width + 8.0f, juce::PathStrokeType::curved, cap));
        g.setColour (c.withAlpha (0.14f * glow));
        g.strokePath (p, juce::PathStrokeType (width + 4.0f, juce::PathStrokeType::curved, cap));
    }
    g.setColour (c);
    g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::curved, cap));
}

//==============================================================================
void CCBLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                       float startAngle, float endAngle, juce::Slider& s)
{
    using namespace colours;
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    const bool active = s.isMouseOverOrDragging() && s.isEnabled();
    const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float arcR = r - 4.0f;

    // Graduations
    g.setColour (line);
    for (int i = 0; i <= 10; ++i)
    {
        const float a = startAngle + (endAngle - startAngle) * (float) i / 10.0f;
        const auto p1 = c.getPointOnCircumference (r + 1.0f, a);
        const auto p2 = c.getPointOnCircumference (r - 1.5f, a);
        g.drawLine ({ p1, p2 }, i % 5 == 0 ? 1.5f : 1.0f);
    }

    // Piste
    juce::Path track;
    track.addCentredArc (c.x, c.y, arcR - 4.0f, arcR - 4.0f, 0.0f, startAngle, endAngle, true);
    g.setColour (line);
    g.strokePath (track, juce::PathStrokeType (metrics::stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Valeur (neon)
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.01f)
    {
        juce::Path value;
        value.addCentredArc (c.x, c.y, arcR - 4.0f, arcR - 4.0f, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        strokeGlow (g, value, s.isEnabled() ? accent : dim, metrics::stroke, active ? 1.6f : 0.8f);
    }

    // Corps du potard
    const float kr = arcR * 0.66f;
    juce::ColourGradient body (juce::Colour (0xff1d212c), c.x, c.y - kr, juce::Colour (0xff0b0d12), c.x, c.y + kr, false);
    g.setGradientFill (body);
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
    g.setColour (active ? accent.withAlpha (0.5f) : panelEdge);
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);

    // Aiguille
    juce::Path needle;
    needle.startNewSubPath (c.getPointOnCircumference (kr * 0.25f, angle));
    needle.lineTo (c.getPointOnCircumference (kr * 0.92f, angle));
    strokeGlow (g, needle, active ? accent : text, 2.0f, active ? 1.0f : 0.0f);
}

void CCBLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                       juce::Slider::SliderStyle, juce::Slider& s)
{
    using namespace colours;
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    const bool active = s.isMouseOverOrDragging();
    const float cy = (float) y + (float) h * 0.5f;

    juce::Path track;
    track.startNewSubPath ((float) x, cy);
    track.lineTo ((float) (x + w), cy);
    g.setColour (line);
    g.strokePath (track, juce::PathStrokeType (metrics::stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.startNewSubPath ((float) x, cy);
    value.lineTo (pos, cy);
    strokeGlow (g, value, accent, metrics::stroke, active ? 1.6f : 0.8f);

    g.setColour (active ? accent : text);
    g.fillRoundedRectangle (pos - 2.0f, cy - 7.0f, 4.0f, 14.0f, 1.5f);
}

void CCBLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    using namespace colours;
    const auto area = b.getLocalBounds().toFloat().reduced (1.0f);
    const auto accent = b.findColour (juce::TextButton::buttonOnColourId);
    const bool on = b.getToggleState();

    g.setColour (on ? accent.withAlpha (down ? 0.28f : 0.16f) : panel.brighter (over ? 0.15f : 0.0f));
    g.fillRoundedRectangle (area, metrics::corner);

    if (on)
    {
        juce::Path p;
        p.addRoundedRectangle (area, metrics::corner);
        strokeGlow (g, p, accent, 1.2f, 1.0f);
    }
    else
    {
        g.setColour (over ? accent.withAlpha (0.6f) : line);
        g.drawRoundedRectangle (area, metrics::corner, 1.0f);
    }
}

void CCBLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool)
{
    using namespace colours;
    const auto accent = b.findColour (juce::TextButton::buttonOnColourId);
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.getToggleState() ? accent : (over ? text : dim));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

juce::Font CCBLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return titleFont (juce::jmin (15.0f, (float) buttonHeight * 0.48f));
}

juce::Font CCBLookAndFeel::getPopupMenuFont()
{
    return monoFont (16.0f);
}

void CCBLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    using namespace colours;
    g.fillAll (panel);
    g.setColour (panelEdge);
    g.drawRect (0, 0, width, height, 1);
}

void CCBLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    using namespace colours;
    const auto area = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h);
    g.setColour (panel.withAlpha (0.96f));
    g.fillRect (area);
    g.setColour (cyan.withAlpha (0.7f));
    g.drawRect (area, 1.0f);
    g.setColour (colours::text);
    g.setFont (monoFont (14.0f));
    g.drawFittedText (text, area.reduced (8.0f, 4.0f).toNearestInt(), juce::Justification::centredLeft, 4);
}

juce::Rectangle<int> CCBLookAndFeel::getTooltipBounds (const juce::String& text, juce::Point<int> pos,
                                                       juce::Rectangle<int> parentArea)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (monoFont (14.0f), text, 0.0f, 0.0f);
    const int w = juce::jmin (360, (int) std::ceil (ga.getBoundingBox (0, -1, true).getWidth()) + 18);
    const int lines = juce::jmax (1, (int) std::ceil ((ga.getBoundingBox (0, -1, true).getWidth() + 18) / 360.0f));
    const int h = 10 + 18 * lines;
    return juce::Rectangle<int> (pos.x > parentArea.getCentreX() ? pos.x - (w + 12) : pos.x + 12,
                                 pos.y > parentArea.getCentreY() ? pos.y - (h + 8) : pos.y + 16, w, h)
        .constrainedWithin (parentArea);
}

} // namespace ccb
