#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <array>
#include <memory>

/** La grille : 12 pistes x 16 pas de la mesure affichee, avec ses calques (variation, fill) et la tete de lecture.
    On y ecrit a la main : clic = poser / enlever, glisser vertical = velocite (Maj = probabilite),
    glisser horizontal = remplir la ligne, Ctrl + clic = roll, clic droit = effacer. */
class Grille final : public droz::ui::Visual
{
public:
    explicit Grille (PluginProcessor& p) : processor (p) {}

    void draw (juce::Graphics& g, juce::Rectangle<float> area, double seconds) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    /** Rang d'une piste a l'ecran (avec les espaces entre groupes), pour placer les boutons M et les cadenas. */
    static juce::Rectangle<int> ligne (juce::Rectangle<int> zone, int v);
    static constexpr int largeurNoms = 176, hauteurLigne = 28, espaceGroupe = 14;

    int mesureAffichee = 0; // 0..3 dans le cycle
    bool suivre = true;
    std::function<void()> surEdition; // l'interface coupe "Suivre" des qu'on ecrit

    /** Mesure du cycle montree (0..3) et partie editee (0 = A, 1 = B). */
    int mesureVue() const;
    int partieVue() const;

private:
    void calculer();
    juce::Rectangle<float> rectCase (juce::Rectangle<int> zone, int v, int s) const;
    bool caseSous (juce::Point<int> p, int& v, int& s) const;
    const dds::Pas& base (int partie, int v, int s) const { return (partie == 1 ? b : a).pistes[v].pas[s]; }

    PluginProcessor& processor;
    dds::Reglages vu {};
    uint32_t versionVue = 0;
    bool aCalculer = true;
    dds::Motif a, b;
    dds::Kit kit;

    // geste en cours
    enum class Geste { aucun, ajuster, peindre };
    Geste geste = Geste::aucun;
    int gv = -1, gs = -1, partieGeste = 0, valeurDepart = 100, yDepart = 0;
    bool bouge = false, ajout = true, proba = false;
    bool visite[16] {};
    int derniereVel = 100;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Grille)
};

/** Cadenas d'une piste : la piste garde ce qu'elle joue (mutation et style ne la touchent plus, ni variation ni fill). */
class Cadenas final : public juce::Button
{
public:
    Cadenas() : juce::Button ("verrou") {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

/** 16 memoires : case vide = ranger ; case pleine = rappeler (a la bascule) ; Maj + clic = ecraser ; clic droit = menu. */
class PadsMemoire final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PadsMemoire (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::Rectangle<float> pad (int i) const;

private:
    PluginProcessor& processor;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PadsMemoire)
};

/** Tout le contenu, dessine a sa taille de base puis mis a l'echelle d'un bloc par l'editeur. */
class Contenu final : public juce::Component, private juce::Timer
{
public:
    explicit Contenu (PluginProcessor&);
    ~Contenu() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

    std::function<void (int)> changerTaille;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void choisirValeur (const char* id, int valeur);
    juce::Rectangle<int> caseMesure (int i) const;
    void majBoutons();

    PluginProcessor& processor;
    droz::ui::LookAndFeel look;

    juce::ComboBox styleBox, formeBox, tailleBox;
    std::unique_ptr<ComboAttachment> styleAttachment, formeAttachment;

    std::array<juce::TextButton, 4> varBoutons, fillBoutons;
    std::array<std::unique_ptr<ButtonAttachment>, 4> varAttachments, fillAttachments;
    juce::ToggleButton suivre;

    Grille grille;
    std::array<juce::TextButton, dds::nbPistes> muets;
    std::array<Cadenas, dds::nbPistes> cadenas;
    juce::TextButton annulerB, retablirB, copierAB, copierBA, effacerB;
    PadsMemoire pads;
    std::array<juce::TextButton, 3> bascules;
    std::array<std::unique_ptr<ButtonAttachment>, dds::nbPistes> muetAttachments;

    std::array<juce::TextButton, 5> doses, intensites;
    juce::TextButton muterBouton;

    struct Potard
    {
        std::unique_ptr<droz::ui::Knob> knob;
        std::unique_ptr<SliderAttachment> attachment;
    };
    std::array<Potard, 8> potards;

    juce::ToggleButton fills, ecoute;
    std::unique_ptr<ButtonAttachment> fillsAttachment, ecouteAttachment;
    juce::ComboBox longueurFill;
    std::unique_ptr<ComboAttachment> longueurAttachment;
    juce::Slider canal { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    std::unique_ptr<SliderAttachment> canalAttachment;

    juce::TooltipWindow tooltips { this };
    int derniereMesure = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Contenu)
};

class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    PluginProcessor& processor;
    Contenu contenu;
    bool ready = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
