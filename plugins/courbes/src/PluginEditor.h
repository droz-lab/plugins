#pragma once

#include <droz/bibliotheque_ui.h>

#include "PluginProcessor.h"
#include "Specimens.h"
#include "Panneaux.h"

#include <droz/controles.h>
#include <droz/icones.h>
#include <droz/panneaux.h>
#include <droz/ui.h>

#include <functional>

/** Couleurs de Courbes : celles de l'habillage Droz (droz::ui), et une couleur de piste par courbe. */
namespace palette
{
const juce::Colour fond = droz::ui::colours::background;
const juce::Colour panneau = droz::ui::colours::panel;
const juce::Colour panneauClair = droz::ui::colours::background; // encart dans un cadre
const juce::Colour grille = droz::ui::colours::line.withAlpha (0.45f);
const juce::Colour grilleForte = droz::ui::colours::line;
const juce::Colour grilleMesure = droz::ui::colours::dim.withAlpha (0.55f);
const juce::Colour texte = droz::ui::colours::text;
const juce::Colour texteDoux = droz::ui::colours::dim;
const juce::Colour lecture = droz::ui::colours::text;
const juce::Colour accent = droz::ui::colours::accent;

/** Couleur de chaque courbe (couleurs de pistes de droz::ui). */
/** Couleur d'une courbe. 0.9.2 : la courbe 1 tire un peu vers l'ambre, pour ne pas se confondre avec l'orange
    general de l'interface (boutons, Map, tiroir ouvert). Demande Zomban. */
inline juce::Colour onglet (int t)
{
    const auto c = droz::ui::colours::track (t);
    return t == 0 ? c.withRotatedHue (0.03f).brighter (0.12f) : c;
}
} // namespace palette

/** Bouton d'onglet : couleur, insecte, numero, CC, et un point quand l'onglet est actif. */
class BoutonOnglet final : public juce::Button
{
public:
    explicit BoutonOnglet (int index);
    void setInfos (bool actif, int cc, bool evolution, bool visible, float valeur, const juce::String& cible, bool sortieCc,
                   const juce::String& famille, float potard, std::pair<float, float> plage);
    void paintButton (juce::Graphics&, bool survol, bool appui) override;
    std::function<void()> onMenu; // clic droit : menu de la courbe (retirer le mapping...)
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() && onMenu != nullptr)
            onMenu();
        else
            juce::Button::mouseDown (e);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! e.mods.isPopupMenu())
            juce::Button::mouseUp (e);
    }

private:
    int index;
    bool actif = false, evolution = false, visible = true;
    float valeur = -1.0f; // derniere valeur envoyee (0..1), -1 : rien
    float potard = 0.5f;  // 0.19 : le point autour duquel la courbe bouge, et la plage parcourue
    std::pair<float, float> plage { 0.0f, 1.0f };
    int cc = 0;
    juce::String cible, famille;
    bool sortieCc = false;
};

/** Curseur qu'une courbe peut piloter (0.19) : Map allume, le toucher le donne a une courbe ; clic droit : choisir laquelle. */
class CurseurPilotable final : public juce::Slider
{
public:
    using juce::Slider::Slider;
    std::function<bool (const juce::MouseEvent&)> intercepter; // vrai : le clic n'est pas pour le curseur
    void mouseDown (const juce::MouseEvent& e) override
    {
        pris = intercepter != nullptr && intercepter (e);
        if (! pris)
            juce::Slider::mouseDown (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (! pris) juce::Slider::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! pris) juce::Slider::mouseUp (e); }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (! pris) juce::Slider::mouseDoubleClick (e); }

private:
    bool pris = false;
};

/** Bouton "ALL ..." : le texte est barre quand ce n'est pas le cas pour toutes les courbes. */
class BoutonTous final : public juce::TextButton
{
public:
    void setBarre (bool b)
    {
        if (b != barre)
        {
            barre = b;
            repaint();
        }
    }
    void paintButton (juce::Graphics&, bool survol, bool appui) override;

private:
    bool barre = true;
};

/** v1.0 : Export MIDI : un clic ecrit le clip dans le dossier Exports, un glisser le depose sur une piste du DAW. */
class BoutonExport final : public juce::TextButton
{
public:
    std::function<juce::StringArray()> fichiers; // rend le clip et renvoie ses fichiers
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (glisse || e.getDistanceFromDragStart() < 8 || fichiers == nullptr)
            return;
        glisse = true;
        const auto liste = fichiers();
        if (! liste.isEmpty())
            juce::DragAndDropContainer::performExternalDragDropOfFiles (liste, false, this);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        const bool etaitGlisse = glisse;
        glisse = false;
        if (! etaitGlisse)
            juce::TextButton::mouseUp (e);
        else
            setState (juce::Button::buttonNormal);
    }

private:
    bool glisse = false;
};

/** Petite vue d'une courbe, sans edition (courbe jouee, prochaine courbe). */
class MiniVue final : public juce::Component, public juce::SettableTooltipClient
{
public:
    void setCourbe (const courbes::Courbe* c, juce::Colour couleur, const juce::String& titre);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (onClic && ! vide && e.getDistanceFromDragStart() < 4)
            onClic (e.mods);
    }
    std::function<void (const juce::ModifierKeys&)> onClic;

private:
    courbes::Courbe courbe;
    bool vide = true;
    juce::Colour couleur;
    juce::String titre;
};

/** Zone ou l'on voit et modifie les courbes : une courbe (onglet affiche) ou plusieurs superposees.
    Points selectionnables sur plusieurs courbes a la fois, deplacement et etirement de la selection. */
class VueCourbe final : public juce::Component, public juce::SettableTooltipClient
{
public:
    VueCourbe();

    void setCourbe (int onglet, const courbes::Courbe& c);
    const courbes::Courbe& getCourbe (int onglet) const noexcept { return calques[static_cast<size_t> (onglet)].courbe; }
    /** Visible : dessinee. Modifiable : ses points se selectionnent et se deplacent. */
    void setCalque (int onglet, bool visible, bool modifiable);
    /** Onglet principal : sa couleur, son remplissage, sa grille, les points ajoutes au double-clic. */
    void setActif (int onglet);
    /** Courbe jouee par l'evolution sur l'onglet principal (dessinee par-dessus), sinon nullptr. */
    void setJouee (const courbes::Courbe* c);
    /** v0.8 : ce que la courbe envoie vraiment (Decalage, Tilt, Minimum / Maximum, Lissage), dessine par-dessus. */
    struct Sortie
    {
        float decalage = 0.0f, potard = 0.5f, moins = -0.5f, plus = 0.5f, amount = 1.0f, tilt = 0.0f;
        float lissage = 0.0f; // constante de temps, en fraction du cycle
        bool operator== (const Sortie&) const = default;
    };
    void setSortie (const Sortie& s);
    void setLecture (int onglet, float phase);
    void setGrille (double cases, double casesParTemps, double casesParMesure);
    void setAimant (bool a) noexcept { aimant = a; }
    void setCrayon (bool c) noexcept { crayon = c; }
    void setInsectes (bool i) { insectes = i; repaint(); }
    bool enTrainDeModifier() const noexcept { return mode != Mode::rien; }
    int nombreChoisis() const noexcept;

    std::function<void()> onDebutModif;          // juste avant une modification (pour Annuler)
    std::function<void (uint32_t)> onModif;      // apres une modification : masque des onglets touches

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    enum class Mode
    {
        rien,
        deplacer,
        etirer,
        tension,
        cadre,
        dessin
    };
    enum Poignee : int
    {
        aucune = 0,
        gauche = 1,
        droite = 2,
        haut = 4,
        bas = 8
    };
    struct Ref
    {
        int t = -1, i = -1;
        bool valide() const noexcept { return t >= 0 && i >= 0; }
    };
    struct Calque
    {
        courbes::Courbe courbe;
        bool visible = false, modifiable = false;
        float lecture = 0.0f;
    };

    juce::Rectangle<float> zone() const;
    juce::Point<float> versEcran (float x, float y) const;
    juce::Point<float> versCourbe (juce::Point<float> ecran) const;
    float aimanterX (float x, const juce::ModifierKeys&) const;
    float aimanterY (float y, const juce::ModifierKeys&) const;
    Ref pointSous (juce::Point<float> ecran) const;
    static int segmentSous (const courbes::Courbe&, float xCourbe);
    int courbeSous (juce::Point<float> ecran) const; // onglet dont la ligne passe sous la souris, ou -1
    juce::Rectangle<float> boiteSelection (const std::array<Calque, nombreOnglets>&) const; // coordonnees courbe
    juce::Rectangle<float> boiteEcran() const;
    int poigneeSous (juce::Point<float> ecran) const;
    uint32_t masqueChoisis() const noexcept;
    void toutDeselectionner();
    void modifie (uint32_t masque);
    void debut();
    void supprimerSelection();
    void menuPoint (Ref);
    void appliquerTrace();
    juce::Path chemin (const courbes::Courbe&) const;

    std::array<Calque, nombreOnglets> calques, depart;
    int actif = 0;
    courbes::Courbe jouee;
    bool afficheJouee = false;
    Sortie sortie;
    juce::Path cheminSortie (const courbes::Courbe&) const;
    double cases = 16.0, casesParTemps = 4.0, casesParMesure = 16.0;
    bool aimant = true, crayon = false, insectes = true;
    std::vector<juce::Point<float>> trace; // trait du crayon, en coordonnees courbe
    Ref survole, saisi;
    Mode mode = Mode::rien;
    int poignee = aucune;
    juce::Point<float> debutSouris;
    juce::Rectangle<float> cadre;
    int calqueTension = -1, segmentTension = -1;
    float tensionDepart = 0.0f;
    bool dejaNote = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VueCourbe)
};

/** Grand visuel : les dernieres generations de l'evolution cote a cote, la generation en cours se dessine
    au fil de la lecture (a droite), la suite prevue de la courbe en pointilles devant la tete de lecture. */
class VueGenerations final : public droz::ui::Visual, public juce::SettableTooltipClient
{
public:
    explicit VueGenerations (PluginProcessor&);
    void setActif (int t) noexcept { actif = t; }
    bool specimensVisibles = true; // v1.0 : reglage "Specimens"
    void draw (juce::Graphics&, juce::Rectangle<float> zone, double secondes) override;
    /** Recupere les valeurs jouees depuis le fil audio (appele par le minuteur de l'editeur). */
    void lire();

private:
    PluginProcessor& processor;
    int actif = 0;
    std::array<std::vector<PluginProcessor::Trace>, nombreOnglets> points;
    std::vector<PluginProcessor::Trace> tampon = std::vector<PluginProcessor::Trace> (PluginProcessor::tailleTrace);
    double dernierTemps = -1.0;
};

class PluginEditor final : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    /** Un tour de minuteur tout de suite (captures et essais sans boucle de messages). */
    void rafraichir() { timerCallback(); }
    void ouvrirPanneau (bool reglages) { reglages ? ouvrirReglages() : lancerTuto(); } // apercu (tests)
    void apercuFiches() { ouvrirFiches(); }

    // v0.6 : glisser un .vst3 ou un .vstpreset sur Courbes.
    bool isInterestedInFileDrag (const juce::StringArray& fichiers) override;
    void filesDropped (const juce::StringArray& fichiers, int x, int y) override;

private:
    /** Un slider horizontal avec son nom (au-dessus ou a gauche). */
    struct Reglette
    {
        CurseurPilotable slider { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
        juce::Label nom;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attache;
    };
    /** Un reglage d'evolution (commun ou propre a l'onglet) : nom, slider, pourcentage reel. */
    struct LigneEvo
    {
        juce::Label nom, pourcent;
        juce::Slider slider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
        juce::TextButton seule; // familles : "ne garder que celle-ci"
    };
    struct Etat
    {
        courbes::Courbe courbe;
        int famille = 0, membre = 0;
        courbes::Reglage reglage;
        bool modifiee = false;
    };
    using Instantane = std::array<Etat, nombreOnglets>; // tous les onglets (la selection peut toucher plusieurs courbes)
    using AttacheBouton = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using AttacheSlider = juce::AudioProcessorValueTreeState::SliderAttachment;

    void timerCallback() override;
    void preparerNom (juce::Label&, const juce::String& texte);
    void preparerReglette (Reglette&, const juce::String& nom, const juce::String& aide, int largeurTexte);
    void preparerBascule (juce::TextButton&, const juce::String& texte, const juce::String& aide);
    void preparerBouton (juce::TextButton&, const juce::String& texte, const juce::String& aide, std::function<void()> action);
    void lierOnglet (int t);
    void attacher (Reglette&, const char* base);

    // Courbe de l'onglet affiche.
    Etat etatActuel() const;
    void appliquer (const Etat&, bool memoriserAvant);
    Etat etatOnglet (int t) const;
    void majCalques();
    void memoriser();
    void annuler();
    void apresAnnulation (const juce::String& quoi);
    void retablir();
    void choisirMembre (int famille, int membre);
    void generer (bool toutAuHasard);
    void regenerer();
    void transformer (std::function<bool (courbes::Courbe&)>);
    void afficherReglages();
    void majTitreMembre();
    void envoyerCourbe();
    void reprendreCourbe();
    void majLongueurs();
    void majGrille();
    void menuMesCourbes();
    void menuDesSeeds();
    PluginProcessor::Seed seedActuelle() const;
    bool evolutionAllumee (int t) const;
    juce::File fichierMesCourbes() const;

    // Evolution.
    bool evoCommune() const;
    void majEvolution (bool forcer);
    void appliquerStyle (int style);
    void reglerFamilles (std::function<float (int famille)>);

    static void placer (Reglette&, juce::Rectangle<int> zone, bool nomAGauche, int largeurNom);

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree
    int onglet = 0;

    droz::ui::LookAndFeel style;
    juce::TooltipWindow infobulles { this, 500 };

    juce::Label titre, version;
    juce::OwnedArray<BoutonOnglet> onglets;

    // Formes et familles.
    juce::ComboBox familles;
    juce::TextButton precedent { "<" }, suivant { ">" }, relancer;
    droz::ui::BoutonIcone boutonGenerer { droz::ui::BoutonIcone::Icone::de }, mesCourbes { droz::ui::BoutonIcone::Icone::bibliotheque };
    juce::Label nomMembre;
    std::array<Reglette, courbes::nombreReglages> reglagesFamille;

    // Outils.
    droz::ui::BoutonIcone boutonAnnuler { droz::ui::BoutonIcone::Icone::annuler }, boutonRetablir { droz::ui::BoutonIcone::Icone::retablir };
    panneaux::BoutonCrayon boutonCrayon;
    juce::TextButton boutonInsectes, boutonPanneau, boutonInverser, boutonRetourner, boutonDoubler, boutonMoitie,
        boutonCopier, boutonColler;
    // v0.7 : tout muter, tout en solo, toute l'evolution (barres quand ce n'est pas le cas partout).
    BoutonTous toutMute, toutSolo, toutEvol;
    void majTous();
    // Dans chaque onglet : Visible, Solo, Mute.
    std::array<juce::TextButton, nombreOnglets> boutonsVisible, boutonsSolo, boutonsMute;
    std::array<CurseurPilotable, nombreOnglets> potards; // 0.19 : le point autour duquel la courbe bouge (bouclable dans Cosmogony)
    // 0.19 : les reglages de la courbe affichee qu'une autre courbe peut piloter.
    struct Pilotable { int reglage; CurseurPilotable* curseur; juce::Label* nom; juce::String texte; int source = -2; };
    std::vector<Pilotable> pilotables;
    void preparerPilotables();
    void majPilotables();
    bool clicPilotable (const juce::MouseEvent&, int courbe, int reglage, juce::Component& ou);
    void menuPilotable (int courbe, int reglage, juce::Component& ou);
    void brancher (int courbe, int reglage, int source);
    std::array<std::unique_ptr<AttacheBouton>, nombreOnglets> attachesSolo, attachesMute, attachesEvolutionOnglet;

    VueCourbe vue;
    juce::Label aide;

    // v0.5 : chaine de plugins, Map, courbes ouvertes, grand visuel.
    void menuEmplacement (int e);
    void chargerDans (int e, const juce::File& paquet);
    void majChaine();
    void message (const juce::String& texte);
    std::array<panneaux::BoutonEmplacement, Hote::maxPlugins> emplacements;
    panneaux::BoutonMap boutonMap;
    juce::TextButton boutonAjouter, sortieCc;
    droz::ui::BoutonIcone autreFamille { droz::ui::BoutonIcone::Icone::de };
    std::array<juce::TextButton, nombreOnglets> boutonsFermer;
    std::unique_ptr<AttacheBouton> attacheSortieCc;
    VueGenerations generations { processor };
    juce::ComboBox iterations;
    juce::Label nomIterations;
    std::unique_ptr<juce::FileChooser> choixFichier;
    int compteurToucheConnu = 0, versionChaineConnue = -1, nbCourbesConnu = -1;
    juce::String texteMessage;
    double finMessage = 0.0;
    juce::Rectangle<int> zoneChaine, zoneVisuel, zonePied;

    // v0.6 : memoire et role de la courbe affichee.
    juce::Label titreMemoire, nomRole, nomReference;
    juce::ComboBox role, reference;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attacheRole, attacheReference;
    Reglette couplage, grain;
    juce::TextButton epingler, oublierMemoire, aideMemoire;
    void montrerAide (juce::Component& depuis, const juce::String& texte);
    int nbEpinglesConnu = -1;
    void majEpingles();

    // v0.7 : parties A a D, ensembles, tilt, variations sur la fin.
    droz::ui::GrilleMemoires memoires; // 0.15 : les 16 memoires de la Galaxy, version reduite des cases communes
    juce::ComboBox galaxieChoix; // 0.11 : Galaxy 1 a 16, comme Cosmogony
    droz::ui::BoutonIcone boutonEnsembles { droz::ui::BoutonIcone::Icone::bibliotheque };
    droz::ui::FenetreBibliotheque bibliotheque; // navigateur de la bibliotheque commune (Kits, Courbes, Evolution...)
    void majParties();
    void menuEnsembles();
    int partiesConnues = -1;
    Reglette tilt;
    juce::Label nomZone;
    juce::ComboBox zone;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attacheZone;

    // Temps.
    CurseurPilotable longueur { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Label nomLongueur;
    std::unique_ptr<juce::ParameterAttachment> attacheLongueur;
    std::vector<int> longueursAutorisees;
    bool ternaireConnu = true;
    juce::TextButton ternaire, grilleTernaire, boutonAimant;
    std::unique_ptr<AttacheBouton> attacheTernaire, attacheGrilleTernaire;
    juce::ComboBox grille, depart;
    juce::Label nomGrille, nomDepart;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attacheGrille, attacheDepart;
    Reglette swing;

    // Sortie.
    Reglette decalage, amount, minimum, maximum, lissage;
    juce::TextButton ecoute;
    std::unique_ptr<AttacheBouton> attacheEcoute;
    juce::Slider cc { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft }, canal { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    juce::Label nomCc, nomCanal, lectureCc;
    std::unique_ptr<AttacheSlider> attacheCc, attacheCanal;

    // Evolution.
    juce::TextButton evolution, lie, nouvelleSuite, suitePrecedente, revenirSeed, garderSeed, menuSeeds, aucunSolo, fullRandom,
        cadenas, seedDepart;
    std::unique_ptr<AttacheBouton> attacheCadenas, attacheSeedDepart;
    Reglette fondu;
    juce::Label titreHistorique;
    std::array<MiniVue, PluginProcessor::Lecture::tailleHistorique> historiqueVues;
    PluginProcessor::Lecture derniereLecture;
    juce::ComboBox mesuresEvo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attacheMesures;
    std::unique_ptr<AttacheBouton> attacheEvolution, attacheLie;
    juce::Label nomSuite, titreReglages, titreIssues, titreFamilles, nomCycles;
    juce::ComboBox rythme;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attacheRythme;
    MiniVue vueJouee, vueProchaine;
    Reglette coherence;
    // v0.8 : ecosystemes (toutes les courbes ensemble).
    juce::Label nomEco, aideEco;
    juce::ComboBox eco;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attacheEco;
    Reglette ecoCycle, ecoVie;
    juce::Rectangle<int> zoneEco;
    // v1.0 : tiroirs repliables (tous les reglages restent la, on n'ouvre que ce qui sert).
    enum class Tiroir : int { forme = 0, sortie, evolution, memoire, parties };
    static constexpr int nombreTiroirs = 5;
    bool tiroirOuvert (Tiroir i) const noexcept { return (processor.tiroirs.load() >> static_cast<int> (i)) & 1; }
    void ouvrirTiroir (Tiroir i, bool ouvert = true);
    // 0.15 : l'en-tete a onglets commun (droz/panneaux.h) remplace les trois boutons de tiroir.
    droz::ui::EnteteOnglets enteteBas { false };
    static constexpr std::array<Tiroir, 3> pagesBas { Tiroir::forme, Tiroir::evolution, Tiroir::memoire };
    int pageBas = 1; // derniere page ouverte : c'est elle qui revient quand on deplie
    void majTiroirs();
    BoutonExport boutonExporter;
    juce::TextButton sortiesAuto, boutonEcoAide, retirerMapping;
    juce::Label nomCosmogony;
    juce::ComboBox suitCosmogony; // Cosmogony : quelle energie ouvre les courbes
    juce::ToggleButton suitOrbiterB; // 0.14 : suivre l'Orbiter de la meme piste
    juce::ToggleButton partageB;     // 0.17 : memes courbes que l'Orbiter de la meme piste
    void menuCourbe (int t);
    Reglette ecoDensite;
    juce::Label nomPas;
    // v1.0 : engrenage (reglages du poste) et tuto de premier lancement.
    droz::ui::BoutonIcone boutonReglages { droz::ui::BoutonIcone::Icone::engrenage }, boutonTuto { droz::ui::BoutonIcone::Icone::aide };
    droz::ui::VoyantBoson voyantBoson; // 0.11 : orbites liees, allumees quand Cosmogony mene
    // Retouches : Sortie CC dans une carte ouverte par une icone en bas a droite ; schemas de l'ecosysteme.
    droz::ui::BoutonIcone boutonSortie { droz::ui::BoutonIcone::Icone::sortieMidi, "CC" };
    /** 0.9.2 : points « i » : chaine, ecosysteme, generations, famille, editeur, tiroir ouvert, carte Sortie CC. */
    enum Info { infoChaine, infoEco, infoGenerations, infoFamille, infoEditeur, infoTiroir, infoSortie, nombreInfos };
    std::array<droz::ui::PointInfo, nombreInfos> infos;
    panneaux::FondPanneau fondSortie;
    panneaux::EmblemeEco emblemeEco { panneaux::EmblemeEco::ecosysteme }, emblemeCycle { panneaux::EmblemeEco::cycle },
        emblemeVie { panneaux::EmblemeEco::vie }, emblemeDensite { panneaux::EmblemeEco::densite };
    juce::Rectangle<int> zoneMacros, zoneGeneral;
    std::unique_ptr<panneaux::Reglages> panneauReglages;
    std::unique_ptr<panneaux::Tuto> tuto;
    std::unique_ptr<panneaux::Fiches> fiches;
    void ouvrirFiches();
    void ouvrirReglages();
    void lancerTuto();
    void suivreTuto();
    void appliquerPreferences (bool taille);
    juce::Rectangle<int> zoneTuto (int etape) const;
    juce::Rectangle<int> zoneLogique;
    int tutoVersionCourbe = -1;
    float tutoPhase = -1.0f;
    void exporterClic();
    juce::StringArray exporterFichiers();
    // v0.8 : la fenetre se redimensionne d'un bloc : tout est dessine a l'echelle `zoom` (1 = 1400 x 1000).
    float zoom = 1.0f;
    void repaintLogique (juce::Rectangle<int> r) { repaint (r.toFloat().transformedBy (juce::AffineTransform::scale (zoom)).getSmallestIntegerContainer()); }
    juce::ComboBox modes; // v0.8 : modes d'evolution (remplacent Stable / Evolutif / Chaotique)
    juce::Label nomModes;
    juce::Slider cycles { juce::Slider::IncDecButtons, juce::Slider::TextBoxLeft };
    std::array<LigneEvo, 5> issues; // garder, revenir, varier, changer, intensite
    std::array<LigneEvo, courbes::nombreFamilles> poids;
    std::array<juce::Label, courbes::nombreGroupes> nomsGroupes;
    std::array<juce::TextButton, courbes::nombreGroupes> groupeTout, groupeRien;
    juce::Rectangle<int> zoneEvolution;
    std::vector<uint32_t> suitesPrecedentes;

    // Courbe affichee.
    int famille = 0, membre = 0;
    courbes::Reglage reglage;
    bool modifiee = false, majEnCours = false;
    int versionConnue = -1, versionLectureConnue = -1;
    std::array<int, nombreOnglets> versionsCalques {};
    bool multi = false;
    static std::unique_ptr<Etat> pressePapier;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
