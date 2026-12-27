// Page Pool : tous les sons, en cartes avec leur forme d'onde (ecoute, tag, type, poids, exclusion, coupes, retrait).
// L'editeur de coupes d'une boucle (VueOnde) s'ouvre par-dessus les cartes.
#pragma once

#include "../PluginProcessor.h"
#include "Controles.h"

namespace pf::ui
{

class VueOnde final : public juce::Component, public juce::SettableTooltipClient
{
public:
    VueOnde (PluginProcessor& p, Selection& s);
    void rafraichir();
    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

    juce::TextButton fermer { "Fermer" };

private:
    juce::Rectangle<int> zoneOnde() const;
    float xDe (int echantillon) const;
    int echantillonDe (float x) const;
    int coupeProche (float x) const;
    void calculerOnde();

    PluginProcessor& proc;
    Selection& selection;
    int index = -1, longueur = 0, genre = 0;
    juce::String nom;
    std::vector<float> mini, maxi;
    std::vector<int> coupes;
    int glisse = -1;
    bool modifie = false, apercu = false;

    juce::Slider sensibilite { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::TextButton redecouper { u8 ("Redécouper") };
};

class CarteSon;

/** Explorateur du kit d'usine, par-dessus les cartes : une colonne par categorie, chaque son s'ecoute (triangle)
    et s'ajoute au pool (+) ; ceux deja dans le pool sont coches. */
class ExplorateurUsine final : public juce::Component
{
public:
    explicit ExplorateurUsine (PluginProcessor& p);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent&) override { survol = -1; repaint(); }
    juce::TextButton fermer { "Fermer" }, tout { "Tout ajouter" }, ajouterChoix { u8 ("Ajouter la sélection") };
    std::function<void (const juce::String&)> message;

private:
    /** Zone d'un son : ligne entiere, triangle d'ecoute, bouton d'ajout. */
    juce::Rectangle<int> ligne (int i) const;
    int sous (juce::Point<int> p) const;
    PluginProcessor& proc;
    std::vector<int> colonne, rang; // par son d'usine
    std::vector<bool> choisis;      // selection (clic, Maj + clic : une plage, Ctrl + clic : un de plus)
    int survol = -1, ancre = -1;
    void majBouton();
};

/** Temoin Fade All : une fausse forme d'onde et ses deux poignees de fondu. Les glisser donne le meme fondu
    d'entree (0 a 50 ms) et de sortie (0 a 200 ms) a tous les sons du pool, au lacher. Double-clic : aucun fondu. */
class TemoinFondus final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit TemoinFondus (PluginProcessor& p);
    void rafraichir();
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    std::function<void (const juce::String&)> message;

private:
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().withTrimmedLeft (66.0f).reduced (2.0f, 4.0f); }
    float xEntree() const { return zone().getX() + entree / 50.0f * zone().getWidth() * 0.3f; }
    float xSortie() const { return zone().getRight() - sortie / 200.0f * zone().getWidth() * 0.6f; }
    void appliquer();
    PluginProcessor& proc;
    float entree = 0.0f, sortie = 0.0f;
    int prise = -1; // 0 = entree, 1 = sortie
};

/** Page Pool : chaque son en carte, avec sa vraie forme d'onde. Ecouter, choisir le tag, le type, le poids,
    l'exclure, ouvrir une boucle pour regler ses coupes, le retirer. Zone de depot pour WAV, AIFF, FLAC, MP3. */
class VuePool final : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    VuePool (PluginProcessor& p, Selection& s);
    ~VuePool() override;

    void rafraichir();
    /** Sons joues par le fill courant (pastille cyan sur leur carte). */
    void marquerFill (const std::vector<bool>& dansFill);
    void paint (juce::Graphics& g) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { survol = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { survol = false; repaint(); }

    /** Ouvre l'editeur de coupes de la boucle `index` par-dessus les cartes. */
    void ouvrirOnde (int index);
    /** Fait defiler jusqu'au son choisi. */
    void montrerSon (int index);

    std::function<void (const juce::String&)> message;

private:
    void reconstruire();

    PluginProcessor& proc;
    Selection& selection;
    juce::Viewport defilement;
    juce::Component liste;
    std::vector<std::unique_ptr<CarteSon>> cartes;
    VueOnde onde;
    juce::TextButton ajouter { u8 ("Ajouter") }, vider { u8 ("Vider") }, usine { u8 ("Kit usine…") };
    juce::ToggleButton mono { "Mono" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attacheMono;
    TemoinFondus fondus { proc };
    ExplorateurUsine explorateur;
    // Cases par type : afficher / masquer les cartes d'un tag.
    juce::OwnedArray<juce::ToggleButton> filtres;
    bool montre[nbTags] { true, true, true, true, true, true, true, true };
    std::unique_ptr<juce::FileChooser> choix;
    bool survol = false;
};
} // namespace pf::ui
