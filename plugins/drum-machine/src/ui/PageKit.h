// Page Kit : la facade facon 808. Seize tuiles rangees par groupe, et les macros du kit.
#pragma once

#include "Outils.h"

namespace ddm::ui
{
class Tuile : public juce::Component, public juce::SettableTooltipClient
{
public:
    Tuile (Contexte& contexte, int numero);
    void rafraichir();
    /** Vrai s'il a refait l'onde (une ou deux par image suffisent). */
    bool majOnde();
    void tic();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    const int piste;
    std::function<void (int, juce::Point<int>, bool)> onGlisse; // piste, place dans la page, lache

private:
    juce::Rectangle<int> zoneOnde() const { return { 8, 46, getWidth() - 16, 34 }; }
    juce::Rectangle<int> zonePas() const { return { 8, 83, getWidth() - 16, 10 }; }

    Contexte& c;
    Onde onde;
    uint64_t vue = 0;
    uint32_t frappesVues = 0;
    float eclat = 0.0f;
    int pasVu = -2;
    bool glisse = false;
    Lettre muet { "M", fr ("Muet") }, solo { "S", fr ("Solo : n'entendre que les pistes en solo") };
    Defileur son;
    std::array<MiniPotard, nbMacros> potards;
    juce::Slider niveau { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    std::vector<std::unique_ptr<AttacheSlider>> liens;
    std::unique_ptr<AttacheBouton> lienMuet, lienSolo;
};

class PageKit : public Page
{
public:
    explicit PageKit (Contexte&);
    void rafraichir() override;
    void tic() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override { placer(); }
    void mouseUp (const juce::MouseEvent&) override;

private:
    struct Place { int piste; juce::Rectangle<int> r; }; // piste -1 = la case libre
    void placer();
    juce::Rectangle<int> caseN (int n) const;
    void menuGroupe (int groupe);
    void menuAjout();

    std::array<std::unique_ptr<Tuile>, nbPistes> tuiles;
    std::vector<Place> places;
    struct Bandeau { int groupe; juce::Rectangle<int> r; bool suite; };
    std::vector<Bandeau> bandeaux;
    int glissee = -1, cible = -1;
    int tour = 0;

    struct Macro { const char* id; const char* nom; const char* aide; };
    static const std::array<Macro, 10>& macros();
    std::array<std::unique_ptr<droz::ui::Knob>, 10> knobs;
    std::vector<std::unique_ptr<AttacheSlider>> liens;
};
} // namespace ddm::ui
