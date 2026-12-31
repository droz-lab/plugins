// Droz Snare : l'ecran entier, sous l'en-tete. Ne connait que le modele (ModeleSnare), pas le processeur :
// un autre plugin (ex. un sequenceur) peut l'afficher en fournissant son propre snare::Hote.
#pragma once

#include "vue/PageFx.h"
#include "vue/Pages.h"
#include "vue/Presets.h"
#include "vue/Tuiles.h"
#include "vue/VisuelSnare.h"

namespace snare::vue
{
class VueSnare : public juce::Component,
                 public juce::DragAndDropContainer,
                 private juce::ChangeListener,
                 private juce::Timer
{
public:
    explicit VueSnare (ModeleSnare& m);
    ~VueSnare() override;

    void paint (juce::Graphics& g) override;
    void paintOverChildren (juce::Graphics& g) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress& k) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    // pour les captures et les tests
    void choisirLayer (int k);
    void montrerOnglet (int o);   // 0 Son, 1 Volume, 2 Pitch, 3 Filtre, 4 FX, 5 Master env
    void montrerPage (int p);     // 0 Layer, 1 Jeu, 2 Bibliotheque
    void montrerExplorateur() { if (! explorateur.isVisible()) basculerExplorateur(); }
    VisuelSnare& visuelPourTests() { return visuel; }

    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails& d, juce::StringArray& files,
                                               bool& canMoveFiles) override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void majEtat();
    void majOutils();
    void ecouteSiAuto();
    void deposer (const juce::String& quoi, int layer, Role role, bool parRole);
    bool chargerDans (const juce::String& quoi, int layer);
    void menuPreset();
    void demanderNom (bool renommer);

    ModeleSnare& m;
    Contexte ctx;
    int page = 0;

    // barre du haut
    Icone presetPrec { Icone::Forme::precedent, fr ("Preset précédent") }, presetSuiv { Icone::Forme::suivant, fr ("Preset suivant") };
    /** Garde l'aspect d'une liste deroulante, mais ouvre l'explorateur de presets. */
    struct ChoixPreset : juce::ComboBox
    {
        std::function<void()> ouvrir;
        void showPopup() override
        {
            if (ouvrir)
                ouvrir();
        }
    } presets;
    PanneauPresets explorateur;
    void basculerExplorateur();
    void sauverDans (const juce::String& nom);
    juce::TextEditor nomPreset;
    bool renommage = false;
    juce::TextButton menu { "Preset" }, annuler { "Annuler" }, retablir { fr ("Rétablir") }, ab { "A / B" },
        aligner { "Aligner" }, ecouter { fr ("Écouter") }, auto_ { fr ("Écoute auto") };
    Inter parts { "Parts", fr ("Parts : découpe le coup en Attaque, Corps et Queue. Chaque layer joue dans la partie de son rôle ; "
                               "les frontières et les fondus se règlent dans le visuel.") };
    Icone deGlobal { Icone::Forme::de, fr ("Tire au hasard tous les layers non verrouillés (et les parties non verrouillées).") };
    TuileExport exportWav;
    juce::StringArray nomsConnus;

    // visuel et ses outils
    juce::TextButton onglets[6];
    Inter menvOn { "On", fr ("Master env allumée ou éteinte (éteinte : le coup joue sans cette courbe, elle reste gardée).") };
    bool modeFx = false;
    juce::TextButton formes { "Formes" }, copier { "Copier" }, coller { "Coller" }, aimant { "Aimant" }, logB { "Log" }, temps { "Lin" },
        lier { "Lier" }, phaseIci { "Phase ici" }, suit { "Suit la note" }, crayon { "Crayon" };
    juce::Slider longueur { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    bool etirement = false;
    VisuelSnare visuel;
    PanneauDetails details;

    // pages et tuiles
    Icone ondes { Icone::Forme::onde, fr ("Somme : montre ou cache la forme d'onde du total (tous les layers ensemble). "
                                          "Le son ne change pas.") };
    std::unique_ptr<Icone> traces[nbLayers]; // une forme d'onde par layer, dans sa couleur : montrer / cacher sa trace
    juce::TextButton pages[3];
    PageLayer pageLayer;
    PageFx pageFx;
    PageJeu pageJeu;
    PageBibliotheque pageBiblio;
    std::unique_ptr<TuileLayer> tuiles[nbLayers];

    juce::String messageAffiche;
    double messageDepuis = 0.0, derniereEcoute = 0.0;
    int compteur = 0, compteurAuClic = 0;
    std::uint64_t dernierApercu = 0;
    juce::String texteLongueur;
};
} // namespace snare::vue
