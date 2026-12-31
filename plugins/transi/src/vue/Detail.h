#pragma once

// Le panneau du bas : ce que contient la lane choisie. Source, Effets, Mouvement ; delai et reverb s'ouvrent en module entier.

#include "Commun.h"

namespace transi::vue
{
/** Un potard qui sait aller par demi-tons pleins (Maj : reglage fin), et qui laisse passer le defilement de la chaine d'effets. */
class Bague final : public SansClicDroit<juce::Slider>
{
public:
    Bague() : SansClicDroit<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow) {}
    std::function<double (double)> cran; // la valeur ronde la plus proche ; nul : tout passe
    double unCran = 1;                   // de l'une a la suivante
    void mouseDown (const juce::MouseEvent& e) override
    {
        base = getValue();
        SansClicDroit<juce::Slider>::mouseDown (e);
    }
    double snapValue (double v, DragMode d) override
    {
        if (cran == nullptr || d == notDragging)
            return v;
        return juce::ModifierKeys::currentModifiers.isShiftDown() ? base + (v - base) * .1 : cran (v);
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& d) override
    {
        if (cran == nullptr)
            return SansClicDroit<juce::Slider>::mouseWheelMove (e, d);
        if (d.isInertial || e.mods.isAnyMouseButtonDown() || ! isEnabled())
            return;
        cumul += (std::abs (d.deltaX) > std::abs (d.deltaY) ? -d.deltaX : d.deltaY) * (d.isReversed ? -1.0f : 1.0f); // Mac : Maj + molette defile de cote
        if (std::abs (cumul) < .15f)
            return;
        const double sens = std::exchange (cumul, 0.0f) > 0 ? unCran : -unCran;
        setValue (e.mods.isShiftDown() ? getValue() + sens * .1 : cran (getValue()) + sens, juce::sendNotificationSync);
        if (onDragEnd)
            onDragEnd();
    }

private:
    double base = 0;
    float cumul = 0;
};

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
    Bague valeur;
    Discret cadenas, vague;
};

/** Un reglage du sample choisi : gain, pitch ou decalage. Il va avec le sample, pas avec la lane. */
class PotardBloc final : public juce::Component
{
public:
    enum class Quoi { gain, pitch, hz };
    PotardBloc (Contexte& contexte, int uid, int num, Quoi q);
    void synchroniser();
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    float lire (const RefSample& s) const { return quoi == Quoi::gain ? s.gain : quoi == Quoi::pitch ? s.pitch : s.hz; }
    Contexte& ctx;
    const int uid, num;
    const Quoi quoi;
    Bague valeur;
    std::vector<RefSample> avant, rendu; // les samples avant ce potard, et ce qu'il en a fait : allonge, il s'arrete au voisin ; raccourci, il retrouve sa fin
};

/** Pre ou post : le mouvement passe avant ou apres les effets, avec le petit schema qui le dit. */
class PrePost final : public juce::Component
{
public:
    static constexpr int largeur = 176, hauteur = 62;
    /** inutile : pourquoi le choix ne change rien ici, vide = il compte. */
    PrePost (bool estPre, const juce::String& inutile, std::function<void (bool pre)> f);
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    const bool estPre, sert;
    Bouton avant { juce::String::fromUTF8 ("Pré") }, apres { "Post" };
};

/** Le dessin d'un module : sample et sa lecture, grains, echos du delai, queue de la reverb. */
class Ecran final : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum class Quoi { grain, audio, delai, reverb };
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
    const RefSample* sample() const; // celui que montre l'ecran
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
    int num = 0;    // sample tenu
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

class Detail final : public juce::Component, public juce::DragAndDropTarget
{
public:
    /** Le son que porte un glisser venu de la bibliotheque, nul sinon. */
    std::function<const Echantillon* (const juce::var&)> porte;
    /** Vrai si un son lache ici prend la place de celui du module (Granulaire ou Noise, onglet Source). */
    bool recoit() const;
    void recevoir (const Echantillon& s);
    void viser (bool oui) { if (std::exchange (vise, oui) != oui) repaint(); }
    bool isInterestedInDragSource (const SourceDetails& d) override { return porte != nullptr && porte (d.description) != nullptr && recoit(); }
    void itemDragEnter (const SourceDetails&) override { viser (true); }
    void itemDragExit (const SourceDetails&) override { viser (false); }
    void itemDropped (const SourceDetails& d) override { if (const auto* s = porte (d.description)) recevoir (*s); }
    void paintOverChildren (juce::Graphics& g) override;
    /** Clic molette ou Ctrl + Alt + glisser, n'importe ou dans le panneau : la chaine defile. */
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override { saisi = false; }
    juce::Point<int> defilement() const { return vue.getViewPosition(); }
    explicit Detail (Contexte& contexte);
    void construire();
    void synchroniser();
    /** Hauteur voulue pour cette largeur : le module reverb tient sur deux rangees. */
    int hauteurPour (int largeur);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void animer(); // la tete de lecture avance

private:
    void sourceAudio (const Lane& l);
    void cartePassage (const Lane& l);
    /** Le choix du son, avec les fleches pour parcourir la bibliotheque et le bouton Charger. */
    void choixDuSon (Carte& q, const juce::String& bulleCharger);
    std::unique_ptr<juce::Component> menuSons (const juce::String& id);
    void source (const Lane& l);
    void effets (const Lane& l);
    void mouvement (const Lane& l);
    void module (const Lane& l, int fx);
    Carte& carte (const juce::String& nom, const std::vector<int>& ids);
    std::unique_ptr<Liste> liste (int uid, const juce::StringArray& noms, int valeur, const juce::String& bulle, std::function<void (Lane&, int)> f);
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
    std::vector<PotardBloc*> potardsBloc;
    bool saisi = false, vise = false;
    int depart = 0, departVue = 0;
    Ecran* ecran = nullptr;
    juce::String titre, aide;
    int rang = -100, cle = -1;
};
} // namespace transi::vue
