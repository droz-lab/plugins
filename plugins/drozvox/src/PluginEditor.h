#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <memory>

namespace vue
{
using Apvts = juce::AudioProcessorValueTreeState;

// Un potard Droz relie a un parametre ; on peut le relier a un autre (bande ou voix choisie).
struct Potard
{
    Potard (const juce::String& nom, const juce::String& aide, const juce::String& suffixe = {}) : knob (nom, aide, suffixe) {}
    void lier (Apvts& a, const juce::String& id)
    {
        att.reset();
        att = std::make_unique<Apvts::SliderAttachment> (a, id, knob.slider);
    }
    droz::ui::Knob knob;
    std::unique_ptr<Apvts::SliderAttachment> att;
};

struct Case
{
    explicit Case (const juce::String& nom, const juce::String& aide) : bouton (nom) { bouton.setTooltip (aide); }
    void lier (Apvts& a, const juce::String& id)
    {
        att.reset();
        att = std::make_unique<Apvts::ButtonAttachment> (a, id, bouton);
    }
    juce::ToggleButton bouton;
    std::unique_ptr<Apvts::ButtonAttachment> att;
};

struct Menu
{
    explicit Menu (const juce::String& aide) { boite.setTooltip (aide); }
    void lier (Apvts& a, const juce::String& id)
    {
        att.reset();
        boite.clear (juce::dontSendNotification);
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (a.getParameter (id)))
            boite.addItemList (p->choices, 1);
        att = std::make_unique<Apvts::ComboBoxAttachment> (a, id, boite);
    }
    juce::ComboBox boite;
    std::unique_ptr<Apvts::ComboBoxAttachment> att;
};

// Curseur en ligne (reglages fins d'un cadre), avec libelle.
struct Ligne : public juce::Component
{
    Ligne (const juce::String& nom, const juce::String& aide, const juce::String& suffixe = {}) : libelle (droz::ui::upper (nom))
    {
        curseur.setSliderStyle (juce::Slider::LinearHorizontal);
        curseur.setTextBoxStyle (juce::Slider::TextBoxRight, false, 76, 18);
        curseur.setTextValueSuffix (suffixe);
        curseur.setTooltip (aide);
        addAndMakeVisible (curseur);
    }
    void lier (Apvts& a, const juce::String& id)
    {
        att.reset();
        att = std::make_unique<Apvts::SliderAttachment> (a, id, curseur);
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (droz::ui::colours::dim);
        g.setFont (droz::ui::caps (9.0f));
        g.drawText (libelle, getLocalBounds().removeFromLeft (96), juce::Justification::centredLeft, true);
    }
    void resized() override { curseur.setBounds (getLocalBounds().withTrimmedLeft (96)); }
    juce::Slider curseur;
    std::unique_ptr<Apvts::SliderAttachment> att;
    juce::String libelle;
};

class Editeur;
} // namespace vue

class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    PluginProcessor& processor;
    bool ready = false;
    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    std::unique_ptr<vue::Editeur> corps;
    juce::TooltipWindow tooltips { this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
