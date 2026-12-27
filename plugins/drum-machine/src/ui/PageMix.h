// Page Mix : une tranche par piste, les envois, les sorties, et ce que joue chaque groupe sur la mesure.
#pragma once

#include "Outils.h"

namespace ddm::ui
{
class Tranche : public juce::Component
{
public:
    Tranche (Contexte&, int numero);
    void rafraichir();
    void tic();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    const int piste;

private:
    juce::Rectangle<int> zoneCrete() const { return { getWidth() - 14, 30, 5, 150 }; }
    Contexte& c;
    juce::Slider niveau { juce::Slider::LinearVertical, juce::Slider::NoTextBox };
    MiniPotard pan, delai, reverb;
    Lettre muet { "M", "Muet" }, solo { "S", "Solo" };
    juce::ComboBox sortie;
    std::vector<std::unique_ptr<AttacheSlider>> liens;
    std::unique_ptr<AttacheBouton> lienMuet, lienSolo;
    float crete = 0.0f;
};

/** La derniere mesure jouee, un couloir par groupe. */
class VueMesure : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit VueMesure (Contexte& contexte) : c (contexte) { setTooltip (fr ("Ce que joue chaque groupe sur la mesure. La ligne orange est la tête de lecture.")); }
    void paint (juce::Graphics&) override;

private:
    Contexte& c;
};

class PageMix : public Page
{
public:
    explicit PageMix (Contexte&);
    void rafraichir() override;
    void tic() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    std::array<std::unique_ptr<Tranche>, nbPistes> tranches;
    VueMesure mesure;
    droz::ui::Knob retour { fr ("Retour"), fr ("Nombre de répétitions du délai"), " %" }, taille { "Taille", fr ("D'une petite pièce à un grand espace"), " %" },
        ton { "Ton", "Reverb sombre ou claire", " %" }, volume { "Volume", fr ("Niveau général"), " dB" };
    juce::ComboBox temps;
    juce::TextButton tout { "Une sortie" }, troisBus { "3 bus" };
    std::vector<std::unique_ptr<AttacheSlider>> liens;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lienTemps;
};
} // namespace ddm::ui
