#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>
#include <droz/panneaux.h>
#include <droz/bibliotheque_ui.h>
#include <droz/icones.h>
#include <droz/controles.h>
#include "Facade.h"

/** Le visuel : la grille en haut (chiffrages), la partie en rouleau de piano, la tete de lecture en orange. */
class VuePartie final : public droz::ui::Visual, public juce::TooltipClient
{
public:
    explicit VuePartie (PluginProcessor& p) : processor (p) {}
    void draw (juce::Graphics&, juce::Rectangle<float>, double) override;
    void mouseDown (const juce::MouseEvent&) override; // 21/12 : clic sur une case de la grille = la changer a la main
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override; // 0.8 : edition des notes dans la grille
    void mouseUp (const juce::MouseEvent&) override;

private:
    PluginProcessor& processor;
    juce::Rectangle<float> zoneBande, zoneNotes; // poses par draw
    // 0.12 : la courbe de phrase sous les notes, redessinable au crayon
    juce::Rectangle<float> zoneCourbe;
    std::unique_ptr<std::array<droz::phrase::Evenement, gen::maxNotes>> evVue = std::make_unique<std::array<droz::phrase::Evenement, gen::maxNotes>>();
    std::array<float, PluginProcessor::pointsPhrase> formeVue {};
    bool traceCourbe = false;
    int dernierPointCourbe = -1;
    void tracerCourbe (juce::Point<float>);
    int caseSurvolee = -1;
    juce::String bulle;
public:
    juce::String getTooltip() override { return bulle; }
private:
    void menuCase (int i);
    std::unique_ptr<PluginProcessor::Vue> vue = std::make_unique<PluginProcessor::Vue>();

    // 0.8 (Zomban) : edition complete dans la grille. Pendant un geste, la vue dessine la copie editee ; au lacher,
    // la copie devient la phrase jouee (PluginProcessor::imposerNotes).
    enum class Geste { aucun, deplacer, longueur, velocite, gommer };
    std::vector<gen::Note> edition;
    std::unique_ptr<gen::Table> tableEdition = std::make_unique<gen::Table>();
    gen::Harmonie harmonieEdition;
    double cycleEdition = 16.0;
    bool enEdition = false, attente = false;
    uint32_t versionAvant = 0;
    int attenteTics = 0;
    int noteTenue = -1;
    Geste geste = Geste::aucun;
    double decalage = 0.0;
    // 0.10 (Zomban : « un menu d'édition plus poussé, crayon… ») : outils, sélection, vélocité, copier/coller de mesure
    std::vector<std::pair<double, int>> choix; // notes choisies : (début, hauteur)
    struct Origine { int i; double debut, fin; int rangee; int force; };
    std::vector<Origine> origines;             // pendant un déplacement ou une vélocité : où étaient les notes
    double tempsDepart = 0.0;
    float yDepart = 0.0f;
    int rangeeDepart = 0;
    int mesureSurvolee = -1;
    bool estChoisie (const gen::Note&) const;
    void choisirSeulement (const gen::Note&);
    int rangeeA (float y) const;
    // la mise en page du dernier dessin (registre et rangees), pour retrouver une note sous la souris
    int basDessin = 45, hautDessin = 64, nbRangees = 1;
    double cycleDessin = 16.0;
    std::array<int, 128> rangeeDe {}, noteDeRangee {};
    double tempsA (float x) const;
    int hauteurA (float y) const;
    juce::Rectangle<float> rectNote (const gen::Note&) const;
    int noteSous (juce::Point<float>) const;
    void commencerEdition();
    void validerEdition();
    std::vector<gen::Note> avantEdition;
    struct Annulation
    {
        uint32_t ordre = 0;
        std::vector<gen::Note> notes;
        gen::Harmonie harmonie;
        double cycle = 16.0;
    };
    std::vector<Annulation> annulations;
public:
    std::function<uint32_t()> nouvelOrdre; // ordre commun avec l'historique des reglages (Ctrl+Z)
    uint32_t dernierOrdre() const { return annulations.empty() ? 0u : annulations.back().ordre; }
    bool annulerEdition();
    /** 25/12 (Zomban) : monter / descendre les notes choisies (toutes si aucune) : d'un pas (de la gamme en mode Gamme,
        d'un demi-ton en chromatique) et d'octaves. */
    bool transposer (int pas, int octaves);
    enum class Outil { selection, crayon, gomme, velocite };
    /** 0.16 (comme le DS) : la velocite des notes posees au crayon ; elle reprend celle de la note qu'on touche. */
    int velNouvelle = 100;
    std::function<void()> surVelocite;
    Outil outil = Outil::crayon;
    std::function<void()> surOutil; // l'editeur suit l'outil (ses boutons)
    /** Raccourcis de la grille : Ctrl+C / Ctrl+V (la mesure sous la souris, entre Orbiter aussi), Ctrl+A, Suppr. */
    bool touche (const juce::KeyPress&);
    void copierMesure (int mesure);
    int derniereMesure() const { return juce::jmax (0, mesureSurvolee); } // la mesure survolee en dernier
    void collerMesure (int mesure);
    void effacerChoix();
    void toutChoisir();
private:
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
    /** resume : quelques mots ecrits sous le reglage (21/12, Vie plus claire). */
    void ajouter (juce::Component& c, const juce::String& resume = {})
    {
        elements.push_back ({ &c, resume, sectionEnAttente, {} });
        sectionEnAttente = {};
        addAndMakeVisible (c);
    }
    /** Les reglages ajoutes ensuite forment un groupe, sur une nouvelle ligne, sous ce titre. */
    void section (const juce::String& t) { sectionEnAttente = t; }
    void paint (juce::Graphics&) override;
    void resized() override;
    int colonnes = 4;
    juce::String note; // une ligne d'explication sous les reglages

private:
    struct Element
    {
        juce::Component* c;
        juce::String resume, section;
        juce::Rectangle<int> zoneSection;
    };
    juce::String titre, sectionEnAttente;
    std::vector<Element> elements;
};

/** Une ligne de l'onglet Courbes : apercu anime, famille, forme, longueur, CC, base, dose. */
class LigneCourbe final : public juce::Component
{
public:
    LigneCourbe (PluginProcessor&, int index);
    void rafraichir(); // 0.22 : apres une reprise des courbes de Biocycles (forme, nom)
    void resized() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;

private:
    struct Apercu final : public droz::ui::Visual
    {
        Apercu (PluginProcessor& p, int i) : processor (p), index (i) {}
        void draw (juce::Graphics&, juce::Rectangle<float>, double) override;
        PluginProcessor& processor;
        int index;
        droz::courbes::Courbe courbe;
        int cle = -1, reprisesVues = -1;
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
    juce::TextButton muette; // 0.20 : M = muter cette courbe
    juce::TextEditor nom;    // 0.20 : « vers… » = le parametre mappe sur ce CC (tape a la main, garde dans le projet)
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aMuette;
};

class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
    int reprisesVues = 0; // 0.22 : courbes reprises de Biocycles deja montrees
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void ouvrirTiroir (int t); // 0 aucun, 1 Vie, 2 Grille, 3 Avance
    bool keyPressed (const juce::KeyPress&) override;
    /** 21/12 : Ctrl+Z / Ctrl+Y. Rend vrai si quelque chose a ete annule (ou refait). */
    bool annuler();
    bool refaire();

private:
    // 21/12 : historique des reglages pour Ctrl+Z (une photo de l'etat des parametres a chaque geste fini, 64 au plus)
    std::vector<juce::ValueTree> historique;
    std::vector<uint32_t> ordres; // 0.8 : l'ordre de chaque photo, pour annuler aussi les notes editees dans la grille
    uint32_t ordreCompteur = 0;
    int positionHistorique = -1;
    void noterHistorique();
    using Combo = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using Slider = juce::AudioProcessorValueTreeState::SliderAttachment;
    using Bouton = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void remplirJeux();
    void majRole();
    void placerCellules (juce::Rectangle<int> zone, const std::vector<Cellule*>&, int colonnes);
    void montrerPage (int page);
    // 0.16 (Zomban 24/12, comme le DS) : fenetre du bas et fenetre de droite, chacune avec sa page, repliables
    void majPages();
    std::vector<int> pagesDispo() const;
    static juce::String nomPage (int);
    static juce::String aidePage (int);
    static int codeDispo (const droz::ui::Disposition&);
    int pageBas() const { return sortieOuverte ? 1 : dispo.bas; }
    int pageDroite() const { return dispo.droite; }
    bool affichee (int p) const
    {
        return p == 1 ? sortieOuverte
                      : ((p == pageBas() && ! dispo.basReplie) || (p == dispo.droite && ! dispo.droiteReplie));
    }
    void placerPage (int p, juce::Rectangle<int>);
    void peindrePage (juce::Graphics&, int p, juce::Rectangle<int>);
    droz::ui::EnteteOnglets enteteBas { false }, enteteDroite { true };
    droz::ui::Disposition dispo;
    bool sortieOuverte = false;
    std::array<juce::Rectangle<int>, 5> zonesPage;
    juce::Rectangle<int> zoneMemGauche, zoneMemDroite;
    std::array<bool, 5> pagesTronquees {};
    std::vector<juce::Component*> cachesParDebord;
    std::vector<juce::Component*> composantsPage (int p);
    static constexpr int largeurDroite = 330;
    static constexpr int hauteurAvant = 16 + 4 + 38; // la bande « Avant » de la page Memoires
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
    juce::TextButton ongletInteractions { "Interactions" };

    // 0.10 : nouvelle facade (maquette « chemin créatif »)
    TuilesRoles tuiles { processor };
    GalerieJeux galerie { processor };
    BandeAvant avant { processor };
public:
    /** 0.14 : ouvre le selecteur d'idees (jeu, -1 tous ; -2 le ferme). */
    void ouvrirIdees (int jeu) { if (jeu == -2) choixIdees.fermer(); else choixIdees.ouvrir (jeu); }
private:
    // 0.16 : la velocite generale (force_globale, 0.14) passe dans le tiroir Avance ; la barre a le voyant VEL
    ChoixIdees choixIdees { processor }; // 0.14 selecteur d'idees (pose au-dessus de tout)
    droz::ui::BoutonIcone varier { droz::ui::BoutonIcone::Icone::de, "Varier" };
    juce::ComboBox cibleVarier;
    juce::TextButton boutonAvance { juce::String::fromUTF8 ("Avancé") };
    droz::ui::PadXY padEnergieVie, padRegistreClave; // les pads communs (droz/controles.h)
    std::array<juce::Rectangle<int>, 3> zonesVie;
    Tiroir tiroirAvance { juce::String::fromUTF8 ("Avancé") };
    std::vector<std::unique_ptr<Cellule>> cellulesAvance;
    std::array<droz::ui::BoutonIcone, 4> outils; // Selection, Crayon, Gomme, Velocite (0.16 : dessins communs, dans la grille)
    std::vector<int> pagesEntete; // 0.16 : les pages des en-tetes, dans l'ordre (pour leurs dessins)
    std::array<juce::TextButton, 2> octaveB; // 25/12 : octave plus bas / plus haut en un clic
    std::array<juce::TextButton, 2> mesuresB; // 0.21 : une mesure de moins / de plus (grille autonome)
    VoyantVel voyantVel;               // 0.16 : la velocite des notes posees, comme les voyants du DS
    juce::TextButton developper { juce::String::fromUTF8 ("Développer") }, contraster { "Contraster" },
                     depouiller { juce::String::fromUTF8 ("Dépouiller") }; // 0.16 : les gestes de Cosmogony
    std::array<droz::ui::BoutonIcone, 4> actionsGrille; // 0.16 : Annuler, Retablir, Copier, Coller la mesure
    juce::Rectangle<int> zoneGrille, barreEdition; // 0.16 : la grille et sa barre d'edition, dans un meme cadre
    void majOutils();
    juce::Rectangle<int> zoneQuoi, zoneAvant, zoneResumeAvance;
    std::vector<std::unique_ptr<LigneInteraction>> interactions;
    juce::TextButton interactionsUsine { juce::String::fromUTF8 ("Valeurs d'usine") };

    // Page Courbes
    std::vector<std::unique_ptr<LigneCourbe>> lignes;
    juce::TextButton muterCourbes { "Muter les courbes" }; // 25/12 : toutes les courbes (phrase comprise) en un clic
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aMuterCourbes;
    juce::TextButton muterPhrase; // 0.20 : la courbe de phrase seule
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aMuterPhrase;
    juce::TextButton plusCourbe { "+ courbe" }, moinsCourbe { juce::String::fromUTF8 ("− courbe") };

    // Des (page Jeu) : clic = petite dose, Maj-clic = grande
    std::array<droz::ui::BoutonIcone, 5> des; // 21/12 : le de commun de droz::ui sur tout ce qui tire au hasard
    int page = 0;

    // Page Jeu : 4 menus, 4 potards
    juce::ComboBox role, jeu, moteur, style;
    juce::ComboBox energieSource, quantif, freezeLongueur; // 0.16 : la longueur du freeze, a cote du flocon

    // Reglages propres au role (affiches selon le role choisi) et tiroirs
    std::vector<std::unique_ptr<Cellule>> cellulesRole;
    std::vector<Cellule*> visiblesRole;
    Cellule* cellule (const juce::String& id);
    std::vector<std::unique_ptr<Cellule>> cellulesVie, cellulesGrille, cellulesPhrase;
    Tiroir tiroirVie { juce::String::fromUTF8 ("Vie en détail") };
    Tiroir tiroirGrille { juce::String::fromUTF8 ("Grille d'Orbiter") };
    juce::TextButton boutonVie { juce::String::fromUTF8 ("Détail") }, boutonGrille { "Grille" };
    droz::ui::BoutonIcone genererGrille { droz::ui::BoutonIcone::Icone::de, juce::String::fromUTF8 ("Générer") };
    juce::TextButton boutonGamme { "Gamme" };
    juce::ComboBox grilleSource;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aGrilleSource;
    int tiroir = 0;
    int roleCellules = -1;
    droz::ui::Knob vie { "Vie", juce::String::fromUTF8 ("Combien la partie bouge d'un cycle à l'autre : 0 = l'idée telle quelle, 100 = elle varie beaucoup (notes voisines, silences, octaves, notes fantômes). Double-clic : 40."), " %" };
    droz::ui::Knob octave { "Registre", juce::String::fromUTF8 ("Monte ou descend la partie d'octaves entières. Double-clic : 0.") };
    droz::ui::Knob claveK { "Clave", juce::String::fromUTF8 ("Suit la clave du morceau (accents du Drum Sequencer, ou celle de Cosmogony). Jusqu'à 50 % : les notes sur un accent jouent plus fort. Au-delà : les notes voisines d'un accent viennent s'y poser. 0 : ignore la clave. Le détail (Suit ou Évite) est dans l'onglet Interactions. Double-clic : 50 %."), " %" };
    droz::ui::Knob energieFixe { juce::String::fromUTF8 ("Énergie"), juce::String::fromUTF8 ("Énergie utilisée quand la source est Fixe ou sans Cosmogony. Double-clic : 60."), " %" };

    // Gestes
    droz::ui::BoutonIcone regenerer { droz::ui::BoutonIcone::Icone::de, juce::String::fromUTF8 ("Régénérer") };
    juce::TextButton muter { "Muter" }, revenir { "Revenir" }, garder { "Garder" };
    droz::ui::BoutonIcone freeze { droz::ui::BoutonIcone::Icone::flocon }; // 0.16 : le flocon seul (Freeze dans la bulle) // 21/12 : flocon comme le Drum Sequencer
    droz::ui::BoutonIcone reglagesB { droz::ui::BoutonIcone::Icone::engrenage }; // 21/12 : taille de la fenetre + Sortie et reglages
    void menuReglages();
    void montrerAide();
    droz::ui::BoutonIcone aideB { droz::ui::BoutonIcone::Icone::aide }; // « ? » : touches et notes de commande
    droz::ui::PointInfo infoBas, infoDroite; // le « i » de chaque fenetre : l'aide de la page affichee
    bool phraseMain = false;
    juce::Rectangle<int> aideEdition, varierZone; // 0.8 : ligne d'aide de la grille, libelle « Varier »

    // Page Memoires : la Galaxie, ses 16 cases ; Program Change et CC de selecteur (gardes dans chaque case)
    juce::ComboBox galaxie;
    droz::ui::GrilleMemoires grilleMem; // les 16 cases communes : memes clics que le DS, Cosmogony et Biocycles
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
    droz::ui::BoutonIcone biblioB { droz::ui::BoutonIcone::Icone::bibliotheque, juce::String::fromUTF8 ("Bibliothèque") }; // 0.16 : le logo commun
    droz::ui::FenetreBibliotheque bibliotheque;
    juce::String messageBiblio;
    juce::uint32 messageBiblioDebut = 0;
    juce::Rectangle<int> zonePatterns;
    void majPatterns();
    void ouvrirBibliotheque();
    void direBiblio (const juce::String& t);

    // Page Sortie
    droz::ui::Knob canal { "Canal", juce::String::fromUTF8 ("Canal MIDI des notes jouées. Double-clic : 1.") };
    droz::ui::Knob canalCmd { "Commandes", juce::String::fromUTF8 ("Canal MIDI des notes de commande (carte commune Droz : 36-51 mémoires 1-16, 52 Régénérer, 54 Freeze, 58 Garder, 59 Muter, 60 Revenir, 61 Développer, 62 Contraster, 63 Dépouiller, 64/65 octave, 66-70 dés). Double-clic : 16.") };
    droz::ui::Knob bus { "Bus suivi", juce::String::fromUTF8 ("Bus de Cosmogony dont l'énergie est suivie. 0 = celui du rôle. Double-clic : 0.") };
    droz::ui::Knob freezeMesures { "Freeze", juce::String::fromUTF8 ("Longueur de la boucle figée par Freeze, en mesures. Double-clic : 1."), " mes." };
    juce::ToggleButton ecoute { juce::String::fromUTF8 ("Écoute") };

    std::unique_ptr<Combo> aRole, aMoteur, aStyle, aEnergieSource, aQuantif, aFreezeLongueur;
    std::unique_ptr<Slider> aClave;
    std::unique_ptr<Slider> aVie, aOctave, aEnergieFixe, aCanal, aCanalCmd, aBus, aFreezeMesures;
    std::unique_ptr<Bouton> aFreeze, aEcoute;

    int roleAffiche = -1;
    juce::String pied;

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
