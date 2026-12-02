#pragma once

#include "PluginProcessor.h"

#include <droz/ui.h>

#include <functional>

/** Le cycle du chef : une case par accord, son chiffrage, les quatre voix en points (basse en bas), la case jouee en
    orange. Premiere forme de la "carte" du plan ; l'interface complete vient a l'etape 5. */
class Cycle final : public droz::ui::Visual
{
public:
    explicit Cycle (PluginProcessor& p) : processor (p) {}
    void draw (juce::Graphics& g, juce::Rectangle<float> area, double seconds) override;

private:
    PluginProcessor& processor;
};

/** Bouton qu'on tire vers une piste du DAW : il depose le clip MIDI du role. */
class BoutonClip final : public juce::TextButton
{
public:
    std::function<void()> tirer;

    void mouseDrag (const juce::MouseEvent& e) override
    {
        juce::TextButton::mouseDrag (e);
        if (! enCours && tirer != nullptr && e.getDistanceFromDragStart() > 6)
        {
            enCours = true;
            tirer();
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        enCours = false;
        juce::TextButton::mouseUp (e);
    }

private:
    bool enCours = false;
};

class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    juce::String etat() const;

    PluginProcessor& processor;
    bool ready = false; // vrai une fois la taille gardee restauree

    droz::ui::LookAndFeel look; // declare avant les controles : ils s'en servent jusqu'a leur destruction
    Cycle cycle;
    juce::ComboBox mode, role, tonique, sortie;
    droz::ui::Knob temoin { juce::String::fromUTF8 ("Témoin"),
                            juce::String::fromUTF8 ("Niveau du petit son interne, pour entendre sans synthé. Double-clic : valeur par défaut."),
                            " %" };
    BoutonClip clipBasse, clipAccords; // un fichier MIDI par role

    using Choix = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<Choix> modeAttache, roleAttache, toniqueAttache, sortieAttache;
    juce::AudioProcessorValueTreeState::SliderAttachment temoinAttache;

    juce::Rectangle<int> cadre;            // cadre des reglages
    juce::Rectangle<int> libelles[4];      // au-dessus de chaque menu
    juce::String dernierEtat;

    juce::TooltipWindow tooltips { this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
