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

/** Clic molette, ou Ctrl + Alt : fait defiler la chaine d'effets, sans toucher au controle sous la souris. */
inline bool defile (const juce::ModifierKeys& k) noexcept { return k.isMiddleButtonDown() || (k.isAltDown() && (k.isCtrlDown() || k.isCommandDown())); }
/** Un clic droit ne declenche pas le controle : il remonte a la lane, qui ouvre son menu. Un defilement non plus. */
template <typename Base> struct SansClicDroit : public Base
{
    using Base::Base;
    void mouseDown (const juce::MouseEvent& e) override
    {
        muet = e.mods.isPopupMenu() || defile (e.mods);
        if (! muet)
            Base::mouseDown (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (! muet) Base::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! muet) Base::mouseUp (e); }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (! muet) Base::mouseDoubleClick (e); }

private:
    bool muet = false;
};
using Liste = SansClicDroit<juce::ComboBox>;
using Bouton = SansClicDroit<juce::TextButton>;
using BoutonDe = SansClicDroit<droz::ui::BoutonIcone>;

/** Petit bouton sans cadre : cadenas, replier, menu, pastille d'allumage, bouton d'automation. */
class Discret final : public juce::Button
{
public:
    enum class Dessin { cadenas, fleche, points, pastille, vague, texte, croix };
    Discret (Dessin d, const juce::String& nom, const juce::String& bulle);
    void paintButton (juce::Graphics& g, bool survol, bool appui) override;
    void mouseDown (const juce::MouseEvent& e) override { muet = defile (e.mods) || (dessin != Dessin::vague && e.mods.isPopupMenu()); if (! muet) Button::mouseDown (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! muet) Button::mouseUp (e); }
    using juce::Button::clicked;
    // onClick : juce::Button s'en charge juste apres. L'appeler ici aussi ferait compter chaque clic deux fois.
    void clicked (const juce::ModifierKeys& k) override { if (action) action (k); }
    std::function<void (const juce::ModifierKeys&)> action;
    juce::Colour couleur { c::accent };

private:
    Dessin dessin;
    bool muet = false;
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
    std::function<void (juce::Component& sous, const juce::String&)> annoncer; // un message bien visible, juste sous ce bouton
    std::function<void (int rang)> renommer, montrerRang;  // ouvrir le nom d'une lane, la faire defiler a l'ecran
    std::function<void (int uid)> chargerSon;              // choisir un fichier : s'ajoute dans une lane audio, prend la place du son ailleurs
    std::function<void (double u)> poserTete;              // la tete de lecture, la ou l'on clique dans un sample
    /** Met un son dans une lane du type t (uid 0 : une lane de plus), a la place u de la fenetre. Vrai si c'est fait. */
    std::function<bool (const Echantillon& s, int uid, Type t, double u)> poserSon;
    /** Demande un nom. Le retour dit ce qui ne va pas, vide = c'est fait. */
    std::function<void (const juce::String& titre, const juce::String& depart, std::function<juce::String (const juce::String&)> f)> demanderNom;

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
    // lane audio
    /** Le sample choisi de cette lane : le dernier touche, sinon le premier. Nul s'il n'y en a pas. */
    const RefSample* blocChoisi (int uid) const noexcept;
    void choisirBloc (int uid, int num);
    /** Choisit ce sample et montre sa Source en bas. */
    void ouvrirSource (int uid, int num);
    template <typename F> void changerBloc (int uid, int num, F&& f) { changerLane (uid, [&] (Lane& l) { if (const auto* s = blocDe (l, num)) { auto x = *s; f (x); poserBloc (l, x, Bouge::rien, p.banque.durees(), p.bpm()); } }); }
    /** Le sample qui se trouve a la place u de la fenetre : celui qui est choisi d'abord. 0 = aucun. */
    int blocEn (int uid, double u) const;
    /** Coupe a la place u le sample qui s'y trouve ; les deux morceaux restent dans la lane. */
    void couper (int uid, double u);
    void dupliquerSuite (int uid);
    void supprimerBloc (int uid, int num);
    /** Le bloc dans la fenetre : ses deux bords en places (0..1, ou dehors). Faux si le son manque. */
    bool bords (const RefSample& s, double& a, double& b) const;
    /** Tous les sons a choisir, relus sur le disque. */
    std::vector<Echantillon> samples() const { return p.banque.choix (Bibliotheque::dossierSamples()); }
    /** Le meme endroit, un autre son : le sample choisi d'une lane audio, le son d'un granulaire ou d'un noise a soi. */
    /** Faux si le son est illisible : rien ne change. */
    bool remplacerSon (int uid, const Echantillon& s);
    /** L'identifiant du son montre dans la Source de cette lane, vide = aucun. */
    juce::String sonDe (int uid) const;
    /** Le son d'avant ou d'apres dans la bibliotheque. Un noise calcule passe au type voisin. */
    void parcourir (int uid, int d);
    void auHasard (int uid);
    /** La tonalite des sons, pour les tirages. */
    Cles cles() const { return [this] (const juce::String& id) { return p.banque.cleTirage (id); }; }
    double dose() const noexcept { return p.dose(); }
    juce::uint32 graine();

    juce::PopupMenu menuReglages (int uid, std::function<void (int)> f) const;
    juce::PopupMenu menuLier (int uid, int id);
    juce::PopupMenu menuFormes (int rang);
    juce::PopupMenu menuLane (int rang);
    juce::PopupMenu menuBloc (int uid, int num, double u);
    /** Presets d'automation : usine, User et de quoi les ranger. */
    juce::PopupMenu menuAutomations (int uid);
    juce::PopupMenu menuDe (int uid);
    /** Random d'une seule lane. */
    enum class Quoi { automations, source, tout };
    void tirer (int uid, Quoi q);
    void ouvrir (juce::PopupMenu menu, juce::Component* sous = nullptr);

private:
    int vus = 0;
    void poser (int rang, Courbe q);
    void poserAutomations (int uid, const Automation& a);
};

void retirerLien (Etat& e, Lane& l, int id);
/** Teinte d'une lane, ou la couleur donnee si elle n'en a pas. */
juce::Colour teinte (const Lane& l, juce::Colour sinon);
} // namespace transi::vue
