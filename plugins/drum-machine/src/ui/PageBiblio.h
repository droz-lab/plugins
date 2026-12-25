// Page Bibliotheque : kits et sons, d'usine et enregistres, filtres par etiquettes. Un clic charge et joue.
#pragma once

#include "Outils.h"

#include "../De.h"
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
    void montrerSons (int piste);
    /** Les memes, du plus proche au plus lointain du son de la piste. */
    void montrerProches (int piste);
    void montrerCarte (bool oui);
    void ouvrirDossier (const juce::String& racine) { dossiers.ouvrir (racine); }
    void toutesFamilles() { familles.clear(); filtrer(); }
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
    };
    class Liste : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit Liste (PageBiblio& page) : b (page) {}
        void paint (juce::Graphics&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent& e) override { const int s = sous (e.getPosition()); if (s != survol) { survol = s; repaint(); } }
        void mouseExit (const juce::MouseEvent&) override { survol = -1; repaint(); }
        int colonnes() const { return b.sons ? 3 : 2; }
        int hauteur() const { return b.sons ? 58 : 84; }
        juce::Rectangle<int> carte (int i) const;
        int sous (juce::Point<int>) const;
        int survol = -1;

    private:
        PageBiblio& b;
    };
    /** La carte des sons, d'usine et des dossiers : deux sons proches a l'oreille sont voisins. Cliquer ou glisser d'un point a l'autre. */
    class Carte : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit Carte (PageBiblio& page) : b (page) {}
        void paint (juce::Graphics&) override;
        void resized() override { fond = {}; }
        void mouseDown (const juce::MouseEvent& e) override { pose = nullptr; poser (e.position); }
        void mouseDrag (const juce::MouseEvent& e) override { poser (e.position); }
        void mouseMove (const juce::MouseEvent& e) override { survoler (sous (e.position)); }
        void mouseExit (const juce::MouseEvent&) override { survoler (nullptr); }
        /** Refait les points d'apres les filtres et les dossiers visibles. */
        void refaire();

    private:
        struct Point
        {
            const usine::Son* son;  // l'un ou l'autre
            const Echantillon* ech;
            float x, y;
            bool garde;             // passe les filtres
            const void* qui() const { return son != nullptr ? (const void*) son : (const void*) ech; }
            Machine machine() const { return son != nullptr ? son->machine : ech->famille; }
            juce::String nom() const { return son != nullptr ? fr (son->nom) : ech->nom; }
        };
        juce::Point<float> place (const Point& p) const;
        const Point* sous (juce::Point<float>) const; // parmi les sons gardes par les filtres
        const Point* trouver (const void* qui) const;
        void survoler (const Point* p) { const auto* q = p != nullptr ? p->qui() : nullptr; if (q != survol) { survol = q; repaint(); } }
        void poser (juce::Point<float>);
        void dessinerFond (float echelle);
        PageBiblio& b;
        std::vector<Point> points;
        juce::Image fond; // les points, refaits seulement quand ils changent : il peut y en avoir des milliers
        float echelleFond = 0.0f;
        const void* voisinsDe = nullptr; // les cinq plus proches de ce point, gardes
        std::vector<const Point*> cinq;
        const void* survol = nullptr;
        const void* pose = nullptr; // le dernier pose pendant ce geste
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
    struct Puce { juce::String texte, valeur; int sorte; juce::Rectangle<int> r; }; // sorte : 0 famille ou machine, 1 etiquette, 2 energie
    class Filtres : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit Filtres (PageBiblio& page) : b (page) { setTooltip (fr ("Clic : garder ou retirer ce filtre")); }
        void paint (juce::Graphics&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void placer();
        int bas() const { return puces.empty() ? 0 : puces.back().r.getBottom(); }

    private:
        PageBiblio& b;
        std::vector<std::pair<juce::String, int>> titres;
        std::vector<Puce> puces;
    };

    void filtrer();
    void choisirDossier();
    void ajouterDossier (const juce::File&);
    std::shared_ptr<const Dossiers::Liste> echantillons = std::make_shared<Dossiers::Liste>();
    std::set<const Echantillon*> gardesEch; // samples que les filtres laissent passer
    uint32_t versionVue = 0;
    void charger (const Item&);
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
    juce::TextButton bKits { "Kits" }, bSons { "Sons" }, bAvant { "Revenir au kit d'avant" }, bEnregistrer { "Enregistrer" }, bProches { "Proches" }, bCarte { "Carte" }, bDossier { "Ajouter un dossier" };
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
    std::unique_ptr<juce::XmlElement> avant;
    int ecoute = -1; // pas de la petite boucle d'ecoute, -1 = arretee
    juce::Rectangle<int> rGauche;
};
} // namespace ddm::ui
