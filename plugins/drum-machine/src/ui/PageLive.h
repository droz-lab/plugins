// La page Live : rien a regler, tout a jouer. Drop, memoires, gestes, macros et pads au choix (Live.h), pistes a couper.
#pragma once

#include "../Sequenceur.h"
#include "Outils.h"

#include <droz/bouton_drop.h>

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

class PageLive final : public Page, private juce::MultiTimer
{
public:
    explicit PageLive (Contexte&);
    ~PageLive() override { lacher(); }
    void rafraichir() override;
    void tic() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    /** Relache tout ce que la main tient (rolls, fill, solo, pads). */
    void lacher();

private:
    static constexpr int nbM = live::Montre::nbM, nbP = live::Montre::nbP;

    /** Un bouton qui agit tant qu'on le tient. */
    struct Tenir final : juce::TextButton
    {
        std::function<void (bool)> tenir;
        void buttonStateChanged() override
        {
            const bool b = isDown();
            if (b != std::exchange (tenu, b) && tenir)
                tenir (b);
        }
        bool tenu = false;
    };
    /** Une macro : son nom ouvre la liste, le potard la joue, ses cibles sont ecrites dessous. */
    struct Potard final : juce::Component
    {
        explicit Potard (PageLive& p);
        void paint (juce::Graphics&) override;
        void resized() override;
        void montrer (int macro);
        PageLive& page;
        juce::ComboBox choix;
        juce::Slider bouton { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        std::unique_ptr<AttacheSlider> lien;
        int macro = -1;
        float entendue = 0.0f;
    };
    struct Pad final : droz::ui::PadXY
    {
        std::function<void()> lache;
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
    /** Une piste : toucher la coupe, tenir la joue seule. */
    struct Tuile final : juce::Component, juce::SettableTooltipClient
    {
        Tuile (PageLive& p, int i) : page (p), piste (i) { setRepaintsOnMouseActivity (true); }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void tic();
        PageLive& page;
        const int piste;
        float niveau = 0.0f;
        bool seule = false, muette = false;
    };

    void timerCallback (int piste) override;
    void montrerPad (int k, int pad);
    void majPieces();
    void couper (std::initializer_list<live::Famille> familles);
    bool coupees (std::initializer_list<live::Famille> familles) const;
    void poser (juce::RangedAudioParameter* p, float v01);

    SeqProcessor& seq;
    droz::ui::BoutonDrop drop { "Drop" };
    Cran montee, respiration, intensite, rappel, bascule, portee;
    PadsMemoire memoires { seq };
    std::array<juce::TextButton, 3> gestes;
    juce::TextButton sansKick, sansHats, avant, neutre, ressort;
    droz::ui::BoutonIcone freeze { droz::ui::BoutonIcone::Icone::flocon, "Freeze" }, varier { droz::ui::BoutonIcone::Icone::de, "Varier" };
    std::unique_ptr<AttacheBouton> lienFreeze;
    Tenir fill, roll;
    std::array<std::unique_ptr<Potard>, (size_t) nbM> potards;
    std::array<juce::ComboBox, (size_t) nbP> choixPads;
    std::array<Pad, (size_t) nbP> pads;
    std::array<std::unique_ptr<PadRolls>, (size_t) nbP> padsRolls;
    std::array<int, (size_t) nbP> padMontre {};
    juce::ComboBox dropMacro, fillMacro;
    droz::ui::Curseur dropDose { couleurs::accent }, fillDose { couleurs::fill };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lienDropMacro, lienFillMacro;
    std::unique_ptr<AttacheSlider> lienDropDose, lienFillDose;
    std::array<std::unique_ptr<Tuile>, (size_t) nbPistes> tuiles;
    int dernierVarier = -1;
    juce::Rectangle<int> zDrop, zMem, zGestes, zMacros, zPads, zPistes;
};
} // namespace ddm::ui
