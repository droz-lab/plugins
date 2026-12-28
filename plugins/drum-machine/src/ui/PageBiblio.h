// Page Bibliotheque : kits et sons, d'usine et enregistres, filtres par etiquettes. Un clic charge et joue.
#pragma once

#include "Bandes.h"
#include "Outils.h"

#include "../De.h"
#include "../Styles.h"
#include "../moteur/Timbre.h"

#include <set>

namespace ddm::ui
{
class PageBiblio : public Page, public juce::FileDragAndDropTarget
{
public:
    explicit PageBiblio (Contexte&);
    void rafraichir() override;
    void tic() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;
    /** Montre les sons qui vont sur une piste. */
    void montrerSons (int piste, bool toutLeGroupe = false);
    /** Les memes, du plus proche au plus lointain du son de la piste. */
    void montrerProches (int piste);
    void montrerCarte (bool oui);
    void ouvrirDossier (const juce::String& racine) { dossiers.ouvrir (racine); }
    void toutesFamilles() { familles.clear(); filtrer(); }
    /** Touches de la page : F favori, E epingler, fleches : le son d'avant ou d'apres. */
    bool touche (const juce::KeyPress&);
    /** Pose un son sur une piste et le joue. Un sample se lit en arriere-plan : il arrive un instant apres. */
    void poserSur (int piste, const Passage& p, bool depuisFil = false);
    /** Lache un son sur une case de la page Kit (0 a 15) ; une case vide ajoute une piste. */
    void deposer (int laCase, const Passage& p);
    void zoomer (float facteur, juce::Point<float> ou) { carte.zoomer (facteur, ou); } // ou : 0 a 1, dans la carte
    void filtrerStyle (const juce::String& style) { voulus = styles::duNom (style); filtrer(); }
    bool attend() const noexcept { return ! attente.p.vide(); }
    void repeindreCarte (juce::Graphics& g) { carte.paint (g); } // mesures
    // Un dossier depose sur la page entre dans la bibliotheque
    bool isInterestedInFileDrag (const juce::StringArray& f) override;
    void filesDropped (const juce::StringArray& f, int, int) override;

private:
    struct Item
    {
        juce::String nom, etiquettes;
        const usine::Kit* kit = nullptr;
        const usine::Son* son = nullptr;
        droz::biblio::Preset preset; // id vide = usine
        int energie = 0;
        const Echantillon* ech = nullptr; // un sample ; vit dans `echantillons`
        Machine machine = Machine::nb;
        uint32_t styles = 0;
        juce::String cle; // favori
        bool aime = false;
    };
    class Liste : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit Liste (PageBiblio& page) : b (page) {}
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent& e) override { const int s = sous (e.getPosition()); if (s != survol) { survol = s; repaint(); } }
        void mouseExit (const juce::MouseEvent&) override { survol = -1; repaint(); }
        int colonnes() const { return b.sons ? 3 : 2; }
        int hauteur() const { return b.sons ? 58 : 84; }
        juce::Rectangle<int> carte (int i) const;
        int sous (juce::Point<int>) const;
        juce::Rectangle<int> etoile (int i) const { const auto r = carte (i); return { r.getRight() - 28, r.getY() + 5, 22, 22 }; }
        int survol = -1;

    private:
        PageBiblio& b;
        Passage tenu;
        bool glisse = false;
    };
    /** La carte des sons, d'usine et des dossiers : deux sons proches a l'oreille sont voisins. Cliquer, ou glisser d'un
        point a l'autre. Molette : zoom. Glisser le vide : se deplacer. Sortir vers les pistes : poser. (PageCarte.cpp) */
    class Carte : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit Carte (PageBiblio& page);
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent& e) override;
        void mouseDrag (const juce::MouseEvent& e) override;
        void mouseUp (const juce::MouseEvent& e) override;
        void mouseMove (const juce::MouseEvent& e) override { survoler (sous (e.position)); }
        void mouseExit (const juce::MouseEvent&) override { survoler (nullptr); }
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        void mouseMagnify (const juce::MouseEvent& e, float f) override { zoomerSur (f, e.position); }
        /** Refait les points d'apres les filtres et les dossiers visibles. */
        void refaire();
        void tic();
        void zoomer (float facteur, juce::Point<float> ou) { zoomerSur (facteur, { ou.x * (float) getWidth(), ou.y * (float) getHeight() }); }

    private:
        struct Point
        {
            const usine::Son* son;  // l'un ou l'autre
            const Echantillon* ech;
            float x, y;
            bool garde;             // passe les filtres
            bool aime;
            const void* qui() const { return son != nullptr ? (const void*) son : (const void*) ech; }
            Machine machine() const { return son != nullptr ? son->machine : ech->famille; }
            juce::String nom() const { return son != nullptr ? fr (son->nom) : ech->nom; }
            Passage passage() const { return son != nullptr ? Passage::de (*son) : Passage::de (ech->shared_from_this()); }
        };
        juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (30.0f, 26.0f).withTrimmedBottom (30.0f); }
        juce::Point<float> place (const Point& p) const;
        const Point* sous (juce::Point<float>) const; // parmi les sons gardes par les filtres
        const Point* trouver (const void* qui) const;
        const Point* trouver (const Passage& p) const;
        const Point* duMoment() const; // le son de la piste choisie
        void survoler (const Point* p);
        juce::Rectangle<float> cadreNom (const Point& p) const;
        void zoomerSur (float facteur, juce::Point<float> ou);
        void voir (float unZoom, juce::Point<float> unCentre);
        void poser (juce::Point<float>);
        void dessinerFond (float echelle);
        PageBiblio& b;
        std::vector<Point> points;
        juce::Image fond; // tout ce qui ne bouge pas : refait seulement quand la vue, les filtres ou les sons changent
        float echelleFond = 0.0f;
        const void* voisinsDe = nullptr; // les cinq plus proches de ce point, gardes
        std::vector<const Point*> cinq;
        const void* survol = nullptr;
        // La vue
        float zoom = 1.0f;
        juce::Point<float> centre { 0.5f, 0.5f }, centreDepart;
        juce::TextButton plus { "+" }, moins { "-" }, tout { "Tout" };
        // La promenade en cours
        enum class Geste { aucun, promenade, deplacement } geste = Geste::aucun;
        Passage pose;                  // le dernier pose pendant ce geste
        juce::uint32 poseDepuis = 0, survolDepuis = 0; // survolDepuis : 0 = rien a lire d'avance
        Passage arret;                 // le dernier son sur lequel la main s'est arretee : c'est lui qu'on emporte
        bool dehors = false;           // la main est sortie avec un son
        PluginProcessor::Avant avant;  // la piste avant la promenade : elle le retrouve si le son part sur une autre
    };
    /** Les dossiers de samples : montrer ou cacher chacun, et ses sous-dossiers. */
    class ListeDossiers : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit ListeDossiers (PageBiblio& page) : b (page) {}
        void paint (juce::Graphics&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void refaire();
        void ouvrir (const juce::String& racine) { ouverts.insert (racine); refaire(); }
        static constexpr int pas = 24;

    private:
        struct Ligne { juce::String cle, nom; int nb = 0, retrait = 0; bool ouvrable = false, visible = true, absente = false; int ecartes = 0; };
        PageBiblio& b;
        std::vector<Ligne> lignes;
        std::set<juce::String> ouverts;
    };
    struct Puce { juce::String texte, valeur; int sorte; juce::Rectangle<int> r; }; // sorte : 0 famille, 1 etiquette, 2 energie, 3 style
    class Filtres : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit Filtres (PageBiblio& page) : b (page) { setTooltip (fr ("Clic : garder ou retirer ce filtre")); }
        void paint (juce::Graphics&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void placer();
        int bas() const { return fin; }

    private:
        PageBiblio& b;
        struct Titre { juce::String texte; int sorte, y; };
        bool allumee (const Puce& p) const;
        std::vector<Titre> titres;
        std::vector<Puce> puces;
        std::set<int> plies { 1 }; // sections fermees de la page Sons : laisse de la place aux dossiers
        int fin = 0;
    };

    void filtrer();
    void choisirDossier();
    void ajouterDossier (const juce::File&);
    std::shared_ptr<const Dossiers::Liste> echantillons = std::make_shared<Dossiers::Liste>();
    std::set<const Echantillon*> gardesEch; // samples que les filtres laissent passer
    uint32_t versionVue = 0;
    void charger (const Item&);
    static Passage passageDe (const Item&);
    void entendu (int piste, const Passage& p, bool depuisFil);
    bool estFavori (const Passage& p) const;
    void aimer (const Passage& p);
    /** Un son tenu a la souris, venu d'une des trois vues. Vrai : lache et pose. */
    bool porter (const Passage& p, const juce::MouseEvent& e, bool lache, const PluginProcessor::Avant* avant = nullptr);
    void paintOverChildren (juce::Graphics&) override;
    void repeindreHaut() { repaint (0, 0, getWidth(), 34); }
    juce::Rectangle<int> cadrePorte() const { return juce::Rectangle<int> (180, 24).withPosition (ouPorte + juce::Point<int> (12, 8)); }
    juce::String porte; // le nom du son tenu
    juce::Point<int> ouPorte;
    Chargeur chargeur;
    struct Attente { int piste = -1; Passage p; bool depuisFil = false; int laCase = -1; uint32_t revision = 0; } attente; // le sample en cours de lecture
    std::map<std::string, int> etoilesAvant; // un favori retire puis remis retrouve sa note de la bibliotheque commune
    uint32_t filVu = 0;
    bool choisi (const Item&) const;
    void enregistrer();
    void garderAvant();

    bool sons = false;
    timbre::Empreinte reference {}; // le son dont on cherche les proches
    juce::String nomReference;
    void prendreReference (int piste);
    std::set<const usine::Son*> gardes; // sons d'usine que les filtres laissent passer
    void relirePresets();
    std::vector<Item> items;
    std::vector<droz::biblio::Preset> presets; // relus a l'ouverture de la page et apres un changement, pas a chaque lettre
    std::set<juce::String> familles, tags, energies;
    uint32_t voulus = 0; // styles, un bit chacun
    juce::TextButton bKits { "Kits" }, bSons { "Sons" }, bAvant { "Revenir au kit d'avant" }, bEnregistrer { "Enregistrer" }, bProches { "Proches" }, bCarte { "Carte" }, bFavoris { "Favoris" }, bDossier { "Ajouter un dossier" };
    ListeDossiers dossiers;
    juce::Viewport vueDossiers;
    std::unique_ptr<juce::FileChooser> choix;
    juce::Rectangle<int> rTitreDossiers;
    droz::ui::PointInfo infoPage;
    juce::TextEditor recherche, nom;
    Filtres filtres;
    Liste liste;
    juce::Viewport vue;
    Carte carte;
    BandePistes pistes;
    BandeFil bandeFil;
    static constexpr int hautPistes = 66, hautFil = 50;
    std::unique_ptr<juce::XmlElement> avant;
    int ecoute = -1; // pas de la petite boucle d'ecoute, -1 = arretee
    juce::Rectangle<int> rGauche;
};
} // namespace ddm::ui
