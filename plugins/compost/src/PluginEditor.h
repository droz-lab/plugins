#pragma once

#include "PluginProcessor.h"
#include "Portee.h"

#include <droz/ui.h>

#include <functional>
#include <memory>
#include <optional>
#include <vector>

// Interface (paliers/PALIER-2.md, etape 5 ; retours d'ecoute du 0.1, etape B). Une seule page, trois profondeurs
// (plan) : la bande des reglages du chef en haut, le cycle au centre (une case par accord, les voix sur une portee), le
// cadre secondaire en bas ; au clic sur une case, le selecteur d'accords prend la place du cadre secondaire, dans la
// meme fenetre, sans rien recouvrir. Sur un pupitre, les reglages du chef sont grises.

/** Le cycle : une case par accord, son chiffrage en haut, et les quatre voix sur un grand systeme (cle de sol, cle de
    fa, armature, rondes, alterations, nom de chaque note a cote de sa tete ; basse et tenor en bas, alto et soprano en
    haut). La case jouee est en orange. Une case imposee porte un carre plein (reglee ici), une case libre le mot
    "libre" (tiree par la graine). Clic sur une case : "clic" recoit l'indice dans le cycle (0 a accords - 1). Lit tout
    par std::atomic ou par des copies prises sur le fil de message ; jamais rien du fil audio. Le dessin de la portee
    est dans Portee.h (modele et rendu separes, pour la future page Partition). */
class Cycle final : public droz::ui::Visual, public juce::SettableTooltipClient
{
public:
    explicit Cycle (PluginProcessor& p) : processor (p) {}
    void draw (juce::Graphics& g, juce::Rectangle<float> area, double seconds) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    std::function<void (int)> clic; // indice dans le cycle
    int ouverte = -1;               // case dont le selecteur est ouvert (cadre clair), -1 : aucune

    /** Indice dans le cycle de la case sous "position" (coordonnees du composant), -1 si aucune. */
    int caseSous (juce::Point<float> position) const;

    /** Mise en page : interligne, debut des cases (apres cles et armature), noms affiches ou non. Tests et capture. */
    struct Geometrie
    {
        juce::Rectangle<float> zone;    // interieur
        float interligne = 8.0f;
        float xCases = 0.0f;            // debut de la premiere case
        float largeurCase = 0.0f;
        float yDoCentral = 0.0f;
        bool noms = true;
    };
    Geometrie geometrie (const compost_plugin::Table&) const;
    float xAccord (int k, const Geometrie&) const; // x ou dessinerAccord centre les tetes de la case k

private:
    juce::Rectangle<float> boite (int k, const Geometrie&) const; // case k de la table, en coordonnees du composant
    int accordsDuCycle (const compost_plugin::Table&) const;
    bool chef() const;
    const juce::String& affiche (const compost_plugin::Table&, int k); // chiffrage de la case k, ecriture choisie
    juce::String aideDeCase (int k);

    PluginProcessor& processor;
    int survolee = -1; // indice dans la table

    // Chiffrages affiches, refaits seulement quand la table ou l'ecriture changent (fil de message).
    char vusChiffrages[compost_plugin::casesMax][compost_plugin::chiffrageMax] {};
    int vusGamme = -2, vusModerne = -1;
    juce::String textes[compost_plugin::casesMax];
};

/** Selecteur d'accords d'une case (picker). Trois rangees : les suggestions du moteur en tete avec leur probabilite
    (calculees hors du fil de message : jusqu'a 0,5 s), les accords du mode a place fixe (ordre des degres), les
    emprunts (modes paralleles, dominantes secondaires). Un panneau de la fenetre, sous le cycle, a la place du
    cadre secondaire (retour d'ecoute 5 : pas de fenetre qui recouvre). Un clic fixe la case ; recliquer l'accord deja fixe (allume)
    la libere, rendue a la graine ; un chiffrage tape a la main s'impose aussi. Echap ou "Fermer" ferme. Les chiffrages
    s'affichent dans l'ecriture choisie (classique ou moderne), la saisie accepte les deux. */
class Selecteur final : public juce::Component, private juce::Timer
{
public:
    explicit Selecteur (PluginProcessor&);
    ~Selecteur() override;

    void ouvrir (int indice);
    void fermer();
    int indice() const noexcept { return caseOuverte; }
    std::function<void()> surFermeture;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override; // les chiffrages, par-dessus les boutons
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    // Releve les suggestions calculees (minuterie du fil de message ; appele aussi par les tests et la capture).
    // Vrai quand celles de la case ouverte sont arrivees.
    bool relever();
    bool suggestionsRecues() const noexcept { return recues; }

    // Hauteur qu'il lui faut pour une largeur donnee : tout tient sans tasser (deux rangees d'emprunts au plus).
    int hauteurVoulue (int largeur) const;

private:
    struct DoubleClic final : public juce::MouseListener
    {
        std::function<void()> action;
        void mouseDoubleClick (const juce::MouseEvent& e) override
        {
            // JUCE envoie les clics meme a un bouton grise : un accord que le moteur refuse ici ne s'impose pas.
            if (action != nullptr && e.eventComponent != nullptr && e.eventComponent->isEnabled())
                action();
        }
    };
    struct Choix
    {
        std::unique_ptr<DoubleClic> double_; // declare avant le bouton : detruit apres lui
        std::unique_ptr<juce::TextButton> bouton;
        juce::String chiffrage; // classique : ce qui est range dans la case
        juce::String affiche;   // dans l'ecriture choisie
        double probabilite = -1.0; // suggestions seulement
    };

    void timerCallback() override;
    // Le message "le moteur classe..." n'apparait qu'au-dela de ce delai : un calcul rapide ne fait rien clignoter.
    static constexpr juce::uint32 delaiAnnonce = 400; // ms
    juce::uint32 ouvertA = 0;
    bool annonce = false;

    // Boite aux lettres entre le fil de calcul et le fil de message : partagee, elle survit a l'editeur.
    struct Courrier
    {
        juce::CriticalSection verrou;
        int generation = -1;
        std::optional<compost::Suggestions> suggestions;
    };
    std::shared_ptr<Courrier> courrier = std::make_shared<Courrier>();
    // tape : saisie a la main ; peutLiberer : recliquer l'accord fixe le libere (faux pour "Fixer" et le double-clic).
    void choisir (const juce::String& chiffrage, bool tape = false, bool peutLiberer = true);
    juce::String libere; // accord qu'on vient de liberer par un clic : le second clic d'un double-clic l'ignore
    void valider();                                     // "Fixer", Entree, double-clic
    void preselectionner (const juce::String& chiffrage); // clic : on entend, l'accord attend "Fixer"
    juce::String preselection;
    void reconstruire (bool tout);
    Choix& ajouter (std::vector<Choix>&, const juce::String& chiffrage, const juce::String& aide);
    void placer (std::vector<Choix>&, juce::Rectangle<int>& zone, int largeur, int rangeesMax);

    PluginProcessor& processor;
    int caseOuverte = -1;
    juce::String actuel;  // chiffrage impose a la case, vide si libre
    juce::String joue;    // chiffrage que la table donne a la case
    std::vector<std::string> duMode;
    std::vector<compost_plugin::Emprunt> emprunts;
    compost::Suggestions suggestions;
    bool recues = false;
    int generation = 0;
    juce::String message;

    std::vector<Choix> enTete, mode, ailleurs;
    juce::String afficher (const juce::String& classique) const; // ecriture choisie (reglage "chiffrage")

    juce::TextButton fermerBouton, fixer;
    juce::TextEditor saisie;

    juce::Rectangle<int> titre, zoneEnTete, zoneMode, zoneEmprunts;
    juce::Rectangle<int> libelleEnTete, libelleMode, libelleEmprunts;

    juce::ThreadPool calcul { juce::ThreadPoolOptions {}.withThreadName ("Compost suggestions").withNumberOfThreads (1) };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Selecteur)
};

/** La liste des progressions (etape G ; cadrage du catalogue, section 2.4) : les 500 plus communes du style pour les
    reglages du chef, une ligne chacune (rang, chiffrage, familles de fonctions, part du style, etiquette de style),
    filtrable par style et par famille, dans la fenetre a droite du cycle,
    sans rien recouvrir (retour d'ecoute 5). Comme le selecteur : un clic fait entendre la progression et la
    preselectionne ; double-clic, Entree ou "Choisir" la fixe (ses accords sont enregistres, le curseur Commune -> Rare
    se pose sur elle). La ligne jouee est en orange. La liste vient du fil du chef (calculee hors du fil de message). */
class ListeProgressions final : public juce::Component, private juce::ListBoxModel, private juce::Timer
{
public:
    explicit ListeProgressions (PluginProcessor&);
    ~ListeProgressions() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Releve la liste du chef et la progression jouee (minuterie ; tests et capture). Vrai si une liste est la.
    bool relever();
    int nbLignes() const noexcept { return vue != nullptr ? static_cast<int> (vue->lignes.size()) : 0; }
    int ligneJouee() const noexcept { return jouee; } // -1 : hors de la liste (la queue) ou pas encore de liste
    juce::String texteLigne (int ligne) const;      // rang, chiffrage, part, etiquette (tests) ; ligne = rang dans la liste entiere
    int nbMontrees() const noexcept { return static_cast<int> (montrees.size()); } // apres les filtres (style, famille)
    int ligneDeMontree (int rangee) const noexcept { return ligneDe (rangee); }   // tests et capture
    juce::ComboBox& menuFiltre() noexcept { return filtre; }
    juce::ComboBox& menuFamille() noexcept { return filtreFam; }
    void preselectionner (int ligne);               // clic : on entend
    bool choisir (int ligne);                       // double-clic, Entree, "Choisir"

    static constexpr int hauteurLigne = 32; // deux lignes : les accords, puis leurs familles de fonctions en petit

private:
    int getNumRows() override { return nbMontrees(); }
    int ligneDe (int rangee) const noexcept; // rangee montree -> rang dans la liste entiere (-1 si hors)
    int rangeeDe (int ligne) const noexcept; // l'inverse (-1 : ligne filtree)
    void filtrer();                          // refait "montrees" (liste ou filtre changes)
    void paintListBoxItem (int ligne, juce::Graphics&, int largeur, int hauteur, bool selectionnee) override;
    void listBoxItemClicked (int rangee, const juce::MouseEvent&) override { preselectionner (ligneDe (rangee)); }
    void listBoxItemDoubleClicked (int rangee, const juce::MouseEvent&) override { choisir (ligneDe (rangee)); }
    void returnKeyPressed (int rangee) override { choisir (ligneDe (rangee)); }
    juce::String getTooltipForRow (int ligne) override;
    void timerCallback() override { relever(); }

    juce::String chiffrage (int ligne) const;   // dans l'ecriture choisie
    juce::String etiquette (int ligne) const;
    juce::String famillesTexte (int ligne) const; // noms courts des familles de fonctions, "" s'il n'y en a pas
    bool aJour() const;                         // la liste est celle des reglages courants

    PluginProcessor& processor;
    std::shared_ptr<const compost_plugin::ListeVue> vue;
    std::vector<juce::String> textes; // chiffrages affiches, refaits quand la liste ou l'ecriture changent
    int vusModerne = -1;
    compost_plugin::Choix choixVu;
    int jouee = -1;
    bool horsListe = false; // la progression jouee est dans la queue de cette liste
    bool aJourVu = false;
    juce::String info;

    std::vector<int> montrees; // rangs (dans vue->lignes) des lignes que le filtre montre
    int filtreVu = -2, filtreFamilleVu = -2;

    juce::ListBox boite;
    juce::TextButton choisirBouton;
    juce::ComboBox filtre; // filtre par style (regle style-filtre) : 1 = tous, k + 2 = style k de stylesPeses
    juce::ComboBox filtreFam; // filtre par famille (regle famille-filtre) : 1 = toutes, k + 2 = compost::familles()[k]
    juce::Rectangle<int> zoneInfo, zoneAide;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ListeProgressions)
};

/** Bouton qu'on tire vers une piste du DAW : il depose le clip MIDI du role. */
class BoutonClip final : public juce::TextButton
{
public:
    std::function<void()> tirer;

    void mouseDrag (const juce::MouseEvent& e) override
    {
        juce::TextButton::mouseDrag (e);
        if (! enCours && tirer != nullptr && e.getDistanceFromDragStart() > 6)
        {
            enCours = true;
            tirer();
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        enCours = false;
        juce::TextButton::mouseUp (e);
    }

private:
    bool enCours = false;
};

class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Capture et tests : ouvre le selecteur sur une case du cycle.
    void ouvrirSelecteur (int indice);
    Selecteur& selecteurOuvert() noexcept { return selecteur; }
    juce::ComboBox& menuMotif() noexcept { return motif; } // tests : capture du menu ouvert
    ListeProgressions& listeProgressions() noexcept { return liste; }
    juce::Slider& curseurRang() noexcept { return rang; }
    void nouvelleGraine();

    static constexpr int largeurDefaut = 960, hauteurDefaut = 720;
    static constexpr int largeurMin = 760, hauteurMin = 690; // 690 depuis l'etape P (rangee Melodie)

private:
    void timerCallback() override;
    juce::String etat() const;
    void choisirEmplacement (int k);
    void griser();

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction

    // Bande du chef (et l'instance : mode, role).
    juce::ComboBox mode, role, tonique, gamme, style, unPeu;
    // Style (etape H) : le style principal (poids 100 %) et "un peu de" un autre (poids unPeuPoids), ecrits dans les
    // reglages "poids_..." ; relus a chaque tic de la minuterie (automation, emplacement). Id = rang dans stylesPeses + 1.
    void ecrirePoids (int principal, int secondaire);
public:
    void releverStyles(); // aussi pour les tests et la capture (sans boucle de messages, la minuterie ne tourne pas)
private:
    static constexpr int unPeuPoids = 35; // SUPPOSE : "un peu de", en pour cent (a regler a l'oreille)
    // Gamme : menu par categories (ordreDesModes), l'identifiant d'un article = rang dans modesDuPlugin + 1. Attache a
    // la main : celle de JUCE suppose les articles dans l'ordre des valeurs du parametre.
    std::unique_ptr<juce::ParameterAttachment> attacheGamme;
    juce::Slider rang { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight }; // Commune -> Rare (remplace Surprise)
    juce::Slider graine { juce::Slider::LinearHorizontal, juce::Slider::TextBoxLeft };
    juce::TextButton nouvelle;
    juce::TextButton emplacements[PluginProcessor::nbEmplacements];

    Cycle cycle;
    Selecteur selecteur;
    ListeProgressions liste;

    // Cadre secondaire.
    juce::ComboBox accords, sons, duree, motif, texture, sortie, chiffrage, communes;
    // Roles (etape N) : une rangee du cadre secondaire, reglages du chef (grises sur un pupitre).
    juce::ComboBox basseJeu, basseApproche, arpegeOrdre, arpegeVitesse, arpegeOctaves, arpegeRedemarrage;
    juce::Slider arpegeGate { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Rectangle<int> filetRoles; // separe la basse de l'arpege dans la rangee des roles
    // Melodie (etape P) : une rangee sous celle des roles, reglages du chef (grises sur un pupitre).
    juce::ComboBox melodieDensite, melodieAmbitus, melodiePhrase;
    juce::Slider melodieOrnements { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Rectangle<int> filetMelodie; // separe la melodie des notes communes et du port
    // Port MIDI virtuel (etape J) : "Coupe" (id 1) puis les ports du systeme (id 2...). Choisir un port allume le
    // reglage port_virtuel et garde le nom ; "Coupe" l'eteint (le nom reste).
    struct MenuPorts final : juce::ComboBox
    {
        std::function<void()> avantOuverture; // relit les ports du systeme juste avant d'ouvrir la liste
        void showPopup() override
        {
            if (avantOuverture)
                avantOuverture();
            juce::ComboBox::showPopup();
        }
    };
    MenuPorts port;
    juce::StringArray portsVus, portsPresents;
    static constexpr int idSansPort = 1000; // allume (automation) sans port choisi
    void releverPorts (bool relire);
    std::unique_ptr<juce::ParameterAttachment> attacheMotif; // Motif : menu par groupes (ordreDesMotifs), id = rang + 1
    juce::Slider temoin { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    BoutonClip clipBasse, clipAccords, clipArpege, clipMelodie; // un fichier MIDI par role

    using AttacheMenu = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using AttacheCurseur = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<AttacheMenu>> attachesMenus;
    std::vector<std::unique_ptr<AttacheCurseur>> attachesCurseurs;

    // Libelles des controles (dessines dans paint), cadre secondaire.
    struct Libelle
    {
        juce::String texte;
        juce::Component* controle = nullptr;
        juce::Rectangle<int> zone;
    };
    std::vector<Libelle> libelles;
    juce::Rectangle<int> bande, cadre, dessusCycle, cadreListe;
    juce::String dernierEtat;
    bool dernierChef = true;
    juce::String derniereEmpreinte; // reglages qui changent ce que propose le selecteur

    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
