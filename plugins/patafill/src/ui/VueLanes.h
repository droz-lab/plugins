// Lanes de la page Fill : une lane par son joue dans le fill courant (8 au plus), dans la couleur de ses coups
// sur le break. Reglages graphiques du son : enveloppe, filtre (coupe-bas / coupe-haut), pitch, volume, poids.
// Chaque reglage a une base et une plage de hasard (clic droit glisse ou Alt), tiree a chaque generation.
#pragma once

#include "../PluginProcessor.h"
#include "Controles.h"

namespace pf::ui
{
class LaneSon;

class VueLanes final : public juce::Component
{
public:
    VueLanes (PluginProcessor& p, Selection& s);
    ~VueLanes() override;

    /** Sons du fill (dans l'ordre des lanes). Reconstruit les lanes si la liste change. */
    void definirLanes (const std::vector<int>& sons);
    /** Le pool a change : reglages relus. */
    void rafraichir();
    void paint (juce::Graphics& g) override;
    void resized() override;

    struct Colonnes
    {
        juce::Range<int> c[10];
    };
    static Colonnes colonnes (int largeur);

private:
    PluginProcessor& proc;
    Selection& selection;
    std::vector<int> sons;
    std::vector<std::unique_ptr<LaneSon>> lanes;
    juce::TextButton plus { "+" };
    void menuPlus();

public:
    std::function<void (const juce::String&)> message;
};
} // namespace pf::ui
