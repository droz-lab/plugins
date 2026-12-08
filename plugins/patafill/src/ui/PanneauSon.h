// Reglages du son choisi (a droite) : pour chaque parametre, une valeur de base et une plage de random.
#pragma once

#include "../PluginProcessor.h"
#include "Commun.h"

namespace pf::ui
{
class PanneauSon final : public juce::Component
{
public:
    PanneauSon (PluginProcessor& p, Selection& s);
    void rafraichir();
    void paint (juce::Graphics& g) override;
    void resized() override;

    struct Champ
    {
        const char* nom;
        const char* aide;
        double mini, maxi, pas, defaut, centre;
        const char* suffixe;
        float echelle;               // valeur stockee = valeur du potard x echelle
        float& (*acces) (ReglagesSon&);
    };

private:
    void ecrire (size_t k);

    PluginProcessor& proc;
    Selection& selection;
    std::vector<Champ> champs;
    std::vector<std::unique_ptr<droz::ui::Knob>> potards;
    juce::ComboBox filtre;
    juce::TextButton ecouter { u8 ("Écouter") };
    bool miseAJour = false;
};
} // namespace pf::ui
