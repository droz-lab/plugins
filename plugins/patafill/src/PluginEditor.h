#pragma once

#include "PluginProcessor.h"
#include "ui/PanneauSon.h"
#include "ui/VueGrille.h"
#include "ui/VuePool.h"

#include "ui/Patafora.h"

/** Bouton a glisser dans l'arrangement : rend le fill en WAV puis lance le glisser-deposer du fichier. */
class BoutonGlisser final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BoutonGlisser (PluginProcessor& p);
    void paint (juce::Graphics& g) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    bool queue = true;
    std::function<void (const juce::String&)> message;

private:
    PluginProcessor& proc;
    bool enCours = false;
};

/** Contenu de la fenetre, dessine a sa taille de base puis mis a l'echelle (ratio fixe). */
class Contenu final : public juce::Component, private juce::Timer
{
public:
    static constexpr int largeur = 1400, hauteur = 880;

    explicit Contenu (PluginProcessor& p);
    ~Contenu() override;
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    using Attache = juce::AudioProcessorValueTreeState::SliderAttachment;
    using AttacheBouton = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using AttacheListe = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct Module
    {
        juce::String titre;
        std::unique_ptr<juce::ToggleButton> marche;
        std::unique_ptr<AttacheBouton> attache;
        std::vector<pf::look::Knob*> potards;
        juce::Rectangle<int> zone;
    };

    void timerCallback() override;
    pf::look::Knob& potard (const char* id, const char* nom, const char* aide, const char* suffixe = "", bool petit = false);
    void liste (juce::ComboBox& cb, const char* id, const char* aide);
    void module (const char* titre, const char* idMarche, std::vector<pf::look::Knob*> potards);
    void majEtats();
    void montrer (const juce::String& m);

    PluginProcessor& proc;
    pf::ui::Selection selection;
    pf::ui::VuePool pool;
    pf::ui::VueGrille grille;
    pf::ui::PanneauSon panneauSon;

    juce::TextButton generer { "Generate" }, ecouter { pf::ui::u8 ("Écouter") }, muter { "Mutate" }, verrou { "Lock" };
    juce::TextButton annuler { "<" }, refaire { ">" }, sauver { "Sauver" }, charger { "Charger" };
    juce::ToggleButton queue { "Queue" }, avecPool { "Avec le pool" };
    juce::TextEditor seed;
    juce::ComboBox mode, grilleChoix, longueur, ratchetMax;
    BoutonGlisser glisser { proc };
    std::unique_ptr<AttacheBouton> attacheVerrou;
    std::vector<std::unique_ptr<AttacheListe>> attachesListes;

    std::vector<std::unique_ptr<pf::look::Knob>> potards;
    std::vector<std::unique_ptr<Attache>> attaches;
    std::vector<pf::look::Knob*> generation;
    pf::look::Knob* mixGlobal = nullptr;
    pf::look::Knob* sortieGlobale = nullptr;
    std::vector<Module> modules;
    juce::Rectangle<int> zoneGeneration, zoneMaster, zoneGlobal;

    std::unique_ptr<juce::FileChooser> choix;
    juce::Image fond;
    juce::String message;
    int messageAge = 0;
    int versionPool = -1;
    std::uint32_t seedAffichee = 0xffffffffu;

    friend class PluginEditor;
};

class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    PluginProcessor& processor;
    bool ready = false;
    pf::look::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    Contenu contenu { processor };
    juce::TooltipWindow tooltips { this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
