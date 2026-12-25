// Page Bibliotheque : kits et sons, d'usine et enregistres, filtres par etiquettes. Un clic charge et joue.
#pragma once

#include "Outils.h"

#include "../De.h"
#include "../moteur/Timbre.h"

#include <set>

namespace ddm::ui
{
class PageBiblio : public Page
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
    void toutesFamilles() { familles.clear(); filtrer(); }

private:
    struct Item
    {
        juce::String nom, etiquettes;
        const usine::Kit* kit = nullptr;
        const usine::Son* son = nullptr;
        droz::biblio::Preset preset; // id vide = usine
        int energie = 0;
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
    /** La carte des sons d'usine : deux sons proches a l'oreille sont voisins. Cliquer ou glisser d'un point a l'autre. */
    class Carte : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit Carte (PageBiblio& page) : b (page) {}
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent& e) override { pose = nullptr; poser (e.position); }
        void mouseDrag (const juce::MouseEvent& e) override { poser (e.position); }
        void mouseMove (const juce::MouseEvent& e) override { survoler (sous (e.position)); }
        void mouseExit (const juce::MouseEvent&) override { survoler (nullptr); }

    private:
        juce::Point<float> place (const timbre::Place& p) const;
        const usine::Son* sous (juce::Point<float>) const; // parmi les sons gardes par les filtres
        void survoler (const usine::Son* s) { if (s != survol) { survol = s; repaint(); } }
        void poser (juce::Point<float>);
        PageBiblio& b;
        const usine::Son* survol = nullptr;
        const usine::Son* pose = nullptr; // le dernier pose pendant ce geste
    };
    struct Puce { juce::String texte, valeur; int sorte; juce::Rectangle<int> r; }; // sorte : 0 famille ou machine, 1 etiquette, 2 energie
    class Filtres : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        explicit Filtres (PageBiblio& page) : b (page) { setTooltip (fr ("Clic : garder ou retirer ce filtre")); }
        void paint (juce::Graphics&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void placer();

    private:
        PageBiblio& b;
        std::vector<std::pair<juce::String, int>> titres;
        std::vector<Puce> puces;
    };

    void filtrer();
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
    juce::TextButton bKits { "Kits" }, bSons { "Sons" }, bAvant { "Revenir au kit d'avant" }, bEnregistrer { "Enregistrer" }, bProches { "Proches" }, bCarte { "Carte" };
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
