#pragma once

#include "PluginProcessor.h"
#include "ui/Animations.h"
#include "ui/Ecrans.h"
#include "ui/VueBreak.h"
#include "ui/VueLanes.h"
#include "ui/VuePool.h"
#include "ui/Visite.h"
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

/** Poignee de deplacement d'un module de la page Effets (trois traits, a droite du titre). */
class PoigneeModule final : public juce::Component, public juce::SettableTooltipClient
{
public:
    PoigneeModule()
    {
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        setTooltip (juce::String::fromUTF8 ("Glisser pour déplacer ce module dans la chaîne (le signal va de gauche à droite, "
                                            "rangée du haut puis rangée du bas)."));
    }
    std::function<void (juce::Point<int>)> glisse, lache;
    void paint (juce::Graphics& g) override
    {
        g.setColour (pf::look::colours::text.withAlpha (isMouseOverOrDragging() ? 0.8f : 0.35f));
        const auto r = getLocalBounds().toFloat().reduced (4.0f, 6.0f);
        for (int i = 0; i < 3; ++i)
            g.fillRect (r.getX(), r.getY() + static_cast<float> (i) * r.getHeight() * 0.5f - 0.5f, r.getWidth(), 1.2f);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (glisse)
            glisse (e.getEventRelativeTo (getParentComponent()).getPosition());
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (lache && e.mouseWasDraggedSinceMouseDown())
            lache (e.getEventRelativeTo (getParentComponent()).getPosition());
    }
};

/** Petit de (preset au hasard). */
class BoutonDe final : public juce::Button
{
public:
    BoutonDe() : juce::Button ("De") {}
    void paintButton (juce::Graphics& g, bool survol, bool bas) override
    {
        const auto r = getLocalBounds().toFloat().reduced (3.0f);
        g.setColour (pf::look::colours::accent.withAlpha (survol || bas ? 0.25f : 0.0f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 4.0f);
        pf::ui::dessinerDe (g, r, survol ? pf::look::colours::text : pf::look::colours::accent);
    }
};

/** Disquette : enregistrer le preset courant d'un clic. */
class BoutonDisquette final : public juce::Button
{
public:
    BoutonDisquette() : juce::Button ("Enregistrer") {}
    void paintButton (juce::Graphics& g, bool survol, bool bas) override
    {
        g.setColour (pf::look::colours::accent.withAlpha (survol || bas ? 0.25f : 0.0f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 4.0f);
        const auto col = survol ? pf::look::colours::text : pf::look::colours::accent;
        auto r = getLocalBounds().toFloat().reduced (5.0f);
        r = r.withSizeKeepingCentre (std::min (r.getWidth(), r.getHeight()), std::min (r.getWidth(), r.getHeight()));
        const float u = r.getWidth();
        juce::Path corps; // coin haut droit coupe
        corps.startNewSubPath (r.getX(), r.getY());
        corps.lineTo (r.getRight() - 0.22f * u, r.getY());
        corps.lineTo (r.getRight(), r.getY() + 0.22f * u);
        corps.lineTo (r.getRight(), r.getBottom());
        corps.lineTo (r.getX(), r.getBottom());
        corps.closeSubPath();
        g.setColour (col);
        g.strokePath (corps, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved));
        // Volet metallique en haut, etiquette en bas.
        g.fillRect (juce::Rectangle<float> (r.getX() + 0.22f * u, r.getY(), 0.46f * u, 0.3f * u));
        g.drawRoundedRectangle (juce::Rectangle<float> (r.getX() + 0.16f * u, r.getY() + 0.52f * u, 0.68f * u, 0.48f * u), 1.0f, 1.2f);
    }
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
class Contenu final : public juce::Component, public juce::DragAndDropContainer, private juce::Timer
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
        int id = 0;        // pf::Module (nbModules = limiteur, toujours le dernier)
        int largeur = 240; // largeur souhaitee ; la rangee l'etire pour remplir la page
        std::unique_ptr<PoigneeModule> poignee;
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
    Module& module (const char* titre, const char* idMarche, juce::Colour teinte, int largeur, std::unique_ptr<pf::ui::Ecran> ecran);
    void placerModules();
    int moduleSous (juce::Point<int> p) const;
    pf::ui::Arc& arc (Module& m, const char* id, const char* nom, const char* aide, bool bipolaire = false);
    void majEtats();
    void montrer (const juce::String& m);
    // Presets : liste (usine puis utilisateur), menu, precedent / suivant, au hasard.
    struct EntreePreset
    {
        juce::String nom;
        int usine = -1; // index d'usine, sinon fichier
        juce::File fichier;
        juce::String dossier; // categorie d'usine ou sous-dossier de l'utilisateur ("A/B"), vide a la racine
    };
    std::vector<EntreePreset> listePresets() const;
    bool estCourant (const EntreePreset& e) const;
    void enregistrerSous();
    void enregistrerVite();
    void nouveauDossier();
    void chargerEntree (const EntreePreset& e);
    void menuPresets();
    void presetVoisin (int sens);
    void presetAuHasard();
    void apresPreset();

    PluginProcessor& proc;
    pf::ui::Selection selection;
    Page pagePool, pageFill, pageEffets;
    juce::TextButton ongletPool { "Pool" }, ongletFill { "Fill" }, ongletEffets { "FX" };
    pf::ui::VuePool pool;
    pf::ui::VueBreak vueBreak;
    pf::ui::VueLanes lanes;

    juce::TextButton generer { "Generate" }, ecouter { pf::ui::u8 ("Écouter") }, muter { "Mutate" }, verrou { "Lock" };
    juce::TextButton annuler { "<" }, refaire { ">" };
    juce::ToggleButton queue { "Queue" }, boutonAnimations { "Animations" };
    // Gestionnaire de presets, en haut a droite (symetrique des onglets).
    juce::TextButton presetPrec { "<" }, presetSuiv { ">" }, presetNom { "Init" };
    BoutonDe presetDe;
    BoutonDisquette presetSauver;
    // Visite guidee (premiere ouverture, puis le bouton ?).
    pf::ui::Visite visite;
    juce::TextButton aide { "?" };
    bool visiteAFaire = false;
    void preparerVisite();
    juce::TextEditor seed;
    juce::ComboBox mode;
    BoutonGlisser glisser { proc };
    std::unique_ptr<AttacheBouton> attacheVerrou;
    std::vector<std::unique_ptr<AttacheListe>> attachesListes;

    // Generation : formes et couleurs differentes (pad, arcs, rail, segments).
    pf::ui::PadXY pad;
    pf::ui::Arc ratchets, mutation;
    pf::ui::Rail swing;
    juce::ComboBox grille, longueur, ratchetMax, sonsMax;
    pf::ui::Arc pitchKit;
    juce::ToggleButton genPitch { "Pitch" }, genSerre { "Tightness" }, genHaas { "Haas" };
    std::vector<std::unique_ptr<AttacheBouton>> attachesGen;

    std::vector<std::unique_ptr<Module>> modules;
    std::unique_ptr<pf::ui::FaderSortie> fader;
    std::unique_ptr<pf::ui::Arc> gainEntree;
    int cibleDeplacement = -1;
    juce::Rectangle<int> zoneSortie;
    // Module tire : son image suit la souris (comme dans CCB Rack).
    juce::ImageComponent fantome;
    juce::Point<int> prise;
    std::unique_ptr<pf::ui::Arc> chaos;
    juce::TextButton hasard { "Random" }, depart { "Reset" };

    pf::ui::Animations animations { proc };
    std::unique_ptr<juce::FileChooser> choix;
    juce::Image fond;
    juce::String message;
    int messageAge = 0;
    int versionPool = -1;
    std::uint64_t signatureFill = 0;
    float padVu[3] { -1.0f, -1.0f, -1.0f }; // densite, complexite, sons max : le pad regenere en direct
    std::uint32_t seedAffichee = 0xffffffffu;
    int phaseBleu = 0;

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
