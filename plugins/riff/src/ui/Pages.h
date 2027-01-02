// Droz Riff : les pages. Chacune occupe tout l'ecran (1280 x 820) et laisse passer les clics la ou elle n'a rien.
#pragma once

#include "../Grille.h"
#include "Dessins.h"

#include <droz/bouton_drop.h>

class Page : public juce::Component
{
public:
    explicit Page (Partage& c) : ctx (c), proc (c.proc) { setInterceptsMouseClicks (false, true); }
    /** A chaque tic, quand la page est montree. neuf : le motif ou les courbes ont change. */
    virtual void suivre (bool neuf);
    /** Une touche que l'editeur n'a pas prise. */
    virtual bool touche (const juce::KeyPress&) { return false; }

protected:
    Pot& pot (int param, const char* nom, juce::Rectangle<int>);
    Choix& choix (int param, const char* nom, juce::Rectangle<int>);
    juce::TextButton& bouton (const char* texte, const char* bulle, juce::Rectangle<int>, std::function<void()>);
    droz::ui::BoutonIcone& icone (droz::ui::BoutonIcone::Icone, const char* texte, const char* bulle, juce::Rectangle<int>, std::function<void()>);
    template <typename T> T& garder (T* c, juce::Rectangle<int> r)
    {
        pieces.add (c);
        addAndMakeVisible (c);
        c->setBounds (r);
        return *c;
    }
    static void titre (juce::Graphics&, const char* t, int x, int y, int l = 400);
    Partage& ctx;
    PluginProcessor& proc;
    juce::OwnedArray<juce::Component> pieces;
    std::vector<Pot*> pots;
};

/** « fleche gauche, nom, fleche droite » : un preset parmi ceux d'usine, et le menu complet sur le nom. */
class Selecteur final : public juce::Component
{
public:
    Selecteur (MenuPresets, std::function<juce::String()> nom, const juce::String& vide);
    void suivre();
    void resized() override;

private:
    void aller (int d);
    MenuPresets q;
    std::function<juce::String()> lire;
    juce::String vide;
    juce::TextButton gauche, nom, droite;
};
MenuPresets presetsComplets (PluginProcessor&);

class PageMotifs final : public Page
{
public:
    explicit PageMotifs (Partage&);
    void paint (juce::Graphics&) override;
    void suivre (bool) override;

    bool touche (const juce::KeyPress&) override;

private:
    static constexpr int yGrille (int s) { return 168 + s * 204; }
    static constexpr int hGrille = 196;
    static constexpr std::array<int, 6> longueurs { 8, 12, 16, 24, 32, 64 };
    void outil (EditionGrille::Outil);
    void menuLongueur (int s);
    juce::String texte() const;
    EditionGrille edition;
    std::array<droz::ui::BoutonIcone*, EditionGrille::nbOutils> outils {};
    std::array<std::array<juce::TextButton*, 6>, 2> pas {};
    std::array<juce::TextButton*, 2> compte {};
    std::array<std::unique_ptr<Grille>, 2> grilles;
    void menuAvec (int s);
    std::array<juce::TextButton*, 2> avec {};
    std::array<std::array<juce::Component*, 2>, 2> lien {}; // relation, qui s'adapte
    std::array<Selecteur*, 2> sons {};
    juce::TextButton *famille = nullptr, *clavier = nullptr;
    std::vector<juce::Component*> accords, deux;
    juce::Component *tonalite = nullptr, *mode = nullptr;
};

/** Un bloc du son ou un effet : son dessin, son de, son cadenas, et les seuls reglages utiles au choix en cours. */
class Bloc final : public juce::Component
{
public:
    enum Quand { toujours = -1 }; // sinon : seulement pour ce choix (la source, ou le type du Limiter)
    static constexpr int parmi (std::initializer_list<int> l) noexcept // ou pour plusieurs
    {
        int m = 64;
        for (int i : l)
            m |= 128 << i;
        return m;
    }
    Bloc (Partage&, int sequence, int bloc, const char* titre, int interrupteur = -1);
    void grille (int param, std::initializer_list<int> lignes, int quand = toujours);
    void menu (int param, const char* nom, int quand = toujours);
    void pot (int param, const char* nom, int quand = toujours);
    /** Un reglage ecrit en ligne, deja porte par un point du dessin ou moins souvent touche. */
    void ligne (int param, const char* nom, int quand = toujours);
    void groupe (const char* titre, int quand = toujours); // au-dessus des lignes qui suivent
    void deuxSons (int param);
    void bouton (std::unique_ptr<juce::Component>, int hauteur);
    void sansDe() { avecDe = false; }
    void suivre();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool pliable = false, plie = false;
    std::function<void (int dx, bool lache)> deplacer; // on le prend par son titre
    int colonnes = 1;   // des lignes
    int hDessin = 0;    // 0 : la place libre
    int condition = -1; // le reglage dont depend ce qui s'affiche
    juce::Colour couleur { droz::ui::colours::accent };
    std::function<void()> change;

private:
    enum Sorte { large, potard, enLigne };
    struct Piece { std::unique_ptr<juce::Component> c; int quand = 0, h = 0; Pot* p = nullptr; Sorte s = large; };
    int ind (int p) const { return PluginProcessor::estSon (bloc) ? riff::parSon (seq, p) : p; }
    Partage& ctx;
    const int seq, bloc, inter;
    juce::String titre;
    Ecran ecran;
    droz::ui::BoutonIcone de { droz::ui::BoutonIcone::Icone::de };
    Cadenas cadenas;
    Interrupteur marche;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lien;
    std::vector<Piece> pieces;
    int source = -1;
    bool voir (int quand) const noexcept;
    bool on = true, glisse = false, avecDe = true;
};

class PageSon final : public Page
{
public:
    PageSon (Partage&, int sequence);
    void suivre (bool) override;
    void resized() override { placer(); }

private:
    void placer();
    const int seq;
    Selecteur* nom = nullptr;
    juce::TextButton* sortie = nullptr;
    std::array<Bloc*, 7> blocs {};
};

class PageEffets final : public Page
{
public:
    explicit PageEffets (Partage&);
    void suivre (bool) override;
    void paint (juce::Graphics&) override;

private:
    static int place (int i) { return 18 + i * 188; }
    void ranger();
    void deplacer (int effet, int dx, bool lache);
    int ordre = -1, pris = -1;
    Selecteur* nom = nullptr;
    std::array<Bloc*, 6> blocs {};
    Pot* sec = nullptr;
};

/** La course d'un lien autour de son potard : deux poignees, de -100 a +100 % ; le trait du milieu est le potard. */
class Course final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Course (Partage&);
    void montrer (int parametre);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { prise = 0; }

private:
    juce::Rectangle<float> piste() const { return getLocalBounds().toFloat().withTrimmedRight (132).reduced (7, 0); }
    Partage& ctx;
    int param = -1, prise = 0; // 1 : bas, 2 : haut, 3 : les deux
    float de = 0;
    void poser (float moins, float plus);
    riff::Lien depart;
};

/** Un reglage d'une courbe. Une autre courbe peut le piloter, comme un potard : clic droit, ou glisser la courbe dessus. */
class ReglageDeCourbe final : public juce::Component, public juce::DragAndDropTarget
{
public:
    ReglageDeCourbe (Partage&, int reglage, int largeurNom);
    int courbe = 0;
    void suivre();
    void paint (juce::Graphics&) override;
    void resized() override { slider.setBounds (getLocalBounds().withTrimmedLeft (nom).withTrimmedRight (62)); }
    void mouseDown (const juce::MouseEvent&) override;
    bool isInterestedInDragSource (const SourceDetails& d) override { return d.description.isInt(); }
    void itemDragEnter (const SourceDetails&) override { vise = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { vise = false; repaint(); }
    void itemDropped (const SourceDetails&) override;

private:
    int cible() const noexcept { return riff::cibleCourbe (courbe, reglage); }
    void menu();
    Partage& ctx;
    const int reglage, nom;
    struct Glissiere final : droz::ui::Curseur // le clic droit ouvre un menu, il ne regle rien
    {
        void mouseDown (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) Curseur::mouseDown (e); }
        void mouseDrag (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) Curseur::mouseDrag (e); }
        void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) Curseur::mouseUp (e); }
    };
    Glissiere slider;
    bool vise = false;
};

/** Une courbe dessinee, avec les notes en gris derriere. Elle s'edite, en petit comme en grand. */
class VueCourbe final : public juce::Component, public juce::SettableTooltipClient
{
public:
    VueCourbe (Partage&, bool grande);
    int courbe = 0;
    void suivre();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { point = segment = -1; }
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    juce::Point<float> place (const droz::courbes::Point&) const;
    int trouver (juce::Point<float>) const;
    Partage& ctx;
    const bool grande;
    int point = -1, segment = -1;
    float tension = 0;
    bool debut = false;
    float tete = -1;
};
void dessinerCourbe (juce::Graphics&, juce::Rectangle<float>, const droz::courbes::Courbe&, juce::Colour, bool plein, float trait = 1.8f);

/** Famille, longueur, Varier : les memes commandes dans la petite fenetre et dans la page Courbes. */
class CommandesCourbe final : public juce::Component
{
public:
    explicit CommandesCourbe (Partage&);
    int courbe = 0;
    void suivre();
    void resized() override;
    juce::ComboBox famille, longueur;
    juce::TextButton avant, apres;
    droz::ui::BoutonIcone varier { droz::ui::BoutonIcone::Icone::de };

private:
    void aller (int fam);
    Partage& ctx;
};

/** A cote d'un potard : sa courbe, sans quitter la page. Un clic ailleurs la ferme. */
class FenetreCourbe final : public juce::Component
{
public:
    explicit FenetreCourbe (Partage&);
    ~FenetreCourbe() override;
    void ouvrir (int param, juce::Component& cible);
    void fermer();
    void suivre (bool neuf);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    Partage& ctx;
    int param = -1;
    VueCourbe vue;
    CommandesCourbe commandes;
    ReglageDeCourbe amount;
    Course course;
    juce::TextButton muette { "Mute" }, retirer { "Retirer" }, ouvrirPage { "Ouvrir" };
};

/** Les huit courbes sous les sons et les effets : on les glisse sur un potard. */
class BarreCourbes final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BarreCourbes (Partage&);
    void suivre (bool neuf);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<int> place (int i) const { return { 132 + i * 122, 6, 116, 36 }; }
    int a (juce::Point<int>) const;
    Partage& ctx;
    juce::TextButton assigner { "Assigner" };
};

class PageCourbes final : public Page
{
public:
    explicit PageCourbes (Partage&);
    void paint (juce::Graphics&) override;
    void suivre (bool) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    bool hitTest (int x, int y) override { return (x < 250 && y > 200) || Page::hitTest (x, y); }
    bool touche (const juce::KeyPress&) override;

private:
    void supprimer();
    void edite (const std::function<void (riff::CourbeRiff&)>&);
    static juce::Rectangle<int> ligne (int i) { return { 18, 216 + i * 62, 226, 56 }; }
    VueCourbe* vue = nullptr;
    CommandesCourbe* commandes = nullptr;
    juce::TextButton *muette = nullptr, *evolue = nullptr;
    static constexpr int nbLignes = 7;
    std::array<ReglageDeCourbe*, riff::nbReglagesCourbe> reglages {};
    std::array<Course*, nbLignes> courses {};
    std::array<juce::TextButton*, nbLignes> croix {};
    std::array<int, nbLignes> params {};
    int enPlus = 0, fixes = 0;
    bool vide = true;
    juce::String dit; // ce que Generer vient de faire
};

class PageEvolution final : public Page
{
public:
    explicit PageEvolution (Partage&);
    void paint (juce::Graphics&) override;
    void suivre (bool) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool hitTest (int x, int y) override { return (y > 200 && y < 400) || Page::hitTest (x, y); }

private:
    static juce::Rectangle<int> ligne (int i) { return { 18 + (i % 6) * 208, 236 + (i / 6) * 66, 200, 58 }; }
    juce::TextButton *avant = nullptr;
    int prochaine = -2;
};

/** Huit grandes memoires. */
class Cases final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Cases (Partage&);
    int serie = 0;
    void suivre (bool neuf);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::Rectangle<int> place (int i) const;
    void menu (int i);
    Partage& ctx;
    std::array<riff::Riff, 8> riffs;
    std::array<droz::ui::CaseMemoire, 8> vues;
    bool allume = false;
};

class PageLive final : public Page
{
public:
    explicit PageLive (Partage&);
    void paint (juce::Graphics&) override;
    void suivre (bool) override;

private:
    void choisir (bool oui);
    Cases* cases = nullptr;
    std::array<droz::ui::PadXY*, 2> pads {};
    std::array<Pot*, riff::nbMacros> macros {};
    std::vector<Choix*> roles;
    std::vector<Tenu*> gestes;
    std::array<juce::TextButton*, 2> series {};
    juce::TextButton *reglerRoles = nullptr, *retour = nullptr;
    droz::ui::BoutonDrop* drop = nullptr;
    std::array<int, 4> axes { -1, -1, -1, -1 };
    bool choix_ = false;
};
