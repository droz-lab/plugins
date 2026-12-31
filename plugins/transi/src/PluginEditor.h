#pragma once

#include <droz/ui.h>

#include "PluginProcessor.h"
#include "vue/Detail.h"
#include "vue/Lanes.h"
#include "vue/Navigateur.h"
#include "vue/Samples.h"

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
    bool surRepere (juce::Point<float> s) const; // le depart de la note MIDI
    double colle (double u, const juce::ModifierKeys& k) const;
    void partir (double u); // tete de lecture et depart, pendant un geste
    transi::vue::Contexte& ctx;
    enum class Geste { aucun, centre, tete, repere, zone } geste = Geste::aucun;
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

/** Un message pose juste sous le bouton qu'on vient de cliquer, la ou l'on regarde. Un clic, ou quelques secondes, l'enleve. */
class Annonce final : public juce::Component, private juce::Timer
{
public:
    void montrer (juce::Rectangle<int> bouton, const juce::String& t); // place dans le parent
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
    juce::String texte;

private:
    void timerCallback() override { stopTimer(); setVisible (false); }
};

/** La dose du random, 0 a 150 %. Elle colle un peu a 100 %. Au-dela du trait de 100 %, la zone sauvage, d'une autre couleur. */
class JaugeDose final : public juce::Slider
{
public:
    JaugeDose() : juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox) {}
    void paint (juce::Graphics& g) override;
    double snapValue (double v, DragMode d) override { return d != notDragging && std::abs (v - 1.0) < .07 ? 1.0 : v; }
};

/** Le Pitch general, en demi-tons pleins. Maj : reglage fin. */
class PotardPitch final : public juce::Slider
{
public:
    PotardPitch() : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxRight) {}
    void mouseDown (const juce::MouseEvent& e) override { base = getValue(); juce::Slider::mouseDown (e); }
    double snapValue (double v, DragMode d) override
    {
        if (d == notDragging)
            return v;
        return juce::ModifierKeys::currentModifiers.isShiftDown() ? std::round ((base + (v - base) * .1) * 100) / 100 : std::round (v);
    }

    /** Un cran : un demi-ton, un dixieme avec Maj. */
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& d) override
    {
        if (d.isInertial || e.mods.isAnyMouseButtonDown())
            return;
        cumul += (std::abs (d.deltaX) > std::abs (d.deltaY) ? -d.deltaX : d.deltaY) * (d.isReversed ? -1.0f : 1.0f); // Mac : Maj + molette defile de cote
        if (std::abs (cumul) < .15f)
            return;
        const double sens = std::exchange (cumul, 0.0f) > 0 ? 1.0 : -1.0;
        setValue (e.mods.isShiftDown() ? std::round (getValue() * 10 + sens) / 10 : std::round (getValue()) + sens, juce::sendNotificationSync);
        if (onDragEnd)
            onDragEnd();
    }

private:
    float cumul = 0;
    double base = 0;
};

/** La pile des lanes : elle recoit aussi les samples glisses depuis la bibliotheque. */
class Pile final : public juce::Viewport, public juce::DragAndDropTarget
{
public:
    std::function<bool (const juce::var&)> veut;
    std::function<void (juce::Point<int>)> survol; // dans la pile
    std::function<void()> sortie;
    std::function<void (const juce::var&, juce::Point<int>)> lache;
    bool isInterestedInDragSource (const SourceDetails& d) override { return veut (d.description); }
    void itemDragMove (const SourceDetails& d) override { survol (d.localPosition); }
    void itemDragExit (const SourceDetails&) override { sortie(); }
    void itemDropped (const SourceDetails& d) override { lache (d.description, d.localPosition); }
};

class PluginEditor final : public juce::AudioProcessorEditor,
                           public juce::DragAndDropContainer,
                           public juce::FileDragAndDropTarget,
                           private juce::AsyncUpdater,
                           private juce::Timer
{
public:
    static constexpr int largeurMin = 1250; // en dessous, la barre du haut ne tient plus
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
    transi::vue::Navigateur& navigateur() noexcept { return biblio; }
    transi::vue::Samples& bibliothequeSons() noexcept { return sons; }
    transi::vue::Saisie& saisie() noexcept { return nommer; }
    const Annonce& annonce() const noexcept { return bulle; }
    /** "Verrouiller les pitchs". */
    void verrouiller (bool oui);
    bool chargerPreset (const transi::Bibliotheque::Fiche& f);
    /** Pose un son dans une lane, ou dans une de plus (uid 0). */
    bool poser (const transi::Echantillon& s, int uid, transi::Type t, double u);
    /** Un clic n'importe ou : les fenetres ouvertes se ferment, sauf s'il est dedans. */
    void mouseDown (const juce::MouseEvent& e) override;
    void ouvrirSamples (bool oui);
    /** Un son lache sur la fenetre : dans la lane audio visee, dans le module Granulaire ou Noise du bas, sinon dans une lane audio de plus. */
    void deposer (const transi::Echantillon& s, int x, int y);

private:
    void handleAsyncUpdate() override;
    void timerCallback() override;
    void barre();
    void jouer();
    void outil (bool crayon);
    void dire (const juce::String& t);
    void charger (const juce::File& f, int uid);
    void recevoir (const juce::File& f); // un preset, ou un preset d'automation
    void ouvrirNavigateur (bool oui);
    void exporter();
    void survoler (int x, int y);
    void dragOperationStarted (const juce::DragAndDropTarget::SourceDetails&) override { sons.effacer (true); }
    void dragOperationEnded (const juce::DragAndDropTarget::SourceDetails&) override { sons.effacer (false); }
    double placeDepot (int x) const;
    juce::File ecrireWav();
    juce::String signatureLanes() const, signatureDetail() const;
    transi::vue::Rangee* sous (int x, int y) const;

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree
    droz::ui::LookAndFeel look;
    transi::vue::Contexte ctx;

    using Icone = droz::ui::BoutonIcone;
    juce::TextButton retour, bJouer, bBoucle { "Boucle" }, bVarier, bAutomations { "Automations" }, bSources { "Sources" }, nomPreset, avant { "<" }, apres { ">" }, bVerrou { "Verrou" };
    juce::ComboBox duree, grille;
    PotardPitch hauteur;
    Icone points { Icone::Icone::selection }, crayon { Icone::Icone::crayon }, samples { Icone::Icone::samples }, rayons { Icone::Icone::bibliotheque }, de { Icone::Icone::de, "Tout varier" }, annuler { Icone::Icone::annuler }, retablir { Icone::Icone::retablir }, aide { Icone::Icone::aide };
    JaugeDose dose;
    BoutonWav wav;
    Regle regle;
    transi::vue::ListeLanes liste;
    Pile pile;
    transi::vue::Detail detail;
    PageAide page;
    transi::vue::Navigateur biblio;
    transi::vue::Samples sons;
    transi::vue::Saisie nommer;
    Annonce bulle;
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
    juce::Rectangle<int> zDoseTexte, zInfos, zLabels[3], zTon;

    juce::TooltipWindow tooltips { this };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
