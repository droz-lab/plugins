#include "PluginEditor.h"

PluginEditor::PluginEditor (PluginProcessor& p) : AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&look);
    setResizable (true, true);
    setResizeLimits (PluginProcessor::largeurMin, PluginProcessor::hauteurMin, PluginProcessor::largeurMax, PluginProcessor::hauteurMax);
    setSize (processor.editorWidth.load(), processor.editorHeight.load());
    ready = true;
}

PluginEditor::~PluginEditor() { setLookAndFeel (nullptr); }

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (droz::ui::colours::background);
}

void PluginEditor::resized()
{
    if (ready)
    {
        processor.editorWidth = getWidth();
        processor.editorHeight = getHeight();
    }
}
