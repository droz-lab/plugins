#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

/** Le visuel : la grille en haut (chiffrages), la partie en rouleau de piano, la tete de lecture en orange. */
class VuePartie final : public droz::ui::Visual
{
public:
    explicit VuePartie (PluginProcessor& p) : processor (p) {}
    void draw (juce::Graphics&, juce::Rectangle<float>, double) override;

private:
    PluginProcessor& processor;
    std::unique_ptr<PluginProcessor::Vue> vue = std::make_unique<PluginProcessor::Vue>();
};

/** Une ligne de l'onglet Courbes : apercu anime, famille, forme, longueur, CC, base, dose. */
class LigneCourbe final : public juce::Component
{
public:
    LigneCourbe (PluginProcessor&, int index);
    void resized() override;
    void paint (juce::Graphics&) override;

private:
    struct Apercu final : public droz::ui::Visual
    {
        Apercu (PluginProcessor& p, int i) : processor (p), index (i) {}
        void draw (juce::Graphics&, juce::Rectangle<float>, double) override;
        PluginProcessor& processor;
        int index;
        droz::courbes::Courbe courbe;
        int cle = -1;
    };
    PluginProcessor& processor;
    int index;
    Apercu apercu;
    juce::ComboBox famille, forme, mesures;
    juce::Slider cc { juce::Slider::LinearHorizontal, juce::Slider::TextBoxLeft };
    juce::Slider base { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Slider dose { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aFamille, aMesures;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> aCc, aBase, aDose;
};

class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using Combo = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using Slider = juce::AudioProcessorValueTreeState::SliderAttachment;
    using Bouton = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void remplirJeux();
    void montrerPage (int page);
    juce::Component* ajouterMenu (juce::ComboBox&, const juce::String& aide);

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction

    VuePartie visuel { processor };
    droz::ui::VoyantBoson voyant;

    // Onglets
    juce::TextButton ongletJeu { "Jeu" }, ongletCourbes { "Courbes" }, ongletMemoires { juce::String::fromUTF8 ("Mémoires") }, ongletSortie { "Sortie" };

    // Page Courbes
    std::vector<std::unique_ptr<LigneCourbe>> lignes;
    juce::TextButton plusCourbe { "+ courbe" }, moinsCourbe { juce::String::fromUTF8 ("− courbe") };

    // Des (page Jeu) : clic = petite dose, Maj-clic = grande
    std::array<juce::TextButton, 5> des;
    int page = 0;

    // Page Jeu : 4 menus, 4 potards
    juce::ComboBox role, jeu, moteur, style;
    juce::ComboBox energieSource, quantif, kick;
    droz::ui::Knob vie { "Vie", juce::String::fromUTF8 ("Combien la partie bouge d'un cycle à l'autre : 0 = l'idée telle quelle, 100 = elle varie beaucoup (notes voisines, silences, octaves, notes fantômes). Double-clic : 40."), " %" };
    droz::ui::Knob octave { "Octave", juce::String::fromUTF8 ("Décale la partie d'octaves entières. Double-clic : 0.") };
    droz::ui::Knob energieFixe { juce::String::fromUTF8 ("Énergie"), juce::String::fromUTF8 ("Énergie utilisée quand la source est Fixe ou sans Cosmogony. Double-clic : 60."), " %" };

    // Gestes
    juce::TextButton regenerer { juce::String::fromUTF8 ("Régénérer") }, muter { "Muter" }, revenir { "Revenir" }, garder { "Garder" };
    juce::TextButton freeze { "Freeze" };

    // Page Memoires : la Galaxie, ses 16 cases ; Program Change et CC de selecteur (gardes dans chaque case)
    juce::ComboBox galaxie;
    std::array<juce::TextButton, PluginProcessor::nbCasesMemoire> cases;
    juce::TextButton garderIci { juce::String::fromUTF8 ("Garder ici") }, effacer { "Effacer" };
    juce::ToggleButton pc { "Program Change" }, sel { juce::String::fromUTF8 ("CC sélecteur") };
    droz::ui::Knob pcMsb { "Playlist", juce::String::fromUTF8 ("Bank MSB envoyé avant le Program Change. Analog Lab V : le numéro de la playlist. Double-clic : 0.") };
    droz::ui::Knob pcLsb { "Song", juce::String::fromUTF8 ("Bank LSB. Analog Lab V : la song dans la playlist. Double-clic : 0.") };
    droz::ui::Knob pcProg { "Preset", juce::String::fromUTF8 ("Numéro du Program Change (1 à 128). Analog Lab V : le preset dans la song. Double-clic : 1.") };
    droz::ui::Knob selCc { juce::String::fromUTF8 ("N° CC"), juce::String::fromUTF8 ("CC envoyé pour un sélecteur d'instruments de Bitwig (Vital ignore les Program Change). Double-clic : 20.") };
    droz::ui::Knob selVal { "Valeur", juce::String::fromUTF8 ("Valeur du CC : relie-la à la chaîne voulue du sélecteur. Double-clic : 0.") };
    std::unique_ptr<Slider> aPcMsb, aPcLsb, aPcProg, aSelCc, aSelVal;
    std::unique_ptr<Bouton> aPc, aSel;
    void majCases();

    // Page Sortie
    droz::ui::Knob canal { "Canal", juce::String::fromUTF8 ("Canal MIDI des notes jouées. Double-clic : 1.") };
    droz::ui::Knob canalCmd { "Commandes", juce::String::fromUTF8 ("Canal MIDI des notes de commande (48 Régénérer, 49 Muter, 50 Revenir, 51 Freeze, 53 Garder, 54/55 octave). Double-clic : 16.") };
    droz::ui::Knob bus { "Bus suivi", juce::String::fromUTF8 ("Bus de Cosmogony dont l'énergie est suivie. 0 = celui du rôle. Double-clic : 0.") };
    droz::ui::Knob freezeMesures { "Freeze", juce::String::fromUTF8 ("Longueur de la boucle figée par Freeze, en mesures. Double-clic : 1."), " mes." };
    juce::ToggleButton ecoute { juce::String::fromUTF8 ("Écoute") };

    std::unique_ptr<Combo> aRole, aMoteur, aStyle, aEnergieSource, aQuantif, aKick;
    std::unique_ptr<Slider> aVie, aOctave, aEnergieFixe, aCanal, aCanalCmd, aBus, aFreezeMesures;
    std::unique_ptr<Bouton> aFreeze, aEcoute;

    int roleAffiche = -1;
    juce::String pied;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
