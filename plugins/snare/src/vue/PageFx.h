// Droz Snare : l'onglet FX. La chaine d'effets de Patafill en ecrans (on attrape les points), dans l'ordre du
// signal sur deux rangees ; chaque module a son interrupteur (son nom, allume = orange) et sa poignee pour le
// deplacer. A droite : gain d'entree, fader de sortie, Reset.
#pragma once

#include "vue/Ecrans.h"
#include "vue/Pages.h"

namespace snare::vue
{
class PageFx : public juce::Component, private juce::Timer, private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit PageFx (Contexte& c);
    ~PageFx() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void majEtat();

private:
    /** Petite poignee (trois traits) : glisser un module vers une autre place. */
    struct Poignee : public juce::Component, public juce::SettableTooltipClient
    {
        std::function<void (juce::Point<int>)> glisse, lache;
        void paint (juce::Graphics& g) override;
        void mouseDrag (const juce::MouseEvent& e) override;
        void mouseUp (const juce::MouseEvent& e) override;
    };

    struct Module
    {
        int id = 0, largeur = 200;
        juce::Rectangle<int> zone;
        Inter marche;
        Poignee poignee;
        std::unique_ptr<Ecran> ecran;
        std::vector<std::unique_ptr<Potard>> potards;
        // Reverb : un second ecran (son EQ), echange par un bouton a cote du nom
        std::unique_ptr<Ecran> ecran2;
        std::unique_ptr<juce::TextButton> bascule;
        std::unique_ptr<Inter> marche2;
        bool vue2 = false;
        Module (const juce::String& nom, const juce::String& aide) : marche (nom, aide) {}
    };

    Module& module (fx::Module id, const char* nom, const char* idMarche, int largeur, std::unique_ptr<Ecran> ecran);
    void potard (Module& m, const char* id, const char* nom, const char* aide, const char* suffixe = "");
    void placerModules();
    void montrerVue2 (Module&, bool);
    int moduleSous (juce::Point<int> p) const;
    void deplacer (int id, int cible);
    void timerCallback() override;
    /** Toucher un reglage d'un module eteint (ecran, potard, molette) l'allume : on entend tout de suite. */
    void parameterChanged (const juce::String& id, float) override;
    bool enReset = false;

    Contexte& ctx;
    fx::Mesures mesuresLocales; // si l'hote n'en fournit pas (autre plugin qui affiche la vue)
    fx::Mesures& mesures;
    std::vector<std::unique_ptr<Module>> modules; // indice = fx::Module, puis le limiteur
    std::unique_ptr<Ecran> fader;
    Potard entree { fr ("Entrée"), fr ("Gain d'entrée de la chaîne FX, avant tous les modules."), " dB" };
    juce::TextButton reset { "Reset" };
    Potard pitchMaster { "Pitch master",
                         fr ("Pitch master : décale le pitch de TOUS les layers (SYNTH compris), de -24 à +24 demi-tons. "
                             "Ce n'est pas un effet sur le son fini : chaque layer est joué plus grave ou plus aigu (plus long "
                             "ou plus court). Les frontières, fondus et courbes restent à leur place. Double-clic : 0."),
                         " st" };
    juce::Rectangle<int> zoneSortie, zoneDepart;
    fx::Ordre ordreAffiche = 0;
    int cible = -1;
};
} // namespace snare::vue
