#pragma once

// 0.10 (Zomban, maquette « chemin créatif ») : la façade d'Orbiter se lit de haut en bas.
// 1 · Qu'est-ce qui joue : les 12 rôles en tuiles, puis les jeux du rôle en vignettes qui montrent leur motif.
// La grille au centre, la barre Décider dessous (Varier, Muter, Garder, Freeze, les idées d'avant).
// 2 · Quel caractère : 4 potards, le reste dans Avancé. Onglet Interactions : la matrice Suit / Évite / Ignore.

#include "PluginProcessor.h"

#include <droz/ui.h>

/** Les 12 rôles en tuiles dessinées : un clic choisit le rôle. */
class TuilesRoles final : public juce::Component, public juce::TooltipClient
{
public:
    explicit TuilesRoles (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    /** A appeler par la minuterie : redessine si le rôle a changé. */
    void suivre();

private:
    PluginProcessor& processor;
    int survol = -1, roleDessine = -1;
    juce::Rectangle<float> tuile (int i) const;
    int tuileA (juce::Point<float>) const;
};

/** Les jeux du rôle en vignettes (leur motif dessiné), rangés par familles ; un clic choisit le jeu. */
class GalerieJeux final : public juce::Component, public juce::TooltipClient
{
public:
    explicit GalerieJeux (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    void suivre();
    /** 0.14 : ouvrir le selecteur d'idees (jeu : celui de la vignette, -1 : tous). */
    std::function<void (int jeu)> surIdees;

private:
    struct Famille
    {
        juce::String titre;
        std::vector<int> jeux;
    };
    PluginProcessor& processor;
    std::vector<Famille> familles;
    int roleFamilles = -1, famille = 0, debut = 0, survol = -1, jeuDessine = -1, apercusVus = 0;
    juce::Rectangle<float> zoneOnglets, zoneVignettes, flecheG, flecheD, lienIdees;
    std::vector<juce::Rectangle<float>> onglets;
    std::vector<std::pair<int, juce::Rectangle<float>>> vignettes; // jeu, place (posées par paint)
    void majFamilles (int role);
    int parPage() const;
};

/** 0.14 (Zomban : « sélecteur de patterns comme dans DS ») : douze idées en aperçus, d'un jeu ou de tous,
    ou Mes phrases (la bibliothèque commune). Clic = la poser, double-clic = la poser et fermer, clic dehors ou Échap = fermer. */
class ChoixIdees final : public juce::Component, private juce::Timer
{
public:
    explicit ChoixIdees (PluginProcessor&);
    void ouvrir (int jeu);
    void fermer();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    std::function<void (const juce::String&)> surMessage;
    /** La fenetre (le reste de l'editeur est le fond qui ferme). */
    juce::Rectangle<int> fenetre() const;

private:
    struct Phrase
    {
        juce::String nom, detail;
        PluginProcessor::Apercu apercu;
        std::string id;
    };
    PluginProcessor& processor;
    int source = 0, jeu = -1, page = 0, choisie = -1, survol = -1, role = -1;
    std::vector<Phrase> phrases;
    juce::TextButton droz, mes, autres, garderB, fermerB;
    juce::ComboBox jeux;
    void remplir();
    void timerCallback() override;
    juce::Rectangle<float> carte (int k) const;
    int carteA (juce::Point<float>) const;
    void poser (int k);
    void garder();
};

/** 0.14 : la force de toutes les notes (Zomban : « changer la vélocité de toutes les notes facilement »).
    Glisser (vers la droite ou le haut) = plus fort, double-clic = 100 %, molette = pas de 5 %. */
class BoutonForce final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BoutonForce (PluginProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void suivre();

private:
    juce::RangedAudioParameter* prm = nullptr;
    float depart = 100.0f, vu = -1.0f;
    void regler (float v);
};

/** 0.16 (Zomban : « les modes d'édition dans la grille, avec les images comme dans Biocycles ») : un outil ou
    une action de la grille, dessine. 0 Selection (fleche), 1 Crayon, 2 Gomme, 3 Annuler, 4 Retablir,
    5 Copier, 6 Coller. Les outils portent leur touche (1, 2, 3) dans le coin ; allume = case orange. */
class BoutonOutil final : public juce::Button
{
public:
    BoutonOutil() : juce::Button ({}) {}
    int sorte = 0;
    juce::String touche;
    void paintButton (juce::Graphics&, bool survol, bool appui) override;
};

/** 0.16 (comme les voyants du DS) : « VÉL 100 », la velocite des notes posees au crayon. Glisser haut/bas ou
    molette ; il reprend la valeur de la note qu'on touche ; double-clic = 100. */
class VoyantVel final : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<int()> lire;
    std::function<void (int)> regler;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    int depart = 100;
};

/** Bande « Avant » : les idées passées en vignettes ; un clic y revient. */
class BandeAvant final : public juce::Component, public juce::TooltipClient
{
public:
    explicit BandeAvant (PluginProcessor& p) : processor (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    void suivre();
    static constexpr int nb = 8;

private:
    PluginProcessor& processor;
    int nbVu = -1;
    juce::Rectangle<float> place (int k) const;
};

/** 0.11 (Zomban : « j'aime les pads XY pour tout ce qui est du jeu ») : deux reglages a la fois sous le doigt.
    Double-clic : les valeurs d'usine. Les valeurs sont ecrites dans le pad. */
class PadXY final : public juce::Component, public juce::SettableTooltipClient
{
public:
    PadXY (PluginProcessor&, const char* idX, const char* idY, const juce::String& nomX, const juce::String& nomY);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void suivre();

private:
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (1.0f); }
    void regler (juce::Point<float>);
    PluginProcessor& processor;
    juce::RangedAudioParameter *px = nullptr, *py = nullptr;
    juce::String nx, ny;
    bool tire = false;
    float vuX = -1.0f, vuY = -1.0f;
};

/** Une ligne de l'onglet Interactions : la source, d'où elle vient, Ignore / Suit / Évite, la dose. */
class LigneInteraction final : public juce::Component
{
public:
    /** orbiter : -1 pour une source du Drum Sequencer, 0 ou 1 pour Orbiter A ou B (menu des pistes). */
    LigneInteraction (PluginProcessor&, const juce::String& nom, const juce::String& origine, const char* idRelation,
                      const char* idDose, int orbiter, const juce::String& aide);
    void paint (juce::Graphics&) override;
    void resized() override;
    void suivre();
    static constexpr int hauteur = 34;
    bool suitUnOrbiter() const noexcept { return orbiter >= 0; } // 0.16 : a droite, sa ligne prend deux rangs

private:
    PluginProcessor& processor;
    juce::String nom, origine;
    juce::RangedAudioParameter* relation = nullptr;
    int orbiter = -1;
    std::array<juce::TextButton, 3> choix;
    juce::Slider dose { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::ComboBox pistes;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> aDose;
    juce::StringArray pistesVues;
};
