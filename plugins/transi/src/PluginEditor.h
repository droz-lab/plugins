#pragma once

#include <droz/ui.h>

#include "PluginProcessor.h"
#include "vue/Detail.h"
#include "vue/Lanes.h"

/** La regle du haut : tout le son, la tete de lecture, la zone d'ecoute et la ligne centrale. */
class Regle final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Regle (transi::vue::Contexte& contexte);
    void paint (juce::Graphics& g) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    std::function<void()> zoneChangee;
    double tete = -1;

private:
    bool surCentre (juce::Point<float> s) const;
    transi::vue::Contexte& ctx;
    enum class Geste { aucun, centre, tete, zone } geste = Geste::aucun;
    double depart = 0;
};

/** Le rendu en WAV : a glisser dans l'hote, ou clic pour l'enregistrer. */
class BoutonWav final : public juce::TextButton
{
public:
    BoutonWav() : juce::TextButton ("WAV") {}
    std::function<void()> glisser;
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.getDistanceFromDragStart() > 6 && ! std::exchange (parti, true))
            glisser();
    }
    void mouseDown (const juce::MouseEvent& e) override { parti = false; juce::TextButton::mouseDown (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (parti) setState (buttonNormal); else juce::TextButton::mouseUp (e); }

private:
    bool parti = false;
};

/** En bas a droite : le poids du patch (une note jouee en direct, mesure au dernier calcul) et ce que le plugin prend en ce moment. */
class Jauge final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Jauge();
    void paint (juce::Graphics& g) override;
    void montrer (int nouveauPatch, int nouveauCpu);
    int patch = -1, cpu = 0; // en %, patch < 0 : pas encore mesure
};

/** Tous les gestes, par-dessus la fenetre. Un clic la ferme. */
class PageAide final : public juce::Component
{
public:
    void paint (juce::Graphics& g) override;
    void mouseUp (const juce::MouseEvent&) override { setVisible (false); }
};

class PluginEditor final : public juce::AudioProcessorEditor,
                           public juce::DragAndDropContainer,
                           public juce::FileDragAndDropTarget,
                           private juce::AsyncUpdater,
                           private juce::Timer
{
public:
    static constexpr int largeurMin = 1110; // en dessous, la barre du haut ne tient plus
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress& k) override;
    bool isInterestedInFileDrag (const juce::StringArray& f) override;
    void fileDragMove (const juce::StringArray&, int x, int y) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray& f, int x, int y) override;

    /** Remet l'ecran d'accord avec l'etat tout de suite (tests, captures). */
    void actualiser() { triggerAsyncUpdate(); handleUpdateNowIfNeeded(); }
    transi::vue::ListeLanes& lanes() noexcept { return liste; }
    transi::vue::Contexte& contexte() noexcept { return ctx; }
    transi::vue::Detail& panneau() noexcept { return detail; }
    /** Ce que demande un fichier depose : sampler ou audio. */
    juce::PopupMenu menuDepot (const juce::File& f, int uid, double u);

private:
    void handleAsyncUpdate() override;
    void timerCallback() override;
    void barre();
    void jouer();
    void outil (bool crayon);
    void dire (const juce::String& t);
    void charger (const juce::File& f, int uid);
    void charger (const juce::File& f, int uid, transi::Type t, double u);
    double placeDepot (int x) const;
    juce::File ecrireWav();
    juce::String signatureLanes() const, signatureDetail() const;
    transi::vue::Rangee* sous (int x, int y) const;

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree
    droz::ui::LookAndFeel look;
    transi::vue::Contexte ctx;

    using Icone = droz::ui::BoutonIcone;
    juce::TextButton retour, bJouer, bBoucle { "Boucle" }, bVarier, bAutomations { "Automations" }, bSources { "Sources" };
    juce::ComboBox duree, grille, presets;
    Icone points { Icone::Icone::selection }, crayon { Icone::Icone::crayon }, de { Icone::Icone::de, "Tout varier" }, annuler { Icone::Icone::annuler }, retablir { Icone::Icone::retablir }, aide { Icone::Icone::aide };
    juce::Slider dose { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::SliderParameterAttachment doseLiee;
    BoutonWav wav;
    Regle regle;
    transi::vue::ListeLanes liste;
    juce::Viewport pile;
    transi::vue::Detail detail;
    PageAide page;
    Jauge jauge;
    juce::uint32 blocsVus = 0, dateBlocs = 0;
    int tours = 0;
    std::unique_ptr<juce::FileChooser> choix;

    juce::String sLanes, sDetail, message;
    juce::uint32 finMessage = 0;
    int version = -1, rendu = 0, aMontrer = -100, aRenommer = -100;
    double tempo = 0, tete = -1;
    bool enAttente = false, calcul = false, jouait = false;
    transi::Courbe pressePapiers;
    juce::Rectangle<int> zDoseTexte, zInfos, zLabels[3];

    juce::TooltipWindow tooltips { this };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
