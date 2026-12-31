#pragma once

// Le dessin d'une lane : ouverte, on y edite la courbe du reglage montre (points, crayon, pentes) ; repliee, une bande fine
// montre toutes ses courbes. Meme place dans le temps partout : la fenetre entiere sur la largeur.

#include "Commun.h"

namespace transi::vue
{
/** Fond commun a la regle et aux lanes : mesures, ligne centrale, zone d'ecoute. */
void dessinerFond (juce::Graphics& g, const Contexte& x, float w, float h, bool discret);
void dessinerOnde (juce::Graphics& g, const std::vector<float>& cretes, juce::Rectangle<float> r, juce::Colour coul, float alpha);
/** Place entendue en ce moment (0..1), -1 au repos : note de l'hote, sinon bouton Jouer. */
double teteDe (const PluginProcessor& p) noexcept;
double aimant (const Contexte& x, double u, bool sansGrille);
/** Pareil, sans rester dans la fenetre : un sample audio peut deborder. */
double grille (const Contexte& x, double u, bool sansGrille);
/** Alt (comme dans Ableton) ou Maj : le geste ne colle pas a la grille. */
inline bool sansGrille (const juce::ModifierKeys& k) noexcept { return k.isAltDown() || k.isShiftDown(); }
juce::String ecartTexte (const Contexte& x, double u);

/** Le curseur du mode crayon : la meme icone que le bouton. */
struct CurseurCrayon
{
    CurseurCrayon();
    juce::MouseCursor curseur;
};

/** Maj + Ctrl (ou Cmd) : fait defiler le contenu du sample sous la souris, sans bouger le bloc. */
inline bool porte (const juce::ModifierKeys& k) noexcept { return k.isShiftDown() && (k.isCtrlDown() || k.isCommandDown()); }

class Courbes final : public juce::Component
{
public:
    Courbes (Contexte& contexte, int rang, bool grand);
    void paint (juce::Graphics& g) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    /** Redessine seulement la ou passe la tete de lecture. */
    void bougerTete (double u);
    void coller (const Courbe& q); // positions en p = place 0..1 depuis le debut du morceau copie
    bool survolee() const noexcept { return souris.x >= 0; }
    double survol() const noexcept { return souris.x / juce::jmax (1.0f, w()); }
    void modifierKeysChanged (const juce::ModifierKeys& k) override { curseur (k); }
    void curseur (const juce::ModifierKeys& k);
    float yPoint (float y) const noexcept { return yDe (y); } // hauteur d'une valeur, en pixels
    static constexpr float hTitre = 15.0f; // bandeau du nom des samples, en haut d'une lane audio

    const int rang;

private:
    enum class Geste { aucun, attend, points, segment, pente, rectangle, crayon,
                      bloc, defile, bordG, bordD, fonduE, fonduS, coinE, coinS, courbeE, courbeS, corps }; // le sample audio ; corps : la waveform
    static bool surSample (Geste g) noexcept { return g >= Geste::bloc; }
    static constexpr float haut = 8.0f;
    float w() const noexcept { return (float) getWidth(); }
    float h() const noexcept { return (float) getHeight(); }
    float marge() const noexcept { return grand ? haut : 3.0f; }
    float xDe (float p) const noexcept { return (float) uDe (ctx.e().centre, p) * w(); }
    bool estAudio() const noexcept { const auto* l = ctx.lane (rang); return l != nullptr && l->type == Type::audio; }
    /** La souris est sur la courbe montree : un point, ou son trait a moins de d pixels. */
    bool surCourbe (juce::Point<float> s, float d) const;
    float ciel() const noexcept { return marge() + (grand && estAudio() ? hTitre : 0.0f); } // les courbes passent sous le bandeau
    float yDe (float y) const noexcept { return h() - marge() - y * (h() - marge() - ciel()); }
    float valeurEn (float y) const noexcept { return juce::jlimit (0.0f, 1.0f, (h() - marge() - y) / (h() - marge() - ciel())); }
    float pEn (double u) const noexcept;
    bool cache (float p) const noexcept { return (p > 0 && ctx.e().centre > .999f) || (p < 0 && ctx.e().centre < .001f); }
    int proche (const Courbe& q, juce::Point<float> s) const;
    static int segmentEn (const Courbe& q, float p);
    const std::vector<RefSample>& blocs() const { return essai != nullptr ? essai->blocs : ctx.lane (rang)->blocs; }
    bool cadre (const RefSample& s, juce::Rectangle<float>& r) const; // un sample, en pixels
    struct Touche { Geste g = Geste::aucun; int num = 0; };
    Touche prendre (juce::Point<float> s, const juce::ModifierKeys& k) const; // ce que la souris attrape des samples
    void peindreAudio (juce::Graphics& g, float al);
    void peindreBloc (juce::Graphics& g, const RefSample& s, float al, bool choisi);
    void tirerSample (const juce::MouseEvent& e);
    void etiquette (juce::Graphics& g, const juce::String& t, float y) const;
    void trait (juce::Graphics& g, int id, float epais, float alpha) const;
    void ajouter (juce::Point<float> s, bool libre, bool surTrait);
    void finirCrayon (bool marches);
    void menu (juce::Point<float> s);

    Contexte& ctx;
    const bool grand;
    Geste geste = Geste::aucun;
    juce::Point<float> souris { -1, -1 }, depart, dernierClic { -100, -100 }; // dernierClic : celui qui a pose un point
    Courbe avant;            // la courbe au debut du geste
    std::set<int> choisis;   // points choisis au debut du geste
    int prise = -1;
    bool bouge = false;
    double lo = 0, hi = 0;
    std::vector<juce::Point<float>> trace;
    std::unique_ptr<Lane> essai; // les samples pendant un geste : ecrits au lacher
    int num = 0, num2 = 0;       // sample tenu, et sa copie
    bool copie = false;          // Ctrl + glisser : le sample d'origine reste
    int bascule = -1;            // point deja choisi, touche avec Maj : un simple clic le lache
    bool etire = false;          // Maj a l'appui sur un bord
    int compte = 0; // Contexte::compte a l'appui
    juce::SharedResourcePointer<CurseurCrayon> crayon;
    double tete = -1;
};
} // namespace transi::vue
