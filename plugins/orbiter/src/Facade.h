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

private:
    struct Famille
    {
        juce::String titre;
        std::vector<int> jeux;
    };
    PluginProcessor& processor;
    std::vector<Famille> familles;
    int roleFamilles = -1, famille = 0, debut = 0, survol = -1, jeuDessine = -1, apercusVus = 0;
    juce::Rectangle<float> zoneOnglets, zoneVignettes, flecheG, flecheD;
    std::vector<juce::Rectangle<float>> onglets;
    std::vector<std::pair<int, juce::Rectangle<float>>> vignettes; // jeu, place (posées par paint)
    void majFamilles (int role);
    int parPage() const;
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
