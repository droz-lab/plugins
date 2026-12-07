#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include "CCBComponents.h"
#include "CCBDrawer.h"
#include "CCBKnobRow.h"
#include "CCBModeIcons.h"
#include "CCBScreen.h"
#include "CCBValueReadout.h"
#include "util/Randomizer.h"
#include "util/WindowSize.h"
#include <atomic>
#include <functional>
#include <vector>

namespace ccb
{

/** Gabarit commun a tous les plugins CCB ("panneau de module").

        +--------------------------------------------------------------+
        | CCB // NOM   sous-titre      [icones de mode]  [extra]  [...] |  en-tete
        | +----------------------------------------------------------+ |
        | |                                                   [RND]  | |
        | |                 grand ecran interactif                   | |  ~2/3
        | |                                              [tiroir ->] | |
        | +----------------------------------------------------------+ |
        |        VALEUR NEON           VALEUR NEON  (optionnel)         |
        | [ pot ][ pot ][ pot ][ pot ][ pot ][ pot ]   (6 au maximum)   |
        | pied de page (latence, frequence, aides)                      |
        +--------------------------------------------------------------+

    Taille de base unique 1000 x 600 (ratio 5:3), dessinee puis mise a l'echelle
    d'un bloc par CCBModuleEditor. Chaque plugin derive de cette classe
    (TapePanel, FilterPanel...) : le panneau est autonome (il ne connait que
    l'AudioProcessorValueTreeState et sa brique DSP) et pourra etre affiche tel
    quel dans le futur CCB Rack. */
class CCBModuleLayout : public juce::Component
{
public:
    static constexpr int baseWidth = uiBaseWidth, baseHeight = uiBaseHeight;

    struct Info
    {
        juce::String name;        // "TAPE"
        juce::String subtitle;    // "magnetic memory unit"
        juce::Colour accent;
        juce::String version;     // "0.1.0"
    };

    struct Context
    {
        juce::AudioProcessorValueTreeState& state;
        juce::String outputID, bypassID;
        juce::String rndAmountID = "ccb_rndAmount";
        std::atomic<bool>* drawerOpen = nullptr;     // memorise l'ouverture du tiroir (optionnel)
        std::function<double()> hostRate;            // pour le pied de page (optionnel)
        std::function<int()> latency;                // idem
        /** CCB Rack : intensite 0..1 du module (Amount), pour que l'ecran montre le son reel. */
        std::function<float()> intensity;
        /** CCB Rack : remplace le Mix du module par un autre reglage (Amount du Filter et de
            la Tape, qui n'ont pas de melange sec / traite dans le rack). Vide = Mix normal. */
        juce::String mixID, mixName, mixTooltip;
    };

    CCBModuleLayout (const Info&, const Context&, const juce::String& amountTooltip, const juce::String& rndTooltip);
    ~CCBModuleLayout() override;

    //==========================================================================
    // Assemblage (dans le constructeur du panneau)
    void setScreen (juce::Component& screen);
    void setModeIcons (juce::Component& icons, int width);
    /** Petit element a gauche des icones (ex. All Buttons de CCB Comp). */
    void addHeaderItem (juce::Component& item, int width);
    /** Valeur neon cliquable dans la bande sous l'ecran (2 a 4 conseillees). */
    void addReadout (CCBValueReadout& readout, int width = 300);

    /** Optionnel : remplace la rangee de 6 potards par une zone de reglages plus
        haute (sections de CCB Reverb...). Elle occupe le bas de la facade, l'ecran
        raccourcit d'autant. Sans appel, le gabarit est inchange. */
    void setControlArea (juce::Component& area, int height);
    /** Optionnel : sans tiroir (bouton "..." et petit RND de l'ecran caches), quand
        Output / Bypass / RND sont deja en facade. */
    void setDrawerEnabled (bool enabled);
    bool isDrawerEnabled() const noexcept { return drawerEnabled; }

    /** A appeler une fois tout ajoute : le tiroir connait alors son contenu. */
    void finishLayout();

    //==========================================================================
    /** Appele ~30 fois par seconde par l'editeur : textes, etats des potards... */
    virtual void tick();
    /** Texte du pied de page (en plus de latence / frequence). */
    virtual juce::String footerHints() const;

    /** Tirage RND (bouton du tiroir et petit bouton de l'ecran). */
    virtual void randomize();

    //==========================================================================
    // Outils de test et de capture
    void setDrawerOpenImmediately (bool open);
    bool isDrawerOpen() const noexcept { return drawerGoal; }
    /** Fait avancer l'ecran sans boucle de messages. */
    virtual void advanceScreen (float seconds);
    /** Liste les chevauchements entre elements de facade (vide = mise en page saine). */
    juce::StringArray findLayoutProblems() const;
    juce::Component* getScreen() const noexcept { return screen; }

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

    /** Relie un bouton RND a son Amount (slider) par un fil lumineux : meme tirage. */
    void addRndLink (juce::Component& rndButton, juce::Component& amountSlider);
    /** Dessine ce fil entre deux rectangles (coordonnees du composant qui dessine). */
    static void drawRndLink (juce::Graphics&, juce::Rectangle<int> rndBox, juce::Rectangle<int> amountBox, juce::Colour);

    CCBKnobRow knobRow;
    CCBDrawer drawer;
    juce::TextButton screenRnd { "RND" };
    Randomizer randomizer;

protected:
    /** Titre "CCB // NOM" (surchargeable : franges RVB de Crush...). */
    virtual void paintTitle (juce::Graphics&, juce::Rectangle<float> ccbArea, juce::Rectangle<float> nameArea);
    /** Texte courant du pied de page (pour un panneau qui dessine sa propre facade). */
    const juce::String& getFooter() const noexcept { return footer; }

    Info info;
    Context context;
    juce::Random rng;

private:
    void layoutDrawer();
    juce::Rectangle<int> screenArea() const;
    int controlTop() const;
    juce::Rectangle<int> drawerArea() const;
    juce::Rectangle<float> titleNameArea() const;
    std::vector<std::pair<juce::Component::SafePointer<juce::Component>, juce::Component::SafePointer<juce::Component>>> rndLinks;
    void computeHeaderTexts();

    juce::Component* screen = nullptr;
    juce::Component* modeIcons = nullptr;
    int modeIconsWidth = 0;
    juce::Component* controlArea = nullptr;
    int controlHeight = 0;
    bool drawerEnabled = true;
    std::vector<std::pair<juce::Component*, int>> headerItems;
    std::vector<std::pair<CCBValueReadout*, int>> readouts;

    CCBDrawerButton drawerButton;
    juce::Component drawerHolder;
    float drawerPos = 0.0f;
    bool drawerGoal = false;

    juce::String footer;
    juce::Rectangle<float> subtitleArea, versionArea;
    bool showSubtitle = true, showVersion = true;
};

//==============================================================================
/** Editeur de plugin commun : affiche un panneau de module, le met a l'echelle
    (ratio fixe, redimensionnable de 60 % a 250 %), memorise la taille. */
class CCBModuleEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    CCBModuleEditor (juce::AudioProcessor&, std::unique_ptr<CCBModuleLayout> panel,
                     std::atomic<int>& uiWidth, std::atomic<int>& uiHeight);
    ~CCBModuleEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

    CCBModuleLayout& getPanel() noexcept { return *panel; }

    /** Pour les captures : un pas d'animation complet (tiroir + ecran), sans boucle de messages. */
    void step (float seconds);

private:
    void timerCallback() override;

    CCBLookAndFeel lnf;
    std::unique_ptr<CCBModuleLayout> panel;
    std::atomic<int>& uiWidth;
    std::atomic<int>& uiHeight;
    bool ready = false;
    juce::TooltipWindow tooltips { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBModuleEditor)
};

} // namespace ccb
