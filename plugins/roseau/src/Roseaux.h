#pragma once

#include <droz/ui.h>

#include <array>
#include <vector>

/** Les deux roseaux de l'ecran : un vrai roseau d'herbier (NOTES.md, « Le roseau ») et son reflet. Le souffle les eclaire
    en montant de la base au plumet ; ils s'ecartent ou se redressent avec le tangage. Dans le silence ils restent
    visibles, et rien ne se redessine. */
class Roseaux final : public juce::Component
{
public:
    Roseaux();

    /** A appeler trente fois par seconde, sur le fil de l'interface. souffle 0..1, tangage -1..1. */
    void rafraichir (float souffle, float tangage);
    void paint (juce::Graphics&) override;
    void resized() override { largeurFaite = 0; }

    static constexpr int largeur = 288; // la place d'un roseau, le balancement compris, a la taille de base

private:
    juce::Rectangle<int> cote (bool droite) const;
    void preparer (int large, int haut);
    void colorer();

    juce::Image planche; // telle que livree : rouge = clarte, vert = part de plumet, bleu = opacite
    juce::Image couleur; // a la taille de l'ecran
    std::vector<juce::uint8> clarte, plumet, opacite;
    int largeurFaite = 0;

    static constexpr size_t retard = 12; // le souffle met 0,4 s a monter
    std::array<float, retard + 1> montee {}; // [0] = maintenant, a la base
    float penche = 0.0f, pencheFait = 0.0f;
    bool bouge = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Roseaux)
};
