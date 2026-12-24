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

// ---------------------------------------------------------------------------------------------------------------------
// 24/12 (Zomban : « les petites icones d'edition comme dans Biocycles ») : outils d'edition, dessines dans r (carre)
namespace detail
{
/** Un point de r en coordonnees 0..1. */
inline juce::Point<float> en (juce::Rectangle<float> r, float x, float y) { return { r.getX() + x * r.getWidth(), r.getY() + y * r.getHeight() }; }
inline juce::PathStrokeType trait (juce::Rectangle<float> r) { return { juce::jmax (1.1f, r.getWidth() * 0.09f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded }; }
/** Un chemin SVG ecrit dans une boite de 24 x 24, pose au centre de r. */
inline juce::AffineTransform boite24 (juce::Rectangle<float> r)
{
    const float s = juce::jmin (r.getWidth(), r.getHeight()) / 24.0f;
    return juce::AffineTransform::translation (-12.0f, -12.0f).scaled (s).translated (r.getCentreX(), r.getCentreY());
}
inline void fleche (juce::Path& p, juce::Point<float> a, juce::Point<float> b, float pointe)
{
    p.startNewSubPath (a);
    p.lineTo (b);
    const auto d = (b - a) / juce::jmax (0.001f, a.getDistanceFrom (b));
    const juce::Point<float> n (-d.y, d.x);
    p.startNewSubPath (b - d * pointe + n * pointe * 0.7f);
    p.lineTo (b);
    p.lineTo (b - d * pointe - n * pointe * 0.7f);
}
} // namespace detail

/** Selection : la fleche de Biocycles. */
inline void dessinerSelection (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c);
    g.fillPath (juce::Drawable::parseSVGPath ("M5 3l13 8-6 1.5L9 19z"), detail::boite24 (r).translated (r.getWidth() * 0.02f, 0.0f));
}

/** Crayon : celui de Biocycles. */
inline void dessinerCrayon (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c);
    g.strokePath (juce::Drawable::parseSVGPath ("M4 20l1.2-4.8L15.8 4.6a2 2 0 0 1 2.8 0l.8.8a2 2 0 0 1 0 2.8L8.8 18.8zM14 6.4l3.6 3.6"),
                  juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), detail::boite24 (r));
}

/** Gomme : un bloc penche, la moitie du bout pleine. */
inline void dessinerGomme (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    using detail::en;
    juce::Path bloc, bout;
    bloc.addQuadrilateral (en (r, 0.08f, 0.62f).x, en (r, 0.08f, 0.62f).y, en (r, 0.52f, 0.18f).x, en (r, 0.52f, 0.18f).y,
                           en (r, 0.88f, 0.54f).x, en (r, 0.88f, 0.54f).y, en (r, 0.44f, 0.98f).x, en (r, 0.44f, 0.98f).y);
    bout.addQuadrilateral (en (r, 0.08f, 0.62f).x, en (r, 0.08f, 0.62f).y, en (r, 0.30f, 0.40f).x, en (r, 0.30f, 0.40f).y,
                           en (r, 0.66f, 0.76f).x, en (r, 0.66f, 0.76f).y, en (r, 0.44f, 0.98f).x, en (r, 0.44f, 0.98f).y);
    g.setColour (c);
    g.fillPath (bout);
    g.strokePath (bloc, detail::trait (r));
}

/** Velocite : trois barres de hauteurs differentes. */
inline void dessinerVelocite (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    const float h[3] = { 0.42f, 0.95f, 0.66f };
    g.setColour (c);
    for (int k = 0; k < 3; ++k)
    {
        const float x = 0.1f + k * 0.3f;
        g.fillRoundedRectangle (r.getX() + x * r.getWidth(), r.getY() + (1.0f - h[k]) * r.getHeight(), r.getWidth() * 0.2f, h[k] * r.getHeight(), 1.0f);
    }
}

/** Probabilite : un rond a moitie plein. */
inline void dessinerProbabilite (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    const auto q = r.reduced (r.getWidth() * 0.08f);
    juce::Path moitie;
    moitie.addPieSegment (q, 0.0f, juce::MathConstants<float>::pi, 0.0f);
    g.setColour (c);
    g.fillPath (moitie);
    g.drawEllipse (q, detail::trait (r).getStrokeThickness());
}

/** Ecart : un repere, et la fleche qui decale le coup. */
inline void dessinerEcart (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    using detail::en;
    juce::Path p;
    p.startNewSubPath (en (r, 0.18f, 0.12f));
    p.lineTo (en (r, 0.18f, 0.88f));
    detail::fleche (p, en (r, 0.32f, 0.5f), en (r, 0.92f, 0.5f), r.getWidth() * 0.22f);
    g.setColour (c);
    g.strokePath (p, detail::trait (r));
}

/** Roll : un coup, puis ses repetitions serrees, de meme hauteur. */
inline void dessinerRoll (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c);
    g.fillRoundedRectangle (r.getX() + 0.04f * r.getWidth(), r.getY() + 0.1f * r.getHeight(), r.getWidth() * 0.2f, 0.9f * r.getHeight(), 1.0f);
    for (int k = 0; k < 4; ++k)
        g.fillRect (r.getX() + (0.38f + k * 0.16f) * r.getWidth(), r.getY() + 0.45f * r.getHeight(), r.getWidth() * 0.08f, 0.55f * r.getHeight());
}

/** Condition : un losange (un choix), avec son point. */
inline void dessinerCondition (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    using detail::en;
    juce::Path p;
    p.startNewSubPath (en (r, 0.5f, 0.06f));
    p.lineTo (en (r, 0.94f, 0.5f));
    p.lineTo (en (r, 0.5f, 0.94f));
    p.lineTo (en (r, 0.06f, 0.5f));
    p.closeSubPath();
    g.setColour (c);
    g.strokePath (p, detail::trait (r));
    g.fillEllipse (juce::Rectangle<float> (r.getWidth() * 0.2f, r.getWidth() * 0.2f).withCentre (r.getCentre()));
}

/** Pitch : une fleche qui monte, une qui descend. */
inline void dessinerPitch (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    using detail::en;
    juce::Path p;
    detail::fleche (p, en (r, 0.3f, 0.92f), en (r, 0.3f, 0.08f), r.getWidth() * 0.22f);
    detail::fleche (p, en (r, 0.72f, 0.08f), en (r, 0.72f, 0.92f), r.getWidth() * 0.22f);
    g.setColour (c);
    g.strokePath (p, detail::trait (r));
}

/** Copier : deux feuilles l'une sur l'autre. */
inline void dessinerCopier (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    const float e = detail::trait (r).getStrokeThickness(), w = r.getWidth() * 0.62f, h = r.getHeight() * 0.7f;
    g.setColour (c);
    g.drawRoundedRectangle (r.getX() + r.getWidth() * 0.32f, r.getY() + r.getHeight() * 0.04f, w, h, 1.5f, e);
    g.fillRoundedRectangle (r.getX() + r.getWidth() * 0.06f, r.getY() + r.getHeight() * 0.26f, w, h, 1.5f);
}

/** Coller : une planchette et sa feuille. */
inline void dessinerColler (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    const float e = detail::trait (r).getStrokeThickness();
    g.setColour (c);
    g.drawRoundedRectangle (r.getX() + r.getWidth() * 0.12f, r.getY() + r.getHeight() * 0.12f, r.getWidth() * 0.76f, r.getHeight() * 0.84f, 2.0f, e);
    g.fillRoundedRectangle (r.getX() + r.getWidth() * 0.34f, r.getY() + r.getHeight() * 0.02f, r.getWidth() * 0.32f, r.getHeight() * 0.18f, 1.0f);
    g.fillRoundedRectangle (r.getX() + r.getWidth() * 0.3f, r.getY() + r.getHeight() * 0.42f, r.getWidth() * 0.5f, r.getHeight() * 0.42f, 1.0f);
}

/** Effacer : une corbeille. */
inline void dessinerEffacer (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    using detail::en;
    juce::Path p;
    p.startNewSubPath (en (r, 0.08f, 0.22f));
    p.lineTo (en (r, 0.92f, 0.22f));
    p.startNewSubPath (en (r, 0.38f, 0.22f));
    p.lineTo (en (r, 0.42f, 0.06f));
    p.lineTo (en (r, 0.58f, 0.06f));
    p.lineTo (en (r, 0.62f, 0.22f));
    p.startNewSubPath (en (r, 0.2f, 0.22f));
    p.lineTo (en (r, 0.28f, 0.95f));
    p.lineTo (en (r, 0.72f, 0.95f));
    p.lineTo (en (r, 0.8f, 0.22f));
    p.startNewSubPath (en (r, 0.42f, 0.4f));
    p.lineTo (en (r, 0.44f, 0.8f));
    p.startNewSubPath (en (r, 0.58f, 0.4f));
    p.lineTo (en (r, 0.56f, 0.8f));
    g.setColour (c);
    g.strokePath (p, detail::trait (r));
}

/** Annuler : une fleche courbe vers la gauche ; Retablir : la meme, retournee. */
inline void dessinerAnnuler (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool retablir = false)
{
    juce::Path p;
    p.startNewSubPath (6.0f, 9.0f);
    p.lineTo (16.0f, 9.0f);
    p.cubicTo (19.5f, 9.0f, 21.0f, 11.5f, 21.0f, 14.0f);
    p.cubicTo (21.0f, 16.5f, 19.5f, 19.0f, 16.0f, 19.0f);
    p.lineTo (11.0f, 19.0f);
    p.startNewSubPath (9.5f, 5.0f);
    p.lineTo (5.5f, 9.0f);
    p.lineTo (9.5f, 13.0f);
    auto tr = detail::boite24 (r);
    if (retablir)
        tr = juce::AffineTransform::scale (-1.0f, 1.0f, 12.0f, 12.0f).followedBy (tr);
    g.setColour (c);
    g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), tr);
}
inline void dessinerRetablir (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) { dessinerAnnuler (g, r, c, true); }

// ---------------------------------------------------------------------------------------------------------------------
// 24/12 (Zomban : « des icones des menus comme dans Biocycles ») : les boutons de la ligne du haut.
/** Aide : un « ? » dans un rond (le bouton ? de Biocycles). */
inline void dessinerAide (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c);
    const auto q = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight()), juce::jmin (r.getWidth(), r.getHeight())).reduced (0.7f);
    g.drawEllipse (q, detail::trait (r).getStrokeThickness() * 0.85f);
    g.setFont (caps (q.getHeight() * 0.72f));
    g.drawText ("?", q, juce::Justification::centred, false);
}
/** Journal : une page et ses lignes. */
inline void dessinerJournal (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c);
    g.strokePath (juce::Drawable::parseSVGPath ("M6 3h9l4 4v14H6zM15 3v4h4M9 11h7M9 14.5h7M9 18h4"),
                  juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), detail::boite24 (r));
}
/** Live : un dossier (le dossier de live, ses Galaxies). */
inline void dessinerLive (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c);
    g.strokePath (juce::Drawable::parseSVGPath ("M3 7a1.5 1.5 0 0 1 1.5-1.5h4.5l2 2h8.5A1.5 1.5 0 0 1 21 9v9a1.5 1.5 0 0 1-1.5 1.5h-15A1.5 1.5 0 0 1 3 18z"),
                  juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), detail::boite24 (r));
}
/** Pistes : trois lignes de piste avec leur curseur. */
inline void dessinerPistes (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    using detail::en;
    g.setColour (c);
    const float e = detail::trait (r).getStrokeThickness();
    const float xs[3] = { 0.3f, 0.7f, 0.5f };
    for (int k = 0; k < 3; ++k)
    {
        const float y = 0.2f + k * 0.3f;
        g.drawLine ({ en (r, 0.05f, y), en (r, 0.95f, y) }, e * 0.8f);
        g.fillEllipse (juce::Rectangle<float> (r.getHeight() * 0.26f, r.getHeight() * 0.26f).withCentre (en (r, xs[k], y)));
    }
}
/** Sortie MIDI : la prise a cinq broches (la sortie CC de Biocycles). */
inline void dessinerSortieMidi (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour (c);
    const auto q = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight()), juce::jmin (r.getWidth(), r.getHeight())).reduced (0.7f);
    g.drawEllipse (q, detail::trait (r).getStrokeThickness() * 0.85f);
    const auto c0 = q.getCentre();
    const float rr = q.getWidth() * 0.3f, d = juce::jmax (1.6f, q.getWidth() * 0.13f);
    for (int k = 0; k < 5; ++k)
    {
        const float a = juce::MathConstants<float>::pi * (0.75f + 0.25f * static_cast<float> (k)) + juce::MathConstants<float>::halfPi;
        g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (c0 + juce::Point<float> (std::cos (a), std::sin (a)) * rr));
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// 24/12 (Zomban : « des animations des menus comme dans Biocycles ») : un petit dessin par page des fenetres a onglets,
// anime avec t (secondes ; t = 0 : le dessin au repos). Pour droz::ui::EnteteOnglets::dessinerIcone.
enum class Page { jeu, structure, interactions, courbes, memoires, avance,
                  // Cosmogony (24/12) : ajoutees a la fin, les valeurs du dessus ne bougent pas
                  idees, main, preparer, bus, looper };

inline void dessinerPage (juce::Graphics& g, juce::Rectangle<float> r, Page page, juce::Colour c, double temps)
{
    using detail::en;
    const float t = static_cast<float> (std::fmod (temps, 3600.0)); // jamais d'angle immense (piege de Biocycles 0.14.5)
    constexpr float pi = juce::MathConstants<float>::pi;
    const float e = juce::jmax (1.1f, r.getHeight() * 0.1f);
    g.setColour (c);
    switch (page)
    {
        case Page::jeu:
        {
            // un pad XY et son point qui se promene
            g.drawRoundedRectangle (r.reduced (0.5f), 2.0f, e * 0.8f);
            const float x = 0.5f + 0.26f * std::sin (t * 1.3f), y = 0.5f + 0.26f * std::sin (t * 1.9f + 0.6f);
            g.fillEllipse (juce::Rectangle<float> (r.getHeight() * 0.36f, r.getHeight() * 0.36f).withCentre (en (r, x, y)));
            break;
        }
        case Page::structure:
        {
            // l'arc : des barres de mesure qui montent l'une apres l'autre
            for (int k = 0; k < 4; ++k)
            {
                const float h = t > 0.0f ? 0.3f + 0.6f * (0.5f + 0.5f * std::sin (t * 1.6f - k * 0.9f)) : 0.3f + k * 0.2f;
                g.fillRoundedRectangle (r.getX() + k * r.getWidth() * 0.26f, r.getBottom() - h * r.getHeight(), r.getWidth() * 0.18f, h * r.getHeight(), 1.0f);
            }
            break;
        }
        case Page::interactions:
        {
            // deux pistes reliees : quand l'une monte, l'autre lui repond
            const float a = 0.5f + 0.28f * std::sin (t * 2.0f), b = 0.5f - 0.28f * std::sin (t * 2.0f);
            const auto p1 = en (r, 0.18f, a), p2 = en (r, 0.82f, b);
            g.drawLine ({ p1, p2 }, e * 0.8f);
            const float d = r.getHeight() * 0.42f;
            g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (p1));
            g.drawEllipse (juce::Rectangle<float> (d, d).withCentre (p2), e * 0.8f);
            break;
        }
        case Page::courbes:
        {
            // une onde qui passe du sinus au carre (le bouton Forme de Biocycles)
            const float m = 0.5f + 0.5f * std::sin (t * 1.3f);
            juce::Path p;
            for (int k = 0; k <= 24; ++k)
            {
                const float u = static_cast<float> (k) / 24.0f, sn = std::sin (u * 2.0f * pi);
                const auto q = en (r, u, 0.5f - 0.42f * (sn * (1.0f - m) + (sn >= 0.0f ? 1.0f : -1.0f) * m));
                k == 0 ? p.startNewSubPath (q) : p.lineTo (q);
            }
            g.strokePath (p, juce::PathStrokeType (e, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            break;
        }
        case Page::memoires:
        {
            // quatre cases ; la memoire jouee passe de l'une a l'autre
            const int allumee = static_cast<int> (t * 1.5f) % 4;
            const float w = r.getWidth() * 0.44f, h = r.getHeight() * 0.44f;
            for (int k = 0; k < 4; ++k)
            {
                const juce::Rectangle<float> q (r.getX() + (k % 2) * r.getWidth() * 0.56f, r.getY() + (k / 2) * r.getHeight() * 0.56f, w, h);
                if (k == allumee)
                    g.fillRoundedRectangle (q, 1.5f);
                else
                    g.drawRoundedRectangle (q.reduced (0.5f), 1.5f, e * 0.7f);
            }
            break;
        }
        case Page::idees:
        {
            // huit cartes ; l'idee qui joue passe de l'une a l'autre (cartes Idees de Cosmogony)
            const int allumee = static_cast<int> (t * 1.2f) % 8;
            const float w = r.getWidth() * 0.2f, h = r.getHeight() * 0.42f;
            for (int k = 0; k < 8; ++k)
            {
                const juce::Rectangle<float> q (r.getX() + (k % 4) * r.getWidth() * 0.27f, r.getY() + (k / 4) * r.getHeight() * 0.58f, w, h);
                if (k == allumee)
                    g.fillRoundedRectangle (q, 1.0f);
                else
                    g.drawRoundedRectangle (q.reduced (0.4f), 1.0f, e * 0.6f);
            }
            break;
        }
        case Page::main:
        {
            // la main du live : un bouton Drop qui se remplit puis eclate
            const float m = t > 0.0f ? std::fmod (t * 0.6f, 1.0f) : 0.6f;
            const auto q = r.reduced (0.5f);
            g.drawRoundedRectangle (q, 2.0f, e * 0.8f);
            if (m < 0.85f)
                g.fillRoundedRectangle (q.withWidth (q.getWidth() * m / 0.85f).reduced (1.5f), 1.5f);
            else
                for (int k = 0; k < 6; ++k)
                {
                    const float a = k * pi / 3.0f, l = r.getHeight() * (0.2f + (m - 0.85f) * 2.0f);
                    const auto c0 = q.getCentre();
                    g.drawLine ({ c0, c0 + juce::Point<float> (std::cos (a), std::sin (a)) * l }, e * 0.7f);
                }
            break;
        }
        case Page::preparer:
        {
            // trois pastilles qui s'allument tour a tour, puis tombent ensemble
            const float m = t > 0.0f ? std::fmod (t * 0.5f, 1.0f) : 0.5f;
            for (int k = 0; k < 3; ++k)
            {
                const bool on = m > 0.2f + k * 0.22f;
                const float y = m > 0.86f ? 0.72f : 0.32f;
                const juce::Rectangle<float> q (r.getX() + k * r.getWidth() * 0.36f, r.getY() + (y - 0.2f) * r.getHeight(), r.getWidth() * 0.28f, r.getHeight() * 0.4f);
                if (on)
                    g.fillRoundedRectangle (q, q.getHeight() * 0.5f);
                else
                    g.drawRoundedRectangle (q.reduced (0.4f), q.getHeight() * 0.5f, e * 0.6f);
            }
            break;
        }
        case Page::bus:
        {
            // des vu-metres de bus qui bougent
            for (int k = 0; k < 4; ++k)
            {
                const float h = t > 0.0f ? 0.25f + 0.7f * (0.5f + 0.5f * std::sin (t * (2.3f + k * 0.7f) + k)) : 0.35f + 0.15f * (k % 3);
                g.drawRoundedRectangle (r.getX() + k * r.getWidth() * 0.26f, r.getY(), r.getWidth() * 0.18f, r.getHeight(), 1.0f, e * 0.5f);
                g.fillRoundedRectangle (r.getX() + k * r.getWidth() * 0.26f, r.getBottom() - h * r.getHeight(), r.getWidth() * 0.18f, h * r.getHeight(), 1.0f);
            }
            break;
        }
        case Page::looper:
        {
            // une boucle et sa tete de lecture qui tourne
            const auto c0 = r.getCentre();
            const float rr = juce::jmin (r.getWidth(), r.getHeight()) * 0.42f;
            g.drawEllipse (juce::Rectangle<float> (rr * 2.0f, rr * 2.0f).withCentre (c0), e * 0.8f);
            const float a = t * 2.4f - pi * 0.5f;
            const float d = r.getHeight() * 0.34f;
            g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (c0 + juce::Point<float> (std::cos (a), std::sin (a)) * rr));
            break;
        }
        case Page::avance:
        {
            // deux curseurs qui se reglent
            for (int k = 0; k < 2; ++k)
            {
                const float y = 0.28f + k * 0.44f;
                const float x = 0.5f + 0.32f * std::sin (t * (1.1f + k * 0.5f) + k * 2.0f);
                g.drawLine ({ en (r, 0.0f, y), en (r, 1.0f, y) }, e * 0.7f);
                const float d = r.getHeight() * 0.38f;
                g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (en (r, x, y)));
            }
            break;
        }
    }
}

/** Un bouton du LookAndFeel Droz qui porte une icone : seule (bouton carre) ou devant son texte. Le de se dessine
    dans la couleur du texte, et en orange au survol : on reconnait d'un coup d'oeil ce qui tire au hasard. */
class BoutonIcone : public juce::TextButton
{
public:
    enum class Icone { de, flocon, engrenage, bibliotheque, selection, crayon, gomme, velocite, probabilite, ecart, roll, condition,
                       pitch, copier, coller, effacer, annuler, retablir,
                       aide, journal, live, pistes, sortieMidi }; // 24/12 : icones des menus (a la fin)

    explicit BoutonIcone (Icone i = Icone::de, const juce::String& texte = {}) : juce::TextButton (texte), icone (i) {}

    Icone icone;
    /** 24/12 : un raccourci clavier facultatif (« 1 », « B »), en petit dans le coin ; fonce quand le bouton est allume. */
    juce::String touche;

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
            case Icone::selection: dessinerSelection (g, place, couleurIcone); break;
            case Icone::crayon: dessinerCrayon (g, place, couleurIcone); break;
            case Icone::gomme: dessinerGomme (g, place, couleurIcone); break;
            case Icone::velocite: dessinerVelocite (g, place, couleurIcone); break;
            case Icone::probabilite: dessinerProbabilite (g, place, couleurIcone); break;
            case Icone::ecart: dessinerEcart (g, place, couleurIcone); break;
            case Icone::roll: dessinerRoll (g, place, couleurIcone); break;
            case Icone::condition: dessinerCondition (g, place, couleurIcone); break;
            case Icone::pitch: dessinerPitch (g, place, couleurIcone); break;
            case Icone::copier: dessinerCopier (g, place, couleurIcone); break;
            case Icone::coller: dessinerColler (g, place, couleurIcone); break;
            case Icone::effacer: dessinerEffacer (g, place, couleurIcone); break;
            case Icone::annuler: dessinerAnnuler (g, place, couleurIcone); break;
            case Icone::retablir: dessinerRetablir (g, place, couleurIcone); break;
            case Icone::aide: dessinerAide (g, place, couleurIcone); break;
            case Icone::journal: dessinerJournal (g, place, couleurIcone); break;
            case Icone::live: dessinerLive (g, place, couleurIcone); break;
            case Icone::pistes: dessinerPistes (g, place, couleurIcone); break;
            case Icone::sortieMidi: dessinerSortieMidi (g, place, couleurIcone); break;
        }
        if (touche.isNotEmpty())
        {
            g.setFont (caps (7.5f));
            g.setColour (getToggleState() ? juce::Colour (0xff111111).withAlpha (0.7f) : colours::dim);
            g.drawText (touche, getLocalBounds().reduced (3, 1).removeFromBottom (10), juce::Justification::bottomRight);
        }
    }
};
} // namespace droz::ui
