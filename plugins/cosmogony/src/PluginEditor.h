#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <array>
#include <functional>
#include <memory>

// Habillage repris du Drum Sequencer (couleurs, boutons, curseurs, cases, points « i »).
// Hors de droz::ui pour l'instant, comme dans le Drum Sequencer : a proposer dans l'habillage commun (PR commun:).
namespace cosmoui
{
/** Bouton au style du Drum Sequencer : gris quand il est allume, texte en capitales. */
class Bouton : public juce::TextButton
{
public:
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::Colour fondOn { 0xff4a525b }, bordOn { 0xffc9ced3 }, texteOn { juce::Colours::white };
    juce::Colour texteOff { 0xffeceff1 }, bordOff { 0xff3a4047 };
};

/** Curseur du Drum Sequencer : piste epaisse, valeur en couleur, poignee ronde. */
class Curseur final : public juce::Slider
{
public:
    Curseur() : juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox) {}
    void paint (juce::Graphics&) override;
    juce::Colour couleur { 0xffff5b1f };
};

/** Point « i » d'un panneau : son aide au survol, ou dans une bulle au clic. */
class PointInfo final : public juce::Component, public juce::SettableTooltipClient
{
public:
    PointInfo() { setRepaintsOnMouseActivity (true); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
};

/** Rangee de cases (tonique, quantification, intensite...) liee a un parametre : clic = choisir. */
class Cases final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Cases (PluginProcessor& p, const char* id, juce::StringArray noms, int premier, bool escalier)
        : processor (p), parametre (id), libelles (std::move (noms)), base (premier), enEscalier (escalier) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    int valeur() const;
    juce::Colour couleur { 0xffffa43a };

private:
    juce::Rectangle<float> caseN (int i) const;
    PluginProcessor& processor;
    const char* parametre;
    juce::StringArray libelles;
    int base;
    bool enEscalier;
};

/** Les 16 snapshots en 4 x 4, comme les memoires du Drum Sequencer. */
class PadsSnapshots final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PadsSnapshots (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void (int, bool garder)> clic;

private:
    juce::Rectangle<float> pad (int i) const;
    PluginProcessor& processor;
};

/** Les 8 grilles : clic = celle qui jouera (a la fin de la grille en cours). */
class ChoixGrilles final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ChoixGrilles (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::array<cosmo::Grille, cosmo::nbGrilles> grilles {};

private:
    juce::Rectangle<float> caseN (int i) const;
    PluginProcessor& processor;
};

/** La grille qui joue, au temps : une case par mesure (8 par rangee), divisee en 2, 3 ou 4 au besoin. Un accord qui dure
    plusieurs cases est un seul bloc (tenu) ; un accord rejoue a chaque mesure fait des blocs separes. Clic sur une case :
    son menu (accord, tenu, rejouer, vide, division, mesures). Clic sur + : une mesure de plus, sans limite. */
class PasGrille final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PasGrille (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    std::array<cosmo::Grille, cosmo::nbGrilles> grilles {};
    int grille = 0;
    int page = 0; // rangee du haut affichee (8 mesures par rangee, 2 rangees visibles)

private:
    static constexpr int parRangee = 8, rangees = 2;
    juce::Rectangle<float> caseMesure (int b) const; // b relatif a la page
    void menu (int mesure, int division, int k);
    void envoyer();
    PluginProcessor& processor;
};

/** Bouton cadenas d'un bus (verrou). */
class Cadenas final : public juce::Button
{
public:
    Cadenas() : juce::Button ("cadenas") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

/** Le journal du live en entier : ce qui est tombe et quand, a copier ou vider. */
class PanneauJournal final : public juce::Component
{
public:
    explicit PanneauJournal (PluginProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void rafraichir();
    std::function<void()> fermer;

private:
    PluginProcessor& processor;
    Bouton copier, vider, fermerB;
    juce::TextEditor liste;
};
} // namespace cosmoui

/** Tout le contenu, dessine a la taille de base et mis a l'echelle par l'editeur. */
class Contenu final : public juce::Component, private juce::Timer
{
public:
    explicit Contenu (PluginProcessor&);
    ~Contenu() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using Bouton = cosmoui::Bouton;
    PluginProcessor& processor;
    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction

    // Barre du haut
    cosmoui::Cases quantif;
    Bouton liveB, ecoutentB, journalB; // « Qui ecoute » remplace le bouton Launchpad (mis de cote le 12/12)
    // Boson vu par l'interface : qui ecoute (presences), voyant orbites liees
    droz::boson::Lien bosonUI;
    uint32_t curseurBoson = 0;
    droz::boson::Presences presences;
    droz::ui::VoyantBoson voyant;
    juce::String texteEcoutent;
    void montrerEcoutent();
    // Galaxies (pages de snapshots) et dossier de live
    juce::ComboBox galaxyBox;
    uint32_t versionGalaxiesVue = 0xffffffffu;
    void remplirGalaxies();
    void choixGalaxy();
    void menuLive();
    void demanderNom (const juce::String& titre, const juce::String& defaut, std::function<void (juce::String)> suite);
    std::unique_ptr<juce::AlertWindow> fenetreNom;
    std::unique_ptr<juce::FileChooser> choixDossier;
    // Tonalite
    cosmoui::Cases tonique;
    juce::ComboBox mode, transposition;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeA, transpoA;
    // Drop (nom de l'univers : Nova pour l'impact)
    Bouton dropB, annulerB;
    juce::ComboBox montee, respiration;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> monteeA, respirationA;
    cosmoui::Cases intensite;
    // Energie, geste, bus
    cosmoui::Curseur energie;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> energieA;
    Bouton recB, effacerB;
    juce::ComboBox longueurGeste;
    std::array<cosmoui::Cadenas, droz::boson::nbBus> verrous;
    std::array<cosmoui::Curseur, droz::boson::nbBus> curseursBus;
    // Snapshots (Constellation)
    cosmoui::PadsSnapshots pads;
    juce::ComboBox fondu;
    Bouton avecTonalite, avecPartie;
    // Partie et journal
    juce::ComboBox typePartie;
    juce::TextEditor nomPartie;
    Bouton lancerPartie, renommerB;
    cosmoui::PanneauJournal panneauJournal;
    // Grilles d'accords
    cosmoui::ChoixGrilles choixGrilles;
    cosmoui::PasGrille pasGrille;
    Bouton saisieB, sortieB, effacerGrilleB;
    juce::ComboBox dureeSaisie;
    uint32_t versionGrillesVue = 0xffffffffu;
    // Generation par le moteur de Compost
    Bouton genererB, quatreSonsB;
    juce::ComboBox styleCompost, nbAccords;
    cosmoui::Curseur surprise;
    juce::String messageCompost;
    uint64_t graine = 1;
    std::shared_ptr<std::atomic<bool>> vivant = std::make_shared<std::atomic<bool>> (true);
    void generer();
    uint32_t versionJournalVue = 0xffffffffu;
    juce::StringArray dernieres;

    std::array<cosmoui::PointInfo, 7> infos;
    juce::String etat;
    juce::TooltipWindow tooltips { this };

    void envoyerBus (int b, bool verrou, float valeur);
    void clicSnapshot (int i, bool garder);
    void timerCallback() override;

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
    bool ready = false; // vrai une fois la taille gardee restauree

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
