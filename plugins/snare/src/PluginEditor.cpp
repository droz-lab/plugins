#include "PluginEditor.h"

PluginEditor::PluginEditor (PluginProcessor& p) : AudioProcessorEditor (p), processor (p)
{
    ecran = std::make_unique<snare::vue::VueSnare> (*processor.modele);
    addAndMakeVisible (*ecran);
    setLookAndFeel (&look); // apres avoir ajoute les controles (docs/PIEGES.md)

    // Limites d'abord, taille ensuite : sinon la taille gardee est ecrasee (docs/PIEGES.md).
    setResizable (true, true);
    setResizeLimits (PluginProcessor::largeurMin, PluginProcessor::hauteurMin, PluginProcessor::largeurMax, PluginProcessor::hauteurMax);
    setSize (processor.editorWidth.load(), processor.editorHeight.load());
    ready = true;
}

PluginEditor::~PluginEditor()
{
    ecran = nullptr;
    setLookAndFeel (nullptr);
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (droz::ui::colours::background);
    droz::ui::drawHeader (g, getLocalBounds(), "Snare", JucePlugin_VersionString);
}

void PluginEditor::resized()
{
    ecran->setBounds (getLocalBounds().withTrimmedTop (droz::ui::metrics::header));
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
}
