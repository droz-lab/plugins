// Controles graphiques relies aux parametres (APVTS) : potard en arc facon CCB (couleur au choix), rail horizontal,
// pad XY a deux parametres, selecteur en segments. Ils servent a varier les formes et les couleurs : jamais une
// rangee de potards identiques.
#pragma once

#include "Commun.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace pf::ui
{
/** Trace lumineux facon CCB : halo large et pale, puis trait net. */
void traitNeon (juce::Graphics& g, const juce::Path& p, juce::Colour c, float epaisseur, float halo);

/** Potard en arc (skin CCB : graduations, arc neon, corps sombre, aiguille), libelle dessous, valeur au survol. */
class Arc final : public juce::Component
{
public:
    Arc (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& libelle, const juce::String& aide, juce::Colour c,
         bool bipolaire = false);
    void paint (juce::Graphics& g) override;
    void resized() override;

    class Bouton final : public juce::Slider
    {
    public:
        Bouton() : juce::Slider (RotaryHorizontalVerticalDrag, NoTextBox) {}
        void paint (juce::Graphics& g) override;
        /** Valeurs entieres (pitch du kit en demi-tons) ; Shift tenu = reglage fin, sans arrondi. */
        double snapValue (double v, DragMode m) override
        {
            if (entiers && m != notDragging && ! juce::ModifierKeys::currentModifiers.isShiftDown())
                return std::round (v);
            return v;
        }
        juce::Colour teinte;
        bool bipolaire = false, entiers = false;
    };
    Bouton bouton;

private:
    juce::String libelle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attache;
};

/** Rail horizontal : une ligne lumineuse et un curseur, libelle a gauche, valeur a droite. */
class Rail final : public juce::Component
{
public:
    Rail (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& libelle, const juce::String& aide, juce::Colour c);
    void resized() override { glissiere.setBounds (getLocalBounds().withTrimmedLeft (78).withTrimmedRight (52)); }
    void paint (juce::Graphics& g) override;

    class Glissiere final : public juce::Slider
    {
    public:
        Glissiere() : juce::Slider (LinearHorizontal, NoTextBox) {}
        void paint (juce::Graphics& g) override;
        juce::Colour teinte;
    };
    Glissiere glissiere;

private:
    juce::String libelle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attache;
};

/** Pad XY : deux parametres (gauche / droite, bas / haut), un point qu'on attrape n'importe ou. */
class PadXY final : public juce::Component, public juce::SettableTooltipClient
{
public:
    PadXY (juce::AudioProcessorValueTreeState& s, const char* idX, const char* idY, const juce::String& nomX, const juce::String& nomY,
           juce::Colour c);
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

private:
    juce::Rectangle<float> zone() const { return getLocalBounds().toFloat().reduced (10.0f, 10.0f).withTrimmedBottom (8.0f).withTrimmedLeft (8.0f); }
    juce::RangedAudioParameter *px, *py;
    std::unique_ptr<juce::ParameterAttachment> ax, ay;
    juce::String nomX, nomY;
    juce::Colour teinte;
    bool glisse = false;
    std::vector<juce::Point<float>> trace;
};

/** Selecteur en segments pour un parametre a choix : chaque choix est une case, la case allumee est pleine. */
class Segments final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Segments (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& libelle, const juce::String& aide, juce::Colour c,
              juce::StringArray textes = {});
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    juce::Rectangle<int> cases() const { return getLocalBounds().withTrimmedTop (libelle.isEmpty() ? 0 : 14); }
    juce::RangedAudioParameter* p;
    std::unique_ptr<juce::ParameterAttachment> a;
    juce::String libelle;
    juce::StringArray textes;
    juce::Colour teinte;
    int choix = 0, decalage = 0; // decalage : premiere valeur d'un parametre entier
};
} // namespace pf::ui
