#pragma once

#include "Grille.h"
#include "PluginProcessor.h"

#include <droz/bouton_drop.h>
#include <droz/boutons.h>
#include <droz/controles.h>
#include <droz/icones.h>
#include <droz/ui.h>

/** Un menu deroulant avec son nom au-dessus, relie a un parametre a choix. */
class Choix final : public juce::Component
{
public:
    Choix (PluginProcessor&, int parametre, const juce::String& nom, const juce::String& bulle);
    void paint (juce::Graphics&) override;
    void resized() override { boite.setBounds (getLocalBounds().withTrimmedTop (14)); }
    juce::ComboBox boite;

private:
    juce::String nom;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lien;
};

/** Un potard relie a un parametre. */
class Potard final : public droz::ui::Knob
{
public:
    Potard (PluginProcessor&, int parametre, const juce::String& nom, const juce::String& bulle);

private:
    juce::AudioProcessorValueTreeState::SliderAttachment lien;
};

/** Le trajet : chaque etape de l'evolution, ecrite. Un clic y revient. */
class Trajet final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Trajet (PluginProcessor&);
    void montrer (const PluginProcessor::Vue&, bool avant);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    PluginProcessor& proc;
    juce::StringArray textes;
    std::vector<juce::Rectangle<float>> places;
    int ici = 0;
    bool avant = false;
};

/** Tout l'ecran, dessine a 1120 x 760 et mis a l'echelle de la fenetre. */
class Contenu final : public juce::Component, private juce::Timer
{
public:
    static constexpr int largeur = 1120, hauteur = 760;
    explicit Contenu (PluginProcessor&);
    ~Contenu() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void montrerPage (int p);

private:
    enum Page { pMotif = 0, pSon1, pSon2, pEffets, pLive, nbPages };
    struct Colonne // a gauche d'une grille
    {
        juce::TextButton on, moins { "-" }, plus { "+" }, son;
        droz::ui::BoutonIcone varier { droz::ui::BoutonIcone::Icone::de };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lien;
    };
    void timerCallback() override;
    void preparerColonne (int seq);
    void preparerPages();
    void mettre (int page, juce::Component&);
    Potard& potard (int page, int parametre, const char* nom, const char* bulle);
    Choix& choix (int page, int parametre, const char* nom, const char* bulle);
    void menuIdees();
    void menuFamilles();
    void menuSons (int seq);
    juce::String nomSon (int seq) const;
    juce::String texteMotif() const;
    void placerSource();

    PluginProcessor& proc;
    droz::ui::LookAndFeel look;
    PluginProcessor::Vue vue;

    using Ic = droz::ui::BoutonIcone::Icone;
    droz::ui::BoutonIcone idees { Ic::bibliotheque, "Idées" }, varier { Ic::de, "Motif" }, noyau { Ic::de, "Noyau" }, orne { Ic::de, "Ornements" };
    juce::TextButton famille, pas { "Un pas" }, developper, contraster { "Contraster" }, depouiller, revenir { "Revenir" }, avant, seconde, ecouter;
    droz::ui::BoutonIcone annuler { Ic::annuler }, retablir { Ic::retablir };
    droz::ui::BoutonDrop drop;
    droz::ui::VoyantBoson voyant;
    std::array<Colonne, 2> colonnes;
    std::array<Grille, 2> grilles;
    Trajet trajet;
    Choix evolution, auDrop;

    std::array<juce::TextButton, nbPages> onglets;
    int page = pMotif;
    std::array<std::vector<juce::Component*>, nbPages> contenus;
    std::vector<std::unique_ptr<juce::Component>> gardes;
    std::array<std::vector<Potard*>, nbPages> potards;
    std::array<std::vector<Choix*>, nbPages> menus;
    std::array<std::array<Potard*, 5>, 2> source {}; // Onde, Sub, Rapport, Mordant, Etouffe
    std::array<std::vector<droz::ui::Boutons*>, nbPages> rangees;
    std::array<int, 3> tonVu {};
    std::array<int, 2> sourceVue { -1, -1 };
    juce::ToggleButton suivre;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lienSuivre;
    droz::ui::GrilleMemoires memoires;
    std::array<droz::ui::PadXY, 3> pads;
    droz::ui::PointInfo info;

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
