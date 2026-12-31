#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <juce_dsp/juce_dsp.h>

/** La plante d'un role : une vraie planche d'herbier, preparee une fois pour toutes (NOTES.md, « La plante »).
    L'image porte trois mesures par point : rouge = clarte de la planche, bleu = forme (opacite), vert = partie de la
    plante. Folioles de gauche 0 a 104, de droite 120 a 224 (huit par paire, de haut en bas), tige 240, rhizome 244,
    graine 248. Une autre plante se branche en ajoutant son image et sa ligne dans planteDuRole. */
struct ImageDePlante
{
    const void* png;
    int octets;
    int paires;       // nombre de paires de folioles, donc de bandes de frequence
    const char* nom;  // UTF-8
    const char* source;
};
const ImageDePlante& planteDuRole (humus::Role) noexcept;

/** Le visuel, au centre : la plante est l'analyseur. Chaque paire de folioles est une bande de frequence, le grave pres
    des racines, l'aigu a la pointe ; le cote gauche ecoute la voie gauche, le droit la droite. La graine s'eclaire a
    chaque note. Au repos la plante reste visible, et rien ne se redessine tant que rien ne bouge. */
class Plante final : public juce::Component
{
public:
    explicit Plante (PluginProcessor&);
    ~Plante() override;

    /** A appeler trente fois par seconde, sur le fil de l'interface. */
    void rafraichir();
    void paint (juce::Graphics&) override;
    void resized() override { largeurFaite = 0; }

    static constexpr int pairesMax = 14;

private:
    void ecouter();
    void preparer (int largeur, int hauteur);
    void colorer (juce::Rectangle<int> zone);

    PluginProcessor& processor;
    const ImageDePlante* plante = nullptr;
    juce::Image planche;                 // telle que livree
    juce::Image forme, couleur;          // a la taille de l'ecran : les mesures, puis l'image coloree
    juce::Array<juce::uint8> parties;
    int largeurFaite = 0;
    juce::Rectangle<int> feuillage, zoneGraine; // en points de l'image : le reste ne change jamais
    bool feuillesBougent = true, graineBouge = true;

    static constexpr int ordre = 12, taille = 1 << ordre;
    static_assert (taille == PluginProcessor::tailleEcoute);
    juce::dsp::FFT fft { ordre };
    juce::dsp::WindowingFunction<float> fenetre { (size_t) taille, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, 2 * taille> calcul {};
    std::array<std::array<float, pairesMax>, 2> niveaux {};
    float graine = 0.0f;
    std::uint32_t notesVues = 0, teteVue = 0;
    int ticsSansSon = 1000; // depuis combien de tics l'hote n'a rien envoye

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Plante)
};
