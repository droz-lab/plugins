#pragma once

#include "PluginProcessor.h"
#include "ui/Pages.h"

/** Tout l'ecran, dessine a 1280 x 820 et mis a l'echelle de la fenetre. */
class Contenu final : public juce::Component, public juce::DragAndDropContainer, private juce::Timer
{
public:
    static constexpr int largeur = 1280, hauteur = 820;
    enum Onglet { oMotifs = 0, oSon1, oSon2, oEffets, oCourbes, oEvolution, oLive, nbOnglets };
    explicit Contenu (PluginProcessor&);
    ~Contenu() override;
    void paint (juce::Graphics&) override;
    bool keyPressed (const juce::KeyPress&) override;
    void montrerPage (int p);
    /** Pour les tests : un tic tout de suite. */
    void tic (bool neuf) { suivre (neuf); }
    Partage ctx;

private:
    void timerCallback() override { suivre (false); }
    void suivre (bool neuf);

    PluginProcessor& proc;
    droz::ui::LookAndFeel look;
    std::array<juce::TextButton, nbOnglets> onglets;
    std::array<std::unique_ptr<Page>, nbOnglets> pages;
    int page = oMotifs;
    Selecteur preset;
    droz::ui::BoutonDrop drop;
    droz::ui::VoyantBoson voyant;
    droz::ui::BoutonIcone annuler { droz::ui::BoutonIcone::Icone::annuler }, retablir { droz::ui::BoutonIcone::Icone::retablir };
    juce::TextButton ecouter;
    std::array<std::unique_ptr<juce::TextButton>, 2> sequences;
    BarreCourbes barre;
    JaugeCpu cpu;
    juce::uint32 lu = 0; // quand la charge a ete lue
    FenetreCourbe fenetre;
    std::array<int, 5> vu {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Contenu)
};

class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    void paint (juce::Graphics& g) override { g.fillAll (droz::ui::colours::background); }
    void resized() override;
    Contenu contenu;

private:
    PluginProcessor& processor;
    bool ready = false;
    juce::TooltipWindow bulles { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
