#pragma once

#include "PluginProcessor.h"
#include <droz/boson.h>

#include <droz/ui.h>

#include <array>
#include <memory>

/** Ce qu'un glisser vertical regle sur une note (comme « Glisser » dans le prototype). */
enum class ModeGlisser { vel, prob, ecart, roll, pitch, glisse, cond };

/** La grille : en-tetes des pistes (couleur, nom, M, cadenas) et 12 pistes x 16 pas de la mesure affichee,
    avec ses calques (variation, fill) et la tete de lecture. Rendu calque sur le prototype.
    On y ecrit a la main : clic = poser / enlever, glisser vertical = velocite (ou le mode choisi),
    glisser horizontal = remplir la ligne, Ctrl + clic = roll, clic droit = effacer. */
class Grille final : public droz::ui::Visual, public juce::TooltipClient
{
public:
    explicit Grille (PluginProcessor& p) : processor (p) {}

    void draw (juce::Graphics& g, juce::Rectangle<float> area, double seconds) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    juce::String getTooltip() override;

    juce::Rectangle<int> ligne (juce::Rectangle<int> zone, int v) const;
    int nbV = dds::nbPistes; // pistes affichees (kit + ajoutees)
    static constexpr int largeurNoms = 236, hauteurLigne = 31, espaceGroupe = 20;

    int mesureAffichee = 0; // 0..3 dans le cycle
    bool suivre = true, voirVariations = true, voirFills = true;
    ModeGlisser mode = ModeGlisser::vel;
    bool modePitch = false; // bouton Pitch : glisser regle la hauteur (Alt : le roll glisse)
    int memVel = 100, memProb = 100; // valeurs des nouveaux pas (voyants Vel / Prob)
    std::function<void()> surEdition; // l'interface coupe "Suivre" des qu'on ecrit

    int mesureVue() const;
    int partieVue() const;

private:
    void calculer();
    juce::Rectangle<float> rectCase (juce::Rectangle<int> zone, int v, int s) const;
    /** Colonnes affichees : la mesure, ou plus si une piste est plus longue (polymetrie). */
    int colonnes() const noexcept;
    int longueur (int v) const noexcept { return dds::longueurPiste (vu, v); }
    bool caseSous (juce::Point<int> p, int& v, int& s) const;
    juce::Rectangle<int> boutonMuet (juce::Rectangle<int> zone, int v) const;
    juce::Rectangle<int> boutonSolo (juce::Rectangle<int> zone, int v) const;
    juce::Rectangle<int> boutonVerrou (juce::Rectangle<int> zone, int v) const;
    juce::Rectangle<int> boutonDe (juce::Rectangle<int> zone, int v) const;
    juce::Rectangle<int> boutonReglages (juce::Rectangle<int> zone, int v) const;
    void menuPiste (int v);
    void menuStyleGroupe (int g);
    juce::Rectangle<int> enTeteGroupe (juce::Rectangle<int> zone, int g) const;
    const dds::Pas& base (int partie, int v, int s) const { return (partie == 1 ? b : a).pistes[v].pas[s]; }
    void modifierToutePiste (int v, int champ, int choix);
    void dessinerNote (juce::Graphics&, juce::Rectangle<float> c, const dds::Pas& x, juce::Colour col, float alpha, bool trait) const;

    PluginProcessor& processor;
    dds::Reglages vu {};
    uint32_t versionVue = 0;
    bool aCalculer = true;
    dds::Motif a, b;
    dds::CacheArc cacheArc;
    dds::Kit kit;
    std::unique_ptr<dds::Evolution> evolution; // pattern du cycle qui joue (evolution)
    int cycleVu = 0;
    double evoVue = 0.0;

    enum class Geste { aucun, ajuster, peindre };
    Geste geste = Geste::aucun;
    ModeGlisser modeGeste = ModeGlisser::vel;
    int gv = -1, gs = -1, partieGeste = 0, valeurDepart = 100, yDepart = 0;
    bool bouge = false, ajout = true;
    bool visite[dds::maxPas] {};
    int survolV = -1, survolS = -1;
    int pisteTiree = -1;
    // 0.12 : glisser verticalement le nom d'une piste = regler tous ses pas (mode Glisser, Maj, Alt), de cote = l'exporter
    bool pisteReglee = false;
    ModeGlisser modePiste = ModeGlisser::vel;
    dds::Pas pisteDepart[dds::maxPas] {};
    int partiePiste = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Grille)
};

/** Voyants « Vél » et « Prob » (comme XO) : valeur des nouveaux pas ; glisser verticalement ou molette. */
class Voyants final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Voyants (Grille& g) : grille (g) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    int cible (juce::Point<float> p) const { return p.x < getWidth() * 0.45f ? 0 : 1; }
    Grille& grille;
    int enCours = -1, depart = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Voyants)
};

/** Une rangee de cases numerotees 1 a 5 : la dose (remplie jusqu'au niveau) ou l'intensite (escalier). */
class Echelle final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Echelle (PluginProcessor& p, const char* id, bool escalier) : processor (p), parametre (id), enEscalier (escalier) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent& e) override { mouseDown (e); }
    int valeur() const;

private:
    juce::Rectangle<float> caseN (int i) const;
    PluginProcessor& processor;
    const char* parametre;
    bool enEscalier;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Echelle)
};

/** Pad XY des gestes : deux parametres a la fois (Forme : Complexite / Symetrie ; Montee : Densite / Energie). */
class PadXY final : public juce::Component, public juce::SettableTooltipClient
{
public:
    PadXY (PluginProcessor& p, const char* idX, const char* idY, const char* nomX, const char* nomY)
        : processor (p), px (idX), py (idY), nx (nomX), ny (nomY) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    bool montrerArc = false; // ligne orange : le chemin de l'arc autour du point (pad Montee)
    bool inverserY = false;  // 0.12 : pad Forme, l'axe vertical montre l'asymetrie (1 - symetrie)

private:
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (1.0f); }
    void regler (juce::Point<float> p);
    PluginProcessor& processor;
    const char *px, *py, *nx, *ny;
    bool tire = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PadXY)
};

/** Banques A a D et 16 pads : vide = ranger ; plein = rappeler (a la bascule) ; Maj + clic = ecraser ;
    Alt + clic = vider ; pastille = couleur ; double-clic ou clic droit = renommer et menu. */
class PadsMemoire final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PadsMemoire (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    int banque = 0;

private:
    juce::Rectangle<float> pad (int i) const;
    juce::Rectangle<float> boutonBanque (int k) const;
    juce::Rectangle<float> pastille (int i) const { return pad (i).removeFromTop (24.0f).removeFromRight (24.0f).reduced (3.0f); }
    void renommer (int m);
    void choisirCouleur (int m);
    PluginProcessor& processor;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PadsMemoire)
};

/** Bouton au style du prototype : gris quand il est allume (ou la couleur donnee), texte en capitales. */
class Bouton : public juce::TextButton
{
public:
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::Colour fondOn { 0xff4a525b }, bordOn { 0xffc9ced3 }, texteOn { juce::Colours::white };
    juce::Colour texteOff { 0xffeceff1 }, bordOff { 0xff3a4047 };
    juce::Colour pastille { juce::Colours::transparentBlack }; // petit carre de couleur avant le texte (calques)
    enum class Icone { aucune, flocon, cycle };
    Icone icone = Icone::aucune; // Freeze : flocon ; Tournent : fleches en cycle (a la place du texte)
};

/** Clips MIDI : fichier temporaire, glisser vers le DAW, ou enregistrer. */
struct ClipMidi
{
    static juce::File ecrire (PluginProcessor&, const PluginProcessor::OptionsExport&);
    static void glisser (PluginProcessor&, const PluginProcessor::OptionsExport&, juce::Component* source);
    static void enregistrer (PluginProcessor&, const PluginProcessor::OptionsExport&, std::unique_ptr<juce::FileChooser>& chooser);
};

/** Une tuile d'export : mini-rouleau des notes, a glisser dans le DAW (clic : enregistrer). */
class TuileExport final : public juce::Component, public juce::SettableTooltipClient
{
public:
    TuileExport (PluginProcessor& p, std::unique_ptr<juce::FileChooser>& fc) : processor (p), chooser (fc) {}
    void regler (const PluginProcessor::OptionsExport& o, const juce::String& titre, const juce::String& sousTitre);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { parti = false; } // Windows : le mouseUp peut ne jamais arriver apres un glisser
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    PluginProcessor& processor;
    std::unique_ptr<juce::FileChooser>& chooser;
    PluginProcessor::OptionsExport options;
    std::vector<PluginProcessor::NoteExport> notes;
    juce::String titre, sous;
    bool parti = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuileExport)
};

/** Le menu « Export MIDI » (comme XLN / XO) : options, puis le tout, les parties et chaque piste a glisser. */
class PanneauExport final : public juce::Component
{
public:
    explicit PanneauExport (PluginProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void rafraichir();
    std::function<void()> fermer;

private:
    PluginProcessor& processor;
    std::unique_ptr<juce::FileChooser> chooser;
    Bouton variations, fills, courbesB, fermerB, tempoDaw, tempoStyle;
    std::array<Bouton, 3> cycles;
    PluginProcessor::OptionsExport base;
    TuileExport tout { processor, chooser }, partieA { processor, chooser }, partieB { processor, chooser };
    std::array<std::unique_ptr<TuileExport>, dds::maxPistes> pistes;
    int nbPistesVisibles = 0;
    bool avecB = true;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanneauExport)
};

/** Curseur du prototype : piste epaisse, valeur en couleur, poignee ronde. */
class Curseur final : public juce::Slider
{
public:
    Curseur() : juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox) {}
    void paint (juce::Graphics&) override;
    juce::Colour couleur { 0xffff5b1f };
};

/** Menu des styles : rangés par familles, avec une recherche (taper quelques lettres, Entrée = le premier). */
class ComboStyle final : public juce::ComboBox
{
public:
    void showPopup() override;
};

/** Point « i » d'un panneau : son aide au survol, ou dans une bulle au clic. */
class PointInfo final : public juce::Component, public juce::SettableTooltipClient
{
public:
    PointInfo() { setRepaintsOnMouseActivity (true); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
};

/** Bouton icone : cadenas, fleche ◀, de, engrenage, croix. */
class BoutonIcone final : public juce::Button
{
public:
    enum Forme { cadenas, precedent, de, engrenage, croix };
    explicit BoutonIcone (Forme f) : juce::Button ("icone"), forme (f) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    Forme forme;
};

/** Onglet Jeu, comme le prototype : curseurs a de, fill (type, verrou, retour), variations, groove importe. */
class PanneauJeu final : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    explicit PanneauJeu (PluginProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void maj(); // etat des boutons (appele par le minuteur de l'interface)
    bool isInterestedInFileDrag (const juce::StringArray& f) override;
    void filesDropped (const juce::StringArray& f, int, int) override;

private:
    void importer (const juce::File& f);
    PluginProcessor& processor;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    struct Ligne
    {
        juce::String id, nom;
        juce::Colour couleur;
        Curseur curseur;
        BoutonIcone de { BoutonIcone::de };
        std::unique_ptr<SliderAttachment> attachment;
    };
    std::array<Ligne, 7> lignes; // 0.12 : vie, evolution, variation (Ornements), vie_fills, vie_courbes, swing, humain
    Bouton detailsB;
    bool details = false; // la fenetre de detail de la Vie (a la place de Fill, Swing, Humain, Groove)
    juce::ComboBox retourBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> retourAttachment;
    BoutonIcone garderEvo { BoutonIcone::cadenas }, deJeu { BoutonIcone::de };
    Bouton fills, changent, importerB;
    std::unique_ptr<ButtonAttachment> fillsAttachment;
    juce::ComboBox typeFill, longueurFill;
    std::unique_ptr<ComboAttachment> typeAttachment, longueurAttachment;
    BoutonIcone verrouFill { BoutonIcone::cadenas }, precedentFill { BoutonIcone::precedent }, verrouVar { BoutonIcone::cadenas };
    Curseur doseGroove;
    BoutonIcone retirerGroove { BoutonIcone::croix };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String message;
    juce::Random alea;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanneauJeu)
};

/** Courbes CC (comme le prototype) : chacune parle a une piste ou a un groupe ; generees avec le style, ou dessinees au crayon. */
class PanneauCourbes final : public juce::Component
{
public:
    explicit PanneauCourbes (PluginProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void maj(); // appele par le minuteur : reconstruit si les courbes ou le pattern ont change

    static constexpr int maxAffichees = dds::Courbes::max;

private:
    struct Carte final : public juce::Component, public juce::SettableTooltipClient
    {
        Carte (PanneauCourbes& p, int i);
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        void majControles();
        juce::Rectangle<float> zoneTrace() const;
        juce::Rectangle<int> zoneNombre() const;
        void peindre (int k, float v);

        PanneauCourbes& panneau;
        int i;
        juce::ComboBox cible, param, forme;
        BoutonIcone verrou { BoutonIcone::cadenas }, de { BoutonIcone::de }, croix { BoutonIcone::croix };
        Bouton on;
        // crayon
        bool dessine = false, ligne = false, parTemps = false, surNombre = false;
        int k0 = 0, lk = 0, nombreDepart = 0;
        float v0 = 0, lv = 0;
        dds::Courbe enCours, base;
    };

    void calculer();
    PluginProcessor& processor;
    std::vector<std::unique_ptr<Carte>> cartes;
    Bouton ajouter;
    // valeurs affichees : 4 mesures (comme drawCurve du prototype), calculees quand le pattern change
    int valeurs[dds::Courbes::max][4 * dds::maxPas] {};
    int N = 16, bt = 4, nbVu = -1;
    uint32_t versionVue = 0;
    dds::Reglages rVu {};
    dds::Kit kit;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanneauCourbes)
};

/** Preferences (engrenage) : sortie MIDI et son d'ecoute. */
class PanneauPreferences final : public juce::Component
{
public:
    explicit PanneauPreferences (PluginProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void()> fermer, revoirVisite;

private:
    PluginProcessor& processor;
    Bouton fermerB, ecoute, visiteB;
    std::array<juce::ToggleButton, dds::regles::nb> regles;
    juce::ToggleButton suitCosmogony; // 0.13
    juce::ToggleButton vieCosmogony;  // 0.13
    juce::ToggleButton tonaliteCosmogony; // 0.13
    juce::ToggleButton snapshotsCosmogony; // 0.13
    juce::ToggleButton jeuCosmogony; // 0.14
    juce::Slider canalCommandes { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> commandesAttachment;
    juce::Slider canal { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Slider volume { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> canalAttachment, volumeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ecouteAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanneauPreferences)
};

/** Visite guidee (tuto du prototype) : 5 etapes, une bulle sous la zone eclairee. Seule la bulle prend la souris. */
class Visite final : public juce::Component
{
public:
    struct Etape
    {
        juce::Rectangle<int> cible;
        juce::String titre, texte;
        std::function<void()> avant;
    };
    Visite();
    void demarrer (std::vector<Etape> e);
    std::function<void()> fini;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool hitTest (int x, int y) override { return bulle().contains (x, y); }

private:
    void aller (int i);
    juce::Rectangle<int> bulle() const;
    std::vector<Etape> etapes;
    int etape = -1;
    Bouton passer, suivant;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Visite)
};

/** Petit bouton icone (annuler / retablir). */
class Icone final : public juce::Button
{
public:
    explicit Icone (bool retablir) : juce::Button (retablir ? "retablir" : "annuler"), versLaDroite (retablir) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;

private:
    bool versLaDroite;
};

/** Tout le contenu, dessine a sa taille de base puis mis a l'echelle d'un bloc par l'editeur. */
class Contenu final : public juce::Component, private juce::Timer
{
public:
    explicit Contenu (PluginProcessor&);
    ~Contenu() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

    std::function<void (int)> changerTaille;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void choisirValeur (const char* id, int valeur);
    juce::Rectangle<int> caseMesure (int i) const;
    void majBoutons();
    void montrerOnglet (int onglet);

    PluginProcessor& processor;
    droz::ui::LookAndFeel look;

    ComboStyle styleBox;
    juce::ComboBox formeBox, tailleBox, mesureBox;
    std::unique_ptr<ComboAttachment> styleAttachment, formeAttachment, mesureAttachment;
    Icone annulerB { false }, retablirB { true };

    std::array<Bouton, 4> varBoutons, fillBoutons;
    std::array<Bouton, 3> arcBoutons;
    juce::ComboBox arcFormeBox, arcProfondeurBox;
    std::unique_ptr<ComboAttachment> arcFormeAttachment, arcProfondeurAttachment;
    std::array<std::unique_ptr<ButtonAttachment>, 4> varAttachments, fillAttachments;

    std::array<Bouton, 5> modes;
    Bouton copierB, effacerB, suivreB, calqueVar, calqueFill;
    Bouton pitchB;
    juce::ComboBox gammeBox;
    std::unique_ptr<ComboAttachment> gammeAttachment;
    Grille grille;
    Voyants voyants { grille };

    Echelle dose, intensite, dropIntensite;
    Bouton muterBouton;
    std::array<Bouton, 3> regenParties; // 0.13 : Regenerer seulement kick+snare, hats ou percus
    std::array<Bouton, 3> bascules;
    std::array<PointInfo, 6> infos; // sequence, regeneration, memoires/jeu, gestes, grille, courbes
    // 0.12 : Drop et Freeze (panneau Regeneration), arc qui finit en drop
    Bouton dropB, freezeB, rotationB, arcDropB;
    float dropVu = -2.0f;
    bool sourceVue = false;
    juce::ComboBox dropMonteeBox, dropRespBox, freezeLongueurBox;
    std::unique_ptr<ComboAttachment> dropMonteeAtt, dropRespAtt, freezeLongueurAtt;
    std::unique_ptr<ButtonAttachment> freezeAtt, rotationAtt, arcDropAtt;

    Bouton ongletMemoires, ongletJeu;
    int onglet = 0;
    PadsMemoire pads;

    PadXY forme, montee;
    BoutonIcone deForme { BoutonIcone::de }, deMontee { BoutonIcone::de };

    PanneauJeu jeu { processor };
    PanneauCourbes courbesPanneau { processor };
    BoutonIcone prefsB { BoutonIcone::engrenage };
    PanneauPreferences panneauPrefs { processor };

    Bouton exportB, patternsB, ajouterPisteB, courbesVisB;
    void menuPatterns();
    juce::Rectangle<float> caseArc (int b, int Lb) const;
    void voirMesure (int bar);
    void sauterAuCalque (bool fill);
    int voyantsVus[2] { 100, 100 };
    juce::String typesFillVus[4]; // 0.12 : types des prochains fills affiches sous les cases
    Visite visite;
    void lancerVisite();
    static juce::File fichierVisite();
    /** Message passager dans le pied de page (8 s). */
    void message (const juce::String& t);
    juce::String messageTexte;
    // 0.13 : ce que Cosmogony publie, lu par l'interface elle-meme (pas par le fil audio), affiche en bas a droite
    droz::boson::Lien bosonUI;
    droz::ui::VoyantBoson voyantBoson;
    juce::String texteCosmo;
    juce::String cosmoTexte() const;
    juce::uint32 messageDebut = 0;
    void demanderNom (const juce::String& titre, std::function<void (juce::String)> fait);
    std::unique_ptr<juce::AlertWindow> fenetreNom;
    std::array<Bouton, 3> vitesses;
    PanneauExport panneauExport { processor };
    int mesureTiree = -1;
    bool tirageFait = false;

    juce::TooltipWindow tooltips { this };
    int derniereMesure = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Contenu)
};

class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    PluginProcessor& processor;
    Contenu contenu;
    bool ready = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
