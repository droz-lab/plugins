#pragma once

#include "PluginProcessor.h"
#include "Roseaux.h"

#include <droz/boutons.h>
#include <droz/fenetre.h>
#include <droz/ui.h>

#include <array>
#include <initializer_list>

/** La colonne d'air : le souffle nait au milieu et s'en va vers les deux roseaux. L'instant present en orange. Dessous,
    ce que le plugin comprend des gestes : le roulis (et le temps de glisse qu'il donne) et le tangage. */
class EcranSouffle final : public juce::Component
{
public:
    explicit EcranSouffle (PluginProcessor& p) : processor (p) { setInterceptsMouseClicks (false, false); }

    /** A appeler trente fois par seconde, sur le fil de l'interface. */
    void rafraichir();
    void paint (juce::Graphics&) override;

private:
    PluginProcessor& processor;
    std::array<float, 90> trace {}; // trois secondes, [0] = maintenant
    float roulis = 0.0f, tangage = 0.0f, glisse = 0.0f;
    int message = -1; // 0 : rien, 1 : attend le souffle, 2 : sans souffle
};

class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Trente fois par seconde : les roseaux et la colonne d'air. */
    void rafraichir();

    static constexpr int largeurBase = PluginProcessor::largeurDeBase, hauteurBase = PluginProcessor::hauteurDeBase;

private:
    static constexpr int nombreDePages = 2;

    /** Tout le contenu, dessine a la taille de base et mis a l'echelle de la fenetre (ratio fixe). */
    struct Contenu final : public juce::Component
    {
        void paint (juce::Graphics&) override;
        struct Libelle { juce::Rectangle<int> zone; juce::String texte; bool titre; int page; };
        juce::Array<Libelle> libelles;
        juce::String aide;
        int page = 0;
    };
    struct Reglage { const char* id; const char* nom; const char* bulle; const char* suffixe; };

    void rangee (int page, int colonne, int y, std::initializer_list<Reglage>);
    void boutons (int page, juce::Rectangle<int> zone, const char* id, const juce::StringArray& noms, const juce::StringArray& bulles);
    /** Le nom, puis ce que c'est, plus discret. */
    void titre (int page, int colonne, int colonnes, int y, const char* nom, const char* precision);
    void montrerPage (int page);
    void timerCallback() override
    {
        if (isShowing())
            rafraichir();
    }

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    Contenu contenu;
    Roseaux roseaux;
    EcranSouffle ecran;
    juce::OwnedArray<juce::TextButton> onglets;
    juce::OwnedArray<droz::ui::Knob> potards;
    juce::OwnedArray<droz::ui::Boutons> choix;
    std::array<juce::Array<juce::Component*>, (size_t) nombreDePages> parPage; // ce qui se montre avec chaque page
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> liens;
    juce::TextButton garder;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles
    droz::ui::FenetreHote hote { *this }; // tient dans l'ecran, espace = lecture de Live

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
