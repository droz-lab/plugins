// Habillage "Patafora" de Patafill : fond bleu nuit etoile, lettres or art nouveau, spirale cyan.
// Exception a l'habillage commun droz::ui, voulue par yoy (FICHE.md, NOTES.md). Meme interface que droz::ui
// (colours, metrics, caps, body, drawHeader, drawPanel, LookAndFeel, Knob, Visual) pour pouvoir y revenir
// ou en faire un theme commun sans toucher aux vues.
// Polices SIL OFL : Cinzel Decorative (le nom PATAFILL), Federo (grands boutons et titres de panneaux, grand()),
// et pour tout le reste les polices de la charte Droz (Lexend Exa et Hanken Grotesk, via droz::ui).
#pragma once

#include <PatafillDonnees.h>
#include <droz/ui.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

namespace pf::look
{
namespace colours
{
inline const juce::Colour background { 0xff060a1c }; // bleu nuit
inline const juce::Colour fondBas { 0xff0b1738 };    // bas du degrade du fond
inline const juce::Colour panel { 0xc80c1431 };      // cadres, un peu transparents sur les etoiles
inline const juce::Colour panelOpaque { 0xff0a1230 }; // cadres poses par-dessus un autre (editeur de coupes)
inline const juce::Colour line { 0xff243560 };       // filets, pistes, etat eteint
inline const juce::Colour text { 0xffefe7cf };       // ivoire
inline const juce::Colour dim { 0xff8d97bb };        // libelles, texte secondaire
inline const juce::Colour accent { 0xffe3b341 };     // or : valeurs, boutons allumes, titres
inline const juce::Colour jeu { 0xff38c6f0 };        // cyan de la spirale : ce qui joue (tete de lecture, coup joue)
inline const juce::Colour selection { 0xff9fdcff };  // bleu clair : selection du break, Generate local

/** Couleurs des tags (pastilles du pool, lignes de la grille). */
inline juce::Colour track (int index)
{
    static const juce::Colour pistes[] = {
        juce::Colour (0xffe3b341), // or
        juce::Colour (0xffe8875f), // terre cuite
        juce::Colour (0xff38c6f0), // cyan
        juce::Colour (0xff7fd8b4), // menthe
        juce::Colour (0xffc7b3ff), // lavande
        juce::Colour (0xff9fb8ff), // bleu pale
        juce::Colour (0xfff29bbd), // rose
        juce::Colour (0xffb9dc6e), // vert anis
    };
    constexpr int n = 8;
    return pistes[((index % n) + n) % n];
}
} // namespace colours

namespace metrics
{
inline constexpr int header = 44;
inline constexpr int footer = 24;
inline constexpr int margin = 16;
inline constexpr int gap = 12;
inline constexpr int knobWidth = 84;
inline constexpr int knobHeight = 108;
inline constexpr int row = 24;
inline constexpr float stroke = 2.0f;
inline constexpr float corner = 6.0f; // plus rond que droz::ui : l'art nouveau n'aime pas les angles
} // namespace metrics

inline juce::Typeface::Ptr titreTypeface()
{
    static const auto face = juce::Typeface::createSystemTypefaceFor (PatafillDonnees::CinzelDecorativeRegular_ttf,
                                                                      PatafillDonnees::CinzelDecorativeRegular_ttfSize);
    return face;
}

inline juce::Typeface::Ptr texteTypeface()
{
    static const auto face = juce::Typeface::createSystemTypefaceFor (PatafillDonnees::FederoRegular_ttf,
                                                                      PatafillDonnees::FederoRegular_ttfSize);
    return face;
}

/** Libelles courts en capitales : Lexend Exa de la charte Droz (plus large que Federo, d'ou l'echelle). */
inline juce::Font caps (float size)
{
    return droz::ui::caps (size * 0.86f);
}

/** Valeurs, menus, textes : Hanken Grotesk de la charte Droz. */
inline juce::Font body (float size)
{
    return droz::ui::body (size);
}

/** Federo en capitales espacees : seulement les grands boutons et les titres de panneaux. */
inline juce::Font grand (float size)
{
    return juce::Font (juce::FontOptions (texteTypeface()).withHeight (size * 1.15f)).withExtraKerningFactor (0.03f);
}

/** Cinzel Decorative : le nom du plugin et les grands titres. */
inline juce::Font titre (float size)
{
    return juce::Font (juce::FontOptions (titreTypeface()).withHeight (size)).withExtraKerningFactor (0.06f);
}

/** Majuscules, accents compris. */
inline juce::String upper (const juce::String& text)
{
    juce::String out;
    for (auto c : text)
    {
        if ((c >= 0xE0 && c <= 0xFE && c != 0xF7) || (c >= 'a' && c <= 'z'))
            c -= 32;
        out += c;
    }
    return out;
}

inline float scaleFor (juce::Rectangle<int> bounds, int baseWidth, int baseHeight)
{
    return juce::jmin ((float) bounds.getWidth() / (float) baseWidth, (float) bounds.getHeight() / (float) baseHeight);
}

/** Spirale d'Hypnoland : anneaux elliptiques concentriques qui s'enroulent (vue en perspective).
    tours : nombre de tours ; phase : rotation (animation) ; epaisseur en pixels. */
inline juce::Path spirale (juce::Point<float> centre, float rx, float ry, float tours, float phase = 0.0f)
{
    juce::Path p;
    const int pas = juce::jmax (32, (int) (tours * 96.0f));
    for (int i = 0; i <= pas; ++i)
    {
        const float t = (float) i / (float) pas;
        const float r = 0.08f + 0.92f * t;
        const float a = phase + t * tours * juce::MathConstants<float>::twoPi;
        const juce::Point<float> q (centre.x + rx * r * std::cos (a), centre.y + ry * r * std::sin (a));
        if (i == 0)
            p.startNewSubPath (q);
        else
            p.lineTo (q);
    }
    return p;
}

/** Trait lumineux : halo large et transparent, puis trait net. */
inline void traitLumineux (juce::Graphics& g, const juce::Path& p, juce::Colour c, float epaisseur)
{
    const auto style = [] (float e) { return juce::PathStrokeType (e, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
    g.setColour (c.withMultipliedAlpha (0.10f));
    g.strokePath (p, style (epaisseur * 5.0f));
    g.setColour (c.withMultipliedAlpha (0.22f));
    g.strokePath (p, style (epaisseur * 2.4f));
    g.setColour (c);
    g.strokePath (p, style (epaisseur));
}

/** Fond complet : degrade bleu nuit, poussiere d'etoiles (graine fixe : meme ciel a chaque ouverture),
    grande spirale cyan en bas a droite, tres discrete. A dessiner une fois dans une image (cout). */
inline void drawFond (juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto r = area.toFloat();
    g.setGradientFill (juce::ColourGradient (colours::background, r.getX(), r.getY(), colours::fondBas, r.getX(), r.getBottom(), false));
    g.fillRect (r);
    juce::Random alea (1789);
    const int nb = (int) (r.getWidth() * r.getHeight() / 900.0f);
    for (int i = 0; i < nb; ++i)
    {
        const float x = r.getX() + alea.nextFloat() * r.getWidth();
        const float y = r.getY() + alea.nextFloat() * r.getHeight();
        const float e = alea.nextFloat();
        // Etoiles bien visibles (retours de yoy, vague 4) : plus grosses, plus claires, les plus grandes avec un halo.
        const float taille = e > 0.985f ? 2.8f : (e > 0.9f ? 1.8f : 1.2f);
        const auto couleur = (alea.nextFloat() > 0.8f ? colours::accent : juce::Colour (0xffdfe6ff))
                                 .withAlpha (0.3f + 0.65f * alea.nextFloat());
        if (taille > 1.5f)
        {
            g.setColour (couleur.withMultipliedAlpha (0.18f));
            g.fillEllipse (x - taille * 1.5f, y - taille * 1.5f, taille * 3.0f, taille * 3.0f);
        }
        g.setColour (couleur);
        g.fillEllipse (x - taille * 0.5f, y - taille * 0.5f, taille, taille);
    }
    const auto c = juce::Point<float> (r.getRight() - r.getWidth() * 0.12f, r.getBottom() - r.getHeight() * 0.07f);
    traitLumineux (g, spirale (c, r.getWidth() * 0.22f, r.getHeight() * 0.06f, 4.5f), colours::jeu.withAlpha (0.16f), 2.0f);
}

/** En-tete : spirale et "Droz Lab" a gauche, nom du plugin en or au centre (lettres soulignees d'un double
    filet, comme sur Patafora), version a droite. Renvoie la zone restante. */
inline juce::Rectangle<int> drawHeader (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& pluginName,
                                        const juce::String& version = {}, float pulsation = 0.0f)
{
    auto header = area.removeFromTop (metrics::header);
    const auto filet = header.removeFromBottom (1);
    auto inner = header.reduced (metrics::margin, 0);

    auto gauche = inner.removeFromLeft (180);
    const auto zs = gauche.removeFromLeft (34).toFloat();
    // La spirale pulse avec le titre : elle grandit un peu et s'illumine a chaque coup.
    const float ps = juce::jlimit (0.0f, 1.0f, pulsation);
    traitLumineux (g, spirale (zs.getCentre(), 15.0f * (1.0f + 0.22f * ps), 7.0f * (1.0f + 0.22f * ps), 3.0f),
                   colours::jeu.interpolatedWith (colours::text, 0.35f * ps), 1.2f + 0.9f * ps);
    // Logo Droz de la charte, teinte ivoire (jamais d'orange ici).
    const auto image = droz::ui::logo();
    if (image.isValid())
    {
        const float h = 13.0f, w = h * (float) image.getWidth() / (float) image.getHeight();
        g.setColour (colours::text.withAlpha (0.85f));
        g.drawImage (image, gauche.withTrimmedLeft (10).toFloat().withWidth (w).withSizeKeepingCentre (w, h), juce::RectanglePlacement::centred, true);
    }

    // Titre : contour or (lettres creuses, comme le titre Patafora), un leger halo.
    const auto nom = upper (pluginName);
    juce::GlyphArrangement ga;
    ga.addLineOfText (titre (30.0f), nom, 0.0f, 0.0f);
    juce::Path lettres;
    ga.createPath (lettres);
    const auto b = lettres.getBounds();
    // Pulsation (0..1, a chaque coup joue, selon sa velocite) : le titre grossit un peu et s'illumine.
    const float p = juce::jlimit (0.0f, 1.0f, pulsation);
    lettres.applyTransform (juce::AffineTransform::translation (-b.getCentreX(), -b.getCentreY())
                                .scaled (1.0f + 0.09f * p)
                                .translated ((float) header.getCentreX(), (float) header.getCentreY() + 1.0f));
    g.setColour (colours::accent.withAlpha (0.12f + 0.25f * p));
    g.strokePath (lettres, juce::PathStrokeType (4.0f + 5.0f * p));
    g.setColour (colours::accent.withAlpha (0.18f + 0.3f * p));
    g.fillPath (lettres);
    g.setColour (colours::accent);
    g.strokePath (lettres, juce::PathStrokeType (1.1f));

    if (version.isNotEmpty())
    {
        g.setColour (colours::dim);
        g.setFont (body (11.0f));
        g.drawText ("v" + version, inner, juce::Justification::centredRight);
    }
    g.setColour (colours::line);
    g.fillRect (filet);
    g.setColour (colours::accent.withAlpha (0.7f));
    const int l = 220;
    g.fillRect (filet.withX (filet.getCentreX() - l / 2).withWidth (l));
    return area;
}

inline juce::Rectangle<int> drawFooter (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& text)
{
    auto footer = area.removeFromBottom (metrics::footer);
    g.setColour (colours::line);
    g.fillRect (footer.removeFromTop (1));
    g.setColour (colours::dim);
    g.setFont (body (11.0f));
    g.drawText (text, footer.reduced (metrics::margin, 0), juce::Justification::centredLeft, true);
    return area;
}

/** Cadre de section : fond bleu translucide, fin liseré, titre en capitales or pale. Renvoie l'interieur. */
inline juce::Rectangle<int> drawPanel (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title = {})
{
    const auto r = area.toFloat();
    g.setColour (colours::panel);
    g.fillRoundedRectangle (r, metrics::corner);
    g.setColour (colours::line.withAlpha (0.8f));
    g.drawRoundedRectangle (r.reduced (0.5f), metrics::corner, 1.0f);
    auto inner = area.reduced (metrics::gap);
    if (title.isNotEmpty())
    {
        g.setColour (colours::accent.withAlpha (0.85f));
        g.setFont (grand (10.0f));
        g.drawText (upper (title), inner.removeFromTop (14), juce::Justification::centredLeft);
        inner.removeFromTop (4);
    }
    return inner;
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel()
    {
        using namespace juce;
        setColour (ResizableWindow::backgroundColourId, colours::background);
        setColour (Label::textColourId, colours::text);
        setColour (Slider::textBoxTextColourId, colours::text);
        setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
        setColour (Slider::textBoxHighlightColourId, colours::line);
        setColour (TextEditor::backgroundColourId, colours::panel);
        setColour (TextEditor::textColourId, colours::text);
        setColour (TextEditor::highlightColourId, colours::line);
        setColour (TextEditor::highlightedTextColourId, colours::text);
        setColour (TextEditor::outlineColourId, colours::line);
        setColour (TextEditor::focusedOutlineColourId, colours::accent);
        setColour (CaretComponent::caretColourId, colours::accent);
        setColour (TextButton::textColourOffId, colours::text);
        setColour (TextButton::textColourOnId, colours::background);
        setColour (ToggleButton::textColourId, colours::text);
        setColour (ComboBox::textColourId, colours::text);
        setColour (ComboBox::backgroundColourId, colours::panel);
        setColour (ComboBox::outlineColourId, colours::line);
        setColour (ComboBox::arrowColourId, colours::dim);
        setColour (PopupMenu::backgroundColourId, juce::Colour (0xff0c1431));
        setColour (PopupMenu::textColourId, colours::text);
        setColour (PopupMenu::highlightedBackgroundColourId, colours::line);
        setColour (PopupMenu::highlightedTextColourId, colours::accent);
        setColour (TooltipWindow::backgroundColourId, juce::Colour (0xff0c1431));
        setColour (TooltipWindow::textColourId, colours::text);
        setColour (TooltipWindow::outlineColourId, colours::accent.withAlpha (0.5f));
        setColour (ScrollBar::thumbColourId, colours::line);
    }

    /** Potard : piste fine, arc or avec halo, pointeur ivoire termine par une perle. */
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float position, float startAngle, float endAngle, juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (8.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = startAngle + position * (endAngle - startAngle);
        const float alpha = slider.isEnabled() ? 1.0f : 0.35f;
        const juce::PathStrokeType stroke (metrics::stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour (colours::line);
        g.strokePath (track, stroke);
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour (colours::accent.withMultipliedAlpha (0.18f * alpha));
        g.strokePath (value, juce::PathStrokeType (metrics::stroke * 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (colours::accent.withMultipliedAlpha (alpha));
        g.strokePath (value, stroke);
        const juce::Point<float> tip (centre.x + (radius - 6.0f) * std::sin (angle), centre.y - (radius - 6.0f) * std::cos (angle));
        const juce::Point<float> base (centre.x + radius * 0.35f * std::sin (angle), centre.y - radius * 0.35f * std::cos (angle));
        g.setColour (colours::text.withMultipliedAlpha (alpha));
        g.drawLine ({ base, tip }, 1.5f);
        g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (tip));
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float minSliderPos,
                           float maxSliderPos, juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        const bool horizontal = style == juce::Slider::LinearHorizontal;
        if (! horizontal && style != juce::Slider::LinearVertical)
        {
            juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
            return;
        }
        const float alpha = slider.isEnabled() ? 1.0f : 0.35f;
        const auto area = juce::Rectangle<int> (x, y, width, height).toFloat();
        const float half = metrics::stroke * 0.5f;
        g.setColour (colours::line);
        if (horizontal)
        {
            const float cy = area.getCentreY();
            g.fillRoundedRectangle (juce::Rectangle<float> (area.getX(), cy - half, area.getWidth(), metrics::stroke), half);
            g.setColour (colours::accent.withMultipliedAlpha (alpha));
            g.fillRoundedRectangle (juce::Rectangle<float> (area.getX(), cy - half, sliderPos - area.getX(), metrics::stroke), half);
            g.setColour (colours::text.withMultipliedAlpha (alpha));
            g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ sliderPos, cy }));
        }
        else
        {
            const float cx = area.getCentreX();
            g.fillRoundedRectangle (juce::Rectangle<float> (cx - half, area.getY(), metrics::stroke, area.getHeight()), half);
            g.setColour (colours::accent.withMultipliedAlpha (alpha));
            g.fillRoundedRectangle (juce::Rectangle<float> (cx - half, sliderPos, metrics::stroke, area.getBottom() - sliderPos), half);
            g.setColour (colours::text.withMultipliedAlpha (alpha));
            g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ cx, sliderPos }));
        }
    }

    juce::Label* createSliderTextBox (juce::Slider& slider) override
    {
        auto* box = juce::LookAndFeel_V4::createSliderTextBox (slider);
        box->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        box->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        return box;
    }

    /** Boutons : cadre or pale, rempli d'or quand allume. */
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&, bool highlighted, bool down) override
    {
        const auto area = button.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = button.getToggleState() || down;
        const float alpha = button.isEnabled() ? 1.0f : 0.35f;
        const float r = juce::jmin (metrics::corner, area.getHeight() * 0.5f);
        // Propriete "bleu" (0..1) : bouton qui ne travaille que sur la selection du break, en bleu clair qui scintille.
        const float bleu = static_cast<float> (button.getProperties().getWithDefault ("bleu", 0.0));
        if (bleu > 0.0f)
        {
            g.setColour (colours::selection.withMultipliedAlpha (alpha * (0.55f + 0.45f * bleu)));
            g.fillRoundedRectangle (area, r);
            return;
        }
        if (on)
        {
            g.setColour (colours::accent.withMultipliedAlpha (alpha));
            g.fillRoundedRectangle (area, r);
            return;
        }
        g.setColour (highlighted ? colours::line : colours::panel);
        g.fillRoundedRectangle (area, r);
        g.setColour ((highlighted ? colours::accent : colours::accent.withAlpha (0.45f)).withMultipliedAlpha (alpha));
        g.drawRoundedRectangle (area, r, 1.0f);
    }

    /** Grands boutons (24 px et plus a la taille de base) : Federo ; petits : la police de la charte. */
    static juce::Font policeBouton (const juce::Component& b)
    {
        if (b.getProperties()["cinzel"])
            return titre (15.0f); // l'onglet Fill, dans la police du titre
        return b.getHeight() >= 24 ? grand (11.0f) : caps (9.5f);
    }
    juce::Font getTextButtonFont (juce::TextButton& b, int) override { return policeBouton (b); }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool down) override
    {
        const bool on = button.getToggleState() || down || static_cast<float> (button.getProperties().getWithDefault ("bleu", 0.0)) > 0.0f;
        g.setFont (policeBouton (button));
        g.setColour ((on ? colours::background : colours::accent).withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.35f));
        if (button.getProperties()["cinzel"])
        {
            // Onglet Fill : Cinzel en gras (lettres remplies et cernees, la police n'a pas de graisse grasse).
            juce::GlyphArrangement ga;
            ga.addFittedText (policeBouton (button), upper (button.getButtonText()), 0.0f, 0.0f, (float) button.getWidth(),
                              (float) button.getHeight(), juce::Justification::centred, 1);
            juce::Path p;
            ga.createPath (p);
            g.fillPath (p);
            g.strokePath (p, juce::PathStrokeType (0.9f));
            return;
        }
        g.drawText (upper (button.getButtonText()), button.getLocalBounds().reduced (6, 0), juce::Justification::centred, true);
    }

    /** Interrupteurs : petit losange, plein d'or quand allume. */
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool) override
    {
        const float alpha = button.isEnabled() ? 1.0f : 0.35f;
        auto area = button.getLocalBounds();
        const auto box = area.removeFromLeft (14).withSizeKeepingCentre (14, 14).toFloat().reduced (1.5f);
        juce::Path losange;
        losange.startNewSubPath (box.getCentreX(), box.getY());
        losange.lineTo (box.getRight(), box.getCentreY());
        losange.lineTo (box.getCentreX(), box.getBottom());
        losange.lineTo (box.getX(), box.getCentreY());
        losange.closeSubPath();
        if (button.getToggleState())
        {
            g.setColour (colours::accent.withMultipliedAlpha (0.25f * alpha));
            g.strokePath (losange, juce::PathStrokeType (4.0f));
            g.setColour (colours::accent.withMultipliedAlpha (alpha));
            g.fillPath (losange);
        }
        else
        {
            g.setColour ((highlighted ? colours::accent : colours::dim).withMultipliedAlpha (alpha));
            g.strokePath (losange, juce::PathStrokeType (1.3f));
        }
        g.setColour (colours::text.withMultipliedAlpha (alpha));
        // Titre d'un module (propriete "titre") : Federo ; sinon la police de texte.
        g.setFont (button.getProperties()["titre"] ? grand (13.0f) : body (13.0f));
        g.drawText (button.getButtonText(), area.withTrimmedLeft (8), juce::Justification::centredLeft, true);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const auto area = juce::Rectangle<int> (width, height).toFloat().reduced (0.5f);
        g.setColour (colours::panel);
        g.fillRoundedRectangle (area, metrics::corner);
        g.setColour (box.hasKeyboardFocus (true) || box.isPopupActive() ? colours::accent : colours::line);
        g.drawRoundedRectangle (area, metrics::corner, 1.0f);
        const float cx = (float) width - 14.0f, cy = (float) height * 0.5f;
        juce::Path chevron;
        chevron.startNewSubPath (cx - 4.0f, cy - 2.0f);
        chevron.lineTo (cx, cy + 2.0f);
        chevron.lineTo (cx + 4.0f, cy - 2.0f);
        g.setColour (colours::accent.withMultipliedAlpha (box.isEnabled() ? 0.8f : 0.3f));
        g.strokePath (chevron, juce::PathStrokeType (1.5f));
    }

    void drawCornerResizer (juce::Graphics& g, int w, int h, bool over, bool dragging) override
    {
        g.setColour (over || dragging ? colours::accent : colours::line);
        for (int i = 1; i <= 3; ++i)
        {
            const float d = (float) i * 4.0f;
            g.drawLine ((float) w - d, (float) h - 1.0f, (float) w - 1.0f, (float) h - d, 1.0f);
        }
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return body (13.0f); }
    juce::Font getPopupMenuFont() override { return body (13.0f); }
    juce::Font getLabelFont (juce::Label&) override { return body (13.0f); }
};

/** Potard complet : libelle en capitales au-dessus, valeur dessous, info-bulle. */
class Knob : public juce::Component
{
public:
    Knob (const juce::String& labelText, const juce::String& tooltip, const juce::String& suffix = {})
        : label (upper (labelText))
    {
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, metrics::knobWidth, 18);
        slider.setTextValueSuffix (suffix);
        slider.setTooltip (tooltip);
        addAndMakeVisible (slider);
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (colours::dim);
        g.setFont (caps (9.0f));
        g.drawText (label, getLocalBounds().removeFromTop (14), juce::Justification::centred, true);
    }

    void resized() override { slider.setBounds (getLocalBounds().withTrimmedTop (14)); }

    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };

private:
    juce::String label;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Knob)
};

/** Base d'un visuel anime : cadre, 30 images par seconde, a l'arret quand il est cache. */
class Visual : public juce::Component, private juce::Timer
{
public:
    Visual() { setOpaque (false); }
    virtual void draw (juce::Graphics& g, juce::Rectangle<float> area, double seconds) = 0;

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (colours::panel);
        g.fillRoundedRectangle (r, metrics::corner);
        g.setColour (colours::line.withAlpha (0.8f));
        g.drawRoundedRectangle (r.reduced (0.5f), metrics::corner, 1.0f);
        juce::Graphics::ScopedSaveState state (g);
        const auto inner = getLocalBounds().reduced (1);
        g.reduceClipRegion (inner);
        draw (g, inner.toFloat(), seconds);
    }

    void visibilityChanged() override { updateTimer(); }
    void parentHierarchyChanged() override { updateTimer(); }

private:
    void updateTimer()
    {
        if (isShowing())
            startTimerHz (30);
        else
            stopTimer();
    }
    void timerCallback() override
    {
        seconds += 1.0 / 30.0;
        repaint();
    }
    double seconds = 0.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Visual)
};
} // namespace pf::look
