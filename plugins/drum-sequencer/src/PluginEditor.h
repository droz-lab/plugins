#pragma once
#include <droz/controles.h>

#include <droz/bibliotheque_ui.h>

#include "PluginProcessor.h"
#include <droz/boson.h>
#include <droz/bouton_drop.h>
#include <droz/icones.h>
#include <droz/panneaux.h>

#include <droz/ui.h>

#include <array>
#include <memory>

/** Ce qu'un glisser vertical regle sur une note (comme « Glisser » dans le prototype). */
enum class ModeGlisser { vel, prob, ecart, roll, pitch, glisse, cond, selection };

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
    static constexpr int largeurNoms = 286, hauteurLigne = 31, espaceGroupe = 8; // 25/12 : colonne des roles plus etroite (320 avant)
    // 0.22 : lignes rangees par role (Pouls, Backbeat, Clave, Reponse, Accompagnement, Libre)
    int ordre[dds::maxPistes] {}, rangLigne[dds::maxPistes] {}, roleV[dds::maxPistes] {}, groupeLigne[dds::maxPistes] {};
    int groupeV[dds::maxPistes] {}; // 0.28 : groupe de la piste (droz/kit.h)
    uint32_t versionKitVue = 0;
    int nbRoles = 0;
    void rangerParRole();
    // 25/12 (Zomban) : glisser une piste (sa poignee, a gauche du nom) sur un autre role
    static constexpr int xNom = 58; // le nom commence ici (92 avant)
    juce::Rectangle<int> poignee (juce::Rectangle<int> zone, int v) const { const auto l = ligne (zone, v); return { l.getX() + 46, l.getY() + 2, 10, l.getHeight() - 4 }; }
    int pisteRole = -1, cibleRole = 0, sourisRoleY = 0;
    int roleSousY (juce::Rectangle<int> zone, int y) const;

    int mesureAffichee = 0; // 0..3 dans le cycle
    bool suivre = true, voirVariations = true, voirFills = true;
    ModeGlisser mode = ModeGlisser::vel;
    int outil = 0; // 0.22 : 0 = normal, 1 = crayon (B), 2 = gomme (E)
    bool modePitch = false; // bouton Pitch : glisser regle la hauteur (Alt : le roll glisse)
    int memVel = 100, memProb = 100; // valeurs des nouveaux pas (voyants Vel / Prob)
    // 0.39 : dans la Drum Machine, la piste choisie est commune aux pages, et sa couleur est celle de son groupe de sons
    std::function<void (int)> surPiste;
    int pisteChoisie = -1;
    // Page Synthese : la colonne des pistes parle des sons. Le de, la bibliotheque, le cadenas et l'engrenage d'une piste
    // agissent alors sur son son ; toucher un nom choisit la piste, rien d'autre.
    struct PourLesSons
    {
        std::function<bool (int)> cadenas;
        std::function<void (int)> basculerCadenas, tirer, choisir, menu;
    };
    std::unique_ptr<PourLesSons> pourLesSons;
    /** L'engrenage d'une piste, a l'ecran : son menu s'ouvre la. */
    juce::Rectangle<int> engrenage (int v) const { return localAreaToGlobal (boutonReglages (getLocalBounds().reduced (1), v)); }
    std::function<juce::String (int)> sousNom; // a la place du groupe, sous le nom de la piste : le son qu'elle joue
    juce::Colour couleurDe (int v) const;
    /** Drum Machine : Ctrl + D sur la piste choisie, sans selection de pas. Recoit la piste et celle de la ligne du dessous. */
    std::function<void (int, int)> surDupliquer;
    int pisteDuDessous (int v) const { const int k = v >= 0 ? rangLigne[v] + 1 : nbV; return k < nbV ? ordre[k] : -1; }
    std::function<void()> surFillsCaches; // on ecrit la ou un fill s'affiche : les fills quittent l'affichage
    std::function<void()> surEdition; // l'interface coupe "Suivre" des qu'on ecrit
    std::function<void (int)> surDeGroupe; // 0.16 : de d'un groupe (0 K+S, 1 hats, 2 percus), quantifie par l'interface
    std::function<void (uint32_t, const juce::String&)> surChoix; // 0.24 : bibliotheque d'une piste (ou de la selection)

    // 0.16 : selection multipiste (mode Sél.), copier / couper / coller / dupliquer
    struct Selection
    {
        int v0 = -1, s0 = 0, v1 = -1, s1 = 0;
        bool active() const noexcept { return v0 >= 0; }
        int vMin() const noexcept { return std::min (v0, v1); }
        int vMax() const noexcept { return std::max (v0, v1); }
        int sMin() const noexcept { return std::min (s0, s1); }
        int sMax() const noexcept { return std::max (s0, s1); }
    } selection;
    bool commandeClavier (const juce::KeyPress& k);

    int mesureVue() const;
    int barVue() const;
    int longueur (int v) const noexcept { return dds::longueurPiste (vu, v); }
    /** Ce qui change la carte sans etre dans les reglages du pattern : fills et arc. */
    int empreinteJeu() const;
    /** Ce que montre une case, et ou elle est (tests). */
    dds::Pas pasMontre (int v, int s) { calculer(); const auto q = vueIci (v, s); return q.calque ? q.x.x : q.dessous; }
    /** Une note se voit-elle, et est-elle pale (muette dans cette mesure) ? */
    std::pair<bool, bool> etatCase (int v, int s) { suivreCalcul(); const auto q = vueIci (v, s); return { q.calque ? q.x.x.on : q.dessous.on, q.tu }; }
    void suivreCalcul(); // refait les motifs s'il le faut

    /** Drum Machine (02/01/2027, Zomban) : ce qui change une case. sans : la case telle qu'elle serait si cela n'agissait pas. */
    struct Influence
    {
        uint32_t effet = 0;
        juce::String nom, detail;
        juce::Colour couleur;
        bool retirable = false;
        dds::Pas sans;
    };
    struct Fiche
    {
        int v = -1, s = -1, partie = 0, mesure = 0;
        dds::Pas pas; // ce que montre la case
        bool sonne = false, dessinee = false, verrou = false;
        std::vector<Influence> influences;
    };
    Fiche ficheDe (int v, int s);
    /** La case s'ecrit comme elle serait sans cet effet : il n'a plus prise sur elle. */
    void retirer (const Fiche& f, const Influence& i);
    bool caseSurvolee (int& v, int& s) const { v = survolV; s = survolS; return v >= 0 && ! isMouseButtonDown(); }
    juce::Rectangle<int> zoneCase (int v, int s) const { return rectCase (getLocalBounds().reduced (1), v, s).toNearestInt(); }
    bool tirageUtile() const; // une note du pattern a une probabilite ou une condition
    std::function<void (int, int)> surEpingler; // retoucher cette case
    juce::Point<int> centreCase (int v, int s) const { return rectCase (getLocalBounds().reduced (1), v, s).getCentre().toInt(); }
    int partieVue() const;
    void menuStyleGroupe (int g);  // 0.22 : appeles par les tuiles des roles
    void menuSwingGroupe (int g);

private:
    void calculer();
    juce::Rectangle<float> rectCase (juce::Rectangle<int> zone, int v, int s) const;
    /** Colonnes affichees : la mesure, ou plus si une piste est plus longue (polymetrie). */
    int colonnes() const noexcept;
    bool caseSous (juce::Point<int> p, int& v, int& s) const;
    juce::Rectangle<int> boutonMuet (juce::Rectangle<int> zone, int v) const;
    juce::Rectangle<int> boutonSolo (juce::Rectangle<int> zone, int v) const;
    juce::Rectangle<int> boutonVerrou (juce::Rectangle<int> zone, int v) const;
    juce::Rectangle<int> boutonDe (juce::Rectangle<int> zone, int v) const;
    juce::Rectangle<int> boutonChoix (juce::Rectangle<int> zone, int v) const;
    void menuSon (int v);
    void menuGroupe (int g);
    juce::Rectangle<int> boutonReglages (juce::Rectangle<int> zone, int v) const;
    void menuPiste (int v);
    juce::Rectangle<int> enTeteGroupe (juce::Rectangle<int> zone, int g) const;
    juce::Rectangle<int> boutonGroupe (juce::Rectangle<int> zone, int g, int quoi) const; // 0.16 : quoi 0 de, 1 M, 2 S
    int nbGroupes() const noexcept { return 0; } // 0.22 : les groupes passent dans les tuiles des roles
    juce::Rectangle<int> boutonSwingGroupe (juce::Rectangle<int> zone, int g) const; // 0.17
    void copierSelection();
    void effacerSelection();
    void collerA (int v0, int s0);
    struct Presse
    {
        int dv, ds;
        dds::Pas x;
    };
    std::vector<Presse> pressePapier;
    int presseH = 0, presseW = 0;
    bool selectionEnCours = false;
    const dds::Pas& base (int partie, int v, int s) const { return (partie == 1 ? b : a).pistes[v].pas[s]; }
    /** Une case comme elle s'affiche : le pattern, puis variations, fills et pads de densite s'ils sont montres. */
    struct Vue
    {
        dds::Pas dessous;      // le pas du pattern
        dds::Case x;
        bool calque = false;
        juce::Colour couleur;  // du calque
        bool tu = false;       // Drum Machine : le tirage l'eteint dans cette mesure, il se voit a peine
    };
    Vue vueDe (int v, int s, int bar, const dds::Motif& A, const dds::Motif& B, const dds::Calques& cq, bool fillsOn) const;
    Vue vueIci (int v, int s);
    /** Le pas qu'on touche. Dans la Drum Machine, celui qu'on voit : l'ecriture part de lui et le remplace. Un fill le
        cache-t-il, les fills quittent l'affichage pour laisser voir ce qu'on ecrit (ils jouent toujours). */
    dds::Pas pasTouche (int partie, int v, int s);
    void modifierToutePiste (int v, int champ, int choix);
    void dessinerNote (juce::Graphics&, juce::Rectangle<float> c, const dds::Pas& x, juce::Colour col, float alpha, bool trait) const;

    std::array<std::unique_ptr<PluginProcessor::CarteJouee>, 11> cartesSans; // une par effet, faites au premier survol
    const PluginProcessor::CarteJouee& carteSans (uint32_t effet);
    uint32_t suspendusVus = 0;
    bool epingle = false; // Maj + clic sans glisser : la fiche, pas la gomme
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
    uint32_t versionEvoVue = 0;
    PluginProcessor::CarteJouee jouee; // Drum Machine : ce qui sonne vraiment dans le cycle regarde
    int cycleJoue = -1;
    void suivreJouee (int bar);
    bool jamais (int v, int s, int partie) const; // dans aucune mesure du cycle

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
    // 28/12, dans la Drum Machine
    bool avecSons = true;                    // ranger prend aussi le kit (page Live), ou le pattern seul (page Sequences)
    bool titre = true;                       // faux : la ligne du haut est a quelqu'un d'autre, sauf les banques a droite
    float reserve = 96.0f;                   // sans titre, ce que cette ligne garde a gauche
    std::function<bool (int)> kitDe;         // un kit est range la aussi
    std::function<bool (int)> macrosDe;      // et les macros de la page Live

private:
    struct Vignette { uint32_t version = 0; droz::reperes::Miniature dessin; };
    std::map<int, Vignette> vignettes;
    const droz::reperes::Miniature& vignette (int m);
    juce::Rectangle<float> pad (int i) const;
    juce::Rectangle<float> boutonBanque (int k) const;
    juce::Rectangle<float> pastille (int i) const 
    {
        if (processor.sons() != nullptr) // plus petite : les reperes sont a cote
            return pad (i).removeFromTop (20.0f).removeFromRight (18.0f).withSizeKeepingCentre (9.0f, 9.0f);
        return pad (i).removeFromTop (24.0f).removeFromRight (24.0f).reduced (3.0f);
    }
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
    // 24/12 (homogeneisation) : un choix allume est plein orange, texte sombre, sauf couleur donnee par le contexte
    juce::Colour fondOn { droz::ui::colours::accent }, bordOn { droz::ui::colours::accent }, texteOn { droz::ui::colours::background };
    juce::Colour texteOff { 0xffeceff1 }, bordOff { 0xff3a4047 };
    juce::Colour pastille { juce::Colours::transparentBlack }; // petit carre de couleur avant le texte (calques)
    enum class Icone { aucune, flocon, cycle, de, bibliotheque };
    Icone icone = Icone::aucune; // Freeze : flocon ; Tournent : fleches en cycle (a la place du texte)
    // 24/12 (Zomban : « les petites icones d'edition comme dans Biocycles ») : un dessin commun (droz/icones.h) a la
    // place du texte, et le raccourci clavier en petit dans le coin
    std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour)> dessin;
    juce::String touche;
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
    /** Drum Machine (02/01/2027, Zomban : « plus lisible ») : tout l'export dans une fenetre, le MIDI a gauche, l'audio a droite. */
    struct Audio
    {
        std::function<void (int mesures, bool parGroupe)> exporter;
        std::function<bool()> occupe, sortieMidi;
        std::function<void()> basculerSortieMidi;
    };
    void avecAudio (Audio a);
    static constexpr int largeurGrande = 980, largeurMidi = 640;

private:
    void placerGrand();
    void peindreGrand (juce::Graphics&);
    std::unique_ptr<Audio> audio;
    std::array<Bouton, 3> mesuresAudio;
    Bouton toutB, groupesB, directB;
    int nbMesuresAudio = 8;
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

/** 24/12 (homogeneisation) : le curseur commun (point lumineux, petit dessin du reglage a gauche), droz/controles.h. */
class Curseur final : public droz::ui::Curseur
{
public:
    Curseur() : droz::ui::Curseur (droz::ui::colours::accent) {}
};

/** Menu des styles : rangés par familles, avec une recherche (taper quelques lettres, Entrée = le premier). */
class ComboStyle final : public juce::ComboBox
{
public:
    void showPopup() override;
};

/** Point « i » d'un panneau : le commun (droz/controles.h). */
using PointInfo = droz::ui::PointInfo;

/** Bouton icone : cadenas, fleche ◀, de, engrenage, croix. */
class BoutonIcone final : public juce::Button
{
public:
    enum Forme { cadenas, precedent, de, engrenage, croix };
    explicit BoutonIcone (Forme f) : juce::Button ("icone"), forme (f) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    Forme forme;
};

/** Les cases « Mes regles ». courtes : sous un titre « Toujours » ou « Jamais ». */
void preparerRegles (PluginProcessor&, std::array<juce::ToggleButton, dds::regles::nb>& cases, bool courtes);

/** Onglet Jeu, comme le prototype : curseurs a de, fill (type, verrou, retour), variations, groove importe. */
class PanneauJeu final : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    /** Dans la Drum Machine, l'onglet se partage : Regles, et le groove en tete de Roles. */
    enum Sorte { complet, reglesDuJeu, groove };
    explicit PanneauJeu (PluginProcessor&, Sorte = complet);
    void paint (juce::Graphics&) override;
    void resized() override;
    void maj(); // etat des boutons (appele par le minuteur de l'interface)
    bool isInterestedInFileDrag (const juce::StringArray& f) override;
    void filesDropped (const juce::StringArray& f, int, int) override;

    struct Colonnes
    {
        bool etroit;
        int cw, x[3], y[3];
        int w[3] {};
    };
    /** 24/12 : trois colonnes cote a cote (fenetre du bas), ou l'une sous l'autre (fenetre de droite). */
    Colonnes colonnes() const
    {
        const int w = getWidth();
        if (sorte == reglesDuJeu && w >= 640)
        {
            const int c0 = (w - 24 - 40) * 29 / 100, c1 = (w - 24 - 40) * 31 / 100;
            return { false, c0, { 12, 12 + c0 + 20, 12 + c0 + c1 + 40 }, { 0, 0, 0 }, { c0, c1, w - 24 - 40 - c0 - c1 } };
        }
        if (sorte == reglesDuJeu)
            return { true, w - 24, { 12, 12, 12 }, { 0, 4 * 28 + 34, 8 * 28 + 68 }, { w - 24, w - 24, w - 24 } };
        if (w < 640)
            return { true, w - 24, { 12, 12, 12 }, { 0, 4 * 28 + 30, 8 * 28 + 60 } };
        const int cw = (w - 24 - 2 * 20) / 3;
        return { false, cw, { 12, 12 + cw + 20, 12 + 2 * (cw + 20) }, { 0, 0, 0 } };
    }

private:
    void importer (const juce::File& f);
    PluginProcessor& processor;
    const Sorte sorte;
    void placerRegles();
    void placerGroove();
    std::array<juce::ToggleButton, dds::regles::nb> regles;
    Bouton revenirB, garderB;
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
    Bouton dosageB; // 0.16 : doser les types de fill et de variation
    juce::ComboBox claveBox; // 0.17 : clave (du style ou un modele) et son influence
    Curseur claveDoseC;
    int claveVue = -1, claveStyleVu = -1;
public:
    std::function<void()> ouvrirDosage;
private:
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
    /** Clic droit sur une carte : ranger la courbe dans la bibliotheque, ou la remplacer par une courbe de la bibliotheque. */
    std::function<void (int)> rangerCourbe, chargerCourbe;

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
        juce::TextEditor nom; // 0.37 : parametre pilote dans la cible (« vers… »)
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

/** 0.16 (Zomban) : doser les types de fill et de variation (menu des parametres de Jeu). */
class PanneauDosage final : public juce::Component
{
public:
    explicit PanneauDosage (PluginProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void maj();
    std::function<void()> fermer;

private:
    PluginProcessor& processor;
    Bouton fermerB, toutB;
    std::array<Curseur, 9> fills;
    std::array<Curseur, 4> vars;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanneauDosage)
};

/** Preferences (engrenage) : sortie MIDI et son d'ecoute. */
class PanneauPreferences final : public juce::Component
{
public:
    explicit PanneauPreferences (PluginProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void()> fermer, revoirVisite;
    std::function<void (int)> changerTaille; // 0.16 : la taille passe dans les preferences

private:
    PluginProcessor& processor;
    Bouton fermerB, ecoute, visiteB;
    juce::ComboBox tailleBox, modsFillsBox; // 0.16
    juce::ComboBox carteBox; // 0.24 : carte de notes
    std::array<juce::ToggleButton, dds::regles::nb> regles;
    juce::ToggleButton suitCosmogony; // 0.13
    juce::ToggleButton vieCosmogony;  // 0.13
    juce::ToggleButton tonaliteCosmogony; // 0.13
    juce::ToggleButton snapshotsCosmogony; // 0.13
    juce::ToggleButton jeuCosmogony; // 0.14
    juce::ToggleButton claveCosmogony; // 0.17
    Bouton effetsCosmoB; // 0.19 : FX1 a FX8 de Cosmogony -> actions du DS
    void menuEffets();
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

/** 0.22 (Zomban) : les tuiles des roles, en haut. Chaque role : ses pistes, une mini-ligne de ses coups, son rang (R1 a R5),
    ⚙ (swing, rang, fin de phrase), son de (RND du role, quantifie), M et S, son style et la piste du live avec qui il joue. */
class TuilesRoles final : public juce::Component, public juce::TooltipClient
{
public:
    TuilesRoles (PluginProcessor& p, Grille& g) : processor (p), grille (g) { setRepaintsOnMouseActivity (true); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    std::function<void (int)> lancerDe;       // role 1..5
    std::function<void (int)> ouvrirChoix;    // 0.24 : bibliotheque du role 1..5
    std::function<void()> ouvrirInteractions;

    enum class Zone { aucune, rang, reglages, de, muet, solo, style, clave, lien, choix };

private:
    juce::Rectangle<int> tuile (int i) const;
    juce::Rectangle<int> rect (int i, Zone z) const;
    Zone sous (juce::Point<int> p, int& i) const;
    void calculer();
    PluginProcessor& processor;
    Grille& grille;
    uint32_t versionVue = 0;
    dds::Reglages rVu {};
    dds::Motif a, b;
    dds::Kit kit;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TuilesRoles)
};

/** 0.22 : pad de jeu « a la main », au choix : Forme, Energie, Rolls (tenu), Densite (hats / percus), Groove (swing / humain),
    Son (decay / hauteur), Clave (influence / ornements). Deux emplacements, choisis par le menu au-dessus du pad. */
class PadJeu final : public juce::Component, public juce::TooltipClient
{
public:
    PadJeu (PluginProcessor& p, int emplacement);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    int mode() const noexcept;
    void majChoix();
    static constexpr int nbModes = 7;

private:
    juce::Rectangle<float> zone() const;
    void lire (float& x, float& y) const;
    void ecrire (float x, float y);
    void regler (juce::Point<float> p);
    PluginProcessor& processor;
    int place;
    juce::ComboBox choix;
    bool tire = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PadJeu)
};

/** 0.22 : « Avant » : les 8 dernieres idees (avant un RND ou un style), un clic en ramene une. */
class Historique final : public juce::Component, public juce::TooltipClient
{
public:
    explicit Historique (PluginProcessor& p) : processor (p) { setRepaintsOnMouseActivity (true); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::String getTooltip() override;

private:
    juce::Rectangle<float> vignette (int i) const;
    PluginProcessor& processor;
    uint32_t versionVue = 0xffffffffu;
    std::vector<std::array<uint8_t, 3 * 16>> motifs; // kick, snare, hats par pas (0 rien, 1 doux, 2 fort)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Historique)
};

/** 0.22 : onglet Structure. Sequence (AABA...), phrase, arc (Off, 8, 16, 32), formes (presets qui dessinent l'arc et posent
    les fills), puis l'arc mesure par mesure au crayon, et sous chaque mesure son fill (type au choix) ou le drop. */
class PanneauStructure final : public juce::Component
{
public:
    explicit PanneauStructure (PluginProcessor& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    std::function<void (int)> voirMesure;

private:
    struct Puce
    {
        juce::Rectangle<int> r;
        juce::String texte;
        int quoi, valeur;
    };
    std::vector<Puce> puces() const;
    int longueur() const;
    bool etroit() const { return getWidth() < 640; } // 24/12 : la page dans la fenetre de droite
    juce::Rectangle<float> zoneBarres() const;
    juce::Rectangle<float> barre (int b) const;
    juce::Rectangle<float> caseFill (int b) const;
    void passerEnMain();
    void dessiner (juce::Point<float> p, bool gomme);
    void menuFill (int b);
    PluginProcessor& processor;
    int outil = 0; // 0 crayon, 1 gomme
    bool dessine = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanneauStructure)
};

/** 0.22 : onglet Interactions. Par role : rang (1 = il mene), la piste du live avec qui il joue, comment (Ignore, Suit,
    Evite, Unisson, Reponse : pas de dosage) et ce qu'il fait en fin de phrase. */
class PanneauInteractions final : public juce::Component
{
public:
    explicit PanneauInteractions (PluginProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    void maj();

private:
    // 24/12 : la page se lit aussi dans la fenetre de droite (etroite) : trois lignes par role
    bool etroit() const { return getWidth() < 640; }
    juce::Rectangle<int> ligne (int i) const { return etroit() ? juce::Rectangle<int> { 8, 8 + i * 104, getWidth() - 16, 32 } : juce::Rectangle<int> { 16, 22 + i * pasLigne(), getWidth() - 32, pasLigne() - 4 }; }
    int pasLigne() const { return juce::jlimit (22, 38, (getHeight() - 24) / 5); } // 24/12 : 5 roles dans la fenetre du bas, plus basse
    int hPuce() const { return etroit() ? 26 : juce::jmin (26, pasLigne() - 6); }
    // 25/12 (Zomban) : le rang reste interne (celui du role), il n'est plus montre
    static constexpr int xAvec = 150;
    juce::Rectangle<int> puceRelation (int i, int k) const;
    bool adaptable (int i) const;
    juce::Rectangle<int> puceAdapte (int i) const; // Drum Machine : qui s'adapte, le role ou la piste liee
    PluginProcessor& processor;
    std::array<juce::ComboBox, 5> avec, fins;
    // Dans la Drum Machine, chaque role a aussi son swing et son placement
    bool parRole() const { return processor.sons() != nullptr; }
    std::array<droz::ui::Curseur, 5> swings, places;
    int debutAvec() const { return parRole() ? 494 : xAvec; }
    juce::StringArray pistesVues;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanneauInteractions)
};

/** Drum Machine (02/01/2027, Zomban : « on peut se perdre ») : au-dessus de la grille, « Tel quel » et tout ce qui agit sur le
    pattern en ce moment. Un clic suspend, un second rend. */
class BarreEffets final : public juce::Component, public juce::TooltipClient
{
public:
    BarreEffets (PluginProcessor& p, Grille& g) : processor (p), grille (g) { setRepaintsOnMouseActivity (true); }
    void maj();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    void resized() override { vu = {}; maj(); }
    juce::String getTooltip() override;

private:
    struct Puce
    {
        uint32_t effet;
        juce::String texte;
        juce::Colour couleur;
        juce::Rectangle<int> r;
    };
    int sous (juce::Point<int> p) const;
    PluginProcessor& processor;
    Grille& grille;
    std::vector<Puce> puces;
    juce::String vu;
    uint32_t avant = 0; // ce qui etait suspendu avant « Tel quel »
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BarreEffets)
};

/** Drum Machine : la fiche d'une case. Au survol, elle dit ce qui part et ce qui l'influence ; epinglee, tout s'y retouche. */
class FicheCase final : public juce::Component
{
public:
    FicheCase (PluginProcessor&, Grille&);
    void tic(); // a chaque battement de l'interface
    void epingler (int v, int s);
    void fermer();
    bool epinglee() const noexcept { return fixe; }
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void montrer (int v, int s);
    void relire();
    void placer();
    void ecrire();
    juce::Rectangle<int> ligneInfluence (int i) const { return { 12, yInfluences + i * 20, getWidth() - 24, 20 }; }
    PluginProcessor& processor;
    Grille& grille;
    Grille::Fiche f;
    bool fixe = false, pose = false;
    int attente = 0, vS = -1, sS = -1, yInfluences = 0;
    uint32_t suspendusVus = 0;
    int jeuVu = 0;
    int mesureVue = -1;
    uint32_t versionVue = 0;
    std::array<Curseur, 5> reglages; // velocite, probabilite, ecart, roll, hauteur
    Bouton fermerB, effacerB, libreB;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FicheCase)
};

/** Le pattern en cours, en haut a gauche (Drum Machine) : sa miniature, son nom, son etoile. Le style est pose dessus. */
class CartePattern final : public juce::Component, public juce::TooltipClient
{
public:
    explicit CartePattern (PluginProcessor& p) : processor (p) { setRepaintsOnMouseActivity (true); }
    std::function<juce::String()> nom;
    std::function<bool()> aime;
    std::function<void()> aimer, ouvrir;
    std::function<void (int)> voisin;
    void maj();
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    juce::String getTooltip() override;
    static constexpr int xTexte = 106;

private:
    juce::Rectangle<int> etoile() const { return { getWidth() - 28, 4, 22, 22 }; }
    juce::Rectangle<int> fleche (int sens) const { return { getWidth() - (sens > 0 ? 24 : 44), 30, 20, 20 }; }
    PluginProcessor& processor;
    droz::reperes::Miniature dessin;
    juce::String texte;
    uint32_t vuEditions = 0, vuKit = 0;
    dds::Reglages rVu {};
    bool etoileVue = false, neuf = true;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CartePattern)
};

/** 0.24 (Zomban) : bibliotheque visuelle a cote des des. Deux manieres d'explorer : le de (hasard) ou choisir ici,
    parmi des apercus (idees du generateur, ou mes phrases rangees). Portee : une piste, un role, la selection ou tout. */
class ChoixPhrases final : public juce::Component, public juce::TooltipClient
{
public:
    explicit ChoixPhrases (PluginProcessor& p);
    /** cibles = pistes visees (0 = tout le groove) ; titre = la portee, en clair. */
    void ouvrir (uint32_t cibles, const juce::String& titre);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDoubleClick (const juce::MouseEvent&) override; // 24/12 : double-clic sur une carte = la poser et fermer
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override { repaint(); }
    juce::String getTooltip() override;
    std::function<void (const juce::String&)> surMessage;
    std::function<void()> surChange;

private:
    struct Carte
    {
        juce::String nom, detail;
        PluginProcessor::PhraseKit kit;
        int style = 0, intensite = 3;
        uint32_t graine = 1;
        std::string presetId; // vide = idee Droz
        std::string patternBlob; // pattern complet (ancien format rythme), seulement pour « tout »
    };
    void remplir();
    juce::Rectangle<int> rectCarte (int i) const;
    void dessinerApercu (juce::Graphics&, juce::Rectangle<float>, const Carte&) const;
    void garder();
    PluginProcessor& processor;
    uint32_t cibles = 0;
    juce::String titre;
    int source = 0; // 0 = idees Droz, 1 = mes phrases
    int page = 0, intensiteFiltre = 0, choisie = -1;
    std::vector<Carte> cartes;
    juce::ComboBox styleBox;
    Bouton droz, mes, autres, garderB, fermer;
    std::array<Bouton, 6> intensites;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChoixPhrases)
};

class Contenu final : public juce::Component, public juce::TooltipClient, private juce::Timer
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

    // 0.39 : la page Sequences de la Drum Machine, qui dessine elle-meme l'en-tete
    Grille& laGrille() noexcept { return grille; }
    PadsMemoire& lesMemoires() noexcept { return pads; }
    void basculerExport();
    void dire (const juce::String& t) { message (t); }
    /** La bibliotheque de patterns de la Drum Machine ; roles : ceux qu'on veut prendre (0 : tous). */
    std::function<void (uint32_t)> ouvrirPatterns;
    CartePattern& laCarte() noexcept { return carte; }
    FicheCase& laFiche() noexcept { return fiche; }
    BarreEffets& lesEffets() noexcept { return effets; }
    void pourTests() { timerCallback(); }
    void montrerOnglet (int onglet); // 0 Jeu, 1 Structure, 2 Roles, 3 Courbes, 4 Memoires, 5 Avance

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void choisirValeur (const char* id, int valeur);
    juce::Rectangle<int> caseMesure (int i) const;
    juce::String getTooltip() override;
    juce::Rectangle<int> croixMesure (int i) const { return caseMesure (i).withSize (14, 14).translated (46, 9); } // 0.16 : couper la mesure
    void majBoutons();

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

    std::array<Bouton, 6> modes;
    Bouton copierB, effacerB, suivreB, calqueVar, calqueFill;
    Bouton pitchB;
    juce::ComboBox gammeBox;
    std::unique_ptr<ComboAttachment> gammeAttachment;
    Grille grille;
    Voyants voyants { grille };
    BarreEffets effets { processor, grille };
    FicheCase fiche { processor, grille };

    Echelle dose, intensite, dropIntensite; // 0.16 : dose et intensite visee passent en curseurs (RND facon CCB) ; Echelle reste pour le drop
    Bouton muterBouton; // 0.16 : « RND », quantifie a la mesure ; 24/12 : « Varier »
    Bouton developperB, contrasterB, depouillerB; // 24/12 : les gestes communs
    void geste (int g);
    Curseur amountC, intensiteC;
    std::unique_ptr<SliderAttachment> amountAtt, intensiteAtt;
    std::array<Bouton, 3> regenParties; // 0.13 ; 0.16 : retires (des par groupe dans la grille)
    int rndArme = -2, rndMesure = -1; // 0.16 : RND / de de groupe en attente de la mesure suivante (-2 = rien, -1 = tout, 0..2 = groupe)
    void lancerRnd (int groupe);
    void executerRnd (int groupe);
    Curseur swingC, humainC; // 0.16 : dans le bloc Memoires (gardes par chaque memoire)
    std::unique_ptr<SliderAttachment> swingAtt, humainAtt;
    std::array<Bouton, 4> bascules;
    std::array<PointInfo, 7> infos; // sequence, regeneration, memoires, gestes, grille, courbes, jeu (0.16)
    // 0.12 : Drop et Freeze (panneau Regeneration), arc qui finit en drop
    droz::ui::BoutonDrop dropB { "Drop" }; // 0.16 : bouton anime commun (Cosmogony, Drum Sequencer)
    Bouton freezeB, rotationB, arcDropB;
    float dropVu = -2.0f;
    bool sourceVue = false;
    juce::ComboBox dropMonteeBox, dropRespBox, freezeLongueurBox;
    std::unique_ptr<ComboAttachment> dropMonteeAtt, dropRespAtt; // 0.16 : boucle du freeze menee a la main (ordre ½ temps .. 4 mesures)
    std::unique_ptr<ButtonAttachment> freezeAtt, rotationAtt, arcDropAtt;

    Bouton ongletMemoires, ongletJeu;
    int onglet = 0;
    PadsMemoire pads;

    PadXY forme, montee;
    BoutonIcone deForme { BoutonIcone::de }, deMontee { BoutonIcone::de };

    PanneauJeu jeu { processor, PanneauJeu::reglesDuJeu }, jeuGroove { processor, PanneauJeu::groove };
    PanneauCourbes courbesPanneau { processor };
    BoutonIcone prefsB { BoutonIcone::engrenage };
    PanneauPreferences panneauPrefs { processor };
    ChoixPhrases choix { processor }; // 0.24 : bibliotheque visuelle
    void ouvrirChoix (uint32_t cibles, const juce::String& titre);
    void paintOverChildren (juce::Graphics&) override;
    Bouton choixRnd; // 0.24 : bibliotheque a cote du RND
    PanneauDosage panneauDosage { processor };

    Bouton exportB, patternsB, ajouterPisteB, courbesVisB;
    void menuPatterns();
    bool integree() const noexcept { return processor.sons() != nullptr; }
    void ouvrirBibliotheque (const std::string& sc = "rythme");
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
    droz::ui::FenetreBibliotheque bibliotheque;
    std::array<Bouton, 3> vitesses;
    PanneauExport panneauExport { processor };
    int mesureTiree = -1;
    bool tirageFait = false;

    // 0.22 (Zomban, maquettes 4 et 5) : tuiles des roles, barre de decision, bas « Quel caractere », onglets
    TuilesRoles tuiles { processor, grille };
    PadJeu padA { processor, 0 }, padB { processor, 1 };
    Historique historique { processor };
    PanneauStructure panneauStructure { processor };
    PanneauInteractions panneauInteractions { processor };
    droz::ui::Knob vieK { "Vie", juce::String::fromUTF8 ("Vie : variations, fills et évolution, d'un groove fixe (0) à très vivant (100). Double-clic : 50 %."), " %" };
    droz::ui::Knob claveK { "Clave", juce::String::fromUTF8 ("Clave : combien la clave mène les autres rôles. 0 = groove d'avant, 50 = la clave mène, 100 = tout tourne autour d'elle."), " %" };
    std::unique_ptr<SliderAttachment> vieAtt;
    juce::ComboBox rndCible;
    droz::reperes::ChoixRoles roles; // a la place de rndCible dans la Drum Machine
    CartePattern carte { processor };
    Bouton crayonB, gommeB, avanceB, resumeSeqB;
    std::array<Bouton, 6> onglets; // 0.23 : Jeu, Structure, Interactions, Courbes, Memoires, Avance (dans le bas)
    PadJeu padC { processor, 2 }, padD { processor, 3 };
    // 0.23 : zones de la facade, recalculees par placerZones() (bandeau Compo Groove ouvert ou replie)
    juce::Rectangle<int> zoneTuiles { 16, 96, 1088, 86 }, zoneSequence { 16, 186, 1088, 66 }, zoneGrille { 16, 290, 1088, 284 },
        zoneMutation { 16, 606, 1088, 54 }, zoneJeu { 16, 668, 1088, 250 }, zoneOnglet { 16, 694, 1088, 224 };
    juce::Rectangle<int> zoneMemoires = zoneOnglet, zoneGestes = zoneOnglet;
    int barreY = 258;
    static constexpr int xVitesses = 262;
    void placerZones();
    juce::Rectangle<int> enTeteCompo() const { return { 16, 112, 260, 14 }; }
    // 24/12 (Zomban) : une fenetre en bas et une a droite ; chacune montre la page choisie (Jeu, Structure,
    // Interactions, Courbes, Memoires, Avance) et se replie. Disposition gardee dans l'etat du plugin.
    droz::ui::Disposition dispo;
    droz::ui::EnteteOnglets enteteBas { false }, enteteDroite { true };
    int gaucheW = 1076;
    juce::Rectangle<int> zoneDroite, zonePageDroite;
    bool pageVisible (int k) const { return (dispo.bas == k && ! dispo.basReplie) || (dispo.droite == k && ! dispo.droiteReplie); }
    // 25/12 (Zomban : « une fenetre seulement, layout ajustable ») : page 6 = Live (2 pads + memoires reduites), premiere
    // dans les onglets ; la fenetre de droite repliee par defaut ; la hauteur du bas se regle en tirant son bord haut
    static constexpr int pageLive = 6, nbPagesUI = 7;
    static int pageDeOnglet (int k) { return k == 0 ? pageLive : k - 1; }
    static int ongletDePage (int p) { return p == pageLive ? 0 : p + 1; }
    struct PoigneeBas final : public juce::Component, public juce::SettableTooltipClient
    {
        explicit PoigneeBas (Contenu& c) : contenu (c) { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); setRepaintsOnMouseActivity (true); }
        void paint (juce::Graphics& g) override;
        void mouseDown (const juce::MouseEvent&) override { depart = contenu.hauteurBasActuelle(); }
        void mouseDrag (const juce::MouseEvent& e) override { contenu.reglerHauteurBas (depart - e.getDistanceFromDragStartY()); }
        void mouseDoubleClick (const juce::MouseEvent&) override { contenu.reglerHauteurBas (hauteurBasDefaut); }
        Contenu& contenu;
        int depart = 0;
    };
    PoigneeBas poigneeBas { *this };
    int hauteurBasActuelle() const;
    void reglerHauteurBas (int h);
    void appliquerDisposition();
    void placerPage (int k, juce::Rectangle<int> r);
    juce::Rectangle<int> zoneLettre (int i) const { return caseMesure (i).withWidth (42); } // clic : A <-> B
    juce::Rectangle<int> enTeteEdition() const { return { 16, barreY, 70, 16 }; }       // replier la barre d'edition
    juce::Rectangle<int> zoneMiniArc;
    Bouton reinitB; // 24/12 : remettre les roles, swing, placement, styles par role selon le style
    // 24/12 (Zomban) : un clic hors d'une fenetre ouverte (bibliotheque, reglages, export, dosage) la ferme
    struct FermeurDehors final : public juce::MouseListener
    {
        explicit FermeurDehors (Contenu& c) : contenu (c) {}
        void mouseDown (const juce::MouseEvent& e) override { contenu.fermerDehors (e); }
        Contenu& contenu;
    };
    FermeurDehors fermeur { *this };
    static constexpr int hauteurBasDefaut = 172, hauteurBasMin = 120, hauteurBasMax = 420; // 25/12 : reglable a la souris
    bool choixVientDOuvrir = false;
    void fermerDehors (const juce::MouseEvent& e);
    void menuReinitialiser();
    int versionIdeesVue = 0;
    int compteur = 0;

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
