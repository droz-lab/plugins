#pragma once

// La bibliotheque de samples : ceux d'usine, un dossier a soi, ceux deja charges. Un clic fait entendre, un glisser vers les lanes
// pose le son. Meme allure que le navigateur de presets.

#include "Navigateur.h"

namespace transi::vue
{
class Samples final : public juce::Component, private juce::Timer
{
public:
    static constexpr int largeur = 600, hauteur = 470;
    explicit Samples (Contexte& contexte);
    /** Demande un dossier a la personne. */
    std::function<void()> choisirDossier;
    std::function<void()> fermer;
    void paint (juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void relire();
    void choisir (const juce::String& famille);
    /** Fait entendre cette ligne ; celle qui joue deja s'arrete. */
    void ecouter (int i);
    /** Ce que porte un glisser venu d'ici ; nul s'il vient d'ailleurs. */
    const Echantillon* porte (const juce::var& description) const;
    /** Pendant un glisser la fenetre s'efface, pour laisser voir les lanes. */
    void effacer (bool oui);
    juce::TextEditor cherche;
    std::vector<Echantillon> montres;

private:
    void timerCallback() override;
    void filtrer();
    juce::StringArray rayons() const;
    Contexte& ctx;
    std::vector<Echantillon> tous;
    Echantillon tenu;
    juce::String rayon { "Tous" }, joue;
    Lignes gauche, liste;
    juce::Viewport vue;
    juce::TextButton dossier { "Choisir mon dossier" }, ouvrir { "Ouvrir le dossier" };
    Discret ferme { Discret::Dessin::croix, "Fermer", {} }, vider { Discret::Dessin::croix, "Effacer la recherche", {} };
};
} // namespace transi::vue
