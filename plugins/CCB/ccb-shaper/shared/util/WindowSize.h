#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <atomic>

namespace ccb
{

/** Taille de base unique de toutes les interfaces CCB (gabarit CCBModuleLayout). */
constexpr int uiBaseWidth = 1000, uiBaseHeight = 600;

/** Relit la taille de fenetre memorisee dans un projet.
    Un projet d'avant la refonte (sans "uiBase") a ete sauvegarde avec un autre
    gabarit : on garde le meme zoom (largeur / largeur de base), pas les pixels. */
inline void restoreWindowSize (const juce::ValueTree& tree, int legacyBaseWidth,
                               std::atomic<int>& uiWidth, std::atomic<int>& uiHeight)
{
    const int savedW = tree.getProperty ("uiWidth", uiBaseWidth);
    const int base = tree.getProperty ("uiBase", legacyBaseWidth);
    const double zoom = juce::jlimit (0.6, 2.5, (double) savedW / (double) juce::jmax (1, base));
    uiWidth  = juce::roundToInt (uiBaseWidth * zoom);
    uiHeight = juce::roundToInt (uiBaseHeight * zoom);
    // Hauteur sauvegardee avec le gabarit actuel : reprise telle quelle (chaine Droz : la taille choisie revient au pixel pres).
    if (tree.hasProperty ("uiBase") && tree.hasProperty ("uiHeight") && base == uiBaseWidth && savedW == uiWidth.load())
        uiHeight = juce::jlimit (juce::roundToInt (uiBaseHeight * 0.6), juce::roundToInt (uiBaseHeight * 2.5), (int) tree.getProperty ("uiHeight"));
}

/** Ecrit la taille de fenetre (et la taille de base qui va avec) dans l'etat. */
inline void storeWindowSize (juce::ValueTree& tree, int uiWidth, int uiHeight)
{
    tree.setProperty ("uiWidth",  uiWidth,  nullptr);
    tree.setProperty ("uiHeight", uiHeight, nullptr);
    tree.setProperty ("uiBase",   uiBaseWidth, nullptr);
}

} // namespace ccb
