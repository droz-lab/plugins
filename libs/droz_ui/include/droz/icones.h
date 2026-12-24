// Icones communes des plugins Droz (21/12, demande de Zomban : un meme repere visuel partout).
//  - de : tout bouton qui tire au hasard (un pattern, une partie, un reglage) porte ce de, dans tous les plugins.
//  - flocon : Freeze (geler ce qui joue).
//  - engrenage : reglages du plugin (taille de la fenetre, preferences).
//  - bibliotheque : tout bouton qui ouvre un choix parmi des apercus (patterns, phrases, grilles, presets).
//    24/12 (Zomban) : de, bibliotheque et flocon sont les trois reperes de tous les plugins Droz (Cosmogony, Orbiter,
//    Drum Sequencer, Biocycles et les suivants) : « Random », « Generer », « Choisir », « Geler »… portent ces dessins.
// Dessins seuls (dessinerDe, dessinerFlocon, dessinerEngrenage) et un bouton qui les porte (BoutonIcone), avec ou
// sans texte. Couleurs de droz::ui::colours seulement ; le fond du bouton vient du LookAndFeel Droz.
#pragma once

#include <droz/ui.h>

#include <cmath>

namespace droz::ui
{
/** Le de : un carre arrondi avec cinq points. r : la place (carree de preference). */
inline void dessinerDe (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    const float t = juce::jmin (r.getWidth(), r.getHeight());
    const auto d = r.withSizeKeepingCentre (t, t).reduced (0.75f);
    g.setColour (c);
    g.drawRoundedRectangle (d, t * 0.18f, juce::jmax (1.0f, t * 0.09f));
    const float k = d.getWidth() / 4.0f, p = juce::jmax (2.0f, t * 0.17f);
    for (const auto pt : { juce::Point<float> (1, 1), juce::Point<float> (3, 1), juce::Point<float> (2, 2), juce::Point<float> (1, 3), juce::Point<float> (3, 3) })
        g.fillEllipse (d.getX() + pt.x * k - p * 0.5f, d.getY() + pt.y * k - p * 0.5f, p, p);
}

/** Le flocon : six branches, chacune avec deux petites pointes. */
inline void dessinerFlocon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    const float R = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
    const auto c0 = r.getCentre();
    juce::Path f;
    for (int k = 0; k < 6; ++k)
    {
        const float a = juce::MathConstants<float>::pi * (0.5f + (float) k / 3.0f);
        const juce::Point<float> u (std::cos (a), -std::sin (a)), n (-u.y, u.x);
        const auto bout = c0 + u * R, m = c0 + u * (R * 0.55f);
        f.startNewSubPath (c0);
        f.lineTo (bout);
        f.startNewSubPath (m + u * (R * 0.25f) + n * (R * 0.28f));
        f.lineTo (m);
        f.lineTo (m + u * (R * 0.25f) - n * (R * 0.28f));
    }
    g.setColour (c);
    g.strokePath (f, juce::PathStrokeType (juce::jmax (1.2f, R * 0.17f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

/** La bibliotheque : quatre petites cartes (choisir parmi des apercus). */
inline void dessinerBibliotheque (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    const float t = juce::jmin (r.getWidth(), r.getHeight());
    const auto d = r.withSizeKeepingCentre (t, t).reduced (0.5f);
    const float e = juce::jmax (1.5f, t * 0.14f), w = (d.getWidth() - e) * 0.5f;
    g.setColour (c);
    for (int k = 0; k < 4; ++k)
        g.drawRoundedRectangle (d.getX() + (float) (k % 2) * (w + e), d.getY() + (float) (k / 2) * (w + e), w, w, t * 0.08f, juce::jmax (1.0f, t * 0.08f));
}

/** L'engrenage : huit dents, un trou au centre (de la couleur du fond, trou). */
inline void dessinerEngrenage (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, juce::Colour trou)
{
    const float s = juce::jmin (r.getWidth(), r.getHeight()) / 14.0f; // dessin prevu pour 14 px
    const auto ctr = r.getCentre();
    juce::Path p;
    for (int i = 0; i < 8; ++i) // une dent, puis tout tourne d'un huitieme
    {
        p.addRectangle (-1.6f, -7.0f, 3.2f, 3.5f);
        p.applyTransform (juce::AffineTransform::rotation (juce::MathConstants<float>::twoPi / 8.0f));
    }
    p.addEllipse (-4.8f, -4.8f, 9.6f, 9.6f);
    g.setColour (c);
    g.fillPath (p, juce::AffineTransform::scale (s).translated (ctr));
    g.setColour (trou);
    g.fillEllipse (ctr.x - 2.0f * s, ctr.y - 2.0f * s, 4.0f * s, 4.0f * s);
}

/** Un bouton du LookAndFeel Droz qui porte une icone : seule (bouton carre) ou devant son texte. Le de se dessine
    dans la couleur du texte, et en orange au survol : on reconnait d'un coup d'oeil ce qui tire au hasard. */
class BoutonIcone : public juce::TextButton
{
public:
    enum class Icone { de, flocon, engrenage, bibliotheque };

    explicit BoutonIcone (Icone i = Icone::de, const juce::String& texte = {}) : juce::TextButton (texte), icone (i) {}

    Icone icone;

    void paintButton (juce::Graphics& g, bool survol, bool appui) override
    {
        auto& lf = getLookAndFeel();
        const auto fond = findColour (getToggleState() ? buttonOnColourId : buttonColourId);
        lf.drawButtonBackground (g, *this, fond, survol, appui);
        const bool actif = isEnabled();
        const auto couleurTexte = findColour (getToggleState() ? textColourOnId : textColourOffId).withMultipliedAlpha (actif ? 1.0f : 0.5f);
        auto zone = getLocalBounds().toFloat().reduced (4.0f, 3.0f);
        const float t = juce::jmin (zone.getHeight(), 16.0f);
        const auto texte = upper (getButtonText()); // comme les autres boutons Droz
        juce::Rectangle<float> place;
        if (texte.isEmpty())
            place = zone.withSizeKeepingCentre (t, t);
        else
        {
            const auto police = lf.getTextButtonFont (*this, getHeight());
            const float lt = (float) juce::GlyphArrangement::getStringWidthInt (police, texte);
            const float x0 = juce::jmax (zone.getX(), zone.getCentreX() - (t + 5.0f + lt) * 0.5f);
            place = { x0, zone.getCentreY() - t * 0.5f, t, t };
            g.setFont (police);
            g.setColour (couleurTexte);
            g.drawFittedText (texte, juce::Rectangle<float> (place.getRight() + 5.0f, zone.getY(), zone.getRight() - place.getRight() - 5.0f, zone.getHeight()).toNearestInt(),
                              juce::Justification::centredLeft, 1);
        }
        const auto couleurIcone = (survol && actif && (icone == Icone::de || icone == Icone::bibliotheque)) ? colours::accent : couleurTexte;
        switch (icone)
        {
            case Icone::de: dessinerDe (g, place, couleurIcone); break;
            case Icone::flocon: dessinerFlocon (g, place, getToggleState() ? colours::accent : couleurIcone); break;
            case Icone::engrenage: dessinerEngrenage (g, place, couleurIcone, fond); break;
            case Icone::bibliotheque: dessinerBibliotheque (g, place, couleurIcone); break;
        }
    }
};
} // namespace droz::ui
