#pragma once

#include "Arbre.h"
#include "PluginProcessor.h"

#include <droz/boutons.h>
#include <droz/fenetre.h>
#include <droz/ui.h>

#include <functional>
#include <initializer_list>
#include <memory>
#include <vector>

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

/** Les seize pas du bouleau. Un clic sur Droit ou Galop part de ce motif et passe en Libre. */
class SeizePas final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit SeizePas (PluginProcessor&);
    void rafraichir();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    int motif() const;
    int pasSous (juce::Point<int>) const;
    void ecrire (int pas);
    PluginProcessor& processor;
    int montre = -1, ici = -1;
    bool allumer = true;
};

/** « Tenir » : l'effet a fond tant que la souris appuie. Orange quand il joue, aussi depuis un controleur. */
class Tenir final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Tenir (juce::RangedAudioParameter&);
    ~Tenir() override { lacher(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { lacher(); }
    void visibilityChanged() override { if (! isVisible()) lacher(); }

private:
    void lacher();
    juce::RangedAudioParameter& parametre;
    bool allume = false, tenu = false;
    juce::ParameterAttachment lien; // declare en dernier : son rappel redessine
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
        struct Libelle { juce::Rectangle<int> zone; juce::String texte; bool titre; int mode = 0, arbre = -1; bool centre = false; };
        juce::Array<Libelle> libelles;
        juce::Array<juce::Rectangle<int>> filets;
        juce::Component* roles = nullptr;
        int role = -1; // celui dont le trait est epais
        int mode = 0, arbre = -1; // ce qui se montre
        bool voit (int m, int a) const noexcept { return (m == 0 || m == mode) && (a < 0 || a == arbre); }
    };
    struct Reglage { const char* id; const char* nom; const char* bulle; const char* suffixe; };
    droz::ui::Knob* potard (juce::Rectangle<int> zone, const Reglage&);
    void rangee (juce::Rectangle<int> zone, std::initializer_list<Reglage>);
    droz::ui::Boutons* boutons (juce::Rectangle<int> zone, const char* id, const juce::StringArray& noms, const juce::StringArray& bulles);
    enum Mode { partout, piste, mix };
    /** Le nom, puis ce que c'est, plus discret. */
    void titre (int x, int y, const char* nom, const char* metier, int largeur);
    /** Un controle qui ne se montre que dans un mode, ou quand son arbre est choisi. `si` : une condition de plus. */
    template <typename T>
    T* montrerSi (T* c, int mode, int arbre = -1, std::function<bool()> si = {})
    {
        places.push_back ({ c, mode, arbre, std::move (si) });
        return c;
    }
    void placer();
    void choisir (int arbre);

    void timerCallback() override { rafraichir(); }
    void voisin (int sens);

    struct Montre { juce::Component* controle; int mode, arbre; std::function<bool()> si; };
    std::vector<Montre> places;
    int arbreChoisi = canopee::Prises::hetre;

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    Contenu contenu;
    juce::OwnedArray<Arbre> arbres;
    juce::OwnedArray<droz::ui::Knob> potards;
    juce::OwnedArray<droz::ui::Boutons> choix;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> liens;
    juce::OwnedArray<Tenir> tenirs;
    SeizePas seizePas;
    Temoin kick, montee;
    juce::TextButton grave { juce::String::fromUTF8 ("Grave protégé") }, compense { juce::String::fromUTF8 ("Volume compensé") }, relacher { juce::String::fromUTF8 ("Tout relâcher") };
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> interrupteurs;
    juce::TextButton presetAvant { "<" }, presetNom, presetApres { ">" }, revenir { "Avant" };
    Grille grille;
    int tics = 0;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles
    droz::ui::FenetreHote hote { *this }; // tient dans l'ecran, espace = lecture de Live

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
