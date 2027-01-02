#pragma once

#include "Plante.h"
#include "PluginProcessor.h"

#include <droz/boutons.h>
#include <droz/fenetre.h>
#include <droz/ui.h>

#include <functional>
#include <memory>

using droz::ui::Boutons;

/** L'onde d'une couche, deux periodes, telle que la Forme et le Timbre la reglent, avec le mouvement. Estompee quand la
    couche est a zero. */
class CourbeOnde final : public juce::Component
{
public:
    CourbeOnde (PluginProcessor& p, int laCouche) : processor (p), couche (laCouche) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;

private:
    PluginProcessor& processor;
    int couche;
};

/** La courbe d'un filtre de 20 Hz a 20 kHz, la ou l'Eclat le place. Le filtre 1 montre aussi, en sombre, jusqu'ou le
    balayage l'ouvre ; le point orange sur sa coupure grossit avec le niveau de sortie. En voile, a gauche : ce que le
    role laisse a la basse. */
class CourbeFiltre final : public juce::Component
{
public:
    CourbeFiltre (PluginProcessor& p, int leFiltre) : processor (p), filtre (leFiltre) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;

private:
    PluginProcessor& processor;
    int filtre;
    float niveau = 0.0f;
};

/** Batterie et FX : le nom d'une piece. Un clic la fait sonner ; elle s'allume en orange a chaque frappe. */
class ToucheDePiece final : public juce::TextButton
{
public:
    ToucheDePiece (PluginProcessor& p, int laPiece) : processor (p), piece (laPiece), vues (p.frappees[(size_t) laPiece].load()) {}
    void rafraichir();
    void paintButton (juce::Graphics&, bool survol, bool appui) override;

private:
    PluginProcessor& processor;
    int piece;
    std::uint32_t vues;
    float lueur = 0.0f;
};

/** La pompe au travail : un point qui s'allume en orange quand elle baisse le son, et qui lui donne le kick. */
class TemoinPompe final : public juce::Component
{
public:
    explicit TemoinPompe (PluginProcessor& p) : processor (p) { setInterceptsMouseClicks (false, false); }
    void rafraichir();
    void paint (juce::Graphics&) override;

private:
    PluginProcessor& processor;
    float ouverture = 1.0f;
    int montre = -1;
};

/** Le nom d'une piece des roles Batterie et FX (UTF-8). */
const char* nomDePiece (humus::Role, int piece);

/** La saveur du kick, en Batterie : deux fleches et le nom. Un clic sur le nom revient au kick du kit. */
class ChoixKick final : public juce::Component
{
public:
    explicit ChoixKick (juce::RangedAudioParameter&);
    void resized() override;

private:
    void montrer (int rang);
    juce::TextButton avant { juce::String::fromUTF8 ("‹") }, nom, apres { juce::String::fromUTF8 ("›") };
    int courante = 0;
    juce::ParameterAttachment lien;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChoixKick)
};

/** Le moteur d'une couche, sans liste : une ligne pour la famille (Analogique, Table, FM), une ligne dessous pour la
    table ou le rapport de FM. Les deux lignes reglent le meme parametre a huit choix. Chaque famille se souvient de
    son dernier choix tant que la fenetre est ouverte. */
class ChoixMoteur final : public juce::Component
{
public:
    ChoixMoteur (juce::RangedAudioParameter& parametre);

    void paint (juce::Graphics&) override;
    void resized() override;
    static constexpr int hauteurLigne = 24, ecart = 6;
    int retraitFamilles = 0; // place laissee au libelle, a gauche de la premiere ligne

private:
    void montrer (int rang);
    void choisir (int rang);

    juce::RangedAudioParameter& parametre;
    juce::OwnedArray<juce::TextButton> familles, variantes;
    int dernier[3] = { 0, 1, 5 };
    int courante = -1;
    juce::ParameterAttachment lien;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChoixMoteur)
};

//==============================================================================
// Le mouvement : on attrape une source, on la lache sur un potard.

/** Une source a attraper : son dessin, et sa valeur en ce moment (un point sur l'onde, ou une jauge pour la
    pression). On la glisse sur un potard pour creer un lien. */
class Poignee final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Poignee (PluginProcessor& p, int laSource) : processor (p), source (laSource) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { partie = false; }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

private:
    PluginProcessor& processor;
    int source;
    bool partie = false; // un glissement par appui : Echap l'annule pour de bon
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Poignee)
};

/** Un potard qui recoit une source. Un anneau par lien, avec la pastille de sa source, montre jusqu'ou le reglage va ; un
    point montre ou il en est. */
class PotardMobile final : public droz::ui::Knob, public juce::DragAndDropTarget
{
public:
    PotardMobile (const juce::String& nom, const juce::String& bulle, const juce::String& suffixe, int laCible)
        : Knob (nom, bulle, suffixe), cible (laCible) {}

    struct Anneau
    {
        int source = 0;
        float bas = 0.0f, haut = 0.0f; // en part de la course, autour de la position du potard
        bool operator== (const Anneau&) const = default;
    };
    void montrer (const juce::Array<Anneau>& nouveaux, float decalage);
    void attendre (bool enAttente); // une source est en l'air : les potards qui peuvent la recevoir se signalent

    void paintOverChildren (juce::Graphics&) override;
    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override { survole = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { survole = false; repaint(); }
    void itemDropped (const SourceDetails&) override;

    const int cible;
    std::function<void (int source, int cible)> quandLache;

private:
    juce::Array<Anneau> anneaux;
    float bouge = 0.0f;
    bool attend = false, survole = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PotardMobile)
};

/** Une ligne de lien : la pastille de la source, le reglage qui bouge, la dose, et une croix. */
class LigneLien final : public juce::Component
{
public:
    LigneLien (PluginProcessor&, int rang);
    void montrer (int source, int cible);
    void paint (juce::Graphics&) override;
    void resized() override;

    std::function<void (int rang)> quandRetire;

private:
    juce::Slider dose { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::TextButton croix { "x" };
    juce::AudioProcessorValueTreeState::SliderAttachment lien;
    int source = -1, cible = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LigneLien)
};

/** La forme d'une Onde : cinq boutons qui portent leur dessin. */
class ChoixForme final : public juce::Component
{
public:
    explicit ChoixForme (juce::RangedAudioParameter&);
    void resized() override;

private:
    struct Dessin final : public juce::TextButton
    {
        explicit Dessin (int f) : forme (f) {}
        void paintButton (juce::Graphics&, bool survol, bool appui) override;
        int forme;
    };
    juce::OwnedArray<Dessin> boutons;
    juce::ParameterAttachment lien;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChoixForme)
};

//==============================================================================
/** La grille des sons : une colonne par famille de Compost, une case par preset, dans son ordre (du plus lent au
    plus rapide), avec le nom du son pour le role en cours.
    Elle se pose sur le haut de la fenetre et reste ouverte tant qu'on essaie. */
class GrilleSons final : public juce::Component
{
public:
    explicit GrilleSons (PluginProcessor&);
    /** Remet les noms et la case allumee a jour (role ou son change). */
    void rafraichir();
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    /** Une case : le nom du preset et son tempo, le nom du son dessous. */
    struct Case final : public juce::TextButton
    {
        void paintButton (juce::Graphics&, bool survol, bool appui) override;
        juce::String preset, son;
        int tempo = 0;
    };
    PluginProcessor& processor;
    juce::OwnedArray<Case> cases;
    juce::TextButton fermer { "Fermer" };
    int montre = -2, roleMontre = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GrilleSons)
};

/** Le rang du son qu'un preset donne au role en cours. Libre montre les sons de Nappe. */
int rangPourLeRole (const PluginProcessor&, int numero);

//==============================================================================
class PluginEditor final : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int largeurBase = 1520, hauteurBase = 880;
    static constexpr int largeurEffets = 160; // a chaque bord, marge comprise : les effets de Canopee

private:
    using Potard = PotardMobile;
    using LienPotard = juce::AudioProcessorValueTreeState::SliderAttachment;

    /** Tout le contenu, dessine a la taille de base et mis a l'echelle de la fenetre (ratio fixe). */
    struct Contenu final : public juce::Component
    {
        void paint (juce::Graphics&) override;
        /** Ce qui se montre toujours, avec les voix, avec la Batterie et les FX, ou toujours mais estompe chez ces deux-la. */
        enum Groupe { tous, voix, frappes, estompe };
        struct Libelle { juce::Rectangle<int> zone; juce::String texte; bool titre; Groupe groupe = tous; };
        Groupe montre = voix;
        struct Filet { int x, y, largeur; Groupe groupe; };
        juce::Array<Filet> filets;
        juce::Array<Libelle> libelles;
        juce::String aide;
        juce::Array<juce::Rectangle<int>> placesLibres; // les liens qui restent a creer
        Boutons* roles = nullptr;
        humus::Role role = humus::Role::libre; // celui dont le trait est epais
    };

    Potard* potard (juce::Rectangle<int> zone, const char* id, const char* nom, const char* bulle, const char* suffixe);
    Boutons* boutons (juce::Rectangle<int> zone, const char* id, const juce::StringArray& noms, const juce::Array<int>& valeurs,
                      const juce::StringArray& bulles);
    void libelle (juce::Rectangle<int> zone, const char* nom, bool titre = false);
    void filet (int x, int y, int largeur) { contenu.filets.add ({ x, y, largeur, groupe }); }
    /** Ajoute un controle au groupe en cours de construction (`groupe`). */
    void ajouter (juce::Component&);
    void montrerLeRole();
    void lesEffets();
    /** Une rangee de potards repartis sur la zone, chacun large de `largeur`. A l'envers : en miroir de la colonne d'en face. */
    struct Reglage { const char* id; const char* nom; const char* bulle; const char* suffixe; };
    void rangee (juce::Rectangle<int> zone, int largeur, bool envers, std::initializer_list<Reglage> reglages, juce::Array<juce::Component*>* liste = nullptr);

    void timerCallback() override { rafraichir(); }
    /** Remet a jour ce que montre le mouvement : anneaux, liste des liens, messages du pied. */
    void rafraichir();
    void lier (int source, int cible);
    void poser (const juce::String& id, float valeur);
    void dire (const juce::String& message); // dans le pied, quelques secondes
    void dragOperationStarted (const juce::DragAndDropTarget::SourceDetails&) override;
    void dragOperationEnded (const juce::DragAndDropTarget::SourceDetails&) override;

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    Contenu contenu;
    Plante plante;
    TemoinPompe temoin { processor };
    juce::OwnedArray<CourbeOnde> courbesOndes;
    juce::OwnedArray<CourbeFiltre> courbesFiltres;
    int ticsCourbes = 0;
    juce::OwnedArray<Potard> potards;
    juce::OwnedArray<Boutons> choix;
    juce::OwnedArray<ChoixMoteur> moteurs;
    juce::OwnedArray<ChoixForme> formes;
    juce::OwnedArray<Poignee> poignees;
    juce::OwnedArray<LigneLien> lignes;
    juce::OwnedArray<LienPotard> liensPotards;
    // L'en-tete, a droite du nom : le son, ses voisins, le son d'avant, le cadenas. La grille se pose dessus.
    juce::TextButton sonAvant { "<" }, sonNom, sonApres { ">" }, revenir { "Avant" }, cadenas { "Cadenas" };
    std::unique_ptr<juce::ParameterAttachment> lienCadenas;
    GrilleSons grille;
    void rafraichirSon();
    void voisin (int sens);
    int annonceMontree = 0, ticsSon = 0;

    juce::String aideDeBase;
    int resteMessage = 0, liensMontres = -1; // tics avant que le pied reprenne son texte ; nombre de lignes placees
    Contenu::Groupe groupe = Contenu::tous;
    juce::Array<juce::Component*> groupeVoix, groupeFrappes, groupeEstompe;
    juce::OwnedArray<ToucheDePiece> essais;
    std::unique_ptr<ChoixKick> choixKick; // sur la ligne du kick, en Batterie seulement
    humus::Role roleMontre = static_cast<humus::Role> (-1);
    juce::Array<juce::Component*> filtre2; // les controles du filtre 2 : estompes tant que le routage ne s'en sert pas

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles
    droz::ui::FenetreHote hote { *this }; // tient dans l'ecran, espace = lecture de Live

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
