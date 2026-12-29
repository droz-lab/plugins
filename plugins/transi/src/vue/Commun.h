#pragma once

// Ce que partagent les morceaux de l'interface : couleurs par famille, boutons discrets, et le Contexte (qui est choisi, quel
// outil, quels points). Tout vient de droz::ui.

#include "../PluginProcessor.h"

#include <droz/icones.h>
#include <droz/ui.h>

#include <set>

namespace transi::vue
{
namespace c = droz::ui::colours;
namespace m = droz::ui::metrics;
inline juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

juce::Colour couleurDe (Famille f);
inline juce::Colour couleurDe (int id) { return couleurDe (reglage (id).famille); }
juce::String nomDe (Famille f);
void dessinerCadenas (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour couleur, bool ferme);
int largeurTexte (const juce::Font& f, const juce::String& t);
/** Largeur d'un juce::TextButton dessine par l'habillage Droz. */
int largeurBouton (const juce::String& t);

/** Un clic droit ne declenche pas le bouton : il remonte a la lane, qui ouvre son menu. */
template <typename Base> struct SansClicDroit : public Base
{
    using Base::Base;
    void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) Base::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) Base::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) Base::mouseUp (e); }
};
using Bouton = SansClicDroit<juce::TextButton>;
using BoutonDe = SansClicDroit<droz::ui::BoutonIcone>;

/** Petit bouton sans cadre : cadenas, replier, menu, pastille d'allumage, bouton d'automation. */
class Discret final : public juce::Button
{
public:
    enum class Dessin { cadenas, fleche, points, pastille, vague, texte };
    Discret (Dessin d, const juce::String& nom, const juce::String& bulle);
    void paintButton (juce::Graphics& g, bool survol, bool appui) override;
    void mouseDown (const juce::MouseEvent& e) override { if (dessin == Dessin::vague || ! e.mods.isPopupMenu()) Button::mouseDown (e); }
    using juce::Button::clicked;
    // onClick : juce::Button s'en charge juste apres. L'appeler ici aussi ferait compter chaque clic deux fois.
    void clicked (const juce::ModifierKeys& k) override { if (action) action (k); }
    std::function<void (const juce::ModifierKeys&)> action;
    juce::Colour couleur { c::accent };

private:
    Dessin dessin;
};

/** Qui est choisi, avec quel outil. Un seul par editeur ; les morceaux d'interface s'y referent. */
struct Contexte
{
    Contexte (PluginProcessor& processeur, juce::Component& ed) : p (processeur), editeur (ed), vue (processeur.vue) {}
    PluginProcessor& p;
    juce::Component& editeur;
    PluginProcessor::Vue& vue;
    std::set<int> points;  // points choisis dans la courbe montree du rang rangPoints
    int rangPoints = -100;
    int ajoute = -1;       // point pose par le clic qui precede : un double-clic ne l'enleve pas
    juce::uint32 dateAjout = 0;
    std::function<void()> suite;                          // l'etat a change : remettre l'ecran d'accord (plus tard, jamais dans le geste)
    std::function<void (const juce::String&)> dire;
    std::function<void (int rang)> renommer, montrerRang;  // ouvrir le nom d'une lane, la faire defiler a l'ecran
    std::function<void (int uid)> chargerSon;

    const Etat& e() const noexcept { return p.etat(); }
    static int rangMaitresse (int m) noexcept { return -1 - m; }
    static int maitresse (int rang) noexcept { return rang < 0 ? -1 - rang : -1; }
    bool existe (int rang) const noexcept;
    juce::String nom (int rang) const;
    const Lane* lane (int rang) const noexcept { return rang < 0 ? nullptr : e().lane (rang); }
    /** La courbe que l'on dessine : nulle si le reglage montre est lie, ou n'a pas encore de courbe. */
    const Courbe* pts (int rang) const noexcept;
    static Courbe& libre (Etat& e, int rang);
    juce::Colour couleur (int rang) const;
    juce::String ecrit (int rang, float y) const;
    juce::String texte (const Lane& l, int id, float y) const;
    float lu (int rang, float pos) const;

    /** Un geste fini : dans l'historique, et a l'ecran. */
    template <typename F> void changer (F&& f) { p.changer (std::forward<F> (f)); suite(); }
    template <typename F> void changerLane (int uid, F&& f) { changer ([&] (Etat& x) { if (auto* l = x.lane (uid)) f (*l); }); }
    void fini() { p.valider(); suite(); }
    void choisir (int rang);
    void oublierPoints() { points.clear(); rangPoints = -100; }
    /** L'etat entier a ete remplace (projet, annuler) : les points choisis ne designent plus rien. Vrai si c'est le cas. */
    bool perime()
    {
        if (std::exchange (vus, p.remplacements()) == p.remplacements())
            return false;
        oublierPoints();
        return true;
    }
    /** Pour un geste : le compte pris a l'appui. S'il change, l'etat a ete remplace sous la main et le geste s'arrete. */
    int compte() const noexcept { return p.remplacements(); }
    /** Montre un reglage dans sa lane ; creer : lui dessine une courbe plate et allume son effet. */
    void montrer (int uid, int id, bool creer);
    void retirer (int uid, int id);
    void retirerTout (int uid);
    void lier (int uid, int id, int m);
    void delier (int uid, int id);
    /** Lane audio : coupe le bloc a la place u (0..1) de la fenetre, ou le repete juste apres. Le second morceau va dans une lane neuve. */
    void couper (int uid, double u);
    /** u ramene sur la grille (Alt : non), sauf si la grille tombe hors du bloc. */
    double placeCoupe (int uid, double u) const;
    void dupliquerSuite (int uid);
    /** Le bloc dans la fenetre : ses deux bords en places (0..1, ou dehors). Faux si le son manque. */
    bool bords (const RefSample& s, double& a, double& b) const;
    double dose() const noexcept { return p.dose(); }
    juce::uint32 graine();

    juce::PopupMenu menuReglages (int uid, std::function<void (int)> f) const;
    juce::PopupMenu menuLier (int uid, int id);
    juce::PopupMenu menuFormes (int rang);
    juce::PopupMenu menuLane (int rang);
    juce::PopupMenu menuBloc (int uid, double u);
    juce::PopupMenu menuDe (int uid);
    /** Random d'une seule lane. */
    enum class Quoi { automations, source, tout };
    void tirer (int uid, Quoi q);
    void ouvrir (juce::PopupMenu menu, juce::Component* sous = nullptr);

private:
    int vus = 0;
    void poser (int rang, Courbe q);
    void ajouterApres (int uid, RefSample ici, RefSample apres, const juce::String& dit);
};

void retirerLien (Etat& e, Lane& l, int id);
} // namespace transi::vue
