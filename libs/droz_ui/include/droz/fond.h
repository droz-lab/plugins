// Fond tire d'un tableau de Clara, l'artiste du Droz : docs/HABILLAGE.md, « Les tableaux ». En option dans un plugin.
#pragma once

#include <droz/ui.h>

namespace droz::ui
{
/** Le tableau, deja assombri : le noir de la peinture est `background`, ses traits restent sous `dim` et `text`.
    Pas de variable statique, comme logo() dans ui.h. */
inline juce::Image fondTableau()
{
    return juce::ImageCache::getFromMemory (DrozPolices::fondtableau_jpg, DrozPolices::fondtableau_jpgSize);
}

/** A garder dans l'editeur, et a dessiner a la place de fillAll (colours::background). L'image est mise a l'echelle une
    fois par taille, pas a chaque dessin : un Fond par zone. */
class Fond
{
public:
    void dessiner (juce::Graphics& g, juce::Rectangle<int> zone)
    {
        if (zone.isEmpty())
            return;
        const float echelle = juce::jlimit (0.25f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        const int l = juce::jmax (1, juce::roundToInt ((float) zone.getWidth() * echelle));
        const int h = juce::jmax (1, juce::roundToInt ((float) zone.getHeight() * echelle));
        if (cache.getWidth() != l || cache.getHeight() != h)
        {
            cache = juce::Image (juce::Image::RGB, l, h, false);
            juce::Graphics c (cache);
            c.fillAll (colours::background);
            c.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            c.drawImage (fondTableau(), cache.getBounds().toFloat(), juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
        }
        // Le fond uni d'abord : a une echelle fractionnaire (125 %), l'image peut s'arreter un pixel avant le bord.
        const juce::Graphics::ScopedSaveState etat (g);
        g.reduceClipRegion (zone);
        g.fillAll (colours::background);
        g.drawImage (cache, zone.toFloat());
    }

private:
    juce::Image cache;
};
} // namespace droz::ui
