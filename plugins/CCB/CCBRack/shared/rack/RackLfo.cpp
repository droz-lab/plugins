#include "RackLfo.h"
#include "shaper/core/FactoryBank.h"
#include <cmath>

namespace ccb
{

namespace
{
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
}

RackLfo::RackLfo (int i) : index (i), ids (shaper::ParamIDs::forPrefix (prefix (i)))
{
    store.onChanged = [this] (const auto& patterns) { engine.publish (patterns); };
    resetPatterns();
}

void RackLfo::addParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int i)
{
    using namespace juce;
    const auto id = shaper::ParamIDs::forPrefix (prefix (i));
    const String n = "LFO " + String (i + 1) + " ";
    auto pct = [] (float v, int) { return String (roundToInt (v)); };

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.smooth, 1 }, n + "Smooth",
        NormalisableRange<float> (0.0f, 50.0f, 0.01f, 0.4f), 4.0f,
        AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return v < 10.0f ? String (v, 1) : String (roundToInt (v)); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.swing, 1 }, n + "Swing",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (pct)));
    StringArray slots { fr ("Édition") };
    for (int s = 1; s <= shaper::numSlots; ++s) slots.add (String (s));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id.slot, 1 }, n + "Pattern", slots, 0));

    auto notAuto = AudioParameterFloatAttributes().withLabel ("%").withAutomatable (false).withStringFromValueFunction (pct);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.chaos, 1 }, n + "Chaos",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, notAuto));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.density, 1 }, n + fr ("Densité"),
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, notAuto));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id.style, 1 }, n + "Style",
        shaper::Generator::styleNames(), defaultStyle (i), AudioParameterChoiceAttributes().withAutomatable (false)));
    for (auto [pid, name] : { std::pair<String, const char*> { id.lockRhythm, "Lock Rhythm" }, { id.lockLevel, "Lock Levels" },
                              { id.lockShape, "Lock Shapes" }, { id.lockRatchet, "Lock Ratchets" } })
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { pid, 1 }, n + name, false,
                                                          AudioParameterBoolAttributes().withAutomatable (false)));
}

void RackLfo::attach (juce::AudioProcessorValueTreeState& s)
{
    state = &s;
    pSmooth = s.getRawParameterValue (ids.smooth);
    pSwing  = s.getRawParameterValue (ids.swing);
    pSlot   = s.getRawParameterValue (ids.slot);
    jassert (pSmooth && pSwing && pSlot);
}

int RackLfo::getActiveSlot() const
{
    return pSlot != nullptr ? juce::jlimit (0, shaper::numBanks - 1, juce::roundToInt (pSlot->load())) : 0;
}

void RackLfo::setActiveSlot (int slot)
{
    if (state == nullptr) return;
    if (auto* p = state->getParameter (ids.slot))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (0, shaper::numBanks - 1, slot)));
        p->endChangeGesture();
    }
}

void RackLfo::generate()
{
    shaper::Generator::Settings g;
    if (state != nullptr)
    {
        auto get = [this] (const juce::String& id) { auto* v = state->getRawParameterValue (id); return v != nullptr ? v->load() : 0.0f; };
        g.style = (shaper::Generator::Style) juce::jlimit (0, shaper::Generator::numStyles - 1, juce::roundToInt (get (ids.style)));
        g.chaos = get (ids.chaos) * 0.01f;
        g.density = get (ids.density) * 0.01f;
        g.lockRhythm  = get (ids.lockRhythm) > 0.5f;
        g.lockLevel   = get (ids.lockLevel) > 0.5f;
        g.lockShape   = get (ids.lockShape) > 0.5f;
        g.lockRatchet = get (ids.lockRatchet) > 0.5f;
    }
    store.set (shaper::editIndex, shaper::Generator::generate (store.editPattern(), g, rng));
}

void RackLfo::prepare (double sampleRate, int maxBlock)
{
    engine.prepare (sampleRate, maxBlock);
    engine.publish (store.all());
}

void RackLfo::render (float* dest, int n, const shaper::ShaperEngine::Transport& t) noexcept
{
    shaper::ShaperEngine::Settings s;
    s.smoothMs = pSmooth != nullptr ? pSmooth->load() : 4.0f;
    s.swing = pSwing != nullptr ? pSwing->load() * 0.01f : 0.0f;
    s.slot = pSlot != nullptr ? juce::roundToInt (pSlot->load()) : 0;
    engine.renderCurve (dest, n, s, t);
}

juce::ValueTree RackLfo::toTree() const
{
    juce::ValueTree t ("LFO");
    t.setProperty ("index", index, nullptr);
    t.setProperty ("snap", snap, nullptr);
    t.appendChild (store.toTree(), nullptr);
    return t;
}

void RackLfo::fromTree (const juce::ValueTree& t)
{
    snap = (bool) t.getProperty ("snap", true);
    const auto patterns = t.getChildWithName ("Patterns");
    if (patterns.isValid())
        store.fromTree (patterns.createCopy());
    else
        resetPatterns();
}

shaper::Pattern RackLfo::defaultPattern (int i)
{
    using namespace shaper;
    if (i == 0)
    {
        for (const auto& e : FactoryBank::entries())
            if (e.category == "Pluck")
                return e.pattern;                       // Pluck 3-3-2
    }
    else if (i == 1)
    {
        // Un Euclide fixe (meme graine a chaque fois), sur 16 doubles-croches
        Pattern grid = FactoryBank::empty();
        juce::Random r (0x5eed + 2);
        Generator::Settings g;
        g.style = Generator::Style::euclid;
        g.chaos = 1.0f;
        g.density = 0.5f;
        return Generator::generate (grid, g, r);
    }
    // Un sinus d'une mesure, tout simple
    Pattern p = FactoryBank::empty();
    p.numSteps = 4;
    p.rate = Rate::r1_4;
    for (int k = 0; k < 4; ++k)
        p.steps[(size_t) k] = shapes::sampled ([k] (float t)
        {
            const float ph = ((float) k + t) / 4.0f;
            return 0.5f - 0.5f * std::cos (ph * juce::MathConstants<float>::twoPi);
        }, 16);
    p.name = "Sinus";
    return p;
}

int RackLfo::defaultStyle (int i)
{
    using S = shaper::Generator::Style;
    return (int) (i == 0 ? S::pluck : i == 1 ? S::euclid : S::gate);
}

void RackLfo::resetPatterns()
{
    shaper::PatternStore clean;
    clean.set (shaper::editIndex, defaultPattern (index));
    store.fromTree (clean.toTree());
    engine.publish (store.all());
}

shaper::Generator::Style RackLfo::pickDiceStyle (juce::Random& r)
{
    using S = shaper::Generator::Style;
    // Des pas surtout : Gate, Pluck, Euclide ; un peu de Stutter ; rarement Broken, Glitch, Pompe
    static const std::pair<S, float> weights[] = {
        { S::gate, 3.0f }, { S::pluck, 3.0f }, { S::euclid, 3.0f }, { S::stutter, 1.2f },
        { S::broken, 0.8f }, { S::glitch, 0.8f }, { S::pump, 0.8f } };
    float total = 0.0f;
    for (const auto& w : weights) total += w.second;
    float x = r.nextFloat() * total;
    for (const auto& w : weights)
    {
        if (x < w.second) return w.first;
        x -= w.second;
    }
    return S::gate;
}

void RackLfo::randomShape()
{
    shaper::Generator::Settings g;
    g.style = pickDiceStyle (rng);
    g.chaos = 1.0f;                                   // une forme toute neuve
    g.density = 0.3f + 0.45f * rng.nextFloat();
    // Grille : celle de la zone d'edition (resolution, nombre de pas)
    store.set (shaper::editIndex, shaper::Generator::generate (store.editPattern(), g, rng));
    if (state != nullptr)
        if (auto* p = state->getParameter (ids.style))
            p->setValueNotifyingHost (p->convertTo0to1 ((float) (int) g.style));
    if (getActiveSlot() != shaper::editIndex)
        setActiveSlot (shaper::editIndex);
}

} // namespace ccb
