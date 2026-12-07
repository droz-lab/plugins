#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include <functional>

namespace ccb
{

/** Curseur JUCE avec reglage fin : Maj + glisser = 5 fois plus precis
    (le changement se fait en cours de geste, sans saut). */
class CCBFineSlider : public juce::Slider
{
public:
    static constexpr int normalSensitivity = 220, fineSensitivity = 1100;
    void mouseDown (const juce::MouseEvent& e) override { applyFine (e); juce::Slider::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override { applyFine (e); juce::Slider::mouseDrag (e); }

private:
    void applyFine (const juce::MouseEvent& e)
    {
        setMouseDragSensitivity (e.mods.isShiftDown() ? fineSensitivity : normalSensitivity);
    }
};

/** Potard CCB relie a un parametre.
    Libelle sous le potard ; au survol ou pendant le reglage, la valeur
    s'affiche a sa place, en neon. Double-clic = valeur par defaut.
    Peut aussi etre un curseur horizontal (Style::linear). */
class CCBKnob : public juce::Component
{
public:
    enum class Style { rotary, linear };

    CCBKnob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
             const juce::String& label, const juce::String& tooltip,
             juce::Colour accent = colours::cyan, bool bipolar = false, Style style = Style::rotary);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    /** Grise : le potard reste visible (sa valeur est conservee) mais s'eteint. */
    void enablementChanged() override { setAlpha (isEnabled() ? 1.0f : 0.32f); repaint(); }

    CCBFineSlider slider;

    /** Parametre pilote (CCB Rack : cible des LFO). */
    juce::RangedAudioParameter* getParameter() const noexcept { return param; }
    bool isRotary() const noexcept { return style == Style::rotary; }
    /** Taille du libelle et de la valeur (potards serres cote a cote). */
    void setTextSizes (float labelSize, float valueSize) { labelFont = labelSize; valueFont = valueSize; repaint(); }

private:
    juce::String valueText() const;

    juce::RangedAudioParameter* param = nullptr;
    juce::String label;
    juce::Colour accent;
    Style style;
    float labelFont = 12.5f, valueFont = 16.0f;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBKnob)
};

/** Bouton marche / arret relie a un parametre booleen. */
class CCBToggle : public juce::TextButton
{
public:
    CCBToggle (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
               const juce::String& buttonText, const juce::String& tooltip, juce::Colour accent = colours::cyan);

    void enablementChanged() override { setAlpha (isEnabled() ? 1.0f : 0.32f); juce::TextButton::enablementChanged(); }

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

/** Selecteur a segments relie a un parametre a choix (vitesse, suréchantillonnage...). */
class CCBChoice : public juce::Component
{
public:
    CCBChoice (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
               const juce::String& label, const juce::StringArray& segmentNames,
               const juce::String& tooltip, juce::Colour accent = colours::cyan);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void select (int index);

    juce::String label;
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBChoice)
};

/** Selecteur compact pour un parametre a choix avec beaucoup de valeurs
    (type de bruit...). Fleches gauche / droite pour passer au suivant,
    clic sur le nom pour la liste complete, molette pour defiler. */
class CCBSelector : public juce::Component, public juce::SettableTooltipClient
{
public:
    CCBSelector (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                 const juce::String& label, const juce::String& tooltip, juce::Colour accent = colours::cyan);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    int getIndex() const noexcept { return index; }
    std::function<void (int)> onChange;

private:
    juce::Rectangle<float> boxArea() const;
    void step (int delta);
    void choose (int newIndex);

    juce::String label;
    juce::Colour accent;
    juce::StringArray names;
    int index = 0;
    std::unique_ptr<juce::ParameterAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CCBSelector)
};

} // namespace ccb
