#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include <vector>

namespace ccb
{

/** Bande de sections titrees ("ESPACE", "TONALITE"...), chacune etant une petite
    grille de 2 rangees. Utilisee comme zone de reglages d'un panneau de module
    (CCBModuleLayout::setControlArea) quand 6 potards ne suffisent pas.
    La largeur de chaque section est proportionnelle a son nombre de colonnes. */
class CCBSections : public juce::Component
{
public:
    static constexpr int numRows = 2;

    /** Comment un element occupe sa case. */
    enum class Fit { knob, button, fill };

    /** Ajoute une section, renvoie son index. */
    int addSection (const juce::String& title, int columns, juce::Colour accent);

    /** Place un composant dans une section (colonne, rangee, etendue). */
    void add (int section, juce::Component& c, int column, int row, int columnSpan = 1, Fit fit = Fit::knob);

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Chevauchements entre elements, elements hors de leur section (vide = sain). */
    juce::StringArray findProblems() const;

    juce::Rectangle<int> getSectionBounds (int section) const;

private:
    struct Item
    {
        juce::Component* comp;
        int column, row, span;
        Fit fit;
    };
    struct Section
    {
        juce::String title;
        int columns;
        juce::Colour accent;
        std::vector<Item> items;
    };

    juce::Rectangle<int> cellBounds (int section, int column, int row, int span) const;

    std::vector<Section> sections;
    static constexpr int gap = 8, titleHeight = 22;
};

} // namespace ccb
