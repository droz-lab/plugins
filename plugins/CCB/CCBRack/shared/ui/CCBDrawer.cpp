#include "CCBDrawer.h"

namespace ccb
{

CCBDrawer::CCBDrawer (juce::AudioProcessorValueTreeState& state, juce::Colour a,
                      const juce::String& outputID, const juce::String& bypassID, const juce::String& amountID,
                      const juce::String& amountTooltip, const juce::String& rndTooltip)
    : output (state, outputID, "Output", juce::String::fromUTF8 ("Volume de sortie (-24 à +12 dB)."), colours::cyan, true),
      bypass (state, bypassID, "BYPASS", juce::String::fromUTF8 ("Contourne l'effet, sans clic."), colours::magenta),
      amount (state, amountID, "Amount", amountTooltip, colours::magenta, false, CCBKnob::Style::linear),
      accent (a)
{
    for (auto* c : std::initializer_list<juce::Component*> { &output, &bypass, &rnd, &amount })
        addAndMakeVisible (c);
    rnd.setColour (juce::TextButton::buttonOnColourId, colours::magenta);
    rnd.setTooltip (rndTooltip);
}

void CCBDrawer::addRow (std::vector<juce::Component*> comps, int height)
{
    addRow (comps, std::vector<int> (comps.size(), 1), height);
}

void CCBDrawer::addRow (std::vector<juce::Component*> comps, std::vector<int> weights, int height)
{
    jassert (comps.size() == weights.size());
    for (auto* c : comps)
        if (c != nullptr)
            addAndMakeVisible (c);
    rows.push_back ({ std::move (comps), std::move (weights), height });
}

int CCBDrawer::requiredHeight() const
{
    int h = headerHeight + 4 + 4;
    for (const auto& r : rows)
        h += r.height + gap;
    return h + outputRow + 4 + rndRow;
}

void CCBDrawer::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (r.translated (-3.0f, 4.0f), 6.0f);
    g.setColour (colours::background.withAlpha (0.96f));
    g.fillRoundedRectangle (r, 6.0f);
    CCBLookAndFeel::drawPanel (g, r, title, accent);
    // RND et son Amount : relies par un fil lumineux (meme tirage)
    drawRndLink (g, rnd.getBounds(), amount.getBounds(), colours::magenta);
}

void CCBDrawer::drawRndLink (juce::Graphics& g, juce::Rectangle<int> rndBox, juce::Rectangle<int> amountBox, juce::Colour c)
{
    // Le curseur d'un Amount lineaire est sous son libelle (18 px) : on vise le debut de sa piste
    const float yR = (float) rndBox.getCentreY();
    const float yA = (float) amountBox.getY() + 18.0f + (float) (amountBox.getHeight() - 18) * 0.5f;
    const float x0 = (float) rndBox.getRight() + 1.0f, x1 = (float) amountBox.getX() + 6.0f;
    juce::Path p;
    p.startNewSubPath (x0, yR);
    const float xm = juce::jmax (x0 + 4.0f, (x0 + x1) * 0.5f);
    p.lineTo (xm, yR);
    p.lineTo (xm, yA);
    p.lineTo (x1, yA);
    CCBLookAndFeel::strokeGlow (g, p, c.withAlpha (0.85f), 1.4f, 0.6f);
    g.setColour (c);
    g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ x0, yR }));
    g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre ({ x1, yA }));
}


void CCBDrawer::resized()
{
    auto a = getLocalBounds().withTrimmedTop (headerHeight).reduced (14, 4);

    for (const auto& row : rows)
    {
        auto line = a.removeFromTop (row.height);
        a.removeFromTop (gap);
        int total = 0;
        for (auto w : row.weights) total += w;
        const int width = line.getWidth();
        for (size_t i = 0; i < row.components.size(); ++i)
        {
            const int w = i + 1 == row.components.size() ? line.getWidth()
                                                         : width * row.weights[i] / juce::jmax (1, total);
            auto cell = line.removeFromLeft (w);
            if (auto* c = row.components[i])
                c->setBounds (dynamic_cast<CCBKnob*> (c) != nullptr ? cell.reduced (8, 0) : cell.reduced (3, 0));
        }
    }

    // Bas du tiroir, identique partout
    auto bottom = getLocalBounds().withTrimmedTop (headerHeight).reduced (14, 4);
    auto rndLine = bottom.removeFromBottom (rndRow);
    bottom.removeFromBottom (4);
    auto outLine = bottom.removeFromBottom (outputRow);
    output.setBounds (outLine.removeFromLeft (110));
    outLine.removeFromLeft (16);
    bypass.setBounds (outLine.withSizeKeepingCentre (outLine.getWidth(), 30));
    rnd.setBounds (rndLine.removeFromLeft (64).withTrimmedTop (8).reduced (1, 0));
    rndLine.removeFromLeft (12);
    amount.setBounds (rndLine);
}

} // namespace ccb
