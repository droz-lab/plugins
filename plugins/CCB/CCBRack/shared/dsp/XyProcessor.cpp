#include "XyProcessor.h"
#include "util/ParamSource.h"

namespace ccb
{

using APVTS = juce::AudioProcessorValueTreeState;

XyProcessor::Weights XyProcessor::weightsFor (float x, float y) noexcept
{
    x = juce::jlimit (0.0f, 1.0f, x);
    y = juce::jlimit (0.0f, 1.0f, y);
    Weights w;
    w.clean   = (1.0f - x) * (1.0f - y);
    w.thin    = x * (1.0f - y);
    w.warm    = (1.0f - x) * y;
    w.vintage = x * y;
    return w;
}

XyProcessor::XyProcessor() = default;

void XyProcessor::addParameters (APVTS::ParameterLayout& layout)
{
    using namespace juce;
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + " %"; });
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::x, 1 }, "XY Pad X", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::y, 1 }, "XY Pad Y", NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f, pct));
}

void XyProcessor::attach (APVTS& state)
{
    px = ccb::rawParam (state, IDs::x);
    py = ccb::rawParam (state, IDs::y);
    jassert (px != nullptr && py != nullptr);
}

void XyProcessor::prepare (double sampleRate, int maximumBlockSize)
{
    fs = sampleRate > 0.0 ? sampleRate : 48000.0;
    lastX = lastY = -1.0f;
    const float x = px != nullptr ? px->load() : manualX, y = py != nullptr ? py->load() : manualY;
    applyWeights (weightsFor (x, y));
    eq.prepare (fs, maximumBlockSize);
    tape.prepare (fs, maximumBlockSize);
    crush.prepare (fs, maximumBlockSize);
    reverb.prepare (fs, maximumBlockSize);
    warmSm.reset (fs, 0.05);
    warmSm.setCurrentAndTargetValue (warmAmount);
    reset();
}

void XyProcessor::reset()
{
    eq.reset(); tape.reset(); crush.reset(); reverb.reset();
    optoEnv = 0.0f;
    optoGain = 1.0f;
}

void XyProcessor::applyWeights (const Weights& w) noexcept
{
    const float colour = w.warm + w.vintage;
    active = w.clean < 0.999f;

    // Thin (et un peu d'adoucissement des aigus pour Warm / Vintage) : EQ
    EqProcessor::Settings e;
    e.on = active;
    e.lcHz = 20.0f * std::exp2 (w.thin * std::log2 (260.0f / 20.0f));
    e.lcSteep = false;
    e.b1Hz = 450.0f; e.b1Db = -5.0f * w.thin; e.b1Q = 0.7f;
    e.b2Hz = 3800.0f; e.b2Db = 2.5f * w.thin - 1.0f * w.vintage; e.b2Q = 0.8f;
    e.hcHz = juce::jlimit (EqProcessor::hcMin, EqProcessor::hcMax, 20000.0f * std::exp2 (-(1.1f * w.warm + 1.5f * w.vintage)));
    eq.setSettings (e);

    // Bande : saturation (Warm), wow / flutter / souffle (Vintage)
    TapeProcessor::Settings t;
    t.bypass = colour < 0.001f;
    t.drive = 0.15f + 0.45f * w.warm + 0.15f * w.vintage;
    t.tone = -0.25f * w.warm;
    t.wow = 0.55f * w.vintage;
    t.flutter = 0.35f * w.vintage;
    t.wowRate = 0.7f;
    t.stereoDrift = 0.3f * w.vintage;
    t.hiss = 0.0f;      // coloration seulement : aucun bruit
    t.autoGain = true;
    t.oversampling = TapeProcessor::Oversampling::x1;
    t.mix = juce::jmin (1.0f, colour * 3.0f);
    tape.setSettings (t);

    // Crush leger (Vintage)
    CrushProcessor::Settings c;
    c.bypass = w.vintage < 0.001f;
    c.bits = 12.0f - 2.0f * w.vintage;
    c.rateHz = 18000.0f;
    c.mix = 0.35f * w.vintage;
    c.gate = 0.4f;          // silence = silence (pas de residu de quantification)
    crush.setSettings (c);

    // Reverb Vintage, discrete
    ReverbProcessor::Settings r;
    r.bypass = w.vintage < 0.001f;
    r.character = ReverbProcessor::Character::vintage;
    r.decay = 1.6f;
    r.size = 0.45f;
    r.predelayMs = 10.0f;
    r.mix = 0.16f * w.vintage;
    reverb.setSettings (r);

    warmAmount = w.warm;
}

void XyProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const float x = px != nullptr ? px->load() : manualX, y = py != nullptr ? py->load() : manualY;
    const float k = intensity.load (std::memory_order_relaxed);
    if (! juce::exactlyEqual (x, lastX) || ! juce::exactlyEqual (y, lastY) || ! juce::exactlyEqual (k, lastK))
    {
        lastX = x; lastY = y; lastK = k;
        auto w = weightsFor (x, y);
        w.warm *= k; w.vintage *= k; w.thin *= k;
        w.clean = 1.0f - (w.warm + w.vintage + w.thin);
        applyWeights (w);
        warmSm.setTargetValue (warmAmount);
    }

    // Les briques gerent elles-memes leurs fondus quand elles passent en bypass
    eq.process (buffer);
    tape.process (buffer);

    // Nivellement opto doux : seuil -16 dB, ratio jusqu'a 2:1, retour lent, gain compense
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    const int n = buffer.getNumSamples();
    if (warmSm.getCurrentValue() > 0.0f || warmSm.isSmoothing())
    {
        const float att = 1.0f - std::exp (-1.0f / (0.010f * (float) fs));
        const float rel = 1.0f - std::exp (-1.0f / (0.350f * (float) fs));
        for (int i = 0; i < n; ++i)
        {
            const float w = warmSm.getNextValue();
            float p = 0.0f;
            for (int c = 0; c < numCh; ++c) p = std::max (p, std::abs (buffer.getSample (c, i)));
            optoEnv += (p > optoEnv ? att : rel) * (p - optoEnv);
            const float lvl = 20.0f * std::log10 (std::max (optoEnv, 1.0e-6f));
            const float ratio = 1.0f + 1.0f * w;
            const float over = juce::jmax (0.0f, lvl + 16.0f);
            const float gDb = -over * (1.0f - 1.0f / ratio) + 3.0f * w;
            const float target = detail::dbToGain (gDb);
            optoGain += 0.01f * (target - optoGain);
            for (int c = 0; c < numCh; ++c)
                buffer.setSample (c, i, buffer.getSample (c, i) * optoGain);
        }
        if (! std::isfinite (optoEnv)) optoEnv = 0.0f;
        if (! std::isfinite (optoGain)) optoGain = 1.0f;
    }
    else
    {
        optoGain = 1.0f;
    }

    crush.process (buffer);
    reverb.process (buffer);
}

} // namespace ccb
