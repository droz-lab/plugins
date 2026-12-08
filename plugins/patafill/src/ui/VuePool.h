// Pool en haut de la fenetre : liste des sons (tag, genre, poids, exclusion, ecoute) et forme d'onde
// du son choisi, avec l'edition des coupes d'une boucle. Zone de depot pour WAV, AIFF, FLAC, MP3.
#pragma once

#include "../PluginProcessor.h"
#include "Commun.h"

namespace pf::ui
{
class LigneSon;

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

class VuePool final : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    VuePool (PluginProcessor& p, Selection& s);
    ~VuePool() override;

    void rafraichir();
    void paint (juce::Graphics& g) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { survol = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { survol = false; repaint(); }

    std::function<void (const juce::String&)> message;

private:
    void reconstruire();

    PluginProcessor& proc;
    Selection& selection;
    juce::Viewport defilement;
    juce::Component liste;
    std::vector<std::unique_ptr<LigneSon>> lignes;
    VueOnde onde;
    juce::TextButton ajouter { u8 ("Ajouter") }, vider { u8 ("Vider") }, usine { u8 ("Kit usine") };
    std::unique_ptr<juce::FileChooser> choix;
    bool survol = false;
};
} // namespace pf::ui
