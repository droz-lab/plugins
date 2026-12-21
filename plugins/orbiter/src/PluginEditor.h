#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>
#include <droz/bibliotheque_ui.h>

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

/** Un reglage en facade : son nom en petites capitales, le controle dessous (menu, curseur ou bascule, selon le
    parametre). Info-bulle sur le controle, double-clic = valeur par defaut. */
class Cellule final : public juce::Component
{
public:
    Cellule (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& nom, const juce::String& aide);
    void resized() override;
    void paint (juce::Graphics&) override;
    const juce::String id;
    static constexpr int hauteur = 14 + droz::ui::metrics::row;

private:
    juce::String nom;
    std::unique_ptr<juce::ComboBox> menu;
    std::unique_ptr<juce::Slider> curseur;
    std::unique_ptr<juce::ToggleButton> bascule;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aMenu;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> aCurseur;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aBascule;
};

/** Un tiroir pose sur le rouleau : un cadre titre et ses reglages en grille (Vie en detail, Grille autonome). */
class Tiroir final : public juce::Component
{
public:
    explicit Tiroir (const juce::String& titre) : titre (titre) {}
    void ajouter (juce::Component& c) { elements.push_back (&c); addAndMakeVisible (c); }
    void paint (juce::Graphics&) override;
    void resized() override;
    int colonnes = 4;
    juce::String note; // une ligne d'explication sous les reglages

private:
    juce::String titre;
    std::vector<juce::Component*> elements;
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
    void ouvrirTiroir (int t); // 0 aucun, 1 Vie, 2 Grille

private:
    using Combo = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using Slider = juce::AudioProcessorValueTreeState::SliderAttachment;
    using Bouton = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void remplirJeux();
    void majRole();
    void placerCellules (juce::Rectangle<int> zone, const std::vector<Cellule*>&, int colonnes);
    void montrerPage (int page);
    juce::Component* ajouterMenu (juce::ComboBox&, const juce::String& aide);

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction

    VuePartie visuel { processor };
    droz::ui::VoyantBoson voyant;
    // 0.5 : Biocycles lie sur la meme piste (visible seulement lie) ; son menu garde ou non les courbes d'Orbiter
    juce::TextButton boutonBiocycles { juce::String::fromUTF8 ("Biocycles lié") };
    bool courbesCachees = false;
    void majLienBiocycles();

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
    juce::ComboBox energieSource, quantif;

    // Reglages propres au role (affiches selon le role choisi) et tiroirs
    std::vector<std::unique_ptr<Cellule>> cellulesRole;
    std::vector<Cellule*> visiblesRole;
    Cellule* cellule (const juce::String& id);
    std::vector<std::unique_ptr<Cellule>> cellulesVie, cellulesGrille;
    Tiroir tiroirVie { juce::String::fromUTF8 ("Vie en détail (chaque dose est multipliée par le potard Vie)") };
    Tiroir tiroirGrille { juce::String::fromUTF8 ("Grille d'Orbiter") };
    juce::TextButton boutonVie { juce::String::fromUTF8 ("Détail") }, boutonGrille { "Grille" }, genererGrille { juce::String::fromUTF8 ("Générer") };
    juce::TextButton boutonGamme { "Gamme" };
    juce::ComboBox grilleSource;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aGrilleSource;
    int tiroir = 0;
    int roleCellules = -1;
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

    // Banque de 16 patterns (Motifs > Phrase) et bibliotheque de presets commune
    std::array<juce::TextButton, PluginProcessor::nbPatterns> patternsB;
    juce::TextButton biblioB { juce::String::fromUTF8 ("Bibliothèque") }, capturerB { "Capturer" };
    droz::ui::FenetreBibliotheque bibliotheque;
    juce::String messageBiblio;
    juce::uint32 messageBiblioDebut = 0;
    juce::Rectangle<int> zonePatterns;
    void majPatterns();
    void ouvrirBibliotheque();
    void direBiblio (const juce::String& t);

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
