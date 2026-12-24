#pragma once

#include <droz/bibliotheque_ui.h>

#include "PluginProcessor.h"

#include <droz/boson2.h>
#include <droz/bouton_drop.h>
#include <droz/pistes.h>
#include <droz/scenes.h>
#include <droz/ui.h>
#include <droz/panneaux.h>

#include "LienCompost.h"

#include <array>
#include <functional>
#include <memory>
#include <vector>

// Habillage repris du Drum Sequencer (couleurs, boutons, curseurs, cases, points « i »).
// Hors de droz::ui pour l'instant, comme dans le Drum Sequencer : a proposer dans l'habillage commun (PR commun:).
namespace cosmoui
{
/** Bouton au style du Drum Sequencer : gris quand il est allume, texte en capitales. */
class Bouton : public juce::TextButton
{
public:
    void paintButton (juce::Graphics&, bool over, bool down) override;
    /** Bouton a icone (sans texte) : fleches Defaire / Refaire, engrenage, grille seule. */
    enum class Icone { aucune, defaire, refaire, engrenage, agrandir, reduire, clavier, de, bibliotheque, flocon, aide, journal, live, pistes };
    /** 0.10 : icones communes (droz/icones.h) devant le texte : de = hasard, bibliotheque = choisir, flocon = geler. */
    Icone icone = Icone::aucune;
    /** 0.7 : clic droit (ou Ctrl+clic) = un menu a part, sans basculer le bouton. */
    std::function<void()> clicDroit;
    /** 0.7 : appui long (plus d'une demi-seconde) = autre chose qu'un clic (ex. l'historique sur Defaire). */
    std::function<void()> appuiLong;
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (clicDroit && e.mods.isPopupMenu()) { clicDroit(); return; }
        juce::TextButton::mouseDown (e);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (appuiLong && e.getLengthOfMousePress() > 500 && ! e.mods.isPopupMenu())
        {
            setState (juce::Button::buttonNormal);
            appuiLong();
            return;
        }
        juce::TextButton::mouseUp (e);
    }
    juce::Colour fondOn { 0xff4a525b }, bordOn { 0xffc9ced3 }, texteOn { juce::Colours::white };
    juce::Colour texteOff { 0xffeceff1 }, bordOff { 0xff3a4047 };
};

/** Curseur du Drum Sequencer : piste epaisse, valeur en couleur, poignee ronde. */
class Curseur final : public juce::Slider
{
public:
    Curseur() : juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox) {}
    void paint (juce::Graphics&) override;
    juce::Colour couleur { 0xffff5b1f };
};

/** Point « i » d'un panneau : son aide au survol, ou dans une bulle au clic. */
class PointInfo final : public juce::Component, public juce::SettableTooltipClient
{
public:
    PointInfo() { setRepaintsOnMouseActivity (true); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
};

/** Rangee de cases (tonique, quantification, intensite...) liee a un parametre : clic = choisir. */
class Cases final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Cases (PluginProcessor& p, const char* id, juce::StringArray noms, int premier, bool escalier)
        : processor (p), parametre (id), libelles (std::move (noms)), base (premier), enEscalier (escalier) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    int valeur() const;
    juce::Colour couleur { 0xffffa43a };

private:
    juce::Rectangle<float> caseN (int i) const;
    PluginProcessor& processor;
    const char* parametre;
    juce::StringArray libelles;
    int base;
    bool enEscalier;
};

/** Les 16 snapshots en 4 x 4, comme les memoires du Drum Sequencer. */
class PadsSnapshots final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PadsSnapshots (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void (int, bool garder)> clic;
    std::function<void (int)> menu; // 0.7 : clic droit = options de la scene
    int colonnes = 8;               // 0.8 : cartes Idees en 2 rangees de 8

private:
    juce::Rectangle<float> pad (int i) const;
    PluginProcessor& processor;
};

/** Les 8 grilles : clic = celle qui jouera (a la fin de la grille en cours). */
class ChoixGrilles final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ChoixGrilles (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::array<cosmo::Grille, cosmo::nbGrilles> grilles {};
    std::function<void (int)> menuGrille; // 0.7 : clic droit sur une grille (sortie MIDI, effacer)

private:
    juce::Rectangle<float> caseN (int i) const;
    PluginProcessor& processor;
};

/** La grille qui joue, au temps : une case par mesure (8 par rangee), divisee en 2, 3 ou 4 au besoin. Un accord qui dure
    plusieurs cases est un seul bloc (tenu) ; un accord rejoue a chaque mesure fait des blocs separes. Clic sur une case :
    son menu (accord, tenu, rejouer, vide, division, mesures). Clic sur + : une mesure de plus, sans limite. */
class PasGrille final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PasGrille (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    std::array<cosmo::Grille, cosmo::nbGrilles> grilles {};
    int grille = 0;
    int page = 0; // rangee du haut affichee (8 mesures par rangee, 2 rangees visibles)

private:
    static constexpr int parRangee = 8, rangees = 2;
    juce::Rectangle<float> caseMesure (int b) const; // b relatif a la page
    void menu (int mesure, int division, int k);
    void envoyer();
    PluginProcessor& processor;
};

/** Bouton cadenas d'un bus (verrou). */
class Cadenas final : public juce::Button
{
public:
    Cadenas() : juce::Button ("cadenas") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

/** Le journal du live en entier : ce qui est tombe et quand, a copier ou vider. */
class PanneauJournal final : public juce::Component
{
public:
    explicit PanneauJournal (PluginProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void rafraichir();
    std::function<void()> fermer;

private:
    PluginProcessor& processor;
    Bouton vueDeroule, vueTout, vueActions, copier, vider, fermerB;
    juce::TextEditor liste;
    bool toutVoir = false; // faux : le deroule (sommaire par partie) ; vrai : le journal brut
    bool actionsVoir = false; // 0.10 : ce que chaque geste a fait
};

/** Les pistes du live (Boson v2, jusqu'a 32 generateurs, au-dela des 8 bus). Une ligne par piste : nom de la piste,
    role, bus ; energie, densite, complexite, symetrie propres (les toucher verrouille la piste, V les rend au bus) ;
    M coupe, S solo, F fige, R regenere. */
class PanneauPistes final : public juce::Component, public juce::TooltipClient
{
public:
    explicit PanneauPistes (droz::boson::v2::Live& l) : live (l) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { glisse = -1; }
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    juce::String getTooltip() override;
    /** Relit la liste (fil de l'interface, quelques fois par seconde). Rend le nombre de pistes. */
    int rafraichir (uint64_t maintenantMs);
    int nombre() const noexcept { return nb; }
    std::function<void()> fermer;
    std::function<void (const juce::String&)> action; // 0.10 : une ligne au journal des actions
    /** 0.7 : tous les plugins Droz relies (ancien « Qui ecoute »), avec piste et version, en bas du panneau. */
    juce::StringArray relies;
    // pour les tests
    const droz::boson::v2::VuePiste& vue (int i) const noexcept { return vues[(size_t) i]; }
    void toucher (int ligne, int colonne, float valeur); // colonne 0-3 : energie, densite, complexite, symetrie
    void basculer (int ligne, int bouton);                // 0 V, 1 M, 2 S, 3 F, 4 R

private:
    droz::boson::v2::Live& live;
    std::array<droz::boson::v2::VuePiste, droz::boson::v2::maxPistes> vues {};
    int nb = 0;
    int glisse = -1, glisseLigne = -1;
    static constexpr int haut = 64;
    /** 30 px par ligne, resserre pour que 32 pistes tiennent sans defilement. */
    int hautLigne() const noexcept { return nb <= 0 ? 30 : juce::jlimit (18, 30, (getHeight() - haut - 32) / nb); }
    juce::Rectangle<int> zoneLigne (int i) const { return { 14, haut + i * hautLigne(), getWidth() - 28, hautLigne() - 2 }; }
    juce::Rectangle<int> zoneBarre (int i, int c) const { return zoneLigne (i).withX (300 + c * 92).withWidth (84).reduced (0, hautLigne() > 24 ? 7 : 3); }
    juce::Rectangle<int> zoneBouton (int i, int b) const { return zoneLigne (i).withX (676 + b * 30).withWidth (26).reduced (0, hautLigne() > 24 ? 4 : 1); }
    juce::Rectangle<int> zoneFermer() const { return { getWidth() - 14 - 80, 8, 80, 26 }; }
    float& valeur (droz::boson::v2::Pilotage& p, int c) noexcept;
    void ecrire (int ligne);
};

/** La grille de scenes unique (21/12) : une ligne par plugin qui ecoute (ses memoires publiees dans droz/scenes.h),
    une colonne par case de la Galaxy courante. Clic sur une case : la scene est rappelee partout, a la quantification. */
class PanneauScenes final : public juce::Component, public juce::SettableTooltipClient
{
public:
    struct Ligne
    {
        juce::String nom;
        droz::boson::Source source = droz::boson::Source::inconnue;
        bool publie = false; // faux : plugin trop ancien pour publier ses memoires
        std::shared_ptr<droz::boson::MemoiresPubliees> m;
    };
    explicit PanneauScenes (PluginProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void rafraichir (std::vector<Ligne> l);
    std::function<void()> fermer;

    /** Ligne et colonne sous un point (-1 hors de la grille ; ligne 0 = Cosmogony). */
    std::pair<int, int> caseSous (juce::Point<int>) const;

private:
    juce::Rectangle<int> zoneGrille() const;
    PluginProcessor& processor;
    Bouton fermerB;
    std::vector<Ligne> lignes;
    int survol = -1;
};

/** La bibliotheque de progressions (bouton Choisir), comme la banque de Compost : celles du style, de la plus commune
    a la plus rare, avec leurs familles de fonctions. Filtres : famille, recherche d'accords. Clic : dans la grille qui
    joue ; double-clic : dans la grille et fermer. */
class PanneauChoisir final : public juce::Component, private juce::ListBoxModel
{
public:
    explicit PanneauChoisir (PluginProcessor&);
    ~PanneauChoisir() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    /** Recalcule la liste (style, mode, nombre d'accords, septiemes, duree d'un accord en ticks Boson). Hors du fil de l'interface. */
    void ouvrir (int style, int mode, int nb, bool quatreSons, int dureeTicks);
    std::function<void()> fermer;
    std::function<void (const cosmo::compostlien::Proposition&)> choisir;
    void montrer (cosmo::compostlien::Bibliotheque b); // la liste calculee (aussi pour les tests)
    /** Source de la liste : le catalogue de Compost ou les grilles de la bibliotheque de presets (Motifs > Harmonie). */
    enum class Source { compost = 0, mesGrilles = 1 };
    void voirSource (Source s);
    Source source() const noexcept { return sourceVue; }
    int nbVisibles() const noexcept { return (int) visibles.size(); }
    /** Garde la grille qui joue dans la bibliotheque de presets (Motifs > Harmonie). Vrai si elle est enregistree. */
    bool garderGrille();

private:
    int getNumRows() override { return (int) visibles.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    void filtrer();
    PluginProcessor& processor;
    Bouton fermerB, garderB;
    juce::ComboBox sourceMenu, famille;
    juce::TextEditor recherche;
    juce::ListBox boite { "progressions", this };
    cosmo::compostlien::Bibliotheque biblio;
    std::vector<int> visibles;
    juce::String titre, message;
    int modeVu = 0, demande = 0;
    Source sourceVue = Source::compost;
    bool calculEnCours = false;
    cosmo::compostlien::Bibliotheque catalogue; // garde la liste de Compost pendant qu'on regarde ses grilles
    juce::String titreCompost;
    void lireMesGrilles();
    std::shared_ptr<std::atomic<bool>> vivant = std::make_shared<std::atomic<bool>> (true);
};

/** La grille vivante : ce qui se joue en ce moment, sur 8 mesures (2 passees, 6 a venir). Une ligne par sujet :
    accords, parties et drops, evenements du live, generateurs qui ecoutent, courbes (energie, densite, complexite,
    symetrie), boucles du looper. La tete de lecture « maintenant » est fixe ; le temps defile. */
class VueLive final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit VueLive (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void noterEvenement (const droz::boson::Evenement& e);
    void noterCourbes (double position, float energie, float densite, float complexite, float symetrie);
    std::array<cosmo::Grille, cosmo::nbGrilles> grilles {};
    juce::StringArray ecoutent;
    /** Les Orbiters (et autres generateurs de notes) connus : instance (24 bits bas) -> nom affiche, dans l'ordre des couleurs. */
    std::vector<std::pair<uint32_t, juce::String>> voix;
    /** Les Oreilles (un musicien chacune) : a chaque tic de l'interface. */
    void noterMusiciens (double position, const std::array<droz::boson::ecoute::VueMusicien, droz::boson::ecoute::maxMusiciens>& vues, int n);
    void mouseUp (const juce::MouseEvent&) override; // 0.7 : clic sur le nom d'une ligne = la replier / deplier
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; // 0.7.2 : zoom 4 / 8 / 16 mesures
    int zoom = 1;               // 0.7.2 : 0 = 4 mesures, 1 = 8, 2 = 16
    uint32_t voixFocus = 0;     // 0.7.2 : un Orbiter choisi (clic sur son nom) : la ligne Notes se cale sur lui
    std::function<void (uint64_t instance)> clicMusicien; // 0.7 : clic sur la voie d'un musicien = sa fiche
    void basculerLigne (int i);

private:
    PluginProcessor& processor;
    struct PointMusicien { double pos = 0.0; float energie = 0.0f; uint8_t note = 255; bool attaque = false, silence = true; };
    struct Musicien
    {
        uint64_t instance = 0;
        juce::String nom;
        uint32_t attaquesVues = 0;
        uint32_t vuTic = 0;
        std::array<PointMusicien, 400> pts {};
        int tete = 0, nb = 0;
        droz::boson::ecoute::Mesures m {};
    };
    std::array<Musicien, 6> musiciensVus {};
    float hauteurUnite = 10.0f;
    struct VoieVue { juce::Rectangle<float> zone; uint64_t instance = 0; };
    std::array<VoieVue, 6> voiesVues {};
    uint32_t ticMusiciens = 0;
    // Notes jouees par les generateurs (evenement Boson note) : un tampon tournant de notes, chacune tenue jusqu'a son relache
    struct NoteVue { double debut = 0.0, fin = -1.0; uint32_t instance = 0; uint8_t note = 0, velocite = 0; };
    std::array<NoteVue, 1024> notes {};
    int teteNotes = 0;
    // 0.7.2 : les coups du Drum Sequencer (toutes ses pistes), a part : la ligne Batterie (kick, snare, hats, percs)
    struct CoupVue { double pos = -1.0e9; uint8_t note = 0, velocite = 0; };
    std::array<CoupVue, 1024> coups {};
    int teteCoups = 0;
    std::vector<std::pair<juce::Rectangle<float>, uint32_t>> legendesVues;
    void noterNote (const droz::boson::Evenement& e);
    int couleurVoix (uint32_t instance) const;
    struct Ev { double pos = 0.0; uint8_t type = 0, source = 0, note = 0, valeur = 0; };
    std::array<Ev, 256> evs {};
    int nbEv = 0, teteEv = 0;
    struct Point { double pos = 0.0; float v[4] {}; };
    std::array<Point, 600> hist {};
    int nbHist = 0, teteHist = 0;
};

/** 0.7 : les 8 bus comme une table de mixage. En haut le numero (clic = mode Entrer sur ce bus, re-clic = tout le live),
    en dessous (cadenas a part), une barre d'energie par bus : glisser = le bus se verrouille a cette energie ; double-clic =
    il rejoint le live. Barre pleine = verrouille, barre pale = il suit le live. */
class TableBus final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit TableBus (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    std::function<void (int bus, bool verrou, float valeur)> regler;
    static constexpr int colonne = 35, hautTete = 24, yBarre = 62;

private:
    int busA (float x) const noexcept { return juce::jlimit (0, droz::boson::nbBus - 1, (int) (x / (float) colonne)); }
    juce::Rectangle<float> barre (int b) const;
    float valeurA (float y) const;
    PluginProcessor& processor;
    int tire = -1;
};

/** 0.7 : l'aide unique (bouton « ? ») : la fenetre s'assombrit sauf une zone, avec son explication ; clic = la suivante. */
class CalqueAide final : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::vector<std::pair<juce::Rectangle<int>, juce::String>> etapes;
    int etape = 0;
};

/** Bande des Oreilles, en haut de la grille vivante : ce que proposent les musiciens (tonalite, densite, energie),
    avec Valider (a la mesure suivante) et Ignorer (une minute), et la case du mix subtil. */
class BandeOreille final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BandeOreille (PluginProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void rafraichir(); // 4 fois par seconde
    static juce::String texteProposition (int type, int valeur);

private:
    PluginProcessor& processor;
    Bouton validerB, ignorerB, mixB;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> mixA;
    int typeMontre = -1;
    juce::String texte;
    bool armee = false;
};

/** Pad XY des gestes, comme dans le Drum Sequencer : deux reglages a la fois (Energie : Densite / Energie ;
    Forme : Complexite / Asymetrie). Ligne orange : le chemin de l'arc autour du point, cercle blanc : ou il en est. */
class PadXY final : public juce::Component, public juce::SettableTooltipClient
{
public:
    PadXY (PluginProcessor& p, const char* idX, const char* idY, const char* nomX, const char* nomY)
        : processor (p), px (idX), py (idY), nx (nomX), ny (nomY) {}
    /** 0.8 : la paire d'axes du pad (selecteur de la Main). */
    void choisir (const char* idX, const char* idY, const char* nomX, const char* nomY, bool inverser, bool forme, bool arc)
    {
        px = idX; py = idY; nx = nomX; ny = nomY; inverserY = inverser; estForme = forme; avecArc = arc;
        repaint();
    }
    bool avecArc = true;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    bool inverserY = false; // pad Forme : l'axe vertical montre l'asymetrie (1 - symetrie)
    bool estForme = false;  // l'arc ne s'y dessine que s'il bouge aussi la forme
    float entenduX = -1.0f, entenduY = -1.0f; // ce qui part vraiment (main + arc + looper), -1 = rien

private:
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (1.0f); }
    void regler (juce::Point<float> p);
    PluginProcessor& processor;
    const char *px, *py, *nx, *ny;
    bool tire = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PadXY)
};

/** Le looper en mode mapping : une ligne par prise (la plus recente en haut), avec son heure, sa mesure, son plugin et
    son reglage, ses tags, sa forme et son etat. M = couper, x = supprimer. Filtres par plugin et par type ; molette = defiler. */
class ListePrises final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ListePrises (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void rafraichir(); // formes, noms, tags, ordre : a chaque nouvelle version du looper
    juce::String filtrePlugin, filtreType; // vides = tout
    juce::StringArray plugins, types;      // ce qu'on trouve dans les prises, pour les menus de filtre

private:
    static constexpr int hauteurLigne = 28;
    int ligneSous (int y) const;
    PluginProcessor& processor;
    std::array<std::array<float, 64>, cosmo::looper::nbPrises> formes {};
    std::array<juce::String, cosmo::looper::nbPrises> noms;
    std::array<juce::StringArray, cosmo::looper::nbPrises> tags;
    std::vector<int> visibles; // indices des prises affichees, dans l'ordre
    int premiere = 0;          // defilement
};

/** 0.8 : « Avant » : les 8 dernieres bascules en vignettes (energie, densite, complexite, symetrie). Clic = la reprendre. */
class VignettesAvant final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit VignettesAvant (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    juce::Rectangle<float> caseN (int i) const;
    PluginProcessor& processor;
};

/** 0.8 : « Qui mene dans cette idee » : une ligne par piste du live (Boson v2). Rang (clic : libre, 1 lead ... 5 suiveur),
    facon de jouer avec le lead et fin de phrase (menus). Ecrit dans le pilotage de la piste ; garde par l'idee. */
class ListeRangs final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ListeRangs (droz::boson::v2::Live& l) : live (l) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void rafraichir();
    static juce::Colour couleurRang (int rang);
private:
    static constexpr int hauteurLigne = 22;
    droz::boson::v2::Live& live;
    std::array<droz::boson::v2::VuePiste, droz::boson::v2::maxPistes> vues {};
    int nb = 0;
};

/** 0.8 : « Preparer la suite » : ce qui change (pastilles), puis quand ca tombe. Clic sur une pastille = la retirer. */
class PanneauPreparer final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PanneauPreparer (PluginProcessor& p);
    ~PanneauPreparer() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void rafraichir(); // 10 fois par seconde
    int nbPastilles() const { return (int) pastilles.size(); }
private:
    struct Pastille { juce::String texte; int locale = -1, distante = -1, extra = -1; juce::Colour couleur; juce::Rectangle<float> zone; };
    PluginProcessor& processor;
    Bouton preparerB, lancerB, garderB, raccourcisB;
    Cases quand;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> preparerA, garderA;
    std::vector<Pastille> pastilles;
    juce::String signature;
    bool etroit() const noexcept;
    juce::Rectangle<int> zonePastilles() const;
    void menuRaccourcis();
};

} // namespace cosmoui

/** Tout le contenu, dessine a la taille de base et mis a l'echelle par l'editeur. Cosmogony V2 (12/12) : en-tete des
    parametres generaux en haut, grille vivante au centre, deroule a gauche, scenes a droite, jeu a la main, mode
    Entrer et looper en bas. */
class Contenu final : public juce::Component, private juce::Timer
{
public:
    explicit Contenu (PluginProcessor&);
    ~Contenu() override;
    void basculerGrilleSeule(); // aussi pour les tests et captures
    void montrerAideTest() { montrerAide(); calqueAide.etape = 3; }
    void rafraichirMaintenant() { timerCallback(); } // tests et captures : un tic de l'interface tout de suite
    cosmoui::PanneauChoisir& bibliotheque() noexcept { return panneauChoisir; }
    cosmoui::PanneauPistes& pistesVue() noexcept { return panneauPistes; }
    cosmoui::PanneauJournal& journalVue() noexcept { return panneauJournal; }
    cosmoui::PanneauScenes& scenesVue() noexcept { rafraichirScenes(); return panneauScenes; }
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using Bouton = cosmoui::Bouton;
    PluginProcessor& processor;
    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction

    // Barre du haut
    juce::ComboBox quantif; // 24/12 (Zomban) : un menu dans les parametres generaux
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> quantifA;
    Bouton liveB, ecoutentB, pistesB, journalB, annulerToutB, refaireB, reglagesB, grilleSeuleB, aideB;
    bool grilleSeule = false; // scenes et cadres du bas replies : la grille vivante prend toute la fenetre
    void menuReglages();
    void menuHistorique();
    void montrerAide(); // 0.7 : aide unique (bouton « ? ») qui presente les zones une par une
    cosmoui::CalqueAide calqueAide;
    std::vector<juce::Component*> composantsHorsGrille();
    droz::ui::FenetreBibliotheque presetsDroz; // bibliotheque de presets commune (Harmonie, Trajectoire, Jeu)
    void ouvrirBibliotheque();
    droz::boson::Lien bosonUI;
    uint32_t curseurBoson = 0;
    droz::boson::Presences presences;
    droz::ui::VoyantBoson voyant;
    juce::String texteEcoutent;
    void montrerEcoutent();
    // Galaxies et dossier de live
    juce::ComboBox galaxyBox;
    uint32_t versionGalaxiesVue = 0xffffffffu;
    void remplirGalaxies();
    void choixGalaxy();
    void menuLive();
    void demanderNom (const juce::String& titre, const juce::String& defaut, std::function<void (juce::String)> suite);
    std::unique_ptr<juce::AlertWindow> fenetreNom;
    std::unique_ptr<juce::FileChooser> choixDossier;

    // En-tete : parametres generaux (repliable)
    juce::ComboBox tonique;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> toniqueA;
    Bouton replierB;
    bool generauxOuverts = true;
    juce::Rectangle<int> zoneEntete() const;
    juce::Rectangle<int> zoneGrille() const;
    juce::Rectangle<int> zoneScenes() const;
    void basculerGeneraux();
    juce::ComboBox mode, transposition, groove, styleDS, styleCompostLive, styleGeneral, claveMorceau;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeA, transpoA, grooveA, styleDSA, styleCompostLiveA, styleGeneralA,
        claveMorceauA;
    cosmoui::Curseur swing, humain;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> swingA, humainA;
    Bouton tempoB;
    cosmoui::Curseur tempoS;
    juce::ComboBox tempoRampe;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> tempoBA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tempoSA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> tempoRampeA;

    // Jeu a la main : pads XY et arc. 0.8 : la Main, avec un choix de paire par pad
    cosmoui::PadXY padEnergie, padForme;
    juce::ComboBox choixPadA, choixPadB;
    void choisirPad (int lequel, int paire);
    // 0.8 : Idees, gestes, Avant, Qui mene, Preparer (onglets du bas : Preparer / Bus / Looper)
    Bouton garderIdeeB, varierB, developperB, contrasterB, depouillerB;
    cosmoui::VignettesAvant avantV { processor };
    // 0.10 : fenetres du bas et de droite, pages au choix, repliables
    // 24/12 (homogeneisation) : ordre commun au DS et a Orbiter, Jeu d'abord, Memoires en dernier
    static constexpr int pageMain = 0, pagePreparer = 1, pageBus = 2, pageLooper = 3, pageIdees = 4, nbPages = 5;
    droz::ui::Disposition dispo;
    droz::ui::EnteteOnglets enteteBas { false }, enteteDroite { true };
    juce::Rectangle<int> legAvant; // 24/12 : legende « Avant » dans la page Memoires
    juce::Rectangle<int> legIntensite, legPhase, legQuiMene;
    void appliquerDisposition();
    juce::Rectangle<int> zoneDroite() const;
    juce::Rectangle<int> zonePage (int page) const;
    Bouton generateursB; // 0.10 : grands reglages des generateurs
    void menuGenerateurs();
    int tickRangs = 0;
    uint32_t versionActionsVue = 0;
    juce::Rectangle<int> zoneIdees() const;
    juce::Rectangle<int> zoneGestes() const;
    juce::Rectangle<int> zoneMain() const;
    juce::Rectangle<int> zoneBas() const;
    juce::ComboBox arcBox, arcFormeBox, arcProfondeurBox, arcCibleBox;
    juce::ComboBox arcChoix; // 0.7 : un seul menu (off, ou forme + longueur), qui regle arc et arc_forme
    void synchroArc();
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> arcA, arcFormeA, arcProfondeurA, arcCibleA;
    droz::ui::BoutonDrop dropB { "Drop" };
    Bouton annulerB;
    juce::ComboBox montee, respiration;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> monteeA, respirationA;
    cosmoui::Cases intensite;

    // Mode Entrer (une piste = un bus) et effets
    juce::ComboBox entrer;
    std::array<cosmoui::Cadenas, droz::boson::nbBus> verrous;
    cosmoui::Curseur busEnergie, busDensite, busComplexite, busSymetrie;
    cosmoui::TableBus tableBus { processor };
    std::array<Bouton, droz::boson::nbEffets> effets;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, droz::boson::nbEffets> effetsA;
    void envoyerBus (int b, bool verrou, float valeur);
    void reglerBus (int quoi, float valeur);

    // Looper
    juce::ComboBox longueurPrise, canalLooper, filtrePlugin, filtreType;
    Bouton recPrise, toutEffacerB, filtresB; // 0.7 : filtres et canal MIDI dans un seul menu
    void menuFiltres();
    void remplirFiltres();
    cosmoui::ListePrises prises;
    uint32_t versionLooperVue = 0xffffffffu;

    // Scenes
    cosmoui::PadsSnapshots pads;
    juce::ComboBox fondu;
    Bouton avecTonalite, avecPartie;

    // Parties (sous les scenes) ; le deroule est dans le journal
    juce::ComboBox typePartie;
    juce::TextEditor nomPartie;
    Bouton lancerPartie;
    cosmoui::PanneauJournal panneauJournal;
    cosmoui::PanneauScenes panneauScenes;
    std::unique_ptr<droz::boson::Scenes> scenesZone = std::make_unique<droz::boson::Scenes>(); // memoires publiees par les ecouteurs
    Bouton scenesB;
    void rafraichirScenes();
    droz::boson::v2::Live live2; // Boson v2 : pistes du live au-dela des 8 bus
    cosmoui::PanneauPistes panneauPistes { live2 };
    uint32_t tickPistes = 0;
    cosmoui::PanneauChoisir panneauChoisir;
    droz::boson::Pistes pistes; // noms des pistes des plugins qui ecoutent (Qui ecoute)
    cosmoui::ListeRangs rangs { live2 };
    cosmoui::PanneauPreparer preparer { processor };

    // Grille vivante
    cosmoui::ChoixGrilles choixGrilles;
    cosmoui::PasGrille pasGrille;
    cosmoui::VueLive vue;
    cosmoui::BandeOreille bandeOreille;
    bool bandeVisible = false; // 0.7 : la bande Oreille n'apparait que s'il y a un musicien ou une proposition
    std::array<droz::boson::ecoute::VueMusicien, droz::boson::ecoute::maxMusiciens> vuesMusiciens {};
    Bouton saisieB, sortieB, effacerGrilleB;
    juce::ComboBox dureeSaisie;
    Bouton genererB, choisirB, quatreSonsB;
    juce::ComboBox nbMesures;
    int styleGrille() const; // le style des grilles generees / choisies : celui des parametres generaux
    int nbAccordsVoulus() const;
    cosmoui::Curseur surprise;
    juce::String messageCompost;
    uint64_t graine = 1;
    std::shared_ptr<std::atomic<bool>> vivant = std::make_shared<std::atomic<bool>> (true);
    void generer();
    uint32_t versionJournalVue = 0xffffffffu;

    std::array<cosmoui::PointInfo, 8> infos; // 1 (ancien deroule) n'est plus montre
    juce::String nomEcouteur (const droz::boson::Presences::Ecouteur&);
    juce::String etat;
    juce::TooltipWindow tooltips { this };

    void clicSnapshot (int i, bool garder);
    void timerCallback() override;
    bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent&) override;
    int tiquesHistorique = 0;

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
    bool ready = false; // vrai une fois la taille gardee restauree

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
