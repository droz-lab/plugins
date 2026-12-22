#pragma once

// v1.0 : panneaux par-dessus l'interface : Reglages (cle a molette) et tuto de premier lancement.
// Petits boutons dessines : cle a molette, aide, emplacement de la chaine (double-clic = ouvrir le plugin).

#include "Preferences.h"
#include "Ecosysteme.h"
#include "Variante.h"
#include <droz/ui.h>
#include <functional>

namespace panneaux
{
inline juce::String T (const char* utf8) { return juce::String::fromUTF8 (utf8); }

/** Bouton icone de l'en-tete : cle a molette (Reglages) ou point d'interrogation (tuto). */
/** 0.9.2 : point « i » d'un panneau, comme dans Drum Sequencer : son aide au survol, ou dans une bulle au clic. */
class PointInfo final : public juce::Component, public juce::SettableTooltipClient
{
public:
    PointInfo() { setRepaintsOnMouseActivity (true); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (isMouseOver() ? droz::ui::colours::text : droz::ui::colours::dim);
        g.drawEllipse (r, 1.2f);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText ("i", r, juce::Justification::centred, false);
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        const auto f = droz::ui::body (13.0f);
        auto* texte = new juce::Label ({}, getTooltip());
        texte->setFont (f);
        texte->setColour (juce::Label::textColourId, droz::ui::colours::text);
        texte->setJustificationType (juce::Justification::topLeft);
        juce::AttributedString as;
        as.append (getTooltip(), f);
        juce::TextLayout tl;
        tl.createLayout (as, 320.0f);
        texte->setSize (340, static_cast<int> (tl.getHeight()) + 16);
        auto* haut = getTopLevelComponent();
        juce::CallOutBox::launchAsynchronously (std::unique_ptr<juce::Component> (texte), haut->getLocalArea (this, getLocalBounds()), haut);
    }
};

class BoutonIcone final : public juce::Button
{
public:
    enum Icone { cle, aide, sortie };
    explicit BoutonIcone (Icone i) : juce::Button (i == cle ? "Reglages" : i == aide ? "Aide" : "Sortie"), icone (i) {}

    void paintButton (juce::Graphics& g, bool survol, bool appui) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (appui ? droz::ui::colours::panel.darker (0.2f) : droz::ui::colours::panel);
        g.fillRoundedRectangle (r, droz::ui::metrics::corner);
        g.setColour (survol || getToggleState() ? droz::ui::colours::accent : droz::ui::colours::line);
        g.drawRoundedRectangle (r, droz::ui::metrics::corner, 1.0f);
        const auto c = survol || getToggleState() ? droz::ui::colours::accent : droz::ui::colours::text;
        g.setColour (c);
        if (icone == aide)
        {
            g.setFont (droz::ui::caps (12.0f));
            g.drawText ("?", getLocalBounds(), juce::Justification::centred);
            return;
        }
        if (icone == sortie)
        {
            // Prise MIDI (cercle a 5 broches) et "CC" : la sortie CC des courbes.
            auto zone = r.reduced (5.0f);
            auto rond = zone.removeFromLeft (zone.getHeight()).reduced (1.0f);
            g.drawEllipse (rond, 1.4f);
            const auto c0 = rond.getCentre();
            const float rr = rond.getWidth() * 0.3f;
            for (int k = 0; k < 5; ++k)
            {
                const float a = juce::MathConstants<float>::pi * (0.75f + 0.25f * static_cast<float> (k)) + juce::MathConstants<float>::halfPi;
                g.fillEllipse (juce::Rectangle<float> (2.4f, 2.4f).withCentre (c0 + juce::Point<float> (std::cos (a), std::sin (a)) * rr));
            }
            g.setFont (droz::ui::caps (10.0f));
            g.drawText ("CC", zone.withTrimmedLeft (4.0f), juce::Justification::centredLeft);
            return;
        }
        // Cle a molette (24 x 24), traits fins.
        const auto p = juce::Drawable::parseSVGPath ("M14.7 6.3a4 4 0 0 0-5.4 5.2L3 17.8V21h3.2l6.3-6.3a4 4 0 0 0 5.2-5.4l-2.5 2.5-2.6-.6-.6-2.6z");
        const float s = juce::jmin (r.getWidth(), r.getHeight()) * 0.7f / 24.0f;
        g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                      juce::AffineTransform::translation (-12.0f, -12.0f).scaled (s).translated (r.getCentreX(), r.getCentreY()));
    }

private:
    Icone icone;
};

/** Fond opaque d'un panneau flottant (carte Sortie CC). */
class FondPanneau final : public juce::Component
{
public:
    juce::String titre;
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (droz::ui::colours::background);
        g.fillRoundedRectangle (r, droz::ui::metrics::corner);
        g.setColour (droz::ui::colours::panel);
        g.fillRoundedRectangle (r.reduced (1.0f), droz::ui::metrics::corner);
        g.setColour (droz::ui::colours::accent);
        g.drawRoundedRectangle (r, droz::ui::metrics::corner, 1.0f);
        if (titre.isNotEmpty())
        {
            g.setFont (droz::ui::caps (10.0f));
            g.drawText (titre, getLocalBounds().reduced (12, 6).removeFromTop (16), juce::Justification::centredLeft);
        }
    }
};

/** v1.0 : petits schemas stylises de l'ecosysteme (et de Cycle, Vie, Densite). Animes au fil du temps. */
class EmblemeEco final : public juce::Component
{
public:
    enum Sorte { ecosysteme, cycle, vie, densite };
    explicit EmblemeEco (Sorte s) : sorte (s) { setInterceptsMouseClicks (false, false); }
    int type = 0;        // ecosysteme choisi
    float valeur = 0.5f; // Cycle (1..64), Vie et Densite (0..1)
    double temps = 0.0;  // secondes, pour l'animation

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (2.0f);
        const auto ligne = droz::ui::colours::line, texte = droz::ui::colours::dim;
        const auto col = [] (int t) { const auto c = droz::ui::colours::track (t); return t == 0 ? c.withRotatedHue (0.03f).brighter (0.12f) : c; };
        const float cx = r.getCentreX(), cy = r.getCentreY(), h = r.getHeight(), w = r.getWidth();
        const float t = static_cast<float> (temps);
        constexpr float pi = juce::MathConstants<float>::pi;
        juce::Path p;
        switch (sorte)
        {
            case cycle:
            {
                // Une boucle avec une fleche ; plus le cycle est court, plus elle tourne vite.
                const float rayon = h * 0.36f;
                const float vitesse = 2.4f / juce::jmax (1.0f, valeur);
                // 0.14.5 : l'angle reste dans un tour. Avant, t (secondes depuis le demarrage du PC) le rendait immense
                // apres quelques jours : addCentredArc avance par pas de 0,05 qu'un float aussi grand ne sait plus
                // ajouter, la boucle ne finissait jamais et le chemin epuisait la memoire (plantage Bitwig de Zomban).
                const float a0 = static_cast<float> (std::fmod (temps * static_cast<double> (vitesse), 1.0)) * 2.0f * pi;
                p.addCentredArc (cx, cy, rayon, rayon, 0.0f, a0, a0 + 1.6f * pi, true);
                g.setColour (texte);
                g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                const auto bout = juce::Point<float> (cx + rayon * std::sin (a0 + 1.6f * pi), cy - rayon * std::cos (a0 + 1.6f * pi));
                g.setColour (droz::ui::colours::accent);
                g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (bout));
                return;
            }
            case vie:
            {
                // Un battement dont l'ampleur suit Vie.
                const float a = juce::jlimit (0.05f, 1.0f, valeur) * h * 0.42f;
                for (int k = 0; k <= 40; ++k)
                {
                    const float x = r.getX() + w * static_cast<float> (k) / 40.0f;
                    const float y = cy - a * std::sin (static_cast<float> (k) / 40.0f * 2.0f * pi * 1.5f + t * 3.0f);
                    k == 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y);
                }
                g.setColour (droz::ui::colours::accent);
                g.strokePath (p, juce::PathStrokeType (1.6f));
                return;
            }
            case densite:
            {
                // Des paliers : plus la densite est haute, plus les marches sont longues.
                const int marches = juce::jlimit (2, 16, juce::roundToInt (16.0f - 14.0f * valeur));
                for (int k = 0; k <= 40; ++k)
                {
                    const float u = static_cast<float> (k) / 40.0f;
                    const float q = std::floor (u * static_cast<float> (marches)) / static_cast<float> (marches);
                    const float y = cy - h * 0.38f * std::sin (q * 2.0f * pi + t * 1.5f);
                    const float x = r.getX() + w * u;
                    k == 0 ? p.startNewSubPath (x, y) : p.lineTo (x, y);
                }
                g.setColour (droz::ui::colours::accent);
                g.strokePath (p, juce::PathStrokeType (1.6f));
                return;
            }
            case ecosysteme: break;
        }
        // Ecosystemes.
        g.setColour (ligne);
        switch (type)
        {
            case 1: // proie-predateur : une orbite fermee, deux populations qui se courent apres
            {
                g.drawEllipse (juce::Rectangle<float> (w * 0.7f, h * 0.8f).withCentre ({ cx, cy }), 1.0f);
                for (int k = 0; k < 2; ++k)
                {
                    const float a = t * 1.4f - static_cast<float> (k) * 1.1f;
                    g.setColour (col (k));
                    g.fillEllipse (juce::Rectangle<float> (k == 0 ? 6.0f : 8.0f, k == 0 ? 6.0f : 8.0f)
                                       .withCentre ({ cx + w * 0.35f * std::cos (a), cy + h * 0.4f * std::sin (a) }));
                }
                break;
            }
            case 2: // ronde : trois courbes dominent a tour de role
            case 3: // synchronisation : trois points qui se rejoignent puis se separent
            {
                const float rayon = h * 0.4f;
                g.drawEllipse (juce::Rectangle<float> (2.0f * rayon, 2.0f * rayon).withCentre ({ cx, cy }), 1.0f);
                for (int k = 0; k < 3; ++k)
                {
                    float a = t * 1.2f + static_cast<float> (k) * 2.0f * pi / 3.0f;
                    float taille = 5.0f;
                    if (type == 3)
                        a = t * 1.2f + static_cast<float> (k) * (2.0f * pi / 3.0f) * (0.5f + 0.5f * std::cos (t * 0.5f));
                    else
                        taille = 4.0f + 5.0f * juce::jmax (0.0f, std::cos (t * 0.8f - static_cast<float> (k) * 2.0f * pi / 3.0f));
                    g.setColour (col (k));
                    g.fillEllipse (juce::Rectangle<float> (taille, taille).withCentre ({ cx + rayon * std::cos (a), cy + rayon * std::sin (a) }));
                }
                break;
            }
            case 4: // nuee : tout le monde dans le meme sens, chacun un peu a cote
                for (int k = 0; k < 9; ++k)
                {
                    const float u = std::fmod (t * 0.25f + static_cast<float> (k) * 0.113f, 1.0f);
                    const float x = r.getX() + w * u;
                    const float y = cy + h * 0.3f * std::sin (u * 2.0f * pi + t) + 4.0f * std::sin (static_cast<float> (k) * 2.3f + t * 2.0f);
                    g.setColour (col (k % 4).withAlpha (0.9f));
                    juce::Path f;
                    f.addTriangle (x + 4.0f, y, x - 3.0f, y - 2.5f, x - 3.0f, y + 2.5f);
                    g.fillPath (f);
                }
                break;
            case 5: // chaos doux : les deux ailes de Lorenz
            {
                juce::Path aile;
                for (int k = 0; k <= 120; ++k)
                {
                    const float a = static_cast<float> (k) / 120.0f * 2.0f * pi;
                    const float x = cx + w * 0.42f * std::sin (a);
                    const float y = cy + h * 0.32f * std::sin (2.0f * a);
                    k == 0 ? aile.startNewSubPath (x, y) : aile.lineTo (x, y);
                }
                g.strokePath (aile, juce::PathStrokeType (1.0f));
                const float a = t * 1.3f + 0.4f * std::sin (t * 0.37f);
                g.setColour (col (0));
                g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ cx + w * 0.42f * std::sin (a), cy + h * 0.32f * std::sin (2.0f * a) }));
                break;
            }
            case 6: // ressort : une masse au bout d'un ressort
            {
                const float x1 = cx + w * 0.22f + w * 0.12f * std::sin (t * 3.0f) * std::exp (-std::fmod (t, 4.0f) * 0.6f);
                p.startNewSubPath (r.getX(), cy);
                const int spires = 7;
                for (int k = 1; k < spires * 2; ++k)
                    p.lineTo (r.getX() + (x1 - r.getX()) * static_cast<float> (k) / static_cast<float> (spires * 2), cy + (k % 2 == 0 ? -6.0f : 6.0f));
                p.lineTo (x1, cy);
                g.strokePath (p, juce::PathStrokeType (1.2f));
                g.setColour (col (0));
                g.fillEllipse (juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ x1 + 5.0f, cy }));
                break;
            }
            case 7: // contagion : une poussee passe d'un point a l'autre en s'affaiblissant
            {
                const int n = 5;
                const float pas = w / static_cast<float> (n);
                const float front = std::fmod (t * 1.2f, static_cast<float> (n + 2));
                for (int k = 0; k < n; ++k)
                {
                    const float x = r.getX() + pas * (static_cast<float> (k) + 0.5f);
                    const float e = juce::jmax (0.0f, 1.0f - std::abs (front - static_cast<float> (k)) * 1.2f) * std::pow (0.8f, static_cast<float> (k));
                    if (k > 0)
                    {
                        g.setColour (ligne);
                        g.drawLine (x - pas + 4.0f, cy, x - 4.0f, cy, 1.0f);
                    }
                    g.setColour (col (k).withAlpha (0.35f + 0.65f * e));
                    const float d = 5.0f + 6.0f * e;
                    g.fillEllipse (juce::Rectangle<float> (d, d).withCentre ({ x, cy }));
                }
                break;
            }
            case 8: // tension : montee lente, relachement brusque
            {
                const float u = std::fmod (t * 0.3f, 1.0f);
                for (int k = 0; k <= 40; ++k)
                {
                    const float v = static_cast<float> (k) / 40.0f;
                    const float y = cy + h * 0.38f - h * 0.76f * std::pow (std::fmod (v * 2.0f, 1.0f), 2.2f);
                    k == 0 ? p.startNewSubPath (r.getX() + w * v, y) : p.lineTo (r.getX() + w * v, y);
                }
                g.strokePath (p, juce::PathStrokeType (1.2f));
                const float uu = std::fmod (u * 2.0f, 1.0f);
                g.setColour (col (0));
                g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ r.getX() + w * u, cy + h * 0.38f - h * 0.76f * std::pow (uu, 2.2f) }));
                break;
            }
            default: // aucun : cercle en pointilles
            {
                juce::Path c;
                c.addEllipse (juce::Rectangle<float> (h * 0.8f, h * 0.8f).withCentre ({ cx, cy }));
                juce::Path pointilles;
                const float tirets[] = { 3.0f, 3.0f };
                juce::PathStrokeType (1.0f).createDashedStroke (pointilles, c, tirets, 2);
                g.fillPath (pointilles);
                break;
            }
        }
    }

private:
    Sorte sorte;
};

/** Crayon / selection : deux icones dessinees, celle de l'outil actif s'allume (allume = crayon). */
class BoutonCrayon final : public juce::TextButton
{
public:
    void paintButton (juce::Graphics& g, bool survol, bool appui) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (droz::ui::colours::panel.darker (appui ? 0.2f : 0.0f));
        g.fillRoundedRectangle (r, droz::ui::metrics::corner);
        g.setColour (survol ? droz::ui::colours::accent : droz::ui::colours::line);
        g.drawRoundedRectangle (r, droz::ui::metrics::corner, 1.0f);
        const bool crayon = getToggleState();
        auto gauche = r.removeFromLeft (r.getWidth() * 0.5f), droite = r;
        // Case active : fond orange.
        g.setColour (droz::ui::colours::accent);
        g.fillRoundedRectangle ((crayon ? droite : gauche).reduced (2.0f), droz::ui::metrics::corner);
        const auto encre = [crayon] (bool pourCrayon) { return pourCrayon == crayon ? droz::ui::colours::background : droz::ui::colours::text; };
        const float s = juce::jmin (gauche.getHeight(), gauche.getWidth()) * 0.62f / 24.0f;
        // Fleche de selection.
        {
            const auto p = juce::Drawable::parseSVGPath ("M5 3l13 8-6 1.5L9 19z");
            g.setColour (encre (false));
            g.fillPath (p, juce::AffineTransform::translation (-11.5f, -11.0f).scaled (s).translated (gauche.getCentreX(), gauche.getCentreY()));
        }
        // Crayon.
        {
            const auto p = juce::Drawable::parseSVGPath ("M4 20l1.2-4.8L15.8 4.6a2 2 0 0 1 2.8 0l.8.8a2 2 0 0 1 0 2.8L8.8 18.8zM14 6.4l3.6 3.6");
            g.setColour (encre (true));
            g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                          juce::AffineTransform::translation (-12.0f, -12.0f).scaled (s).translated (droite.getCentreX(), droite.getCentreY()));
        }
    }
};

/** Bouton de tiroir avec un petit dessin anime : Forme (une onde qui change de forme), Evolution (une lignee qui
    se ramifie), Memoire (une boucle qui revient). */
class BoutonTiroir final : public juce::TextButton
{
public:
    int sorte = 0; // 0 forme, 2 evolution, 3 memoire (meme numeros que les tiroirs)
    double temps = 0.0;
    void paintButton (juce::Graphics& g, bool survol, bool appui) override
    {
        juce::TextButton::paintButton (g, survol, appui);
        const bool on = getToggleState();
        const auto couleur = on ? droz::ui::colours::background : droz::ui::colours::accent;
        auto zone = getLocalBounds().toFloat().reduced (10.0f, 6.0f).removeFromLeft (34.0f);
        const float t = static_cast<float> (temps), cx = zone.getCentreX(), cy = zone.getCentreY(), w = zone.getWidth(), h = zone.getHeight();
        constexpr float pi = juce::MathConstants<float>::pi;
        g.setColour (couleur);
        juce::Path p;
        if (sorte == 0)
        {
            const float m = 0.5f + 0.5f * std::sin (t * 1.3f); // du sinus vers le carre
            for (int k = 0; k <= 24; ++k)
            {
                const float u = static_cast<float> (k) / 24.0f;
                const float sn = std::sin (u * 2.0f * pi);
                const float y = cy - h * 0.4f * (sn * (1.0f - m) + (sn >= 0.0f ? 1.0f : -1.0f) * m);
                k == 0 ? p.startNewSubPath (zone.getX() + w * u, y) : p.lineTo (zone.getX() + w * u, y);
            }
            g.strokePath (p, juce::PathStrokeType (1.4f));
        }
        else if (sorte == 2)
        {
            // Une lignee : un tronc puis des branches qui poussent l'une apres l'autre.
            const float pousse = std::fmod (t * 0.6f, 1.0f);
            const juce::Point<float> base (zone.getX(), cy);
            const juce::Point<float> noeud (zone.getX() + w * 0.4f, cy);
            p.startNewSubPath (base);
            p.lineTo (noeud);
            const float bouts[3] = { -0.42f, 0.0f, 0.42f };
            for (int k = 0; k < 3; ++k)
            {
                const float f = juce::jlimit (0.0f, 1.0f, pousse * 3.0f - static_cast<float> (k) * 0.6f);
                const juce::Point<float> fin (noeud.x + w * 0.6f * f, cy + h * bouts[k] * f);
                p.startNewSubPath (noeud);
                p.lineTo (fin);
                if (f > 0.99f)
                    g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (fin));
            }
            g.strokePath (p, juce::PathStrokeType (1.4f));
        }
        else
        {
            // Une boucle et un point qui revient a son point de depart.
            const float rayon = h * 0.38f;
            p.addCentredArc (cx, cy, rayon, rayon, 0.0f, 0.3f, 2.0f * pi - 0.3f, true);
            g.strokePath (p, juce::PathStrokeType (1.4f));
            const float a = t * 2.0f;
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ cx + rayon * std::sin (a), cy - rayon * std::cos (a) }));
        }
    }
};

/** Bouton Map : plein orange, bien visible ; clair quand il attend un reglage. */
class BoutonMap final : public juce::TextButton
{
public:
    void paintButton (juce::Graphics& g, bool survol, bool appui) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.75f);
        const bool on = getToggleState() || appui;
        // Plein orange au repos (maquette) ; en ecoute il passe en clair et clignote (voir l'editeur).
        g.setColour (on ? droz::ui::colours::text : droz::ui::colours::accent.withMultipliedBrightness (survol ? 1.1f : 1.0f));
        g.fillRoundedRectangle (r, droz::ui::metrics::corner);
        g.setColour (droz::ui::colours::background);
        g.setFont (droz::ui::caps (11.0f));
        g.drawText (getButtonText().toUpperCase(), getLocalBounds(), juce::Justification::centred, false);
    }
};

/** Emplacement de la chaine : clic = menu ; double-clic sur un plugin charge = sa fenetre (comme dans le DAW). */
class BoutonEmplacement final : public juce::TextButton, private juce::Timer
{
public:
    std::function<bool()> occupe;
    std::function<void()> onMenu, onOuvrir;

    void mouseUp (const juce::MouseEvent& e) override
    {
        juce::TextButton::mouseUp (e);
        if (! getLocalBounds().contains (e.getPosition()) || e.mods.isPopupMenu())
            return;
        const bool plein = occupe != nullptr && occupe();
        if (plein && e.getNumberOfClicks() >= 2)
        {
            stopTimer();
            if (onOuvrir)
                onOuvrir();
        }
        else if (plein)
            startTimer (juce::MouseEvent::getDoubleClickTimeout() + 20);
        else if (onMenu)
            onMenu();
    }

private:
    void timerCallback() override
    {
        stopTimer();
        if (onMenu)
            onMenu();
    }
};

//==============================================================================
/** Reglages de Biocycles : 9 reglages gardes sur ce poste. */
class Reglages final : public juce::Component
{
public:
    std::function<void()> onFermer, onChange, onTuto, onDossiersVst3;

    Reglages()
    {
        setWantsKeyboardFocus (true);
        const auto titre = [this] (juce::Label& l, const juce::String& t)
        {
            l.setText (t, juce::dontSendNotification);
            l.setFont (droz::ui::caps (11.0f));
            l.setColour (juce::Label::textColourId, droz::ui::colours::text);
            addAndMakeVisible (l);
        };
        const auto nom = [this] (juce::Label& l, const juce::String& t)
        {
            l.setText (t, juce::dontSendNotification);
            l.setFont (droz::ui::body (13.0f));
            l.setColour (juce::Label::textColourId, droz::ui::colours::dim);
            addAndMakeVisible (l);
        };
        titre (titres[0], T ("Affichage"));
        titre (titres[1], T ("Fichiers"));
        titre (titres[2], T ("Export"));
        titre (titres[3], T ("Sortie MIDI"));
        titre (titreGeneral, T ("Réglages"));
        nom (noms[0], T ("Spécimens"));
        nom (noms[1], T ("Taille"));
        nom (noms[2], T ("Info-bulles"));
        nom (noms[3], T ("Dossier Biocycles"));
        nom (noms[4], T ("Dossiers VST3"));
        nom (noms[5], T ("Format"));
        nom (noms[6], T ("Durée"));
        nom (noms[7], T ("Canal par défaut"));
        nom (noms[8], T ("Premier CC"));

        const auto bascule = [this] (juce::TextButton& b, const char* cle, bool defaut, const juce::String& aide)
        {
            b.setClickingTogglesState (true);
            b.setToggleState (preferences::lireBool (cle, defaut), juce::dontSendNotification);
            b.setButtonText (b.getToggleState() ? "ON" : "OFF");
            b.setTooltip (aide);
            b.onClick = [this, &b, cle]
            {
                b.setButtonText (b.getToggleState() ? "ON" : "OFF");
                preferences::ecrire (cle, b.getToggleState());
                if (onChange)
                    onChange();
            };
            addAndMakeVisible (b);
        };
        bascule (specimens, "specimens", true, T ("Les insectes marchent sur la tête de lecture de leur courbe. Éteint : de simples points."));
        bascule (infobulles, "infobulles", true, T ("Aide au survol de chaque réglage."));

        for (int p = 60; p <= 200; p += 20)
            taille.addItem (juce::String (p) + " %", p);
        taille.setSelectedId (juce::jlimit (60, 200, (preferences::taille() + 10) / 20 * 20), juce::dontSendNotification);
        taille.setTooltip (T ("Taille de la fenêtre (100 % = 1400 x 1000). On peut aussi tirer le coin en bas à droite."));
        taille.onChange = [this]
        {
            preferences::ecrire ("taille", taille.getSelectedId());
            if (onChange)
                onChange();
        };
        addAndMakeVisible (taille);

        dossier.setTooltip (T ("Où Biocycles range tes courbes, tes ensembles et tes exports MIDI."));
        dossier.onClick = [this]
        {
            choix = std::make_unique<juce::FileChooser> (T ("Dossier de Biocycles"), preferences::dossier());
            choix->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc)
                                {
                                    if (fc.getResult().isDirectory())
                                    {
                                        preferences::ecrire ("dossier", fc.getResult().getFullPathName());
                                        majTextes();
                                        if (onChange)
                                            onChange();
                                    }
                                });
        };
        addAndMakeVisible (dossier);
        vst3.setTooltip (T ("Ajouter un dossier où chercher les VST3, ou relancer la recherche."));
        vst3.setButtonText (T ("Dossiers…"));
        vst3.onClick = [this] { if (onDossiersVst3) onDossiersVst3(); };
        addAndMakeVisible (vst3);

        format.addItem (T ("Un clip, tous les CC"), 1);
        format.addItem (T ("Un clip par courbe"), 2);
        format.setSelectedId (preferences::exportFormat() + 1, juce::dontSendNotification);
        format.setTooltip (T ("Ce que dépose « Export MIDI » : un seul clip avec les CC de toutes les courbes, ou un clip par courbe."));
        format.onChange = [this] { preferences::ecrire ("export_format", format.getSelectedId() - 1); };
        addAndMakeVisible (format);
        for (const int n : { 1, 2, 4, 8, 16, 32 })
            duree.addItem (juce::String (n) + (n > 1 ? T (" générations") : T (" génération")), n);
        duree.setSelectedId (preferences::exportGenerations(), juce::dontSendNotification);
        if (duree.getSelectedId() == 0)
            duree.setSelectedId (8, juce::dontSendNotification);
        duree.setTooltip (T ("Longueur exportée, en générations de la courbe 1, depuis le début du morceau."));
        duree.onChange = [this] { preferences::ecrire ("export_generations", duree.getSelectedId()); };
        addAndMakeVisible (duree);

        const auto nombre = [this] (juce::Slider& s, int lo, int hi, int v, const char* cle, const juce::String& aide)
        {
            s.setSliderStyle (juce::Slider::IncDecButtons);
            s.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 44, 24);
            s.setRange (lo, hi, 1);
            s.setValue (v, juce::dontSendNotification);
            s.setTooltip (aide);
            s.onValueChange = [&s, cle] { preferences::ecrire (cle, juce::roundToInt (s.getValue())); };
            addAndMakeVisible (s);
        };
        nombre (canal, 1, 16, preferences::canalDefaut(), "canal_defaut", T ("Canal MIDI des nouvelles courbes."));
        nombre (premierCc, 0, 120, preferences::premierCc(), "premier_cc", T ("CC de la courbe 1 ; la courbe 2 prend le suivant, et ainsi de suite."));

        tuto.setButtonText (T ("Relancer le tuto"));
        tuto.onClick = [this] { if (onTuto) onTuto(); };
        addAndMakeVisible (tuto);
        usine.setButtonText (T ("Valeurs d'usine"));
        usine.setTooltip (T ("Remet ces réglages comme au premier jour. Tes courbes, ensembles et projets ne bougent pas."));
        usine.onClick = [this]
        {
            preferences::valeursUsine();
            specimens.setToggleState (true, juce::dontSendNotification);
            infobulles.setToggleState (true, juce::dontSendNotification);
            specimens.setButtonText ("ON");
            infobulles.setButtonText ("ON");
            taille.setSelectedId (100, juce::dontSendNotification);
            format.setSelectedId (1, juce::dontSendNotification);
            duree.setSelectedId (8, juce::dontSendNotification);
            canal.setValue (1, juce::dontSendNotification);
            premierCc.setValue (20, juce::dontSendNotification);
            majTextes();
            if (onChange)
                onChange();
        };
        addAndMakeVisible (usine);
        fermer.setButtonText (T ("Fermer"));
        fermer.onClick = [this] { if (onFermer) onFermer(); };
        addAndMakeVisible (fermer);
        majTextes();
    }

    void majTextes()
    {
        auto chemin = preferences::dossier().getFullPathName();
        if (chemin.length() > 28)
            chemin = juce::String::fromUTF8 ("…") + chemin.getLastCharacters (27);
        dossier.setButtonText (chemin);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (droz::ui::colours::background.withAlpha (0.82f));
        g.setColour (droz::ui::colours::background);
        g.fillRoundedRectangle (carte.toFloat(), droz::ui::metrics::corner);
        g.setColour (droz::ui::colours::accent);
        g.drawRoundedRectangle (carte.toFloat(), droz::ui::metrics::corner, 1.0f);
        for (const auto& c : colonnes)
            droz::ui::drawPanel (g, c);
    }

    void resized() override
    {
        carte = getLocalBounds().withSizeKeepingCentre (juce::jmin (1120, getWidth() - 40), 330);
        auto r = carte.reduced (20, 16);
        auto haut = r.removeFromTop (28);
        fermer.setBounds (haut.removeFromRight (96));
        titreGeneral.setBounds (haut);
        r.removeFromTop (12);
        auto bas = r.removeFromBottom (28);
        tuto.setBounds (bas.removeFromLeft (150));
        bas.removeFromLeft (8);
        usine.setBounds (bas.removeFromLeft (150));
        r.removeFromBottom (12);
        const int w = (r.getWidth() - 3 * 12) / 4;
        juce::Component* controles[] = { &specimens, &taille, &infobulles, &dossier, &vst3, &format, &duree, &canal, &premierCc };
        const int parColonne[] = { 3, 2, 2, 2 };
        int k = 0;
        for (int c = 0; c < 4; ++c)
        {
            colonnes[static_cast<size_t> (c)] = r.removeFromLeft (w);
            r.removeFromLeft (12);
            auto col = colonnes[static_cast<size_t> (c)].reduced (12, 10);
            titres[static_cast<size_t> (c)].setBounds (col.removeFromTop (22));
            col.removeFromTop (6);
            for (int i = 0; i < parColonne[c]; ++i, ++k)
            {
                noms[static_cast<size_t> (k)].setBounds (col.removeFromTop (20));
                controles[k]->setBounds (col.removeFromTop (28).reduced (0, 1));
                col.removeFromTop (8);
            }
        }
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey && onFermer)
        {
            onFermer();
            return true;
        }
        return false;
    }

private:
    juce::Rectangle<int> carte;
    std::array<juce::Rectangle<int>, 4> colonnes;
    std::array<juce::Label, 4> titres;
    juce::Label titreGeneral;
    std::array<juce::Label, 9> noms;
    juce::TextButton specimens, infobulles, dossier, vst3, tuto, usine, fermer;
    juce::ComboBox taille, format, duree;
    juce::Slider canal, premierCc;
    std::unique_ptr<juce::FileChooser> choix;
};

//==============================================================================
/** Tuto de premier lancement : 5 etapes, chacune eclaire une zone et passe a la suivante quand le geste est fait. */
class Tuto final : public juce::Component
{
public:
    static constexpr int nombreEtapes = 5;
    std::function<void()> onFin;                          // fini ou passe : ne plus le montrer
    std::function<juce::Rectangle<int> (int etape)> zone; // zone a eclairer (coordonnees de ce composant)

    Tuto()
    {
        setInterceptsMouseClicks (false, true); // on peut faire les gestes a travers le voile
        passer.setButtonText (T ("Passer le tuto"));
        passer.onClick = [this] { finir(); };
        addAndMakeVisible (passer);
        suivante.setButtonText (T ("Étape suivante"));
        suivante.onClick = [this] { avancer(); };
        addAndMakeVisible (suivante);
    }

    int etape() const noexcept { return numero; }

    /** L'editeur dit qu'un geste a ete fait : on avance si c'est celui de l'etape en cours. */
    void gesteFait (int etapeDuGeste)
    {
        if (etapeDuGeste == numero)
            avancer();
    }

    void avancer()
    {
        if (++numero >= nombreEtapes)
            finir();
        else
        {
            resized();
            repaint();
        }
    }

    void finir()
    {
        preferences::ecrire ("tuto_vu", true);
        if (onFin)
            onFin();
    }

    bool hitTest (int x, int y) override
    {
        // Seule la carte arrete la souris ; le reste laisse passer les gestes vers l'interface.
        return carte.contains (x, y);
    }

    void paint (juce::Graphics& g) override
    {
        const auto cible = zone ? zone (numero) : juce::Rectangle<int>();
        {
            juce::Graphics::ScopedSaveState s (g);
            if (! cible.isEmpty())
                g.excludeClipRegion (cible.expanded (6));
            g.fillAll (droz::ui::colours::background.withAlpha (0.66f));
        }
        if (! cible.isEmpty())
        {
            g.setColour (droz::ui::colours::accent);
            g.drawRoundedRectangle (cible.expanded (6).toFloat(), droz::ui::metrics::corner, 2.0f);
        }
        g.setColour (droz::ui::colours::panel);
        g.fillRoundedRectangle (carte.toFloat(), droz::ui::metrics::corner);
        g.setColour (droz::ui::colours::accent);
        g.drawRoundedRectangle (carte.toFloat(), droz::ui::metrics::corner, 1.0f);
        auto r = carte.reduced (20, 16);
        const auto& e = etapes()[static_cast<size_t> (numero)];
        g.setFont (droz::ui::caps (10.0f));
        g.drawText ("0" + juce::String (numero + 1) + " / 0" + juce::String (nombreEtapes) + "  ·  " + T (e.zone), r.removeFromTop (16), juce::Justification::centredLeft);
        r.removeFromTop (8);
        g.setColour (droz::ui::colours::text);
        g.setFont (droz::ui::body (20.0f).boldened());
        g.drawText (T (e.titre), r.removeFromTop (28), juce::Justification::centredLeft);
        r.removeFromTop (6);
        g.setColour (droz::ui::colours::dim);
        g.setFont (droz::ui::body (14.0f));
        g.drawFittedText (T (e.texte), r.removeFromTop (60), juce::Justification::topLeft, 3, 1.0f);
        // Progression.
        auto barres = r.removeFromBottom (36).removeFromTop (4);
        for (int i = 0; i < nombreEtapes; ++i)
        {
            g.setColour (i <= numero ? droz::ui::colours::accent : droz::ui::colours::line);
            g.fillRoundedRectangle (barres.removeFromLeft (22).toFloat(), 2.0f);
            barres.removeFromLeft (6);
        }
    }

    void resized() override
    {
        const auto cible = zone ? zone (numero) : juce::Rectangle<int>();
        carte = juce::Rectangle<int> (420, 210);
        // La carte se pose sous la zone eclairee, ou au-dessus si elle n'a pas la place.
        int y = cible.getBottom() + 24;
        if (y + carte.getHeight() > getHeight() - 20)
            y = juce::jmax (20, cible.getY() - carte.getHeight() - 24);
        const int x = juce::jlimit (20, getWidth() - carte.getWidth() - 20, cible.getCentreX() - carte.getWidth() / 2);
        carte.setPosition (x, cible.isEmpty() ? (getHeight() - carte.getHeight()) / 2 : y);
        auto b = carte.reduced (20, 16).removeFromBottom (26);
        passer.setBounds (b.removeFromRight (130));
        b.removeFromRight (8);
        suivante.setBounds (b.removeFromRight (130));
    }

private:
    struct Etape
    {
        const char* zone;
        const char* titre;
        const char* texte;
    };
    static const std::array<Etape, nombreEtapes>& etapes()
    {
        static const std::array<Etape, nombreEtapes> e { {
            { "Chaîne", "Charge un son", variante::fx ? "Clic sur « 1 + Effet » et choisis un effet, ou glisse un fichier .vst3 sur Biocycles FX. Le son de la piste le traverse."
                                         : "Clic sur « 1 + Instrument » et choisis un synthé, ou glisse un fichier .vst3 sur Biocycles." },
            { "Map", "Branche une courbe", "Allume MAP, puis tourne n'importe quel bouton dans la fenêtre du plugin chargé. Une courbe naît, câblée dessus." },
            { "Éditeur", "Dessine", "Double-clic : ajoute un point. Glisse : déplace. Clic droit : formes toutes faites." },
            { "Lecture", "Lance le DAW", "Play dans ton DAW. Le spécimen court sur la courbe, le paramètre suit." },
            { "Écosystème", "Laisse vivre", "Allume E sur ta courbe, ajoute-en une 2e avec +, puis choisis un écosystème. Bonne observation." },
        } };
        return e;
    }

    int numero = 0;
    juce::Rectangle<int> carte;
    juce::TextButton passer, suivante;
};
//==============================================================================
/** Fiches des ecosystemes : les 8, chacune avec son schema anime, son origine et ce qu'elle fait au signal. */
class Fiches final : public juce::Component, private juce::Timer
{
public:
    std::function<void()> onFermer;
    std::function<void (int)> onChoisir; // choisir cet ecosysteme pour le projet

    explicit Fiches (int depart)
    {
        setWantsKeyboardFocus (true);
        choisi = juce::jlimit (1, courbes::ecosysteme::nombre - 1, depart);
        for (int k = 1; k < courbes::ecosysteme::nombre; ++k)
        {
            auto* b = boutons.add (new juce::TextButton (T (courbes::ecosysteme::nom (k))));
            b->setClickingTogglesState (false);
            b->onClick = [this, k] { choisir (k); };
            addAndMakeVisible (b);
            auto* e = emblemes.add (new EmblemeEco (EmblemeEco::ecosysteme));
            e->type = k;
            addAndMakeVisible (e);
        }
        grand.type = choisi;
        addAndMakeVisible (grand);
        fermer.setButtonText (T ("Fermer"));
        fermer.onClick = [this] { if (onFermer) onFermer(); };
        addAndMakeVisible (fermer);
        appliquer.setButtonText (T ("Utiliser cet écosystème"));
        appliquer.onClick = [this] { if (onChoisir) onChoisir (choisi); };
        addAndMakeVisible (appliquer);
        choisir (choisi);
        startTimerHz (30);
    }

    void choisir (int k)
    {
        choisi = k;
        grand.type = k;
        for (int i = 0; i < boutons.size(); ++i)
            boutons[i]->setToggleState (i + 1 == k, juce::dontSendNotification);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (droz::ui::colours::background.withAlpha (0.85f));
        g.setColour (droz::ui::colours::background);
        g.fillRoundedRectangle (carte.toFloat(), droz::ui::metrics::corner);
        g.setColour (droz::ui::colours::accent);
        g.drawRoundedRectangle (carte.toFloat(), droz::ui::metrics::corner, 1.0f);
        droz::ui::drawPanel (g, liste);
        droz::ui::drawPanel (g, texte);
        auto r = texte.reduced (24, 18);
        r.removeFromTop (grand.getHeight() + 14);
        g.setColour (droz::ui::colours::accent);
        g.setFont (droz::ui::caps (11.0f));
        g.drawText (T ("FICHE ÉCOSYSTÈME · 0") + juce::String (choisi) + " / 0" + juce::String (courbes::ecosysteme::nombre - 1), r.removeFromTop (18),
                    juce::Justification::centredLeft);
        g.setColour (droz::ui::colours::text);
        g.setFont (droz::ui::body (24.0f).boldened());
        g.drawText (T (courbes::ecosysteme::nom (choisi)), r.removeFromTop (34), juce::Justification::centredLeft);
        g.setColour (droz::ui::colours::dim);
        g.setFont (droz::ui::body (14.0f));
        g.drawFittedText (T (courbes::ecosysteme::aide (choisi)), r.removeFromTop (40), juce::Justification::topLeft, 2, 1.0f);
        r.removeFromTop (8);
        // Les lignes "// x : y" : la cle en orange, le texte en clair.
        juce::StringArray lignes;
        lignes.addLines (T (courbes::ecosysteme::fiche (choisi)));
        for (const auto& l : lignes)
        {
            const int deuxPoints = l.indexOf (":");
            const auto cle = deuxPoints > 0 ? l.substring (0, deuxPoints + 1) : juce::String();
            const auto suite = deuxPoints > 0 ? l.substring (deuxPoints + 1).trim() : l;
            juce::AttributedString a;
            a.setWordWrap (juce::AttributedString::byWord);
            a.append (cle + " ", droz::ui::caps (11.0f), droz::ui::colours::accent);
            a.append (suite, droz::ui::body (15.0f), droz::ui::colours::text);
            juce::TextLayout tl;
            tl.createLayout (a, static_cast<float> (r.getWidth()));
            const int hauteur = static_cast<int> (std::ceil (tl.getHeight())) + 10;
            tl.draw (g, r.removeFromTop (hauteur).toFloat());
        }
    }

    void resized() override
    {
        carte = getLocalBounds().withSizeKeepingCentre (juce::jmin (1160, getWidth() - 40), juce::jmin (640, getHeight() - 40));
        auto r = carte.reduced (20, 16);
        auto bas = r.removeFromBottom (32);
        fermer.setBounds (bas.removeFromRight (110));
        bas.removeFromRight (8);
        appliquer.setBounds (bas.removeFromRight (230));
        r.removeFromBottom (12);
        liste = r.removeFromLeft (300);
        r.removeFromLeft (14);
        texte = r;
        auto l = liste.reduced (10, 10);
        const int h = l.getHeight() / juce::jmax (1, boutons.size());
        for (int i = 0; i < boutons.size(); ++i)
        {
            auto ligne = l.removeFromTop (h).reduced (0, 3);
            emblemes[i]->setBounds (ligne.removeFromLeft (70));
            ligne.removeFromLeft (8);
            boutons[i]->setBounds (ligne);
        }
        grand.setBounds (texte.reduced (24, 18).removeFromTop (110).removeFromLeft (220));
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey && onFermer)
        {
            onFermer();
            return true;
        }
        return false;
    }

private:
    void timerCallback() override
    {
        const double t = std::fmod (juce::Time::getMillisecondCounterHiRes() * 0.001, 3600.0); // 0.14.5 : reste petit
        for (auto* e : emblemes)
        {
            e->temps = t;
            e->repaint();
        }
        grand.temps = t;
        grand.repaint();
    }

    int choisi = 1;
    juce::Rectangle<int> carte, liste, texte;
    juce::OwnedArray<juce::TextButton> boutons;
    juce::OwnedArray<EmblemeEco> emblemes;
    EmblemeEco grand { EmblemeEco::ecosysteme };
    juce::TextButton fermer, appliquer;
};
} // namespace panneaux
