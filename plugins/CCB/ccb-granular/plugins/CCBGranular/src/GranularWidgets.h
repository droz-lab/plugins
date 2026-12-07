#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "ui/CCBComponents.h"
#include "ui/CCBLookAndFeel.h"

namespace ccbgran
{

/** Couleurs propres a CCB Granular (prises dans la palette CCB). */
namespace palette
{
    inline juce::Colour lane (int i)
    {
        return i == 0 ? ccb::colours::cyan : (i == 1 ? ccb::colours::magenta : ccb::colours::amber);
    }
    /** Teinte des grains transposes / colores (decalee de la couleur de lane). */
    inline juce::Colour laneAlt (int i)
    {
        return i == 0 ? ccb::colours::fogBlue : (i == 1 ? ccb::colours::coralWarm : juce::Colour (0xffffe2a8));
    }
    inline const juce::Colour global = ccb::colours::frost;
    inline const juce::Colour filter = ccb::colours::violet;
}

/** Potard avec sa valeur (au-dessus) et son libelle (dessous), toujours visibles. */
class ParamKnob : public juce::Component
{
public:
    ParamKnob (juce::AudioProcessorValueTreeState&, const juce::String& paramID, const juce::String& label,
               const juce::String& tooltip, juce::Colour accent, bool bipolar = false);

    void paint (juce::Graphics&) override;
    void resized() override;

    ccb::CCBFineSlider slider;
    /** Texte de valeur propre (vide = texte du parametre). */
    std::function<juce::String()> textOverride;

private:
    juce::RangedAudioParameter* param;
    juce::String label;
    juce::Colour accent;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

/** Curseur horizontal compact : libelle a gauche, valeur a droite. */
class ParamSlider : public juce::Component
{
public:
    ParamSlider (juce::AudioProcessorValueTreeState&, const juce::String& paramID, const juce::String& label,
                 const juce::String& tooltip, juce::Colour accent, int labelWidth, int valueWidth);

    void paint (juce::Graphics&) override;
    void resized() override;

    ccb::CCBFineSlider slider;

private:
    juce::RangedAudioParameter* param;
    juce::String label;
    juce::Colour accent;
    int labelW, valueW;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

/** Nombre reglable a la souris (glisser vertical, molette, double-clic = defaut). */
class ParamNumber : public juce::Component, public juce::SettableTooltipClient
{
public:
    ParamNumber (juce::AudioProcessorValueTreeState&, const juce::String& paramID, const juce::String& label,
                 const juce::String& tooltip, juce::Colour accent, std::function<juce::String (float)> format = {});

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

private:
    juce::RangedAudioParameter* param;
    juce::String label;
    juce::Colour accent;
    std::function<juce::String (float)> format;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    float value = 0.0f, dragStart = 0.0f;
    bool dragging = false;
};

/** Bouton a deux etats ecrits (ex. "Nuage" / "Synchrone"), toujours allume. */
class ParamTwoState : public juce::TextButton
{
public:
    ParamTwoState (juce::AudioProcessorValueTreeState&, const juce::String& paramID,
                   const juce::String& textOn, const juce::String& textOff,
                   const juce::String& tooltip, juce::Colour accent);

private:
    std::unique_ptr<juce::ParameterAttachment> attachment;
    juce::String onText, offText;
    bool isOn = true;
};

/** Mini clavier de 12 notes : montre la gamme (tonique en vert), un clic
    ajoute / retire une note et passe la gamme en "Perso". */
class ScaleKeys : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    explicit ScaleKeys (juce::AudioProcessorValueTreeState&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override { repaint(); }
    int keyAt (juce::Point<float>) const;
    juce::Rectangle<float> keyRect (int note) const;

    juce::AudioProcessorValueTreeState& state;
    juce::RangedAudioParameter *root, *type, *mask;
};

/** Tout petit potard sans texte (la valeur s'affiche en bulle pendant le reglage). */
class MiniKnob : public juce::Component
{
public:
    MiniKnob (juce::AudioProcessorValueTreeState&, const juce::String& paramID, const juce::String& tooltip,
              juce::Colour accent, bool bipolar = false);
    void resized() override { slider.setBounds (getLocalBounds()); }
    void paint (juce::Graphics&) override;
    ccb::CCBFineSlider slider;

private:
    juce::Colour colour;
    bool isBipolar = false;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

/** Le potard Tonal, mis en avant : bipolaire, a gauche les transitoires seules
    (orange), a droite le tonal seul (couleur de la lane), au centre l'original.
    Halo qui grandit avec le reglage, valeur en clair dessous. */
class TonalKnob : public juce::Component
{
public:
    TonalKnob (juce::AudioProcessorValueTreeState&, const juce::String& paramID, juce::Colour laneColour);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    /** Pendant le calcul des couches, la valeur laisse la place a "calcul...". */
    std::function<bool()> isBusy;
    ccb::CCBFineSlider slider;

private:
    juce::RangedAudioParameter* param;
    juce::Colour colour;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

/** Filtre de lane en miniature : coupe-bas et coupe-haut (deux noeuds a tirer
    horizontalement, double-clic = grand ouvert), courbe ecrasee, sans spectre. */
class LaneFilterMini : public juce::Component, public juce::SettableTooltipClient
{
public:
    LaneFilterMini (juce::AudioProcessorValueTreeState&, const juce::String& lowCutID, const juce::String& highCutID,
                    juce::Colour accent);
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    float xOf (float hz) const;
    float hzOf (float x) const;
    int nodeAt (juce::Point<float>) const;
    juce::RangedAudioParameter *low, *high;
    std::unique_ptr<juce::ParameterAttachment> lowAtt, highAtt;
    juce::Colour accent;
    int hover = -1, dragging = -1;
};

/** Gestionnaire de presets : precedent / nom (menu) / suivant, Sauver, Sauver sous. */
class PresetBar : public juce::Component
{
public:
    PresetBar (std::function<juce::String()> name, std::function<juce::Array<juce::File>()> list,
               std::function<void (const juce::File&)> load, std::function<bool (const juce::File&)> save,
               std::function<void (int)> step, std::function<juce::File()> current, std::function<juce::File()> folder);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh() { nameButton.setButtonText (getName()); repaint(); }

private:
    void showMenu();
    void saveAs();
    std::function<juce::String()> getName;
    std::function<juce::Array<juce::File>()> getList;
    std::function<void (const juce::File&)> load;
    std::function<bool (const juce::File&)> save;
    std::function<void (int)> step;
    std::function<juce::File()> current, folder;
    juce::TextButton prev { juce::CharPointer_UTF8 ("\xe2\x97\x82") }, next { juce::CharPointer_UTF8 ("\xe2\x96\xb8") },
                     nameButton, saveButton { "Sauver" }, saveAsButton { "Sauver sous" };
    std::unique_ptr<juce::FileChooser> chooser;
};

/** Ecrit un parametre depuis l'interface, en geste complet (automation). */
void setParam (juce::RangedAudioParameter*, float realValue);

} // namespace ccbgran
