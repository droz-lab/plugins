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
    juce::TextButton ongletJeu { "Jeu" }, ongletSortie { "Sortie" };
    int page = 0;

    // Page Jeu : 4 menus, 4 potards
    juce::ComboBox role, jeu, moteur, style;
    juce::ComboBox energieSource, quantif;
    droz::ui::Knob vie { "Vie", juce::String::fromUTF8 ("Combien la partie bouge d'un cycle à l'autre : 0 = l'idée telle quelle, 100 = elle varie beaucoup (notes voisines, silences, octaves, notes fantômes). Double-clic : 40."), " %" };
    droz::ui::Knob octave { "Octave", juce::String::fromUTF8 ("Décale la partie d'octaves entières. Double-clic : 0.") };
    droz::ui::Knob energieFixe { juce::String::fromUTF8 ("Énergie"), juce::String::fromUTF8 ("Énergie utilisée quand la source est Fixe ou sans Cosmogony. Double-clic : 60."), " %" };

    // Gestes
    juce::TextButton regenerer { juce::String::fromUTF8 ("Régénérer") }, muter { "Muter" }, revenir { "Revenir" }, garder { "Garder" };
    juce::TextButton freeze { "Freeze" };

    // Page Sortie
    droz::ui::Knob canal { "Canal", juce::String::fromUTF8 ("Canal MIDI des notes jouées. Double-clic : 1.") };
    droz::ui::Knob canalCmd { "Commandes", juce::String::fromUTF8 ("Canal MIDI des notes de commande (48 Régénérer, 49 Muter, 50 Revenir, 51 Freeze, 53 Garder, 54/55 octave). Double-clic : 16.") };
    droz::ui::Knob bus { "Bus suivi", juce::String::fromUTF8 ("Bus de Cosmogony dont l'énergie est suivie. 0 = celui du rôle. Double-clic : 0.") };
    droz::ui::Knob freezeMesures { "Freeze", juce::String::fromUTF8 ("Longueur de la boucle figée par Freeze, en mesures. Double-clic : 1."), " mes." };
    juce::ToggleButton ecoute { juce::String::fromUTF8 ("Écoute") };

    std::unique_ptr<Combo> aRole, aMoteur, aStyle, aEnergieSource, aQuantif;
    std::unique_ptr<Slider> aVie, aOctave, aEnergieFixe, aCanal, aCanalCmd, aBus, aFreezeMesures;
    std::unique_ptr<Bouton> aFreeze, aEcoute;

    int roleAffiche = -1;
    juce::String pied;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
