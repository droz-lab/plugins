// La page Live : rien a regler, tout a jouer. Ce qu'on pousse (drop, freeze, fill, roll, build), les memoires et ce qui
// invente, les macros et les pads au choix (Live.h), les groupes et les pistes a couper.
#pragma once

#include "../Sequenceur.h"
#include "Cartes.h"
#include "Outils.h"

namespace ddm::ui
{
/** Une rangee de cases, une seule allumee. */
class Cran final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Cran() { setRepaintsOnMouseActivity (true); }
    void regler (const juce::String& nom, int largeurNom, const juce::StringArray& textes, std::function<int()> lire, std::function<void (int)> ecrire, juce::Colour couleur = couleurs::accent);
    /** Relie a un parametre a choix (ou entier) : sa case 0 est sa plus petite valeur. */
    void relier (juce::RangedAudioParameter* p, const juce::String& nom, int largeurNom, const juce::StringArray& textes, juce::Colour couleur = couleurs::accent);
    void tic();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> rCase (int i) const;
    juce::String libelle;
    int large = 0, vu = -1;
    juce::StringArray cases;
    std::function<int()> lit;
    std::function<void (int)> ecrit;
    juce::Colour teinte;
};

/** Un reglage a crans : son nom, puis « ‹ valeur › ». Les fleches vont au cran d'a cote, le centre ouvre la liste. */
class Fleches final : public juce::Component
{
public:
    Fleches();
    /** ordre : les valeurs (reelles) du parametre dans l'ordre des fleches, avec leur nom. */
    void relier (juce::RangedAudioParameter* p, const juce::String& nom, int largeurNom, std::vector<std::pair<int, juce::String>> ordre, const juce::String& aide, juce::Colour couleur = couleurs::text);
    /** Sans parametre : une valeur d'ici. */
    void relier (std::function<int()> lire, std::function<void (int)> ecrire, const juce::String& nom, int largeurNom, std::vector<std::pair<int, juce::String>> ordre, const juce::String& aide, juce::Colour couleur = couleurs::text);
    void tic();
    void paint (juce::Graphics&) override;
    void resized() override { valeur.setBounds (getLocalBounds().withTrimmedLeft (large)); }

private:
    void aller (int rang);
    int rang() const;
    juce::String libelle;
    int large = 0, vu = -2;
    std::vector<std::pair<int, juce::String>> crans;
    std::function<int()> lit;
    std::function<void (int)> ecrit;
    Defileur valeur;
};

/** Un gros bouton de scene : son icone, son nom, sa couleur. Tenir : il agit tant qu'on appuie. */
class Pousse final : public juce::Button
{
public:
    using Dessin = std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour)>;
    Pousse (const char* nom, juce::Colour c, Dessin d, bool aTenir);
    std::function<void (bool)> tenir;
    /** Allume ; part : de 0 a 1, ce qui est rempli (la montee d'un drop) ; bat : il attend. */
    void etat (bool allume, float part = 1.0f, bool bat = false);
    void paintButton (juce::Graphics&, bool survol, bool appui) override;
    void buttonStateChanged() override;
    const bool aTenir;

private:
    juce::Colour teinte;
    Dessin dessin;
    bool tenu = false, on = false, attend = false;
    float rempli = 1.0f;
};

/** Le nom de la macro (ou du pad) a cette place ; un clic ouvre la bibliotheque de macros, chacune avec ce qu'elle fait. */
class ChoixMacro final : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum Sorte { macro, pad, macroOuRien };
    explicit ChoixMacro (Sorte s) : sorte (s) { setRepaintsOnMouseActivity (true); }
    std::function<void (int)> choisi; // -1 : rien
    void montrer (int rang);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    const Sorte sorte;
    int vu = -2;
};

class PageLive final : public Page, private juce::MultiTimer
{
public:
    explicit PageLive (Contexte&);
    ~PageLive() override { fenetreNom.deleteAndZero(); lacher(); }
    void rafraichir() override;
    void tic() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    /** Relache tout ce que la main tient (rolls, fill, solo, pads). */
    void lacher();
    /** Les macros et les pads montres, en une ligne ; le poser, le garder sous un nom (commun a toutes les Drum Machine). */
    juce::String layoutEnCours() const;
    void poserLayout (const juce::String& texte);
    bool garderLayout (const juce::String& nom);
    /** La bulle de la macro a cette place, comme sous la souris (captures). */
    void montrerBulle (int place) { bulle.montrer (potards[(size_t) place]->macro, potards[(size_t) place]->getBounds(), getLocalBounds()); }

private:
    static constexpr int nbM = live::Montre::nbM, nbP = live::Montre::nbP, nbGroupes = 4;

    /** Une macro : son nom ouvre la liste, le potard la joue, ce qu'elle bouge est ecrit dessous. */
    struct Potard final : juce::Component
    {
        explicit Potard (PageLive& p);
        void paint (juce::Graphics&) override;
        void resized() override;
        void montrer (int macro);
        PageLive& page;
        ChoixMacro choix { ChoixMacro::macro };
        juce::Slider bouton { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        std::unique_ptr<AttacheSlider> lien;
        int macro = -1;
        float entendue = 0.0f;
    };
    struct Pad final : droz::ui::PadXY
    {
        std::function<void()> lache, prend;
        std::array<float, 2> avant {};
        void mouseDown (const juce::MouseEvent& e) override { if (prend) prend(); PadXY::mouseDown (e); }
        void mouseUp (const juce::MouseEvent& e) override { PadXY::mouseUp (e); if (lache) lache(); }
    };
    /** Le pad des rolls : le hat roule tant qu'on le tient. */
    struct PadRolls final : juce::Component, juce::SettableTooltipClient
    {
        explicit PadRolls (SeqProcessor& s) : seq (s) {}
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); }
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override { lacher(); }
        void lacher();
        SeqProcessor& seq;
        bool tenu = false;
    };
    /** Une piste, ou un groupe entier : toucher la coupe, tenir la joue seule. */
    struct Tuile final : juce::Component, juce::SettableTooltipClient
    {
        Tuile (PageLive& p, int i, bool g) : page (p), numero (i), groupe (g) { setRepaintsOnMouseActivity (true); }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void tic();
        std::vector<int> pistes() const;
        PageLive& page;
        const int numero;
        const bool groupe;
        float niveau = 0.0f;
        bool seule = false, muette = false;
    };

    /** Ou on en est : les 4 mesures du cycle, le pas qui joue, l'arc. Toucher une mesure la coupe ou la rend. */
    struct Reperage final : juce::Component, juce::SettableTooltipClient
    {
        explicit Reperage (SeqProcessor& s) : seq (s) { setRepaintsOnMouseActivity (true); }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void tic();
        juce::Rectangle<int> mesure (int i) const { const int w = (getWidth() - 18) / 4; return { i * (w + 6), 0, w, getHeight() - 24 }; }
        SeqProcessor& seq;
        int64_t vu = -1;
    };
    /** Sous la souris, ce que bouge une macro. */
    struct Bulle final : juce::Component
    {
        Bulle() { setInterceptsMouseClicks (false, false); }
        void paint (juce::Graphics&) override;
        void montrer (int macro, juce::Rectangle<int> potard, juce::Rectangle<int> dans);
        int macro = -1;
    };
    void timerCallback (int tuile) override;
    Tuile& tuile (int rang) { return rang < nbPistes ? *tuiles[(size_t) rang] : *groupes[(size_t) (rang - nbPistes)]; }
    void montrerPad (int k, int pad);
    void poser (juce::RangedAudioParameter* p, float v01);
    void inventer (PluginProcessor::Geste g);
    void relierEtapes();
    void menuLayouts();
    void nommerLayout();

    SeqProcessor& seq;
    Pousse drop, freeze, fill, roll, build;
    Fleches montee, respiration, intensite, longueurFreeze, chemin, etape, rouleur, nbRolls;
    int cheminVu = -1;
    droz::ui::BoutonIcone layouts { droz::ui::BoutonIcone::Icone::bibliotheque, "Layouts" };
    Rangement rangement { "layouts.xml" };
    juce::Component::SafePointer<juce::AlertWindow> fenetreNom;
    std::array<droz::reperes::BoutonRepere, 3> gestes;
    droz::ui::BoutonIcone varier { droz::ui::BoutonIcone::Icone::de, "Varier" }, biblio { droz::ui::BoutonIcone::Icone::bibliotheque, fr ("Bibliothèque") };
    droz::reperes::BoutonRepere avant { droz::reperes::Repere::avant, "Avant" }, ressort { droz::reperes::Repere::ressort, "Ressort" };
    Cran portee, bascule, reprendre;
    PadsMemoire memoires { seq };
    juce::TextButton neutre;
    std::array<std::unique_ptr<Potard>, (size_t) nbM> potards;
    std::array<std::unique_ptr<ChoixMacro>, (size_t) nbP> choixPads;
    std::array<Pad, (size_t) nbP> pads;
    std::array<std::unique_ptr<PadRolls>, (size_t) nbP> padsRolls;
    std::array<int, (size_t) nbP> padMontre {};
    live::Montre montreVu;
    ChoixMacro dropMacro { ChoixMacro::macroOuRien }, fillMacro { ChoixMacro::macroOuRien };
    droz::ui::Curseur dropDose { couleurs::accent }, fillDose { couleurs::fill };
    std::unique_ptr<AttacheSlider> lienDropDose, lienFillDose;
    std::array<std::unique_ptr<Tuile>, (size_t) nbPistes> tuiles;
    std::array<std::unique_ptr<Tuile>, (size_t) nbGroupes> groupes;
    Reperage reperage { seq };
    Bulle bulle;
    droz::ui::Curseur evolution { couleurs::evolution }, ornements { couleurs::variation }, intensiteVisee { couleurs::accent };
    std::unique_ptr<AttacheSlider> lienEvolution, lienOrnements, lienIntensite;
    juce::TextButton garder, revenir;
    juce::Rectangle<int> zVisu;
    juce::Rectangle<int> zPousser, zMem, zMacros, zPads, zPistes;
};
} // namespace ddm::ui
