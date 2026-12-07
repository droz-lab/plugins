#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "CCBLookAndFeel.h"
#include <functional>

namespace ccb
{

/** Valeur cle en grand texte neon (ex. "8.4 BIT", "1.2 kHz").
    - clic : la taper au clavier (Entree valide, Echap annule) ;
    - glisser verticalement : la regler (Maj = reglage fin) ;
    - double-clic : valeur par defaut ;
    - survol : soulignement pointille (on voit que c'est cliquable).
    Commun a toute la suite CCB (gabarit CCBModuleLayout). */
class CCBValueReadout : public juce::Component, public juce::SettableTooltipClient
{
public:
    CCBValueReadout (juce::AudioProcessorValueTreeState& state, const juce::String& paramID,
                     std::function<juce::String (float)> format = {}, juce::Colour accent = colours::cyan);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { repaint(); }

    /** Texte actuellement affiche (tests, captures). */
    juce::String getText() const;

    float fontHeight = 40.0f;
    juce::Justification justification = juce::Justification::centred;
    juce::Colour accent;
    /** Franges RVB (ecran qui glitche) au lieu du halo simple : style de CCB Crush. */
    bool rgbFringe = false;
    /** Petit libelle discret au-dessus de la valeur (ex. "HP"). */
    juce::String caption;

private:
    void closeEditor (bool apply);

    juce::RangedAudioParameter* param = nullptr;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    std::function<juce::String (float)> format;
    float value = 0.0f;
    std::unique_ptr<juce::TextEditor> editor;
    float dragStartNorm = 0.0f, lastY = 0.0f;
    bool dragged = false;
};

} // namespace ccb
