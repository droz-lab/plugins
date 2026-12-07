#include "PluginEditor.h"

CCBGranularEditor::CCBGranularEditor (CCBGranularProcessor& p)
    : AudioProcessorEditor (p), proc (p), panel ((setLookAndFeel (&lnf), p))
{
    constexpr int BW = CCBGranularProcessor::baseWidth, BH = CCBGranularProcessor::baseHeight;
    const int savedW = proc.uiWidth.load(), savedH = proc.uiHeight.load();

    panel.setLookAndFeel (&lnf);
    addAndMakeVisible (panel);
    panel.setBounds (0, 0, BW, BH);

    setResizable (true, true);
    setResizeLimits (BW / 2, BH / 2, BW * 2, BH * 2);
    getConstrainer()->setFixedAspectRatio ((double) BW / BH);
    ready = true;
    setSize (savedW, savedH);

    lastTick = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (30);
}

CCBGranularEditor::~CCBGranularEditor()
{
    stopTimer();
    panel.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void CCBGranularEditor::resized()
{
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) CCBGranularProcessor::baseWidth));
    if (! ready)
        return;
    proc.uiWidth = getWidth();
    proc.uiHeight = getHeight();
}

void CCBGranularEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit (0.0, 0.1, (now - lastTick) * 0.001);
    lastTick = now;
    panel.tick (dt);
}
