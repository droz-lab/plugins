#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "core/Pattern.h"

class CCBShaperProcessor;

namespace shaper
{

/** En-tete de CCB Shaper : STORE, EDIT et les 8 slots.

    - STORE puis un numero : range la zone d'edition dans ce slot (ecrase, annulable).
    - Clic sur un slot plein : le recharge dans la zone d'edition (on entend l'edition).
    - EDIT : on entend la zone d'edition. Le parametre automatisable "Pattern"
      (Edition, 1..8) choisit ce qu'on entend dans le morceau ; le slot entendu s'allume.
    - Chaque slot montre en miniature la courbe rangee dedans (vide = rien).
    - Clic droit sur un slot : rappeler / vider. */
class SlotBar : public juce::Component
{
public:
    explicit SlotBar (CCBShaperProcessor&);

    void update();
    void resized() override;

    bool isStoreArmed() const noexcept { return storeArmed; }
    /** Clic sur un slot (1..8) : range si STORE est arme, sinon rappelle. */
    void slotClicked (int slot);

    static constexpr int preferredWidth = 64 + 6 + 52 + 10 + 8 * 54;

private:
    struct Thumb : public juce::Component, public juce::SettableTooltipClient
    {
        Thumb (SlotBar& o, int i) : owner (o), index (i) { setRepaintsOnMouseActivity (true); }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        SlotBar& owner;
        int index;
    };

    void showMenu (int slot);

    CCBShaperProcessor& proc;
    juce::TextButton store { "STORE" }, editButton;
    juce::OwnedArray<Thumb> thumbs;
    bool storeArmed = false;
    int shownActive = -1, shownVersion = -1;
    float shownPlayhead = -2.0f;
};

} // namespace shaper
