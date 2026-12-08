// Le break : la forme d'onde du fill rendu (chaine master comprise), recalculee en fond a chaque changement
// (fill, reglages d'un son, effets, tempo). Chaque coup est une pastille posee sur l'onde, dans la couleur de sa
// lane ; l'onde prend la couleur du son qui joue. On y edite le fill a la main :
//   glisser une pastille a gauche / droite : la deplacer (sur la grille) ; la lacher sur une autre : les intervertir ;
//   Ctrl (Cmd) pendant le glisser, meme en cours de route : la copier ("+" a cote) ; Ctrl (Cmd) + D : copie du coup
//   choisi sur le pas libre suivant ; glisser en haut / bas : nombre de ratchets (1 a 4) ; Maj + clic : ratchet
//   suivant ; Alt + glisser : velocite ; double-clic sur une pastille : la retirer ; ailleurs : ajouter un coup ;
//   clic droit : menu (son, ratchet, ghost, ecouter, retirer) ; une lane lachee sur le break y ajoute un coup.
//   Jamais deux coups sur le meme pas : ajout, copie et depot sur un pas pris sont refuses.
// En bas, quatre courbes par pas a redessiner (accents, pitch, tightness, Haas), avec un de chacune ; un pas qui
// porte un ratchet se divise en autant de sous-pas.
#pragma once

#include "../PluginProcessor.h"
#include "Commun.h"

namespace pf::ui
{
/** Rendu du fill courant dans un fil a part (l'interface ne bloque jamais). */
class RenduBreak final : private juce::Thread
{
public:
    explicit RenduBreak (PluginProcessor& p);
    ~RenduBreak() override;

    /** Demande un nouveau rendu (le plus recent gagne). */
    void demander();
    /** Vrai si un nouveau rendu est arrive depuis le dernier appel ; le copie dans `audio`. */
    bool recuperer (juce::AudioBuffer<float>& audio, double& sr);
    bool enCours() const { return travail.load() || demande.load(); }

private:
    void run() override;
    PluginProcessor& proc;
    std::atomic<bool> demande { false }, travail { false };
    juce::CriticalSection verrou;
    juce::AudioBuffer<float> resultat;
    double srResultat = 48000.0;
    bool nouveau = false;
};

class VueBreak final : public pf::look::Visual, public juce::SettableTooltipClient, public juce::DragAndDropTarget
{
public:
    VueBreak (PluginProcessor& p, Selection& s);

    void draw (juce::Graphics& g, juce::Rectangle<float> zone, double secondes) override;
    void resized() override;

    void mouseMove (const juce::MouseEvent& e) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    bool keyPressed (const juce::KeyPress& k) override;
    /** Copie le coup choisi sur le pas libre suivant (Ctrl / Cmd + D). */
    void dupliquer();

    bool isInterestedInDragSource (const SourceDetails& d) override;
    void itemDragMove (const SourceDetails& d) override;
    void itemDragExit (const SourceDetails& d) override;
    void itemDropped (const SourceDetails& d) override;

    /** A appeler regulierement (minuterie de l'editeur) : relance le rendu si quelque chose a change. */
    void surveiller (int versionPool);

    std::function<void()> fillModifie;
    std::function<void (const juce::String&)> message;
    std::vector<int> lanes; // sons du fill, une couleur par lane

private:
    juce::Rectangle<float> zoneOnde() const;
    juce::Rectangle<float> zoneCourbes() const;
    juce::Rectangle<float> zoneCourbe (int k) const;
    juce::Rectangle<float> boutonDe (int k) const;
    /** Nombre de sous-pas du pas `i` (le plus grand ratchet qui y part) ; 1 sans ratchet. */
    int sousPas (const Fill& f, int i) const;
    float valeurCourbe (const Fill& f, int k, int i, int sous) const;
    void dessinerCourbe (juce::Graphics& g, const Fill& f, int k);
    void ajouterCoup (int son, int tic);
    juce::Rectangle<float> rectCoup (const Fill& f, int i) const;
    float xDeTic (double tic) const;
    int ticDeX (float x, const Fill& f) const;
    int coupSous (juce::Point<float> p) const;
    int laneDe (int son) const;
    juce::Colour couleurSon (int son) const;
    bool editable() const;
    void editerCourbe (const juce::MouseEvent& e);
    void menuCoup (int i);
    void appliquer (const Fill& f, bool historique);
    void calculerOnde();

    PluginProcessor& proc;
    Selection& selection;
    RenduBreak rendu;
    juce::AudioBuffer<float> audio;
    double srAudio = 48000.0;
    std::vector<float> mi, ma;
    std::vector<juce::Colour> teintes; // couleur de chaque colonne de l'onde
    std::uint64_t empreinte = 0;
    int attente = 0;

    std::unique_ptr<Fill> edition;
    int coupGlisse = -1, survol = -1;
    enum class Geste { rien, choix, deplacer, velocite, ratchet, courbe } geste = Geste::rien;
    float velDepart = 0.0f;
    int ratchetDepart = 1;
    int ticDepart = 0, ticCible = 0, courbeEditee = 0, ticDepot = -1, survolDe = -1;
    bool copie = false;
    static constexpr int nbCourbes = 4;
    static constexpr float hauteurCourbe = 26.0f, ecartCourbe = 4.0f, hauteurPastille = 14.0f;
};
} // namespace pf::ui
