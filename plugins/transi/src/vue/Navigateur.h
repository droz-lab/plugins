#pragma once

// Le navigateur de presets : categories, etoiles, recherche, et de quoi garder les siens. Il s'ouvre par-dessus les lanes et
// laisse la barre du haut libre : on ecoute en meme temps qu'on choisit.

#include "Commun.h"

namespace transi::vue
{
/** Des lignes a cliquer : les categories, puis les presets ou les samples. */
struct Lignes final : juce::Component, juce::SettableTooltipClient
{
    std::function<int()> combien;
    std::function<void (juce::Graphics&, juce::Rectangle<int>, int, bool)> dessiner;
    std::function<void (int, juce::Point<int>)> clic;
    std::function<void (int)> porter; // glisser une ligne
    int haut = 24;
    void paint (juce::Graphics& g) override;
    void mouseMove (const juce::MouseEvent& e) override { survol = e.y / haut; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { survol = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override { parti = false; }
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    int survol = -1;

private:
    bool parti = false;
};
/** Le fond et le nom d'une ligne : allumee, survolee. */
void peindreLigne (juce::Graphics& g, juce::Rectangle<int> r, bool ici, bool survol);

/** Un nom a taper, par-dessus la fenetre. */
class Saisie final : public juce::Component
{
public:
    Saisie();
    void demander (const juce::String& titre, const juce::String& depart, std::function<juce::String (const juce::String&)> f);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void valider();
    juce::TextEditor texte;

private:
    juce::Rectangle<int> cadre() const { return getLocalBounds().withSizeKeepingCentre (360, 130); }
    juce::String titre, erreur;
    std::function<juce::String (const juce::String&)> suite;
    juce::TextButton oui { "Garder" }, non { "Annuler" };
};

class Navigateur final : public juce::Component
{
public:
    static constexpr int largeur = 600, hauteur = 470;
    explicit Navigateur (Contexte& contexte);
    std::function<void (const Bibliotheque::Fiche&)> charger;
    std::function<void()> exporter;
    void paint (juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override { if (isVisible()) relire(); }
    /** Relit le disque et refait la liste. */
    void relire();
    /** Le preset d'avant ou d'apres dans la liste montree. */
    /** Ce preset vient d'etre charge : le nom et la categorie du bas le suivent. */
    void charge (const Bibliotheque::Fiche& f);
    void voisin (int d);
    /** Celui qui est charge, s'il se retrouve dans la bibliotheque. */
    const Bibliotheque::Fiche* courant() const;
    void choisir (const juce::String& categorie);
    void enregistrer();
    void renommer();
    void supprimer();
    juce::TextEditor cherche, nom;
    juce::ComboBox categorie;
    std::vector<Bibliotheque::Fiche> montres;

private:
    juce::StringArray rayons() const;
    int compter (const juce::String& rayon) const;
    void filtrer();
    void apres (const juce::String& erreur, const juce::String& dit);
    Contexte& ctx;
    std::vector<Bibliotheque::Fiche> tous;
    juce::String rayon { "Tous" }, aConfirmer;
    Lignes gauche, liste;
    juce::Viewport vue;
    juce::TextButton garder { "Enregistrer" }, renomme { "Renommer" }, efface { "Supprimer" }, exporte { "Exporter" }, dossier { "Dossier" };
    Discret ferme { Discret::Dessin::croix, "Fermer", {} };
};
} // namespace transi::vue
