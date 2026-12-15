#pragma once

#include "PluginProcessor.h"

#include <droz/pad_derive.h>
#include <droz/ui.h>

/** Liste des quartiers, dans l'ordre du pad (depuis le haut, sens des aiguilles d'une montre) : pastille, nom,
    dosage, reglage en cours, barre. On la modifie : glisser une ligne la deplace, + la duplique, x la supprime. */
class ListeQuartiers final : public juce::Component, public juce::TooltipClient
{
public:
    derive::Config cfg = derive::Config::usine();
    std::array<float, derive::maxQuartiers> k {};
    std::array<juce::String, derive::maxQuartiers> textes;
    std::function<void (const derive::Config&)> changer;

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::String getTooltip() override;

private:
    enum class Cible { rien, ligne, dupliquer, supprimer };
    struct Touche { Cible cible = Cible::rien; int i = -1; };
    float hauteurLigne() const { return (float) getHeight() / (float) juce::jmax (1, cfg.n); }
    juce::Rectangle<float> bouton (int i, int rang) const; // rang 0 : supprimer (a droite), 1 : dupliquer
    Touche toucher (juce::Point<float>) const;
    int place (float y) const; // ou tomberait la ligne glissee
    Touche survol, appui;
    int vers = -1;
    bool glisse = false;
};

class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void lireEtat (droz::ui::PadDerive::Etat&);
    void placer (float x, float y);
    void debutGeste();
    void finGeste();
    void construirePad();
    void menuAjouter();

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    std::unique_ptr<droz::ui::PadDerive> pad; // refait quand les quartiers changent
    ListeQuartiers liste;
    derive::Config cfg = derive::Config::usine();
    int versionVue = -1;
    juce::TextButton ajouter { "Ajouter" }, usine { "Usine" };

    juce::TextButton maintien { "Maintien" };
    droz::ui::Knob retour { "Retour", juce::String::fromUTF8 ("Temps du retour au centre quand Maintien est éteint. Double-clic : valeur par défaut.") };
    droz::ui::Knob mix { "Mix", juce::String::fromUTF8 ("Son d'origine contre son traité. Double-clic : valeur par défaut.") };
    droz::ui::Knob sortie { "Sortie", juce::String::fromUTF8 ("Niveau de sortie. Double-clic : valeur par défaut.") };
    droz::ui::Knob fondu { "Fondu", juce::String::fromUTF8 ("Fondu entre quartiers voisins. 0 % : bords nets, un seul effet à la fois. 50 % : le fondu d'origine. 100 % : chaque effet déborde jusqu'à deux voisins. Double-clic : valeur par défaut.") };
    juce::AudioProcessorValueTreeState::ButtonAttachment maintienAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment retourAttachment, mixAttachment, sortieAttachment, fonduAttachment;

    juce::RangedAudioParameter* paramX = nullptr;
    juce::RangedAudioParameter* paramY = nullptr;
    bool appui = false;
    bool geste = false;
    bool retourEnCours = false;
    double retourDebut = 0.0;
    float retourX0 = 0.5f, retourY0 = 0.5f;

    juce::Rectangle<int> cadreFacade, cadreListe;
    float ouvertAffiche = 1.0f;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
