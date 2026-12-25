// Les deux bandes sous la bibliotheque de sons : les derniers sons essayes, et les seize pistes ou les poser.
#pragma once

#include "Outils.h"

namespace ddm::ui
{
/** Une etoile de favori : pleine, ou en contour. */
void dessinerEtoile (juce::Graphics& g, juce::Rectangle<float> r, bool pleine, juce::Colour c);
/** La couleur d'une famille de sons, la meme que sur la carte. */
juce::Colour teinteMachine (Machine m);

/** Les seize pistes, rangees comme sur la page Kit : les huit principales, puis les huit autres. */
class BandePistes : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BandePistes (Contexte& contexte);
    /** La case sous un point, -1 = aucune. */
    int caseSous (juce::Point<int> p) const;
    void viser (int laCase) { if (laCase != visee) { visee = laCase; repaint(); } }
    std::function<void (int)> onPiste;
    void tic();
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<int> rCase (int k) const;
    Contexte& c;
    int visee = -1;
    std::array<uint32_t, nbPistes> frappes {};
    std::array<float, nbPistes> eclats {};
};

/** Les derniers sons : une pastille par son, les epingles d'abord, puis du plus recent au plus ancien. */
class BandeFil : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BandeFil (Contexte& contexte);
    std::function<void (int)> onJouer;                                              // numero dans le fil
    std::function<void (const Passage&, const juce::MouseEvent&, bool)> onPorter;   // glisse vers une piste ; vrai : lache
    std::function<void (const Passage&)> onAimer;
    std::function<bool (const Passage&)> favori;
    void menu();
    void tic();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override { survoler (sous (e.getPosition())); }
    void mouseExit (const juce::MouseEvent&) override { survoler (-1); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    static constexpr int gauche = 124, colonnes = 6;

private:
    std::vector<int> ordre() const; // numeros dans le fil, dans l'ordre affiche
    juce::Rectangle<int> pastille (int rang) const; // rang : 0 = la premiere visible
    int sous (juce::Point<int>) const; // numero dans le fil, -1 = rien
    void survoler (int i) { if (i != survol) { survol = i; repaint(); } }
    Contexte& c;
    Defileur titre;
    Passage tenu;
    bool glisse = false;
    int survol = -1, defile = 0; // defile : colonnes passees
    float reste = 0.0f;
    uint32_t vue = 0;
    juce::String cleVue; // le son du moment deja amene en vue
};
} // namespace ddm::ui
