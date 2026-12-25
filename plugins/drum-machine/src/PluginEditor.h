#pragma once

#include "ui/PageBiblio.h"
#include "ui/PageKit.h"
#include "ui/PageMix.h"
#include "ui/PageSon.h"

/** Tout est dessine a 1100 x 800, puis mis a l'echelle de la fenetre. */
class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int largeurBase = 1100, hauteurBase = 800;
    enum Onglet { kit = 0, son, mix, bibliotheque, nbOnglets };
    void montrer (int onglet);
    void choisirPiste (int piste) { c.choisir (piste); }
    void montrerSons (int piste) { c.choisirSonPour (piste); }
    void montrerProches (int piste) { c.sonsProches (piste); }
    void toutesFamilles() { pageBiblio.toutesFamilles(); }
    void ouvrirDossier (const juce::String& racine) { pageBiblio.ouvrirDossier (racine); }
    void montrerCarte (bool oui) { pageBiblio.montrerCarte (oui); }
    ddm::ui::PageBiblio& biblio() { return pageBiblio; }
    bool keyPressed (const juce::KeyPress&) override;
    void montrerElan (bool oui) { pageSon.montrerElan (oui); }
    void montrerFace (int f) { pageSon.montrerFace (f); }
    /** Ce que fait l'horloge de l'interface, 30 fois par seconde (public pour les captures). */
    void battre();

private:
    struct Contenu : juce::Component
    {
        explicit Contenu (PluginEditor& editeur) : e (editeur) {}
        void paint (juce::Graphics& g) override { e.peindre (g); }
        PluginEditor& e;
    };
    void timerCallback() override { battre(); }
    void peindre (juce::Graphics&);
    void menuTaille();
    void voisin (int sens);
    void revenir (bool enAvant);
    void montrerAide();

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree
    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction

    ddm::ui::Contexte c;
    Contenu contenu { *this };
    std::array<juce::TextButton, nbOnglets> onglets;
    ddm::ui::Defileur nomKit;
    droz::ui::BoutonIcone bBiblio { droz::ui::BoutonIcone::Icone::bibliotheque }, bTaille { droz::ui::BoutonIcone::Icone::engrenage };
    droz::ui::BoutonIcone bVarier { droz::ui::BoutonIcone::Icone::de, "Varier" }, bAnnuler { droz::ui::BoutonIcone::Icone::annuler }, bRetablir { droz::ui::BoutonIcone::Icone::retablir }, bAide { droz::ui::BoutonIcone::Icone::aide };
    droz::ui::Curseur ecart { droz::ui::colours::variation };
    std::unique_ptr<ddm::ui::AttacheSlider> lienEcart; // apres son curseur
    droz::ui::VoyantBoson voyant;
    ddm::ui::PageKit pageKit;
    ddm::ui::PageSon pageSon;
    ddm::ui::PageMix pageMix;
    ddm::ui::PageBiblio pageBiblio;
    std::array<ddm::ui::Page*, nbOnglets> pages { &pageKit, &pageSon, &pageMix, &pageBiblio };
    int onglet = kit;
    uint32_t revisionVue = 0xffffffffu;
    juce::String message;
    int tempsMessage = 0;
    bool dsVu = false;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
