// Droz Snare : les 7 tuiles de layer (toujours visibles en bas) et la tuile d'export WAV.
#pragma once

#include "vue/Pages.h"

namespace snare::vue
{
class TuileLayer : public juce::Component,
                   public juce::FileDragAndDropTarget,
                   public juce::DragAndDropTarget,
                   public juce::SettableTooltipClient,
                   private juce::Timer
{
public:
    TuileLayer (Contexte& c, int index);
    void majEtat();
    void paint (juce::Graphics& g) override;
    void paintOverChildren (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

    bool isInterestedInFileDrag (const juce::StringArray&) override { return k < nbSamples; }
    void fileDragEnter (const juce::StringArray&, int, int) override { setSurvol (true); }
    void fileDragExit (const juce::StringArray&) override { setSurvol (false); }
    void filesDropped (const juce::StringArray& f, int, int) override;
    bool isInterestedInDragSource (const SourceDetails& d) override;
    void itemDragEnter (const SourceDetails& d) override;
    void itemDragMove (const SourceDetails& d) override;
    void itemDragExit (const SourceDetails&) override;
    void itemDropped (const SourceDetails& d) override;

    std::function<void()> geste;

private:
    void setSurvol (bool s)
    {
        survolDepot = s;
        repaint();
    }
    void timerCallback() override;
    void menuClicDroit();
    /** Ecoute du layer seul (clic sur sa forme d'onde). */
    void ecouter();
    /** Bulle de valeur (volume en dB, pan) au survol ou pendant le geste. */
    struct Survol final : public juce::MouseListener
    {
        std::function<void()> f;
        void mouseEnter (const juce::MouseEvent&) override { f(); }
        void mouseExit (const juce::MouseEvent&) override { f(); }
        void mouseUp (const juce::MouseEvent&) override { f(); }
    } survolReglage;
    juce::Rectangle<int> zoneOnde;
    double finEcoute = 0.0;          // ms (horloge du systeme) : la forme d'onde s'allume jusque-la
    bool glisseLayer = false, ctrlVu = false; // une tuile glissee passe dessus ; Ctrl tenu (dupliquer)
    juce::Point<int> posGlisse;
    Contexte& ctx;
    const int k;
    void menuSons();
    void survoler (bool oui);
    juce::Slider volume { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::Slider pan { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
    std::unique_ptr<SliderAtt> volAtt, panAtt;
    juce::Rectangle<int> pastille, zoneNom;   // rond de couleur (on / off), nom du son (menu des sons)
    Icone prec { Icone::Forme::precedent, fr ("Son précédent du même dossier") },
        suiv { Icone::Forme::suivant, fr ("Son suivant du même dossier") };
    Inter mute { "M", fr ("Coupe ce layer.") }, solo { "S", fr ("N'écoute que les layers en solo.") };
    Icone verrou { Icone::Forme::cadenas, fr ("Verrou : les dés ne touchent pas à ce layer.") },
        de { Icone::Forme::de, fr ("Tire ce layer au hasard (un sample de la Bibliothèque).") };
    bool survolDepot = false, glisse = false;
};

/** Tuile d'export : glisser vers Ableton (WAV 24 bits, effets et queue compris, sans silence au debut),
    ou sur un layer pour le reechantillonner ; clic = enregistrer sous. */
class TuileExport : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit TuileExport (Contexte& c);
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    Contexte& ctx;
    bool glisse = false, survolSouris = false;
    std::unique_ptr<juce::FileChooser> choix;
    void mouseEnter (const juce::MouseEvent&) override { survolSouris = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { survolSouris = false; repaint(); }
};
} // namespace snare::vue
