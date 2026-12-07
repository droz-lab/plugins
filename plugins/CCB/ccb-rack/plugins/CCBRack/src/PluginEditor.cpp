#include "PluginEditor.h"

CCBRackEditor::CCBRackEditor (CCBRackProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      context { p.getState(), p.getEngine(), p.getController(), &p.drawerOpen,
                [&p] { return p.getSampleRate(); }, [&p] { return p.getLatencySamples(); }, JucePlugin_VersionString }
{
    constexpr float BW = (float) ccb::RackView::baseWidth, BH = (float) ccb::RackView::baseHeight;
    // Lire la taille memorisee AVANT de poser les limites (qui redimensionnent)
    const int savedW = proc.uiWidth.load(), savedH = proc.uiHeight.load();

    setLookAndFeel (&lnf);
    view = std::make_unique<ccb::RackView> (context);
    view->setLookAndFeel (&lnf);
    addAndMakeVisible (*view);

    setResizable (true, true);
    setResizeLimits ((int) (BW * 0.6f), (int) (BH * 0.6f), (int) (BW * 2.0f), (int) (BH * 2.0f));
    getConstrainer()->setFixedAspectRatio (BW / BH);
    ready = true;
    setSize (savedW, savedH);
}

CCBRackEditor::~CCBRackEditor()
{
    view->setLookAndFeel (nullptr);
    view = nullptr;
    setLookAndFeel (nullptr);
}

void CCBRackEditor::resized()
{
    if (view == nullptr) return;
    view->setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) ccb::RackView::baseWidth));
    if (! ready) return;
    proc.uiWidth  = getWidth();
    proc.uiHeight = getHeight();
}
