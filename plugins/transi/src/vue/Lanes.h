#pragma once

// La pile des lanes : courbes maitresses, lanes, master. Une lane se deplace en glissant sa tete.

#include "Courbes.h"

namespace transi::vue
{
/** Un nombre que l'on glisse (minimum et maximum d'un lien). */
class Nombre final : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<float()> lire;
    std::function<void (float)> ecrire;
    std::function<void()> fini;
    std::function<juce::String (float)> texte;
    float defaut = 0;
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    float depart = 0;
    bool bouge = false;
};

/** Une automation de la lane : clic = la montrer, croix = la retirer. */
class Puce final : public juce::Component, public juce::SettableTooltipClient
{
public:
    juce::String texte;
    juce::Colour couleur;
    bool liee = false, active = false, verrouillee = false, croix = true;
    std::function<void()> choisir, retirer;
    int largeur() const;
    void paint (juce::Graphics& g) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
};

/** Le volume de la lane, couche, avec son VU-metre : pilote Sortie, ou l'Entree du master. Glisser, double-clic : 0 dB. */
class Fader final : public SansClicDroit<juce::Slider>
{
public:
    Fader (Contexte& contexte, int uid);
    void synchroniser();
    void paint (juce::Graphics& g) override;
    /** Le niveau entendu, sur la meme echelle que le curseur. Trente fois par seconde. */
    void mesurer();

private:
    float xNiveau() const;
    float niveau = 0; // gain, retombe doucement
    Contexte& ctx;
    const int uid, id;
};

class ListeLanes;

/** Le de d'une lane : clic = automations, clic droit = choisir. */
class DeLane final : public BoutonDe
{
public:
    using BoutonDe::BoutonDe;
};

class Rangee final : public juce::Component, public juce::SettableTooltipClient
{
public:
    static constexpr int largeurTete = 252;
    Rangee (Contexte& contexte, ListeLanes& liste, int rang);
    int hauteurPour (int largeur);
    void paint (juce::Graphics& g) override;
    void paintOverChildren (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    /** Alt + molette : la hauteur de cette lane, sans toucher aux autres. */
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& d) override;
    void renommer();
    /** Remet le fader d'accord avec l'etat. */
    void synchroniser() { if (fader != nullptr) fader->synchroniser(); }
    void mesurer() { if (fader != nullptr) fader->mesurer(); }
    bool ouverte() const;
    /** Hauteur changee de d pixels. Sous le minimum, la lane se replie ; repliee, elle s'ouvre. */
    void grandir (float d);

    const int rang;
    Courbes dessin;

private:
    /** Entend les clics des enfants de la lane (clic droit partout, clic sur la bande repliee). */
    struct Oreille final : juce::MouseListener
    {
        explicit Oreille (Rangee& x) : r (x) {}
        void mouseDown (const juce::MouseEvent& e) override { if (e.eventComponent != &r) r.mouseDown (e); }
        void mouseUp (const juce::MouseEvent& e) override { if (e.eventComponent != &r) r.mouseUp (e); }
        Rangee& r;
    } oreille { *this };
    void plier();
    int ranger (int largeur, bool poser);
    Contexte& ctx;
    ListeLanes& liste;
    juce::OwnedArray<juce::Component> tete, puces; // tete : boutons de droite ; puces : ligne au-dessus du dessin
    std::unique_ptr<Discret> fleche;
    std::vector<std::unique_ptr<Bouton>> types;
    std::unique_ptr<Fader> fader;
    std::unique_ptr<juce::TextEditor> nom;
    juce::Rectangle<int> zoneNom;
    bool porte = false;
    float cran = 0; // reste de molette, pour les paves tactiles
};

class ListeLanes final : public juce::Component
{
public:
    explicit ListeLanes (Contexte& contexte);
    void construire();
    /** Range tout sur cette largeur et prend la hauteur qu'il faut. */
    void ranger (int largeur);
    void paintOverChildren (juce::Graphics& g) override;
    Rangee* rangee (int rang) const;
    Rangee* rangeeEn (juce::Point<int> p) const;
    void bougerTete (double u);
    void synchroniser() { for (auto& r : rangees) r->synchroniser(); }
    void mesurer() { for (auto& r : rangees) r->mesurer(); }
    void curseurs(); // l'outil a change
    void viser (int rang, int y); // pendant qu'on porte une lane
    void poser (int rang);
    int depot = -100;             // lane qui recevrait le fichier survole, rangVide = une nouvelle
    double depotU = 0;            // ou il se poserait dans la fenetre
    static constexpr int rangVide = -99;
    /** La lane que tourne la molette : elle garde le geste, meme si une autre glisse sous la souris parce qu'elle s'est repliee. */
    int molette = -100;
    juce::uint32 dateMolette = 0;

private:
    Contexte& ctx;
    std::vector<std::unique_ptr<Rangee>> rangees;
    Bouton nouvelle { "+ Lane" }, maitresse, replier { "Tout replier" };
    int cible = -1;
};
} // namespace transi::vue
