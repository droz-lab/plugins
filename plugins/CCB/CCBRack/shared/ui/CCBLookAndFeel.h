#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace ccb
{

/** Palette CCB : nuit, ecran fatigue, deux neons utilises avec parcimonie.
    Aucune couleur ne s'ecrit en dur ailleurs que dans ce fichier. */
namespace colours
{
    inline const juce::Colour background { 0xff090a0e };
    inline const juce::Colour panel      { 0xff11131a };
    inline const juce::Colour panelEdge  { 0xff232836 };
    inline const juce::Colour line       { 0xff2b3040 };
    inline const juce::Colour text       { 0xffd4dae3 };
    inline const juce::Colour dim        { 0xff6c7486 };
    inline const juce::Colour cyan       { 0xff3ff3e8 };
    inline const juce::Colour magenta    { 0xffff3fa4 };
    inline const juce::Colour ember      { 0xffff5a2c };   // accent de CCB Distortion (orange-rouge neon)
    inline const juce::Colour amber      { 0xffffb23f };   // accent de CCB Comp
    inline const juce::Colour amberDeep  { 0xffff7a1f };
    /** Vert phosphore (vieux moniteur) : accent de CCB Noise. */
    inline const juce::Colour phosphor   { 0xff5dff8f };
    /** Corail / rose neon : accent de CCB Delay (et sa teinte chaude / froide). */
    inline const juce::Colour coral      { 0xffff5f7e };
    inline const juce::Colour coralWarm  { 0xffff8a4c };
    inline const juce::Colour coralThin  { 0xffc9b8ff };
    /** Blanc electrique et franges RVB (ecran qui glitche) : accent de CCB Crush. */
    inline const juce::Colour electric   { 0xffeaf4ff };
    inline const juce::Colour fringeRed  { 0xffff2e63 };
    inline const juce::Colour fringeBlue { 0xff2ec8ff };
    // Accents propres a chaque plugin (meme luminosite neon que cyan / magenta)
    inline const juce::Colour violet     { 0xffb45cff };   // CCB Filter
    inline const juce::Colour acid       { 0xff9dff5c };   // CCB Filter, mode Diode / analyseur
    /** Bleu pale neon (une lumiere dans le brouillard), bleu nuit et givre : CCB Reverb. */
    inline const juce::Colour fogBlue    { 0xff8ccaff };
    inline const juce::Colour nightBlue  { 0xff2c3f9a };
    inline const juce::Colour frost      { 0xffe2f3ff };
}

/** Mesures de reference (grille de 4 px). L'interface est dessinee a une
    taille de base puis mise a l'echelle d'un bloc. */
namespace metrics
{
    constexpr float stroke = 3.0f;
    constexpr float corner = 4.0f;
}

/** Direction artistique commune a tous les plugins CCB.
    Potards, boutons, curseurs, info-bulles, panneaux et fond texture. */
class CCBLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CCBLookAndFeel();

    /** Police des titres et libelles (Chakra Petch, SIL OFL). */
    static juce::Font titleFont (float height);
    /** Police des valeurs et textes (Share Tech Mono, SIL OFL). */
    static juce::Font monoFont (float height);
    /** Majuscules, y compris les lettres accentuees (toUpperCase depend de la
        langue du systeme et laisse parfois "é" en minuscule). */
    static juce::String upper (const juce::String& s);

    // --- Briques de dessin reutilisables ---------------------------------
    /** Fond sombre, grain, lignes de balayage et vignettage. */
    static void drawBackground (juce::Graphics& g, juce::Rectangle<float> area);
    /** Cadre de section avec son titre. */
    static void drawPanel (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& title,
                           juce::Colour accent);
    /** Trait avec halo neon (plusieurs passes transparentes). */
    static void strokeGlow (juce::Graphics& g, const juce::Path& p, juce::Colour c, float width, float glow);

    // --- LookAndFeel ---------------------------------------------------------
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float min, float max,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& text, juce::Point<int> pos,
                                           juce::Rectangle<int> parentArea) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;

private:
    static juce::Image& grain();
};

} // namespace ccb
