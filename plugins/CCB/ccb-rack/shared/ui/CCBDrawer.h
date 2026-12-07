#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBComponents.h"
#include <functional>
#include <vector>

namespace ccb
{

/** Tiroir "..." des reglages secondaires, commun a toute la suite CCB.
    Ferme par defaut, il glisse depuis la droite par-dessus l'ecran.

    Le plugin y ajoute ses lignes (addRow) ; le bas du tiroir est toujours le meme :
    Output, Bypass, puis RND + Amount. */
class CCBDrawer : public juce::Component
{
public:
    CCBDrawer (juce::AudioProcessorValueTreeState& state, juce::Colour accent,
               const juce::String& outputID, const juce::String& bypassID, const juce::String& amountID,
               const juce::String& amountTooltip, const juce::String& rndTooltip);

    /** Ajoute une ligne : les composants se partagent la largeur a parts egales. */
    void addRow (std::vector<juce::Component*> components, int height);
    /** Ajoute une ligne en indiquant la part de largeur de chacun (ex. { 2, 1 }). */
    void addRow (std::vector<juce::Component*> components, std::vector<int> weights, int height);

    void paint (juce::Graphics&) override;
    void resized() override;
    /** Fil lumineux qui relie un bouton RND a son Amount (slider lineaire, libelle de 18 px). */
    static void drawRndLink (juce::Graphics&, juce::Rectangle<int> rndBox, juce::Rectangle<int> amountBox, juce::Colour);
    void mouseDown (const juce::MouseEvent&) override {}   // ne laisse pas passer les clics vers l'ecran

    /** Hauteur necessaire pour tout afficher (controle de chevauchement). */
    int requiredHeight() const;

    int preferredWidth = 300;
    juce::String title = juce::String::fromUTF8 ("Réglages");

    CCBKnob output;
    CCBToggle bypass;
    juce::TextButton rnd { "RND" };
    CCBKnob amount;

private:
    struct Row
    {
        std::vector<juce::Component*> components;
        std::vector<int> weights;
        int height;
    };
    std::vector<Row> rows;
    juce::Colour accent;

    static constexpr int headerHeight = 38, gap = 6, outputRow = 84, rndRow = 40;
};

} // namespace ccb
