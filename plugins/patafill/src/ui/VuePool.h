// Page Pool : tous les sons, en cartes avec leur forme d'onde (ecoute, tag, type, poids, exclusion, coupes, retrait).
// L'editeur de coupes d'une boucle (VueOnde) s'ouvre par-dessus les cartes.
#pragma once

#include "../PluginProcessor.h"
#include "Controles.h"

namespace pf::ui
{

class VueOnde final : public juce::Component, public juce::SettableTooltipClient
{
public:
    VueOnde (PluginProcessor& p, Selection& s);
    void rafraichir();
    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

    juce::TextButton fermer { "Fermer" };

private:
    juce::Rectangle<int> zoneOnde() const;
    float xDe (int echantillon) const;
    int echantillonDe (float x) const;
    int coupeProche (float x) const;
    void calculerOnde();

    PluginProcessor& proc;
    Selection& selection;
    int index = -1, longueur = 0, genre = 0;
    juce::String nom;
    std::vector<float> mini, maxi;
    std::vector<int> coupes;
    int glisse = -1;
    bool modifie = false;

    juce::Slider sensibilite { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::TextButton redecouper { u8 ("Redécouper") };
};

class CarteSon;

/** Page Pool : chaque son en carte, avec sa vraie forme d'onde. Ecouter, choisir le tag, le type, le poids,
    l'exclure, ouvrir une boucle pour regler ses coupes, le retirer. Zone de depot pour WAV, AIFF, FLAC, MP3. */
class VuePool final : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    VuePool (PluginProcessor& p, Selection& s);
    ~VuePool() override;

    void rafraichir();
    /** Sons joues par le fill courant (pastille cyan sur leur carte). */
    void marquerFill (const std::vector<bool>& dansFill);
    void paint (juce::Graphics& g) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { survol = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { survol = false; repaint(); }

    /** Ouvre l'editeur de coupes de la boucle `index` par-dessus les cartes. */
    void ouvrirOnde (int index);
    /** Fait defiler jusqu'au son choisi. */
    void montrerSon (int index);

    std::function<void (const juce::String&)> message;

private:
    void reconstruire();

    PluginProcessor& proc;
    Selection& selection;
    juce::Viewport defilement;
    juce::Component liste;
    std::vector<std::unique_ptr<CarteSon>> cartes;
    VueOnde onde;
    juce::TextButton ajouter { u8 ("Ajouter") }, vider { u8 ("Vider") }, usine { u8 ("Kit usine") };
    std::unique_ptr<juce::FileChooser> choix;
    bool survol = false;
};
} // namespace pf::ui
