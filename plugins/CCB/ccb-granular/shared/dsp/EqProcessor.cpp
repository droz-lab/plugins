#include "EqProcessor.h"
#include <complex>

namespace ccb
{

using APVTS = juce::AudioProcessorValueTreeState;

namespace
{
    constexpr float smoothingSeconds = 0.05f;
    constexpr double butterQ24[2] = { 0.54119610, 1.30656296 };
    constexpr double butterQ12 = 0.70710678;

    /** Q proportionnel au gain (comportement "console") : large et doux a faible gain. */
    float proportionalQ (float q, float gainDb) noexcept
    {
        return q * (0.6f + 0.4f * juce::jmin (1.0f, std::abs (gainDb) / 12.0f));
    }

    juce::NormalisableRange<float> freqRange (float lo, float hi, float centre)
    {
        juce::NormalisableRange<float> r (lo, hi, 0.1f);
        r.setSkewForCentre (centre);
        return r;
    }

    juce::String hzText (float v)
    {
        return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
    }
}

EqProcessor::IDs EqProcessor::IDs::forPrefix (const juce::String& p)
{
    return { p + "on", p + "lcFreq", p + "lcSlope", p + "b1Freq", p + "b1Gain", p + "b1Q",
             p + "b2Freq", p + "b2Gain", p + "b2Q", p + "hcFreq", p + "hcSlope", p + "output" };
}

EqProcessor::EqProcessor (const juce::String& prefix) : ids (IDs::forPrefix (prefix)) {}

void EqProcessor::addParameters (APVTS::ParameterLayout& layout, const juce::String& prefix, const juce::String& n)
{
    using namespace juce;
    const auto id = IDs::forPrefix (prefix);
    auto hz = AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return hzText (v); });
    auto db = AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; });
    auto q  = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return "Q " + String (v, 2); });
    auto lcText = AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (
        [] (float v, int) { return v <= lcMin + 0.5f ? String ("OFF") : hzText (v); });
    auto hcText = AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (
        [] (float v, int) { return v >= hcMax - 1.0f ? String ("OFF") : hzText (v); });

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { id.on, 1 }, n + "On", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.lcFreq, 1 }, n + "Low Cut", freqRange (lcMin, lcMax, 120.0f), lcMin, lcText));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id.lcSlope, 1 }, n + "Low Cut Slope", StringArray { "12 dB", "24 dB" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.b1Freq, 1 }, n + "Bell 1 Freq", freqRange (bellMinHz, 8000.0f, 400.0f), 250.0f, hz));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.b1Gain, 1 }, n + "Bell 1 Gain", NormalisableRange<float> (-gainRange, gainRange, 0.1f), 0.0f, db));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.b1Q, 1 }, n + "Bell 1 Q", freqRange (0.3f, 6.0f, 1.0f), 0.8f, q));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.b2Freq, 1 }, n + "Bell 2 Freq", freqRange (200.0f, bellMaxHz, 2500.0f), 3000.0f, hz));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.b2Gain, 1 }, n + "Bell 2 Gain", NormalisableRange<float> (-gainRange, gainRange, 0.1f), 0.0f, db));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.b2Q, 1 }, n + "Bell 2 Q", freqRange (0.3f, 6.0f, 1.0f), 0.8f, q));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.hcFreq, 1 }, n + "High Cut", freqRange (hcMin, hcMax, 6000.0f), hcMax, hcText));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id.hcSlope, 1 }, n + "High Cut Slope", StringArray { "12 dB", "24 dB" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.output, 1 }, n + "Output", NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, db));
}

void EqProcessor::attach (APVTS& state)
{
    params.on      = state.getRawParameterValue (ids.on);
    params.lcFreq  = state.getRawParameterValue (ids.lcFreq);
    params.lcSlope = state.getRawParameterValue (ids.lcSlope);
    params.b1Freq  = state.getRawParameterValue (ids.b1Freq);
    params.b1Gain  = state.getRawParameterValue (ids.b1Gain);
    params.b1Q     = state.getRawParameterValue (ids.b1Q);
    params.b2Freq  = state.getRawParameterValue (ids.b2Freq);
    params.b2Gain  = state.getRawParameterValue (ids.b2Gain);
    params.b2Q     = state.getRawParameterValue (ids.b2Q);
    params.hcFreq  = state.getRawParameterValue (ids.hcFreq);
    params.hcSlope = state.getRawParameterValue (ids.hcSlope);
    params.output  = state.getRawParameterValue (ids.output);
    isAttached = params.on && params.lcFreq && params.lcSlope && params.b1Freq && params.b1Gain && params.b1Q
              && params.b2Freq && params.b2Gain && params.b2Q && params.hcFreq && params.hcSlope && params.output;
    jassert (isAttached);
}

EqProcessor::Settings EqProcessor::readSettings() const noexcept
{
    if (! isAttached)
        return manual;
    Settings s;
    s.on       = params.on->load() > 0.5f;
    s.lcHz     = params.lcFreq->load();
    s.lcSteep  = params.lcSlope->load() > 0.5f;
    s.b1Hz     = params.b1Freq->load();
    s.b1Db     = params.b1Gain->load();
    s.b1Q      = params.b1Q->load();
    s.b2Hz     = params.b2Freq->load();
    s.b2Db     = params.b2Gain->load();
    s.b2Q      = params.b2Q->load();
    s.hcHz     = params.hcFreq->load();
    s.hcSteep  = params.hcSlope->load() > 0.5f;
    s.outputDb = params.output->load();
    return s;
}

//==============================================================================
void EqProcessor::Tpt::setFreq (double sr, double f, double q) noexcept
{
    const double fc = juce::jlimit (5.0, 0.49 * sr, f);
    g  = (float) std::tan (juce::MathConstants<double>::pi * fc / sr);
    k  = (float) (1.0 / juce::jmax (0.05, q));
    a1 = 1.0f / (1.0f + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
}

void EqProcessor::Tpt::setLowPass (double sr, double f, double q) noexcept
{
    setFreq (sr, f, q);
    m0 = 0.0f; m1 = 0.0f; m2 = 1.0f;
}

void EqProcessor::Tpt::setHighPass (double sr, double f, double q) noexcept
{
    setFreq (sr, f, q);
    m0 = 1.0f; m1 = -k; m2 = -1.0f;
}

void EqProcessor::Tpt::setBell (double sr, double f, double q, double gainDb) noexcept
{
    const double A = std::pow (10.0, gainDb / 40.0);
    setFreq (sr, f, q * A);           // k = 1 / (Q A)
    m0 = 1.0f; m1 = (float) (k * (A * A - 1.0)); m2 = 0.0f;
}

void EqProcessor::Tpt::sanitize() noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        if (! std::isfinite (ic1[c]) || std::abs (ic1[c]) < 1.0e-20f) ic1[c] = 0.0f;
        if (! std::isfinite (ic2[c]) || std::abs (ic2[c]) < 1.0e-20f) ic2[c] = 0.0f;
    }
}

//==============================================================================
void EqProcessor::prepare (double sampleRate, int)
{
    fs = sampleRate > 0.0 ? sampleRate : 48000.0;
    for (auto* sm : { &lcSm, &b1fSm, &b1gSm, &b1qSm, &b2fSm, &b2gSm, &b2qSm, &hcSm, &outSm, &onSm })
        sm->reset (fs, smoothingSeconds);
    trafoCoef = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 150.0f / (float) fs);
    reset();
}

void EqProcessor::reset()
{
    current = readSettings();
    setTargets (current, true);
    for (auto& f : lc) f.reset();
    for (auto& f : hc) f.reset();
    b1.reset(); b2.reset();
    trafoLp[0] = trafoLp[1] = 0.0f;
    updateFilters();
}

void EqProcessor::setTargets (const Settings& s, bool immediate) noexcept
{
    auto set = [immediate] (Smoother& sm, float v)
    {
        if (immediate) sm.setCurrentAndTargetValue (v);
        else           sm.setTargetValue (v);
    };
    set (lcSm,  std::log2 (juce::jlimit (lcMin, lcMax, s.lcHz)));
    set (b1fSm, std::log2 (juce::jlimit (bellMinHz, bellMaxHz, s.b1Hz)));
    set (b1gSm, juce::jlimit (-gainRange, gainRange, s.b1Db));
    set (b1qSm, juce::jlimit (0.3f, 6.0f, s.b1Q));
    set (b2fSm, std::log2 (juce::jlimit (bellMinHz, bellMaxHz, s.b2Hz)));
    set (b2gSm, juce::jlimit (-gainRange, gainRange, s.b2Db));
    set (b2qSm, juce::jlimit (0.3f, 6.0f, s.b2Q));
    set (hcSm,  std::log2 (juce::jlimit (hcMin, hcMax, s.hcHz)));
    set (outSm, detail::dbToGain (juce::jlimit (-24.0f, 24.0f, s.outputDb)));
    set (onSm,  s.on ? 1.0f : 0.0f);
    lcSteep = s.lcSteep;
    hcSteep = s.hcSteep;
}

void EqProcessor::updateFilters() noexcept
{
    const float lcHz = std::exp2 (lcSm.getCurrentValue());
    const float hcHz = std::exp2 (hcSm.getCurrentValue());
    if (lcHz <= lcMin + 0.5f)
    {
        lc[0].setIdentity(); lc[1].setIdentity();
    }
    else if (lcSteep)
    {
        lc[0].setHighPass (fs, lcHz, butterQ24[0]);
        lc[1].setHighPass (fs, lcHz, butterQ24[1]);
    }
    else
    {
        lc[0].setHighPass (fs, lcHz, butterQ12);
        lc[1].setIdentity();
    }

    if (hcHz >= hcMax - 1.0f)
    {
        hc[0].setIdentity(); hc[1].setIdentity();
    }
    else if (hcSteep)
    {
        hc[0].setLowPass (fs, hcHz, butterQ24[0]);
        hc[1].setLowPass (fs, hcHz, butterQ24[1]);
    }
    else
    {
        hc[0].setLowPass (fs, hcHz, butterQ12);
        hc[1].setIdentity();
    }

    const float g1 = b1gSm.getCurrentValue(), g2 = b2gSm.getCurrentValue();
    if (std::abs (g1) < 0.01f) b1.setIdentity();
    else b1.setBell (fs, std::exp2 (b1fSm.getCurrentValue()), proportionalQ (b1qSm.getCurrentValue(), g1), g1);
    if (std::abs (g2) < 0.01f) b2.setIdentity();
    else b2.setBell (fs, std::exp2 (b2fSm.getCurrentValue()), proportionalQ (b2qSm.getCurrentValue(), g2), g2);
}

void EqProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    const int total = buffer.getNumSamples();
    if (numCh == 0 || total == 0)
        return;

    const auto s = readSettings();
    // Changement de pente : on repart d'etats propres (rare, jamais en continu)
    if (s.lcSteep != lcSteep) { for (auto& f : lc) f.reset(); }
    if (s.hcSteep != hcSteep) { for (auto& f : hc) f.reset(); }
    setTargets (s, false);

    // Completement coupe et stable : rien a faire
    if (onSm.getCurrentValue() <= 0.0f && ! onSm.isSmoothing())
        return;

    for (int start = 0; start < total; start += subBlock)
    {
        const int n = juce::jmin (subBlock, total - start);
        for (auto* sm : { &lcSm, &b1fSm, &b1gSm, &b1qSm, &b2fSm, &b2gSm, &b2qSm, &hcSm })
            sm->skip (n);
        updateFilters();

        float dry[2][subBlock];
        for (int c = 0; c < numCh; ++c)
        {
            float* d = buffer.getWritePointer (c, start);
            for (int i = 0; i < n; ++i)
            {
                const float x = d[i];
                dry[c][i] = x;
                float y = lc[1].process (lc[0].process (x, c), c);
                y = b1.process (y, c);
                y = b2.process (y, c);
                y = hc[1].process (hc[0].process (y, c), c);
                // Couleur console : un transfo qui epaissit a peine le grave
                trafoLp[c] += trafoCoef * (y - trafoLp[c]);
                const float lf = trafoLp[c];
                y += 0.05f * lf * std::abs (lf) - 0.02f * lf * lf * lf;
                d[i] = y;
            }
        }

        // Gain de sortie et marche / arret (fondu sans clic)
        for (int i = 0; i < n; ++i)
        {
            const float og = outSm.getNextValue(), on = onSm.getNextValue();
            for (int c = 0; c < numCh; ++c)
            {
                float* d = buffer.getWritePointer (c, start);
                const float y = d[i] * og * on + dry[c][i] * (1.0f - on);
                d[i] = std::isfinite (y) ? y : 0.0f;
            }
        }
        for (auto& f : lc) f.sanitize();
        for (auto& f : hc) f.sanitize();
        b1.sanitize(); b2.sanitize();
    }
}

float EqProcessor::responseDb (const Settings& s, float hz) noexcept
{
    using C = std::complex<double>;
    auto section = [hz] (double fc, double q, int type, double gainDb) -> C
    {
        const C sj (0.0, (double) hz / fc);
        if (type == 0) return 1.0 / (sj * sj + sj / q + 1.0);                       // passe-bas
        if (type == 1) return (sj * sj) / (sj * sj + sj / q + 1.0);                 // passe-haut
        const double A = std::pow (10.0, gainDb / 40.0), k = 1.0 / (q * A);        // cloche
        return (sj * sj + sj * k * A * A + 1.0) / (sj * sj + sj * k + 1.0);
    };
    if (! s.on)
        return 0.0f;
    C h (1.0, 0.0);
    if (s.lcHz > lcMin + 0.5f)
    {
        if (s.lcSteep) h *= section (s.lcHz, butterQ24[0], 1, 0) * section (s.lcHz, butterQ24[1], 1, 0);
        else           h *= section (s.lcHz, butterQ12, 1, 0);
    }
    if (std::abs (s.b1Db) >= 0.01f) h *= section (s.b1Hz, proportionalQ (s.b1Q, s.b1Db), 2, s.b1Db);
    if (std::abs (s.b2Db) >= 0.01f) h *= section (s.b2Hz, proportionalQ (s.b2Q, s.b2Db), 2, s.b2Db);
    if (s.hcHz < hcMax - 1.0f)
    {
        if (s.hcSteep) h *= section (s.hcHz, butterQ24[0], 0, 0) * section (s.hcHz, butterQ24[1], 0, 0);
        else           h *= section (s.hcHz, butterQ12, 0, 0);
    }
    return (float) (20.0 * std::log10 (juce::jmax (1.0e-9, std::abs (h)))) + s.outputDb;
}

} // namespace ccb
