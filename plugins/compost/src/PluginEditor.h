#pragma once

#include "PluginProcessor.h"
#include "Portee.h"

#include <droz/ui.h>

#include <functional>
#include <memory>
#include <optional>
#include <vector>

// Interface (paliers/PALIER-2.md, etape 5 ; retours d'ecoute du 0.1, etape B ; retouches de l'etape R, PALIER-4.md).
// Une seule page, trois profondeurs (plan) : la bande des reglages du chef en haut, le cycle au centre (une case par
// accord, les voix sur une portee), le cadre secondaire en bas ; au clic sur une case, le selecteur d'accords prend la
// place du cadre secondaire, dans la meme fenetre, sans rien recouvrir. Depuis l'etape R, un pupitre n'affiche que sa
// voix et les reglages de son role, rien n'est grise ; la page est dessinee a une taille fixe et mise a l'echelle
// (100, 125, 150, 200 % et coin entre les paliers).

/** Curseur a crans (retour 7 de Fx) : pour un reglage de 5 options au plus, un curseur dont toutes les options sont
    ecrites sous lui, l'option courante en clair ; un clic sur une option la choisit. Habillage droz::ui (le curseur est
    dessine par droz::ui::LookAndFeel, les options avec ses polices et ses couleurs). A relier au parametre avec un
    SliderAttachment sur "curseur" (double-clic : valeur par defaut). */
class Crans final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Crans();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;
    void setTooltip (const juce::String& t) override // aussi sur les options ecrites sous le curseur
    {
        juce::SettableTooltipClient::setTooltip (t);
        curseur.setTooltip (t);
    }

    juce::Slider curseur { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::StringArray options; // ecrites sous le curseur, dans l'ordre des valeurs
    int choisie() const { return juce::roundToInt (curseur.getValue() - curseur.getMinimum()); }
    float xOption (int i) const; // centre de l'option i, en coordonnees du composant
    static constexpr int hauteurCurseur = 20, hauteurOptions = 16, hauteur = hauteurCurseur + hauteurOptions;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Crans)
};

/** Le contenu de la fenetre, dessine a la taille de base et mis a l'echelle par l'editeur (retour 1 de Fx). */
class Contenu final : public juce::Component
{
public:
    std::function<void (juce::Graphics&)> peindre;
    std::function<void()> placer;
    void paint (juce::Graphics& g) override { if (peindre) peindre (g); }
    void resized() override { if (placer) placer(); }
};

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
    // Notes MIDI entrantes dessinees au dernier dessin (tests) : leur nombre.
    int entrantesDessinees = 0;
    // Frappes de la portee de percussion au dernier dessin (pupitre Batterie, tests et capture).
    int batterieDessinee = 0;

private:
    juce::Rectangle<float> boite (int k, const Geometrie&) const; // case k de la table, en coordonnees du composant
    void dessinerBatterie (juce::Graphics&, const compost_plugin::Table&, const Geometrie&, int caseJouee);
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
    cadre secondaire (retour d'ecoute 5 : pas de fenetre qui recouvre). Un seul geste (etape R, retour 10) : un clic fait
    entendre l'accord et le met a l'essai (cadre clair) ; recliquer l'accord a l'essai le garde (fixe a la case, allume) ;
    cliquer l'accord garde libere la case. Un chiffrage tape a la main s'impose par Entree. Echap ou "Fermer" ferme. Les
    chiffrages s'affichent dans l'ecriture choisie (classique ou moderne), la saisie accepte les deux. */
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
    struct Choix
    {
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
    // tape : saisie a la main ; peutLiberer : recliquer l'accord fixe le libere (faux pour Entree).
    void choisir (const juce::String& chiffrage, bool tape = false, bool peutLiberer = true);
public:
    void cliquer (const juce::String& chiffrage);       // le geste unique (etape R) : essayer, garder, liberer
    juce::String aLEssai() const { return preselection; }
private:
    void valider();                                     // Entree : le texte tape, sinon l'accord a l'essai
    void preselectionner (const juce::String& chiffrage); // premier clic : on entend, l'accord est a l'essai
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

    juce::TextButton fermerBouton;
    juce::TextEditor saisie;

    juce::Rectangle<int> titre, zoneEnTete, zoneMode, zoneEmprunts;
    juce::Rectangle<int> libelleEnTete, libelleMode, libelleEmprunts;

    juce::ThreadPool calcul { juce::ThreadPoolOptions {}.withThreadName ("Compost suggestions").withNumberOfThreads (1) };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Selecteur)
};

/** La liste des progressions (etape G ; cadrage du catalogue, section 2.4) : les 500 plus communes du style pour les
    reglages du chef, une ligne chacune (rang, chiffrage, familles de fonctions, part du style, etiquette de style),
    filtrable par style et par famille, dans la fenetre a droite du cycle,
    sans rien recouvrir (retour d'ecoute 5). Comme le selecteur, un seul geste (etape R) : un clic fait entendre la
    progression et la met a l'essai ; recliquer la meme ligne (ou Entree) la garde (ses accords sont enregistres, le
    curseur Commune -> Rare se pose sur elle). La ligne jouee est en orange. La liste vient du fil du chef. */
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
    void preselectionner (int ligne);               // premier clic : on entend, la ligne est a l'essai
    bool choisir (int ligne);                       // reclic sur la ligne a l'essai, Entree
    void cliquer (int ligne);                       // le geste unique (etape R)

    static constexpr int hauteurLigne = 36; // deux lignes : les accords, puis leurs familles de fonctions en petit

private:
    int getNumRows() override { return nbMontrees(); }
    int ligneDe (int rangee) const noexcept; // rangee montree -> rang dans la liste entiere (-1 si hors)
    int rangeeDe (int ligne) const noexcept; // l'inverse (-1 : ligne filtree)
    void filtrer();                          // refait "montrees" (liste ou filtre changes)
    void paintListBoxItem (int ligne, juce::Graphics&, int largeur, int hauteur, bool selectionnee) override;
    void listBoxItemClicked (int rangee, const juce::MouseEvent&) override { cliquer (ligneDe (rangee)); }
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
    int essai = -1; // ligne a l'essai (premier clic), -1 : aucune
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
    juce::ComboBox& menuPatron() noexcept { return batteriePatron; }
    Crans& cransRole() noexcept { return role; }
    ListeProgressions& listeProgressions() noexcept { return liste; }
    juce::Slider& curseurRang() noexcept { return rang; }
    juce::Component& contenuInterne() noexcept { return contenu; } // tous les controles sont dedans (tests)
    juce::Button& boutonDe() noexcept { return de; }
    Cycle& cycleInterne() noexcept { return cycle; }
    void nouvelleGraine();

    // Taille (etape R, retour 1) : la page est dessinee a largeurBase x hauteurBase puis mise a l'echelle ; les paliers
    // 100, 125, 150 et 200 % et le coin (rapport fixe) entre echelleMin et echelleMax. Les controles caches (pupitre) ne
    // comptent pas.
    static constexpr int largeurBase = 1100, hauteurBase = 780;
    static constexpr float echelleMin = 0.8f, echelleMax = 2.0f;
    static constexpr int largeurDefaut = largeurBase, hauteurDefaut = hauteurBase;
    static constexpr int largeurMin = 880, hauteurMin = 624; // echelleMin
    static constexpr float paliers[4] = { 1.0f, 1.25f, 1.5f, 2.0f };
    float echelle() const noexcept { return static_cast<float> (getWidth()) / static_cast<float> (largeurBase); }
    void choisirEchelle (float e);
    // Taille de depart d'un etat garde : une taille au rapport de la page la reprend ; une autre (avant 0.1.6) : 100 %.
    static juce::Point<int> tailleDepart (int largeur, int hauteur) noexcept;

    // Ce que montre la page : vrai si le controle est visible (tests).
    bool montre (const juce::Component& c) const { return c.isVisible(); }
    void adapter(); // chef ou pupitre, role : ce qui est visible (aussi pour les tests, sans boucle de messages)

private:
    void timerCallback() override;
    juce::String etat() const;
    void choisirEmplacement (int k);
    void placer();                  // mise en page, a la taille de base
    void peindre (juce::Graphics&); // dessin du contenu, a la taille de base

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    Contenu contenu;

    // Bande du chef (et l'instance : mode, role).
    Crans mode, role;
    juce::ComboBox tonique, gamme, style, unPeu;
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
    juce::ShapeButton de { "de", droz::ui::colours::text, droz::ui::colours::accent, droz::ui::colours::accent }; // ex-"Nouvelle" (retour 5)
    juce::TextButton emplacements[PluginProcessor::nbEmplacements];
    juce::TextButton tailles[4]; // paliers 100, 125, 150, 200 %

    Cycle cycle;
    Selecteur selecteur;
    ListeProgressions liste;

    // Cadre secondaire.
    juce::ComboBox accords, motif;
    Crans sons, duree, texture, sortie, chiffrage, communes;
    // Roles (etape N) : une rangee du cadre secondaire ; sur un pupitre, seuls ceux de son role (etape R).
    juce::ComboBox basseJeu, basseApproche, arpegeOrdre, arpegeVitesse;
    Crans arpegeOctaves, arpegeRedemarrage;
    juce::Slider arpegeGate { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Rectangle<int> filetRoles; // separe la basse de l'arpege dans la rangee des roles
    // Melodie (etape P) : une rangee sous celle des roles.
    Crans melodieDensite;
    juce::ComboBox melodieAmbitus, melodiePhrase;
    juce::Slider melodieOrnements { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::Rectangle<int> filetMelodie; // separe la melodie des notes communes et du port
    // Batterie (etape V) : une rangee sous celle de la melodie.
    juce::ComboBox batteriePatron;
    std::unique_ptr<juce::ParameterAttachment> attachePatron; // menu par styles (ordreDesPatrons), id = rang + 1
    Crans batterieBasseKick, batterieRemplissage;
    juce::Rectangle<int> filetBatterie;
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
    juce::Slider ecoute { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight }; // ex-"Temoin" (retour 14)
    BoutonClip clipBasse, clipAccords, clipArpege, clipMelodie, clipBatterie; // un fichier MIDI par role

    using AttacheMenu = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using AttacheCurseur = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<AttacheMenu>> attachesMenus;
    std::vector<std::unique_ptr<AttacheCurseur>> attachesCurseurs;

    // Libelles des controles (dessines dans paint).
    struct Libelle
    {
        juce::String texte;
        juce::Component* controle = nullptr;
        juce::Rectangle<int> zone;
    };
    std::vector<Libelle> libelles;
    juce::Rectangle<int> bande, cadre, dessusCycle, cadreListe, zoneAide, zoneTitrePupitre;
    juce::String dernierEtat;
    int dernierMode = -1, dernierePartie = -1;
    juce::String derniereEmpreinte; // reglages qui changent ce que propose le selecteur

    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
