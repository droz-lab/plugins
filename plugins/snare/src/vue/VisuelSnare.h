// Droz Snare : le grand visuel central.
//   Onglet Son : forme d'onde du resultat (master compris), trait de chaque layer, zones et fondus, tete de lecture.
//   Onglets Volume / Pitch / Filtre : editeur d'enveloppe du layer choisi, sa forme d'onde en fond.
#pragma once

#include "vue/Commun.h"

namespace snare::vue
{
class VisuelSnare : public droz::ui::Visual,
                    public juce::FileDragAndDropTarget,
                    public juce::DragAndDropTarget,
                    public juce::SettableTooltipClient
{
public:
    explicit VisuelSnare (Contexte& c);

    enum Onglet { son = 0, volume, pitch, filtre, master };
    bool estVolume() const { return mode == volume || mode == master; } // Master env : meme echelle que Volume
    void setOnglet (int o);
    int onglet() const { return mode; }

    // Outils de l'editeur d'enveloppe (barre au-dessus du visuel)
    void appliquerForme (int forme);
    juce::StringArray nomsFormes() const;
    void copier();
    void coller();
    bool peutColler() const;
    bool aimant = true;          // pitch : demi-tons entiers
    bool logPitch = true;        // pitch de SYNTH : echelle logarithmique
    bool lier = false;           // Longueur : etire les trois enveloppes ensemble
    bool crayon = false;         // Volume / Pitch / Filtre : dessiner la courbe a main levee (touche B)
    std::function<void()> crayonChange; // pour le bouton Crayon de la barre d'outils
    void debutEtirement();
    void etirer (float facteur); // depuis le debut d'etirement
    void finEtirement();
    void phaseIci();             // SYNTH : verrou de phase sur le point choisi
    void suitLaNote();           // SYNTH : ce point suit la note (keytrack)
    int pointChoisi() const { return choisi; }
    void montrerTout();
    /** Position a l'ecran du point i de l'enveloppe affichee (tests). */
    juce::Point<float> positionPoint (int i) const;
    /** Axe du temps logarithmique (les premieres ms en grand) ou lineaire. */
    void setLogTemps (bool oui);
    bool logTemps() const { return vue.log; }
    /** Suppr dans un onglet d'enveloppe : retire les points choisis (garde au moins un point). */
    bool supprimerSelection();

    void draw (juce::Graphics& g, juce::Rectangle<float> area, double seconds) override;

    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseExit (const juce::MouseEvent&) override;

    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray& fichiers, int x, int y) override;
    bool isInterestedInDragSource (const SourceDetails& d) override;
    void itemDropped (const SourceDetails& d) override;

    std::function<void()> geste; // appele en fin de geste qui a change le son (ecoute auto)

private:
    // geometrie
    juce::Rectangle<float> zoneCourbe() const;
    juce::Rectangle<float> zoneRegle() const;     // bandeau du haut : la regle, qui sert a naviguer
    juce::Rectangle<float> zoneEtiquettes() const;
    juce::Rectangle<float> zoneLecture() const;   // "Defilement : ..." en haut a droite

    // onglet Son
    void dessinerSon (juce::Graphics& g, juce::Rectangle<float> a, const ResultatApercu* r);
    void dessinerParts (juce::Graphics& g, juce::Rectangle<float> a);
    void dessinerLibre (juce::Graphics& g, juce::Rectangle<float> a);
    struct Etendue
    {
        bool ok = false;
        float debut = 0.0f, fin = 0.0f, fadeIn = 0.0f, fadeOut = 0.0f;
    };
    Etendue etendueLayer (int k) const;
    Role zoneEn (float tMs) const;
    /** En mode Parts, un layer qui a un role joue dans sa partie : on regle les fondus croises, pas ses fondus. */
    bool fondusPropres (int k) const;
    /** Somme (gris, detail) puis chaque layer en contour de sa couleur ; le layer choisi rempli, par-dessus.
        attenue : onglets d'enveloppe, les traces restent en fond derriere la courbe. */
    void dessinerTraces (juce::Graphics& g, juce::Rectangle<float> a, const ResultatApercu& r, bool attenue);

    // onglets d'enveloppe
    void dessinerEnveloppe (juce::Graphics& g, juce::Rectangle<float> a, const ResultatApercu* r);
    struct Axe
    {
        float lo = 0.0f, hi = 1.0f;
        bool log = false;
    };
    Axe axe() const;
    float yDe (float v, juce::Rectangle<float> a) const;
    float vDe (float y, juce::Rectangle<float> a) const;
    juce::String texteValeur (float v) const;
    float arrondir (float v) const;
    const Enveloppe& env() const;
    int pointSous (juce::Point<float> p) const;
    int segmentSous (juce::Point<float> p) const;
    float uDe (float v) const;                    // valeur -> hauteur 0..1 sur l'axe
    float vDeU (float u) const;
    bool choisiPt (int i) const { return i >= 0 && i < 32 && (selection >> i & 1u) != 0; }
    void modifierEnv (const std::function<void (Enveloppe&)>& f);

    // gestes
    enum class Geste { aucun, frontiere, fondu, defil, deplacer, bord, finAvec, debut, fadeIn, fadeOut, courbeIn, courbeOut, point, courbe,
                       glisserVue, nav, rectangle, crayonTrait };
    std::vector<juce::Point<float>> trait;           // crayon : (temps ms, valeur) dans l'ordre du geste
    int sensFrontiere = 0;                           // Parts : 0 pas encore choisi, 1 deplacer, 2 epaisseur du fondu
    void appliquerTrait();
    Geste geste_ = Geste::aucun;
    int gesteIndex = 0;
    juce::String gesteParam;
    float valeurDepart = 0.0f, tDepart = 0.0f;
    int defilDepart = 0;
    bool aChange = false;
    void debutParam (const juce::String& id);
    void reglerParam (float v);
    void finParam();
    Geste gesteSous (juce::Point<float> p, const juce::ModifierKeys& m, int& index) const;

    Contexte& ctx;
    int mode = son;
    VueTemps vue, vueDepart;
    int choisi = -1, survol = -1, survolSeg = -1;
    std::uint32_t selection = 0, selectionDepart = 0; // points choisis (enveloppe), un bit par point
    Enveloppe base;                                   // enveloppe au debut d'un deplacement de groupe
    std::uint32_t selectionGeste = 0, ecrases = 0;
    int verrouGeste = -1;                             // verrou de phase de SYNTH au debut du deplacement    // pendant ce deplacement : points bouges et points ecrases (indices de base)
    juce::Rectangle<float> cadre;                     // selection au rectangle
    float hautFondu = 0.0f, finDepart = 0.0f;         // coins bas des fondus : le haut reste en place
    float fondusDepart[2] {};                         // bord droit : fondus d'entree et de sortie au debut du geste
    juce::Point<float> souris { -1.0f, -1.0f };
    Enveloppe etirementBase[3], etirementMaster;
    static Enveloppe pressePapier;
    static int pressePapierType;
    std::shared_ptr<const ResultatApercu> dernier;
    juce::Rectangle<float> rectDe[3], rectVerrou[3];
};
} // namespace snare::vue
