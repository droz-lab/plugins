#pragma once

// Le panneau du bas : ce que contient la lane choisie. Source, Effets, Mouvement ; delai et reverb s'ouvrent en module entier.

#include "Commun.h"

namespace transi::vue
{
/** Un reglage : cadenas, potard, valeur, bouton d'automation. */
class Potard final : public juce::Component, public juce::SettableTooltipClient
{
public:
    static constexpr int largeur = 66, hauteur = 106;
    Potard (Contexte& contexte, int uid, int id);
    void synchroniser();
    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    Contexte& ctx;
    const int uid, id;
    juce::Slider valeur { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    Discret cadenas, vague;
};

/** Le dessin d'un module : sample et sa lecture, grains, echos du delai, queue de la reverb. */
class Ecran final : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum class Quoi { sample, grain, audio, delai, reverb };
    Ecran (Contexte& contexte, int uid, Quoi q);
    void paint (juce::Graphics& g) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

private:
    float val (int id) const; // valeur entendue a la tete de lecture, en unite vraie
    void peindreSample (juce::Graphics& g);
    void peindreDelai (juce::Graphics& g);
    void peindreReverb (juce::Graphics& g);
    /** Ce que la souris attrape : la tete des grains, le depart ou la fin du sample, un bord ou la bande de l'EQ de la reverb. */
    enum class Prise { rien, tete, depart, fin, bas, haut, bande };
    Prise prendre (juce::Point<float> s) const;
    float part (double q) const; // place dans le sens de la lecture -> x a l'ecran
    juce::Rectangle<float> eq() const { return getLocalBounds().toFloat().reduced (8, 0).withTrimmedTop (18).withTrimmedBottom (18); }
    float xHz (float hz) const { return eq().getX() + eq().getWidth() * std::log (hz / 20.0f) / std::log (1000.0f); }
    float hzEn (float x) const { return 20.0f * std::pow (1000.0f, (x - eq().getX()) / eq().getWidth()); }
    Prise prise = Prise::rien;
    Lane avant; // la lane au debut du geste
    int compte = 0; // Contexte::compte a l'appui
    bool bouge = false;
    Contexte& ctx;
    const int uid;
    const Quoi quoi;
    double u = 0;
};

/** Un cadre titre, avec ses controles de tete et ses potards. */
class Carte final : public juce::Component
{
public:
    explicit Carte (const juce::String& titre) : nom (titre) {}
    void tete (std::unique_ptr<juce::Component> x, int largeur, bool avantTitre = false);
    void corps (std::unique_ptr<juce::Component> x, int largeur, int hauteur = Potard::hauteur);
    int largeur() const;
    void paint (juce::Graphics& g) override;
    void resized() override;
    juce::String nom;
    int fx = -1;            // effet deplacable
    bool eteinte = false, portee = false;
    std::function<void()> ouvrir; // clic sur le titre
    std::function<void (Carte&, const juce::MouseEvent&, bool fini)> glisser;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    static constexpr int hauteur = 24 + Potard::hauteur + 14;

private:
    int largeurTitre() const;
    juce::Rectangle<int> zoneTitre() const;
    struct Place { std::unique_ptr<juce::Component> x; int l, h; };
    std::vector<Place> avant, apres, dedans;
};

class Detail final : public juce::Component
{
public:
    explicit Detail (Contexte& contexte);
    void construire();
    void synchroniser();
    /** Hauteur voulue pour cette largeur : le module reverb tient sur deux rangees. */
    int hauteurPour (int largeur);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void animer(); // la tete de lecture avance

private:
    void source (const Lane& l);
    void effets (const Lane& l);
    void mouvement (const Lane& l);
    void module (const Lane& l, int fx);
    Carte& carte (const juce::String& nom, const std::vector<int>& ids);
    std::unique_ptr<juce::ComboBox> liste (int uid, const juce::StringArray& noms, int valeur, const juce::String& bulle, std::function<void (Lane&, int)> f);
    std::unique_ptr<juce::Component> bouton (const juce::String& t, const juce::String& bulle, bool on, std::function<void()> f);
    void segments (Carte& c, int choix, const juce::String& bulle);
    std::unique_ptr<juce::Component> cadenasChoix (int choix, const juce::String& nom);
    std::unique_ptr<juce::Component> de (Module q);
    int ranger (int largeur, bool poser);
    void glisserFx (Carte& c, const juce::MouseEvent& e, bool fini);

    Contexte& ctx;
    std::vector<std::unique_ptr<juce::Component>> onglets;
    std::vector<int> largeurs;
    juce::Component contenu;
    juce::Viewport vue;
    std::vector<std::unique_ptr<juce::Component>> cartes; // Carte ou Ecran
    std::vector<Potard*> potards;
    Ecran* ecran = nullptr;
    juce::String titre, aide;
    int rang = -100, cle = -1;
};
} // namespace transi::vue
