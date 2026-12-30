#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <functional>
#include <memory>

/** Le visuel : a gauche l'onde de chaque couche (A en blanc, B en gris), a droite la courbe des filtres (le filtre 1
    au repos en blanc, ouvert par le balayage en gris fonce ; le filtre 2 en gris quand le routage s'en sert).
    Le point orange sur la coupure grossit avec le niveau de sortie : il montre que ca joue. */
class EcranHumus final : public droz::ui::Visual
{
public:
    explicit EcranHumus (PluginProcessor& p) : processor (p) {}
    void draw (juce::Graphics&, juce::Rectangle<float> area, double seconds) override;

private:
    PluginProcessor& processor;
    float niveau = 0.0f;
};

/** Un choix entre deux a cinq valeurs : des boutons cote a cote, l'allume en orange (docs/HABILLAGE.md), relies a un
    parametre a choix. Remplace une liste deroulante : tout se voit, un clic suffit. `valeurs` donne, pour chaque
    bouton, le rang du choix dans le parametre (l'ordre montre peut differer de l'ordre du parametre). */
class Boutons final : public juce::Component
{
public:
    Boutons (juce::RangedAudioParameter& parametre, const juce::StringArray& noms, const juce::Array<int>& valeurs,
             const juce::StringArray& bulles);

    void resized() override;
    int valeur() const noexcept { return courante; }

    std::function<void (int)> quandChange; // appele sur le fil de l'interface, avec le rang du choix

private:
    void montrer (int rang);

    juce::RangedAudioParameter& parametre;
    juce::Array<int> valeurs;
    juce::OwnedArray<juce::TextButton> boutons;
    int courante = -1;
    juce::ParameterAttachment lien; // declare en dernier : son rappel touche aux boutons

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Boutons)
};

/** Le moteur d'une couche, sans liste : une ligne pour la famille (Analogique, Table, FM), une ligne dessous pour la
    table ou le rapport de FM. Les deux lignes reglent le meme parametre a huit choix. Chaque famille se souvient de
    son dernier choix tant que la fenetre est ouverte. */
class ChoixMoteur final : public juce::Component
{
public:
    ChoixMoteur (juce::RangedAudioParameter& parametre);

    void paint (juce::Graphics&) override;
    void resized() override;
    static constexpr int hauteurLigne = 24, ecart = 6;
    int retraitFamilles = 0; // place laissee au libelle, a gauche de la premiere ligne

private:
    void montrer (int rang);
    void choisir (int rang);

    juce::RangedAudioParameter& parametre;
    juce::OwnedArray<juce::TextButton> familles, variantes;
    int dernier[3] = { 0, 1, 5 };
    int courante = -1;
    juce::ParameterAttachment lien;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChoixMoteur)
};

class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int largeurBase = 1200, hauteurBase = 700;

private:
    using Potard = droz::ui::Knob;
    using LienPotard = juce::AudioProcessorValueTreeState::SliderAttachment;

    /** Tout le contenu, dessine a la taille de base et mis a l'echelle de la fenetre (ratio fixe). */
    struct Contenu final : public juce::Component
    {
        void paint (juce::Graphics&) override;
        struct Cadre { juce::Rectangle<int> zone; juce::String titre; };
        struct Libelle { juce::Rectangle<int> zone; juce::String texte; float alpha; };
        juce::Array<Cadre> cadres;
        juce::Array<Libelle> libelles;
        juce::String aide;
    };

    Potard* potard (juce::Rectangle<int> zone, const char* id, const char* nom, const char* bulle, const char* suffixe);
    Boutons* boutons (juce::Rectangle<int> zone, const char* id, const juce::StringArray& noms, const juce::Array<int>& valeurs,
                      const juce::StringArray& bulles);
    void libelle (juce::Rectangle<int> zone, const char* nom);
    /** Une rangee de potards cote a cote, repartis sur la largeur de la zone. */
    struct Reglage { const char* id; const char* nom; const char* bulle; const char* suffixe; };
    void rangee (juce::Rectangle<int> zone, std::initializer_list<Reglage> reglages, juce::Array<juce::Component*>* liste = nullptr);

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    Contenu contenu;
    EcranHumus ecran;
    juce::OwnedArray<Potard> potards;
    juce::OwnedArray<Boutons> choix;
    juce::OwnedArray<ChoixMoteur> moteurs;
    juce::OwnedArray<LienPotard> liensPotards;
    juce::Array<juce::Component*> filtre2; // les controles du filtre 2 : estompes tant que le routage ne s'en sert pas

    juce::TooltipWindow tooltips { this }; // affiche les info-bulles des controles

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
