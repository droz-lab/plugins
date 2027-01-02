// Page Son : tout ce qui fait le son d'une piste. Le kick a sa propre vue (courbes, couches, phases, basse).
#pragma once

#include "Outils.h"

namespace ddm::ui
{
/** Potard relie au modele (pas a un parametre) : lit et ecrit une valeur du kit. */
class KnobModele : public droz::ui::Knob
{
public:
    KnobModele (Contexte& contexte, const juce::String& nom, const juce::String& aide, const juce::String& unite, double a, double b, double defaut, double milieu, int decimales,
                std::function<double (const Modele&, int)> lecture, std::function<void (Modele&, int, double)> ecriture)
        : droz::ui::Knob (nom, aide, unite), c (contexte), lire (std::move (lecture)), ecrire (std::move (ecriture))
    {
        slider.setRange (a, b, decimales == 0 ? 1.0 : decimales == 1 ? 0.1 : 0.01);
        slider.setNumDecimalPlacesToDisplay (decimales);
        if (milieu > a && milieu < b) // un milieu pose sur un bout donne une courbe infinie : l'arc du potard ne finit jamais
            slider.setSkewFactorFromMidPoint (milieu);
        slider.setDoubleClickReturnValue (true, defaut);
        slider.onValueChange = [this] { c.p.modifier ([this] (Modele& m) { ecrire (m, c.piste, slider.getValue()); }); };
    }
    void rafraichir()
    {
        if (! slider.isMouseButtonDown())
            slider.setValue (lire (c.m, c.piste), juce::dontSendNotification);
    }

private:
    Contexte& c;
    std::function<double (const Modele&, int)> lire;
    std::function<void (Modele&, int, double)> ecrire;
};

/** Le grand visuel : onde des couches, courbe a points par-dessus, basse derriere. Pour les autres sons : l'onde seule. */
class GrandVisuel : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum Vue { hauteur = 0, volume, harmoniques, drive };
    explicit GrandVisuel (Contexte& contexte) : c (contexte) {}

    Vue vue = hauteur;
    bool couches = true, somme = false, basse = true;
    void tic();
    void oublier() { empreinteVue = 0; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { survol = -1; repaint(); }
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    double ms = 400.0; // largeur de la fenetre
    void zoomer (double facteur) { ms = std::clamp (ms * facteur, 25.0, 2500.0); repaint(); }
    /** Pose un point de la courbe de hauteur a tant de demi-tons au-dessus de la queue ; les autres ne bougent pas. */
    static void poserHauteur (Kick& k, int point, float demiTons, float facteur);

private:
    bool estKick() const { return c.laPiste().machine == Machine::kick; }
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (1.0f).withTrimmedBottom (18.0f).withTrimmedTop (6.0f); }
    float xDe (double millis) const { return zone().getX() + (float) (millis / ms) * zone().getWidth(); }
    double tempsDe (float x) const { return (x - zone().getX()) / zone().getWidth() * ms; }
    const Courbe& courbe() const { return vue == volume ? c.laPiste().kick.volume : c.laPiste().kick.hauteur; }
    void changerCourbe (const std::function<void (Courbe&)>& f);
    double dureeCourbe() const; // ms couverts par la courbe
    double departCourbe() const; // decalage du corps, ms
    double queueHz() const;      // la hauteur ou le kick se pose, tonalite comprise
    juce::Point<float> placeDe (const Point& q) const;
    int pointSous (juce::Point<float> p) const;
    void trace (juce::Graphics& g, const std::vector<float>& x, double frequence, juce::Colour couleur, float epaisseur, float echelle) const;
    void peindreCourbe (juce::Graphics&);
    void peindreTemps (juce::Graphics&);
    float etendueJouee() const;
    /** Demi-tons montres du bas en haut : de la place au-dessus du depart, et rien ne bouge tant qu'on tient un point. */
    float demiTonsVus() const { return vue == volume ? 1.0f : point >= 0 && vusAuDepart > 0.0f ? vusAuDepart : std::max (6.0f, etendueJouee() * 1.2f); }
    float parValeur() const { return vue == volume ? 1.0f : etendueJouee() / demiTonsVus(); }
    float vusAuDepart = 0.0f;
    void peindreHarmoniques (juce::Graphics&);
    void peindreDrive (juce::Graphics&);
    juce::Rectangle<float> barre (int h) const;

    Contexte& c;
    uint64_t empreinteVue = 0;
    std::array<std::vector<float>, nbCouches> ondes;
    std::vector<float> total, basseVue, spectre;
    int point = -1, survol = -1, segment = -1;
    float courbureDepart = 0.0f;
    double msVus = 0.0, bpmVu = 0.0;
};

/** Une couche du kick : son onde a glisser, son decalage, sa phase, son niveau. */
class CarteCouche : public juce::Component, public juce::SettableTooltipClient
{
public:
    CarteCouche (Contexte&, Couche);
    void rafraichir();
    void majOnde();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    void changer (const std::function<void (ReglageCouche&)>& f);
    Contexte& c;
    const Couche couche;
    Onde onde;
    ReglageCouche depart;
    Defileur matiere; // la couche Matiere choisit parmi les matieres de base
    void menuMatiere();
    void voisine (int sens);
    Lettre muette { "M", fr ("Couche muette") };
    juce::Slider niveau { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
};

/** Hats et cymbales : qui coupe ce son, et ce que ce son coupe. */
class Exclusions : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Exclusions (Contexte& contexte) : c (contexte) { setRepaintsOnMouseActivity (true); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    struct Case { juce::Rectangle<int> r; int autre; bool coupeMoi, oui; };
    std::vector<Case> cases() const;
    static constexpr int titre = 70;
    Contexte& c;
};

/** Un pad sur deux macros de la piste ; le bouton au-dessus choisit les axes. */
class PadMacros : public droz::ui::PadXY
{
public:
    std::function<void()> onNeutre; // double-clic : les valeurs du son, pas celles du parametre
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (onNeutre && ! e.mods.isPopupMenu()) onNeutre(); }
};

class PageSon : public Page, public juce::FileDragAndDropTarget
{
public:
    void lacherPads();
    explicit PageSon (Contexte&);
    void rafraichir() override;
    void tic() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray& f) override;
    void filesDropped (const juce::StringArray& f, int, int) override;

private:
    void relier();
    void importer();
    void alignerPhases();
    bool kick() const { return c.laPiste().machine == Machine::kick; }

    Defileur choixPiste, choixSon;
    droz::ui::BoutonIcone biblio { droz::ui::BoutonIcone::Icone::bibliotheque }, de { droz::ui::BoutonIcone::Icone::de };
    juce::TextButton bProches { "Proches" };
    droz::ui::PointInfo infoMacros, infoBas;
    std::array<PadMacros, 2> pads;
    std::array<std::array<int, 4>, 2> padsRelies {}; // piste + 1, machine, axes
    std::array<juce::TextButton, 2> axes;
    void menuAxes (int pad);
    void accorderPads();
    void accorderGrille();
    juce::TextButton ecouter { fr ("Écouter") }, reglages { fr ("Piste") }, drozSnare { "Droz Snare" }, importe { "Importer" }, retireSample { "Retirer" }, aligner { "Aligner les phases" };
    juce::ComboBox variante;
    std::array<juce::TextButton, 4> vues;
    juce::TextButton voirCouches { "Couches" }, voirSomme { "Somme" }, voirBasse { "Basse" };
    GrandVisuel visuel;
    juce::TextButton zoomMoins { fr ("−") }, zoomPlus { "+" }, grille;
    Exclusions exclusions;
    bool cymbale() const { const int g = c.laPiste().groupe; return ! kick() && (g == droz::kit::gHats || g == droz::kit::gCymbales); }
    std::array<std::unique_ptr<CarteCouche>, nbCouches> cartes;
    std::array<std::unique_ptr<droz::ui::Knob>, nbMacros> macros;
    juce::ComboBox typeClick, typeDrive;
    juce::ToggleButton tonalite { fr ("La queue suit la tonalité") }, inverse { fr ("Phase inversée") };
    std::vector<std::unique_ptr<KnobModele>> knobsKick, knobsSample;
    // Le panneau du bas a deux faces : la matiere (sample, ou filtres du kick) et l'elan avant le coup
    // Le kick y range aussi ses six autres macros et ses pads.
    enum Face { matiereF = 0, elanF, plusF, padsF };
    juce::TextButton faceMatiere, faceElan, facePlus { "Transformer" }, facePads { "Pads XY" }, ecouterElan { fr ("Écouter") };
    int face = matiereF;
    juce::ComboBox typeElan, longueurElan, noteElan;
    std::vector<std::unique_ptr<KnobModele>> knobsElan; // niveau, timbre, creux, coups
    std::array<std::unique_ptr<droz::ui::Knob>, 4> mix; // niveau, pan, delai, reverb
    std::vector<std::unique_ptr<AttacheSlider>> liens; // apres les potards : detruites avant eux
    Onde ondeFantome, ondeComplete;
    uint64_t fantomeVu = 0;
    int pisteReliee = -1;
    Machine machineReliee = Machine::nb;
    std::unique_ptr<juce::FileChooser> choix;
    juce::Rectangle<int> rMacros, rSample, rMix, rForme, rFantome, rFantomeBas;
    int pisteFantome() const;
    // Les pistes liees a celle-ci (hors page Kick) : l'originale d'abord, puis ses autres variantes
    std::vector<int> famille() const;
    std::vector<int> liees;
    std::array<Onde, 3> ondesLiees;
    uint64_t lieesVues = 0;
    juce::Rectangle<int> rLiees;
    juce::Rectangle<int> ligneLiee (int k) const;
    void changerElan (const std::function<void (Elan&)>& f);

public:
    /** Montre la face "avant le coup" du panneau du bas. */
    void montrerElan (bool oui) { montrerFace (oui ? elanF : matiereF); }
    void montrerFace (int f) { face = f; rafraichir(); }

private:
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override { repaint (rLiees); }
    void mouseExit (const juce::MouseEvent&) override { repaint (rLiees); }
};
} // namespace ddm::ui
