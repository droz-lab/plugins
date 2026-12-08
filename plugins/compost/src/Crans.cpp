// Interface de Compost : le curseur a crans (decoupe de PluginEditor.cpp, etape AA).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

//==============================================================================
Crans::Crans()
{
    curseur.setSliderSnapsToMousePosition (true);
    addAndMakeVisible (curseur);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Crans::resized()
{
    curseur.setVisible (! compact);
    curseur.setBounds (compact ? getLocalBounds() : getLocalBounds().removeFromTop (hauteurCurseur));
}

juce::Rectangle<float> Crans::zoneOption (int i) const
{
    auto zone = getLocalBounds().toFloat();
    if (libelleCompact.isNotEmpty())
        zone.removeFromLeft (juce::GlyphArrangement::getStringWidth (droz::ui::body (12.0f), libelleCompact) + 8.0f);
    const int n = juce::jmax (1, options.size());
    const float l = zone.getWidth() / static_cast<float> (n);
    return { zone.getX() + l * static_cast<float> (i), zone.getY(), l, zone.getHeight() };
}

int Crans::largeurCompacte() const
{
    const auto police = droz::ui::body (12.0f);
    float l = libelleCompact.isNotEmpty() ? juce::GlyphArrangement::getStringWidth (police, libelleCompact) + 8.0f : 0.0f;
    for (const auto& o : options)
        l += juce::GlyphArrangement::getStringWidth (police, o) + 16.0f; // 8 points de chaque cote dans sa case
    return static_cast<int> (std::ceil (l)) + 2;
}

float Crans::xOption (int i) const
{
    if (compact)
        return zoneOption (i).getCentreX();
    return static_cast<float> (curseur.getX()) + static_cast<float> (curseur.getPositionOfValue (curseur.getMinimum() + i));
}

void Crans::paint (juce::Graphics& g)
{
    const int n = options.size();
    if (n == 0)
        return;
    const float alpha = isEnabled() ? 1.0f : 0.35f;
    if (compact)
    {
        // Une rangee d'options (les crans eux-memes) ; le libelle devant, en gris.
        const auto police = droz::ui::body (12.0f);
        g.setFont (police);
        if (libelleCompact.isNotEmpty())
        {
            g.setColour (c::dim.withMultipliedAlpha (alpha));
            g.drawText (libelleCompact, getLocalBounds().toFloat().withWidth (juce::GlyphArrangement::getStringWidth (police, libelleCompact) + 4.0f),
                        juce::Justification::centredLeft, false);
        }
        const int courante = sansChoix ? -1 : choisie();
        // Etape BA1 (rendu de Chef | Pupitre de la maquette, PALIER-5.md 8) : des cases jointives dans un cadre fin ; la
        // case choisie sur fond de filet, texte clair, souligne d'orange ; les autres sur le fond, texte gris.
        const auto tout = zoneOption (0).getUnion (zoneOption (n - 1));
        for (int i = 0; i < n; ++i)
        {
            const auto z = zoneOption (i);
            if (i == courante)
            {
                g.setColour (c::line.withMultipliedAlpha (alpha));
                g.fillRect (z);
                g.setColour (c::accent.withMultipliedAlpha (alpha));
                g.fillRect (z.withTop (z.getBottom() - 2.0f));
            }
            else if (i > 0 && i - 1 != courante)
            {
                g.setColour (c::line.withMultipliedAlpha (alpha));
                g.fillRect (juce::Rectangle<float> (z.getX(), z.getY(), 1.0f, z.getHeight()));
            }
            g.setColour ((i == courante ? c::text : c::dim).withMultipliedAlpha (alpha));
            g.drawText (options[i], z, juce::Justification::centred, false);
        }
        g.setColour (c::line.withMultipliedAlpha (alpha));
        g.drawRoundedRectangle (tout.reduced (0.5f), 3.0f, 1.0f);
        return;
    }
    // Un petit trait a chaque cran, de part et d'autre de la piste (le curseur la dessine par-dessus).
    const float cy = static_cast<float> (curseur.getY()) + static_cast<float> (curseur.getHeight()) * 0.5f;
    g.setColour (c::line.withMultipliedAlpha (alpha));
    for (int i = 0; i < n; ++i)
        g.fillRect (juce::Rectangle<float> (xOption (i) - 1.0f, cy - 5.0f, 2.0f, 10.0f));

    // Les options sous le curseur, la courante en clair ; aucune ne deborde du composant.
    const auto police = droz::ui::body (12.0f);
    g.setFont (police);
    const int courante = choisie();
    for (int i = 0; i < n; ++i)
    {
        const float l = juce::GlyphArrangement::getStringWidth (police, options[i]) + 4.0f;
        const float x = juce::jlimit (0.0f, juce::jmax (0.0f, static_cast<float> (getWidth()) - l), xOption (i) - l * 0.5f);
        g.setColour ((i == courante ? c::text : c::dim).withMultipliedAlpha (alpha));
        g.drawText (options[i], juce::Rectangle<float> (x, static_cast<float> (hauteurCurseur), l, static_cast<float> (hauteurOptions)),
                    juce::Justification::centred, false);
    }
}

void Crans::mouseUp (const juce::MouseEvent& e)
{
    // Un clic sur une option la choisit. Un geste complet pour l'hote et les macros (etape XM : l'attache seule n'en fait
    // pas, le clic passait pour une automation).
    if (! isEnabled() || options.isEmpty() || e.mouseWasDraggedSinceMouseDown())
        return;
    int meilleure = 0;
    for (int i = 1; i < options.size(); ++i)
        if (std::abs (xOption (i) - e.position.x) < std::abs (xOption (meilleure) - e.position.x))
            meilleure = i;
    {
        const juce::Slider::ScopedDragNotification geste (curseur);
        curseur.setValue (curseur.getMinimum() + meilleure, juce::sendNotificationSync);
    }
    if (surChoix)
        surChoix();
    repaint();
}

void Crans::mouseDoubleClick (const juce::MouseEvent&)
{
    // Etape BA1 (relecture) : en cases, le curseur est cache et ne recoit plus le double-clic ; la regle "double-clic =
    // valeur par defaut" passe par ici (la valeur de retour posee par l'attache du parametre).
    if (! compact || ! isEnabled() || ! curseur.isDoubleClickReturnEnabled())
        return;
    {
        const juce::Slider::ScopedDragNotification geste (curseur);
        curseur.setValue (curseur.getDoubleClickReturnValue(), juce::sendNotificationSync);
    }
    if (surChoix)
        surChoix();
    repaint();
}
