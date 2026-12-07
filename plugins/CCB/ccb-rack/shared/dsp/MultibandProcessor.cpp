#include "MultibandProcessor.h"
#include "util/ParamSource.h"

namespace ccb
{

using APVTS = juce::AudioProcessorValueTreeState;

namespace
{
    constexpr float smoothingSeconds = 0.05f;
    constexpr double butterQ = 0.70710678;

    inline float lerp (float a, float b, float t) noexcept { return a + (b - a) * t; }
    inline float toDb (float g) noexcept { return 8.6858896f * std::log (std::max (g, 1.0e-6f)); }
}

void MultibandProcessor::addParameters (APVTS::ParameterLayout& layout)
{
    using namespace juce;
    auto pct = AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v)) + " %"; });
    auto db  = AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; });
    auto style = AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float v, int) { return v < 5.0f ? String ("Classic") : (v > 95.0f ? String ("OTT") : String (juce::roundToInt (v)) + " % OTT"); });
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::on, 1 }, "Multiband On", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::amount, 1 }, "Multiband Amount", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 40.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::style, 1 }, "Multiband Style", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, style));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::time, 1 }, "Multiband Time", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 40.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::input, 1 }, "Multiband Input", NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, db));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::output, 1 }, "Multiband Output", NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, db));
}

void MultibandProcessor::attach (APVTS& state)
{
    params.on     = ccb::rawParam (state, IDs::on);
    params.amount = ccb::rawParam (state, IDs::amount);
    params.style  = ccb::rawParam (state, IDs::style);
    params.time   = ccb::rawParam (state, IDs::time);
    params.input  = ccb::rawParam (state, IDs::input);
    params.output = ccb::rawParam (state, IDs::output);
    isAttached = params.on && params.amount && params.style && params.time && params.input && params.output;
    jassert (isAttached);
}

MultibandProcessor::Settings MultibandProcessor::readSettings() const noexcept
{
    if (! isAttached)
        return manual;
    Settings s;
    s.on       = params.on->load() > 0.5f;
    s.amount   = params.amount->load() * 0.01f;
    s.style    = params.style->load() * 0.01f;
    s.time     = params.time->load() * 0.01f;
    s.inputDb  = params.input->load();
    s.outputDb = params.output->load();
    return s;
}

float MultibandProcessor::staticGainDb (float L, float s) noexcept
{
    s = juce::jlimit (0.0f, 1.0f, s);
    // Vers le bas
    const float thr = lerp (-18.0f, -30.0f, s);
    const float ratio = lerp (3.0f, 30.0f, s * s);
    const float knee = lerp (8.0f, 2.0f, s);
    const float slope = 1.0f - 1.0f / ratio;
    auto downAt = [=] (float level)
    {
        const float over = level - thr;
        if (2.0f * over >= knee)      return -slope * over;
        if (2.0f * over > -knee)      { const float t = over + 0.5f * knee; return -slope * t * t / (2.0f * knee); }
        return 0.0f;
    };

    // Vers le haut (remonte ce qui est faible), jamais le silence
    const float thrUp = lerp (-50.0f, -40.0f, s);
    const float upRatio = lerp (1.15f, 3.5f, s);
    const float maxUp = lerp (3.0f, 24.0f, s);
    float up = juce::jmin (maxUp, juce::jmax (0.0f, (thrUp - L) * (1.0f - 1.0f / upRatio)));
    up *= juce::jlimit (0.0f, 1.0f, (L + 90.0f) / 20.0f);

    // Compensation progressive : environ 40 % de la reduction subie par une bande forte
    // (-14 dB). Classic : +1 dB environ ; a fond vers OTT : +6 dB environ (avant : +15,5 dB,
    // beaucoup trop fort a l'ecoute).
    const float makeup = makeupAmount * -downAt (makeupReferenceDb);
    return downAt (L) + up + makeup;
}

void MultibandProcessor::prepare (double sampleRate, int)
{
    fs = sampleRate > 0.0 ? sampleRate : 48000.0;
    for (int st = 0; st < 2; ++st)
    {
        lp1[st].setLowPass (fs, crossLowHz, butterQ);
        hp1[st].setHighPass (fs, crossLowHz, butterQ);
        lp2[st].setLowPass (fs, crossHighHz, butterQ);
        hp2[st].setHighPass (fs, crossHighHz, butterQ);
        apL[st].setLowPass (fs, crossHighHz, butterQ);
        apH[st].setHighPass (fs, crossHighHz, butterQ);
    }
    for (auto* sm : { &amountSm, &styleSm, &inSm, &outSm, &onSm })
        sm->reset (fs, smoothingSeconds);
    reset();
}

void MultibandProcessor::reset()
{
    const auto s = readSettings();
    amountSm.setCurrentAndTargetValue (s.amount);
    styleSm.setCurrentAndTargetValue (s.style);
    inSm.setCurrentAndTargetValue (detail::dbToGain (s.inputDb));
    outSm.setCurrentAndTargetValue (detail::dbToGain (s.outputDb));
    onSm.setCurrentAndTargetValue (s.on ? 1.0f : 0.0f);
    timeValue = s.time;
    for (auto* arr : { lp1, hp1, lp2, hp2, apL, apH })
        for (int st = 0; st < 2; ++st) arr[st].reset();
    for (int b = 0; b < numBands; ++b) { env[b] = fastEnv[b] = -100.0f; gainDb[b] = 0.0f; bandGainMeter[(size_t) b].store (0.0f); }
}

void MultibandProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    const int total = buffer.getNumSamples();
    if (numCh == 0 || total == 0)
        return;

    const auto s = readSettings();
    amountSm.setTargetValue (s.amount);
    styleSm.setTargetValue (s.style);
    inSm.setTargetValue (detail::dbToGain (juce::jlimit (-24.0f, 24.0f, s.inputDb)));
    outSm.setTargetValue (detail::dbToGain (juce::jlimit (-24.0f, 24.0f, s.outputDb)));
    onSm.setTargetValue (s.on ? 1.0f : 0.0f);
    timeValue = juce::jlimit (0.0f, 1.0f, s.time);

    if (onSm.getCurrentValue() <= 0.0f && ! onSm.isSmoothing())
    {
        for (int b = 0; b < numBands; ++b) bandGainMeter[(size_t) b].store (0.0f, std::memory_order_relaxed);
        return;
    }

    float* L = buffer.getWritePointer (0);
    float* R = numCh > 1 ? buffer.getWritePointer (1) : nullptr;

    float meterDb[numBands] {};
    for (int start = 0; start < total; start += subBlock)
    {
        const int n = juce::jmin (subBlock, total - start);
        const float style = styleSm.getNextValue(); styleSm.skip (n - 1);
        // Time : attaque 0.3 a 25 ms, relachement 25 a 600 ms ; le style OTT accelere
        const float speed = lerp (1.0f, 0.5f, style);
        const float attMs = lerp (0.3f, 25.0f, timeValue * timeValue) * speed;
        const float relMs = lerp (25.0f, 600.0f, timeValue) * speed;
        const float att = 1.0f - std::exp (-1000.0f / (attMs * (float) fs));
        const float rel = 1.0f - std::exp (-1000.0f / (relMs * (float) fs));
        const float fastFall = 60.0f / (0.02f * (float) fs);    // 60 dB en 20 ms

        for (int i = 0; i < n; ++i)
        {
            const float ig = inSm.getNextValue(), og = outSm.getNextValue();
            const float amt = amountSm.getNextValue(), on = onSm.getNextValue();
            const int idx = start + i;
            float x[2] = { L[idx], R != nullptr ? R[idx] : L[idx] };
            float band[numBands][2];
            for (int c = 0; c < 2; ++c)
            {
                const float in = x[c] * ig;
                const float low  = lp1[1].process (lp1[0].process (in, c), c);
                const float rest = hp1[1].process (hp1[0].process (in, c), c);
                const float mid  = lp2[1].process (lp2[0].process (rest, c), c);
                const float high = hp2[1].process (hp2[0].process (rest, c), c);
                // Le grave passe par le meme dephasage que mid + high (somme a plat)
                const float lowAp = apL[1].process (apL[0].process (low, c), c) + apH[1].process (apH[0].process (low, c), c);
                band[0][c] = lowAp; band[1][c] = mid; band[2][c] = high;
            }

            float y[2] = { 0.0f, 0.0f };
            for (int b = 0; b < numBands; ++b)
            {
                const float lvl = toDb (std::max (std::abs (band[b][0]), std::abs (band[b][1])));
                env[b] += (lvl > env[b] ? att : rel) * (lvl - env[b]);
                // Detecteur de crete instantane : pendant l'attaque, une note forte qui
                // arrive apres un silence n'est jamais remontee (pas d'explosion).
                fastEnv[b] = lvl > fastEnv[b] ? lvl : fastEnv[b] - fastFall;
                const float target = juce::jmin (staticGainDb (env[b], style), staticGainDb (fastEnv[b], style));
                gainDb[b] += 0.02f * (target - gainDb[b]);     // anti-crepitement (~1 ms)
                const float g = detail::dbToGain (gainDb[b] * amt);
                for (int c = 0; c < 2; ++c)
                    y[c] += band[b][c] * g;
                meterDb[b] = gainDb[b] * amt;
            }

            for (int c = 0; c < 2; ++c)
            {
                // Sortie : bandes compressees ; en fondu ON / OFF, on revient a l'entree d'origine
                float out = (y[c] * og) * on + x[c] * (1.0f - on);
                if (! std::isfinite (out)) out = 0.0f;
                if (c == 0) L[idx] = out;
                else if (R != nullptr) R[idx] = out;
            }
        }
    }

    for (auto* arr : { lp1, hp1, lp2, hp2, apL, apH })
        for (int st = 0; st < 2; ++st) arr[st].sanitize();
    for (int b = 0; b < numBands; ++b)
    {
        if (! std::isfinite (env[b])) env[b] = -100.0f;
        if (! std::isfinite (fastEnv[b])) fastEnv[b] = -100.0f;
        if (! std::isfinite (gainDb[b])) gainDb[b] = 0.0f;
        bandGainMeter[(size_t) b].store (meterDb[b], std::memory_order_relaxed);
    }
}

} // namespace ccb
