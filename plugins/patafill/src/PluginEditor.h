#pragma once

#include "PluginProcessor.h"
#include "ui/Ecrans.h"
#include "ui/VueBreak.h"
#include "ui/VueLanes.h"
#include "ui/VuePool.h"
#include "ui/Widgets.h"

#include "ui/Patafora.h"

/** Bouton a glisser dans l'arrangement : bounce du break (rendu en WAV) puis glisser-deposer du fichier. */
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

/** Une page de la fenetre (Pool, Fill, Effets) : transparente, elle dessine ses cadres par-dessus le ciel etoile. */
class Page final : public juce::Component
{
public:
    Page() { setInterceptsMouseClicks (false, true); }
    std::function<void (juce::Graphics&)> dessin;
    void paint (juce::Graphics& g) override
    {
        if (dessin)
            dessin (g);
    }
};

/** Contenu de la fenetre, dessine a sa taille de base puis mis a l'echelle (ratio fixe).
    En haut, trois onglets : Pool (tous les sons), Fill (le break, la generation, les sons du fill) et Effets. */
class Contenu final : public juce::Component, private juce::Timer
{
public:
    static constexpr int largeur = 1400, hauteur = 880;

    explicit Contenu (PluginProcessor& p);
    ~Contenu() override;
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    using AttacheBouton = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using AttacheListe = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    /** Un module de la chaine master : interrupteur, ecran, potards en arc, dans la couleur du module. */
    struct Module
    {
        juce::Colour teinte;
        std::unique_ptr<juce::ToggleButton> marche;
        std::unique_ptr<AttacheBouton> attache;
        std::unique_ptr<pf::ui::Ecran> ecran;
        std::vector<std::unique_ptr<pf::ui::Arc>> arcs;
        juce::Rectangle<int> zone;
        int hautEcran = 0;
    };

    void timerCallback() override;
    void liste (juce::Component& parent, juce::ComboBox& cb, const char* id, const char* aide);
    void montrerPage (int p);
    void dessinerFill (juce::Graphics& g);
    void dessinerEffets (juce::Graphics& g);
    Module& module (const char* titre, const char* idMarche, juce::Colour teinte, std::unique_ptr<pf::ui::Ecran> ecran);
    pf::ui::Arc& arc (Module& m, const char* id, const char* nom, const char* aide, bool bipolaire = false);
    void majEtats();
    void montrer (const juce::String& m);

    PluginProcessor& proc;
    pf::ui::Selection selection;
    Page pagePool, pageFill, pageEffets;
    juce::TextButton ongletPool { "Pool" }, ongletFill { "Fill" }, ongletEffets { "Effets" };
    pf::ui::VuePool pool;
    pf::ui::VueBreak vueBreak;
    pf::ui::VueLanes lanes;

    juce::TextButton generer { "Generate" }, ecouter { pf::ui::u8 ("Écouter") }, muter { "Mutate" }, verrou { "Lock" };
    juce::TextButton annuler { "<" }, refaire { ">" }, sauver { "Sauver" }, charger { "Charger" };
    juce::ToggleButton queue { "Queue" }, avecPool { "Avec le pool" };
    juce::TextEditor seed;
    juce::ComboBox mode;
    BoutonGlisser glisser { proc };
    std::unique_ptr<AttacheBouton> attacheVerrou;
    std::vector<std::unique_ptr<AttacheListe>> attachesListes;

    // Generation : formes et couleurs differentes (pad, arcs, rail, segments).
    pf::ui::PadXY pad;
    pf::ui::Arc ratchets, velocite, mutation;
    pf::ui::Rail swing;
    pf::ui::Segments grille, longueur, ratchetMax;

    std::vector<std::unique_ptr<Module>> modules;
    std::unique_ptr<pf::ui::FaderSortie> fader;
    juce::Rectangle<int> zoneSortie;

    std::unique_ptr<juce::FileChooser> choix;
    juce::Image fond;
    juce::String message;
    int messageAge = 0;
    int versionPool = -1;
    std::uint64_t signatureFill = 0;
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
