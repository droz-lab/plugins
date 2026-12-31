#pragma once

#include "Arbre.h"
#include "PluginProcessor.h"

#include <droz/boutons.h>
#include <droz/ui.h>

#include <functional>
#include <initializer_list>

/** Un point qui s'allume en orange quand quelque chose joue, et le mot qui dit quoi. */
class Temoin final : public juce::Component
{
public:
    Temoin() { setInterceptsMouseClicks (false, false); }
    void montrer (const juce::String& mot, float lueur);
    void paint (juce::Graphics&) override;

private:
    juce::String mot;
    float lueur = 0.0f;
};

/** La grille des presets : une colonne par famille de Compost, du plus lent au plus rapide. Elle reste ouverte tant qu'on essaie. */
class Grille final : public juce::Component
{
public:
    explicit Grille (PluginProcessor&);
    void rafraichir();
    void paint (juce::Graphics&) override;
    void resized() override;
    static int hauteur();

private:
    struct Case final : public juce::TextButton
    {
        void paintButton (juce::Graphics&, bool survol, bool appui) override;
        int tempo = 0;
    };
    PluginProcessor& processor;
    juce::OwnedArray<Case> cases;
    juce::TextButton fermer { "Fermer" };
    int montre = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Grille)
};

class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Trente fois par seconde : les arbres, les temoins, le nom du preset. */
    void rafraichir();

    static constexpr int largeurBase = 1200, hauteurBase = 800;

private:
    /** Tout le contenu, dessine a la taille de base et mis a l'echelle de la fenetre (ratio fixe). */
    struct Contenu final : public juce::Component
    {
        void paint (juce::Graphics&) override;
        struct Libelle { juce::Rectangle<int> zone; juce::String texte; bool titre; };
        juce::Array<Libelle> libelles;
        juce::Array<juce::Rectangle<int>> filets;
        juce::Component* roles = nullptr;
        int role = -1; // celui dont le trait est epais
    };
    struct Reglage { const char* id; const char* nom; const char* bulle; const char* suffixe; };
    droz::ui::Knob* potard (juce::Rectangle<int> zone, const Reglage&);
    void rangee (juce::Rectangle<int> zone, std::initializer_list<Reglage>);
    droz::ui::Boutons* boutons (juce::Rectangle<int> zone, const char* id, const juce::StringArray& noms, const juce::StringArray& bulles);
    /** Le nom, puis ce que c'est, plus discret. */
    void titre (int x, int y, const char* nom, const char* metier);

    void timerCallback() override { rafraichir(); }
    void voisin (int sens);

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    Contenu contenu;
    juce::OwnedArray<Arbre> arbres;
    juce::OwnedArray<droz::ui::Knob> potards;
    juce::OwnedArray<droz::ui::Boutons> choix;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> liens;
    Temoin kick, montee;
    juce::TextButton presetAvant { "<" }, presetNom, presetApres { ">" }, revenir { "Avant" };
    Grille grille;
    int tics = 0;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
