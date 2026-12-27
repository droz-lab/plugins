// Droz Snare : explorateur de presets. Une colonne de categories (Snare, Heavy snare, Clap, Rim, Mes presets),
// la liste des presets de la categorie choisie. Un clic charge (le panneau reste ouvert pour comparer).
#pragma once

#include "vue/Commun.h"

namespace snare::vue
{
class PanneauPresets : public juce::Component, private juce::ListBoxModel
{
public:
    explicit PanneauPresets (Contexte& c);
    /** Relit la liste ; montre la categorie du preset en cours. */
    void ouvrir();
    void majListe();
    void paint (juce::Graphics& g) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress& k) override;
    std::function<void()> fermer;

private:
    int getNumRows() override { return (int) lignes.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void choisirCategorie (int c);

    Contexte& ctx;
    juce::TextButton categories[5];
    int categorie = 0;
    std::vector<int> lignes;            // indices dans listePresets()
    std::vector<InfoPreset> tous;
    int courant = -1; // preset en cours dans tous (calcule a chaque mise a jour, pas a chaque ligne dessinee)
    juce::ListBox boite { {}, this };
    juce::TextButton ok { "Fermer" };
};
} // namespace snare::vue
