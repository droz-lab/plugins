#pragma once

#include "ExportAudio.h"
#include "Guet.h"
#include "ui/BandePas.h"
#include "ui/Cartes.h"
#include "ui/EcranSnare.h"
#include "ui/PageBiblio.h"
#include "ui/PageKit.h"
#include "ui/PageLive.h"
#include "ui/PageMix.h"
#include "ui/PageSon.h"

#include <droz/ui.h>

/** Trois pages : Sequences (la facade du Drum Sequencer), Synthese (les pages des sons), Live.
    Tout est dessine a 1460 x 950, puis mis a l'echelle de la fenetre. */
class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override { accorderDessin(); } // des l'ouverture, avant le premier dessin

    static constexpr int largeurBase = 1460, hauteurBase = 950;
    enum PageVue { sequences = 0, synthese, live, nbPages };
    void ouvrir (int page);
    int pageOuverte() const { return page; }
    enum Onglet { kit = 0, son, mix, bibliotheque, nbOnglets };
    /** Ouvre la page Synthese sur cet onglet. */
    void montrer (int onglet);
    void choisirPiste (int piste) { c.choisir (piste); }
    int pisteChoisie() const { return c.piste; }
    void montrerSons (int piste) { c.choisirSonPour (piste); }
    void montrerProches (int piste) { c.sonsProches (piste); }
    void toutesFamilles() { pageBiblio.toutesFamilles(); }
    void ouvrirDossier (const juce::String& racine) { pageBiblio.ouvrirDossier (racine); }
    void montrerCarte (bool oui) { pageBiblio.montrerCarte (oui); }
    ddm::ui::PageBiblio& biblio() { return pageBiblio; }
    ddm::ui::PageLive& laPageLive() { return pageLive; }
    ddm::ui::Cartes& lesCartes() { return cartes; }
    ddm::ui::EcranSnare& lEcranSnare() { return ecranSnare; }
    ::Contenu& laVueSequences() { return seqVue; }
    bool keyPressed (const juce::KeyPress&) override;
    void montrerElan (bool oui) { pageSon.montrerElan (oui); }
    void montrerFace (int f) { pageSon.montrerFace (f); }
    /** Ce que fait l'horloge de l'interface, 30 fois par seconde (public pour les captures). */
    void battre();
    void montrerExport() { ouvrirExport (true); }

private:
    struct Contenu : juce::Component
    {
        explicit Contenu (PluginEditor& editeur) : e (editeur) {}
        void paint (juce::Graphics& g) override { e.peindre (g); }
        PluginEditor& e;
    };
    /** L'en-tete, pose sur la page Sequences qui prend toute la fenetre. */
    struct Entete : juce::Component
    {
        explicit Entete (PluginEditor& editeur) : e (editeur) { setInterceptsMouseClicks (false, true); }
        void paint (juce::Graphics&) override;
        PluginEditor& e;
    };
    /** Dit au guet quel controle la main vient de toucher. */
    struct Temoin : juce::MouseListener
    {
        explicit Temoin (PluginEditor& editeur) : e (editeur) {}
        void mouseDown (const juce::MouseEvent& m) override { noter ("clic", m); }
        void mouseUp (const juce::MouseEvent& m) override { noter ("relache", m); }
        void mouseWheelMove (const juce::MouseEvent& m, const juce::MouseWheelDetails&) override { noter ("molette", m); }
        void noter (const char* quoi, const juce::MouseEvent&);
        PluginEditor& e;
    };
    void timerCallback() override { battre(); }
    void accorderDessin(); // processeur ou carte graphique, pour la fenetre et ses menus (Windows)
    static juce::File fichierDessin();
    void peindre (juce::Graphics&);
    void accorderBulles(); // la page Sequences a deja les siennes, sauf sous la bibliotheque de cartes
    void placer(); // la colonne des pistes suit la grille de la page Sequences
    void menuReglages();
    void ouvrirExport (bool oui);
    void exporterAudio (int mesures, bool parGroupe);
    void voisin (int sens);
    void revenir (bool enAvant);
    void dupliquerPiste (int de, int vers);
    void montrerAide();
    void direPied();
    std::vector<juce::Component*> surSynthese();

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree
    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction

    ddm::ui::Contexte c;
    Contenu contenu { *this };
    ::Contenu seqVue { *processor.seq };

    // Page Synthese : a gauche le kit et les pistes, a droite les pages des sons (dessinees a leur taille, puis agrandies)
    juce::Component colonne, boite;
    Grille pistes { *processor.seq };
    std::array<juce::TextButton, nbOnglets> onglets;
    ddm::ui::Defileur nomKit, nomSon;
    droz::ui::BoutonIcone bBiblio { droz::ui::BoutonIcone::Icone::bibliotheque }, bTaille { droz::ui::BoutonIcone::Icone::engrenage };
    droz::ui::BoutonIcone bVarier { droz::ui::BoutonIcone::Icone::de }, bAnnuler { droz::ui::BoutonIcone::Icone::annuler }, bRetablir { droz::ui::BoutonIcone::Icone::retablir }, bAide { droz::ui::BoutonIcone::Icone::aide };
    droz::ui::BoutonIcone bSonBiblio { droz::ui::BoutonIcone::Icone::bibliotheque }, bSonVarier { droz::ui::BoutonIcone::Icone::de };
    juce::TextButton bEcouter;
    droz::ui::Curseur ecart { droz::ui::colours::variation }, volume;
    std::unique_ptr<ddm::ui::AttacheSlider> lienEcart, lienVolume; // apres leurs curseurs
    ddm::ui::PageKit pageKit;
    ddm::ui::PageSon pageSon;
    ddm::ui::PageMix pageMix;
    ddm::ui::PageBiblio pageBiblio;
    std::array<ddm::ui::Page*, nbOnglets> pages { &pageKit, &pageSon, &pageMix, &pageBiblio };
    ddm::ui::BandePas bandePas;
    ddm::ui::PageLive pageLive;
    ddm::ui::Cartes cartes; // par-dessus les pages
    ddm::ui::EcranSnare ecranSnare;
    ddm::ui::Onde ondeChoisie;
    uint64_t empreinteChoisie = 0;
    juce::Rectangle<int> zKit, zChoisie;

    Entete entete { *this };
    /** Un onglet de page. Avec un parametre, il porte aussi l'interrupteur de son moteur (a droite). */
    struct OngletPage : juce::TextButton
    {
        juce::RangedAudioParameter* moteur = nullptr;
        juce::String aide, aideMoteur;
        bool allume() const { return moteur == nullptr || moteur->getValue() > 0.5f; }
        bool surMoteur() const { return moteur != nullptr && isMouseOver() && getMouseXYRelative().x >= getWidth() - zone; }
        void paintButton (juce::Graphics&, bool, bool) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override { repaint(); }
        juce::String getTooltip() override { return surMoteur() ? aideMoteur : aide; }
        static constexpr int zone = 30;
    };
    std::array<OngletPage, nbPages> bPages;
    juce::TextButton bBuild, bSuspendus; // ce qui change le jeu, rappele sur toutes les pages
    /** La puissance du processeur, en bas a droite : le meme affichage que Droz Transi et Riff. */
    struct Charge final : juce::Component, juce::SettableTooltipClient
    {
        void paint (juce::Graphics&) override;
        int part = 0;
    } charge;
    uint32_t blocsVus = 0, dateBlocs = 0;
    int toursCharge = 0;
    /** L'export, par-dessus toutes les pages ; un clic a cote le ferme. */
    struct Voile final : juce::Component
    {
        std::function<void()> touche;
        void paint (juce::Graphics& g) override { g.fillAll (droz::ui::colours::background.withAlpha (0.6f)); }
        void mouseDown (const juce::MouseEvent&) override { touche(); }
    } voile;
    PanneauExport panneauExport { *processor.seq };
    droz::ui::BoutonIcone bExport { droz::ui::BoutonIcone::Icone::sortieMidi, "Export" };
    droz::ui::VoyantBoson voyant;

    int page = -1, onglet = kit;
    uint32_t revisionVue = 0xffffffffu;
    juce::String message;
    int tempsMessage = 0;
    static inline bool carteGraphique = false; // garde dans dessin.txt ; commun a toutes les fenetres ouvertes, sinon elles se contrediraient
    bool dsVu = false, seqVu = true, sonVu = true;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::SharedResourcePointer<ddm::Guet> guet;
    Temoin temoin { *this };
    std::unique_ptr<juce::TooltipWindow> tooltips; // la page Sequences a deja la sienne

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
