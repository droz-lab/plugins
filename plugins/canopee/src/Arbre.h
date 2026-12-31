#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <juce_dsp/juce_dsp.h>

#include <functional>

/** Un arbre de l'ecran : une vraie branche d'herbier (NOTES.md, « Les arbres »), eclairee par ce que son effet ajoute au
    son. Le grave en bas, l'aigu en haut ; la voie gauche a gauche, la droite a droite. Dose a zero, ou silence : elle
    reste visible, et rien ne se redessine. */
class Arbre final : public juce::Component
{
public:
    Arbre (PluginProcessor&, int rang); // dans l'ordre du signal : canopee::Prises::Arbre

    /** A appeler trente fois par seconde, sur le fil de l'interface. */
    void rafraichir();
    void paint (juce::Graphics&) override;
    void resized() override { largeurFaite = 0; }
    void mouseDown (const juce::MouseEvent&) override { if (quandClic) quandClic(); }
    std::function<void()> quandClic;

private:
    void ecouter();
    void preparer (int largeur, int hauteur);
    void colorer();

    PluginProcessor& processor;
    const int rang;
    juce::Image planche;                   // telle que livree : clarte et opacite
    juce::Image couleur;                   // a la taille de l'ecran
    std::vector<juce::uint8> clarte, opacite;
    int largeurFaite = 0;
    bool bouge = true;

    static constexpr int bandes = 14, ordre = 12, taille = 1 << ordre;
    static_assert (taille == PluginProcessor::tailleEcoute);
    juce::dsp::FFT fft { ordre };
    juce::dsp::WindowingFunction<float> fenetre { (size_t) taille, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, 2 * taille> calcul {};
    std::array<std::array<float, bandes>, 2> niveaux {};
    std::uint32_t teteVue = 0;
    const int decalage; // chaque arbre analyse son son un tic sur deux, pas tous le meme
    int tics = 0;
    int ticsSansSon = 1000; // depuis combien de tics l'hote n'a rien envoye

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Arbre)
};
