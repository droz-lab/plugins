#include "ShaperEngine.h"
#include <cmath>

namespace shaper
{

void CompiledSlot::compile (const Pattern& p)
{
    numSteps = juce::jlimit (1, maxSteps, p.numSteps);
    stepBeats = p.stepBeats();
    for (int s = 0; s < maxSteps; ++s)
    {
        const auto& st = p.steps[(size_t) s];
        ratchet[s] = juce::jlimit (1, 4, st.ratchet);
        for (int i = 0; i <= tableSize; ++i)
        {
            const float x = (float) i / (float) tableSize;
            table[s][i] = st.evaluateBase (x);
        }
    }
}

float CompiledSlot::lookup (int step, float x) const noexcept
{
    const int r = ratchet[step];
    if (r > 1)
    {
        x *= (float) r;
        x -= std::floor (x);
    }
    const float f = juce::jlimit (0.0f, 1.0f, x) * (float) tableSize;
    const int i = juce::jmin ((int) f, tableSize - 1);
    const float t = f - (float) i;
    const float* row = table[step];
    return row[i] + (row[i + 1] - row[i]) * t;
}

//==============================================================================
void ShaperEngine::prepare (double sr, int)
{
    sampleRate = sr > 0.0 ? sr : 44100.0;
    amount.reset (sampleRate, 0.03);
    outGain.reset (sampleRate, 0.03);
    reset();
}

void ShaperEngine::reset()
{
    gainState = 1.0f;
    amount.setCurrentAndTargetValue (1.0f);
    outGain.setCurrentAndTargetValue (1.0f);
    lastBin = -1;
}

void ShaperEngine::publish (const std::array<Pattern, numBanks>& patterns)
{
    auto& b = bank.writeBuffer();
    for (int i = 0; i < numBanks; ++i)
        b.slots[i].compile (patterns[(size_t) i]);
    bank.publish();
}

void ShaperEngine::locate (double pos, const CompiledSlot& slot, float swing, int& step, float& local) noexcept
{
    const double sb = slot.stepBeats;
    const int n = slot.numSteps;
    const double len = sb * n;
    pos = std::fmod (pos, len);
    if (pos < 0.0) pos += len;

    const double u = pos / sb;                 // en pas (0..n)
    const int pair = (int) (u * 0.5);
    const int first = pair * 2;
    if (swing > 0.0f && first + 1 < n)
    {
        // Le premier pas de chaque paire s'allonge : la frontiere passe de 1 a 1 + swing/2
        const double b = 1.0 + 0.5 * (double) swing;
        const double v = u - first;            // 0..2
        if (v < b) { step = first;     local = (float) (v / b); }
        else       { step = first + 1; local = (float) ((v - b) / (2.0 - b)); }
    }
    else
    {
        step = juce::jlimit (0, n - 1, (int) u);
        local = (float) (u - step);
    }
    step = juce::jlimit (0, n - 1, step);
    local = juce::jlimit (0.0f, 1.0f, local);
}

void ShaperEngine::process (juce::AudioBuffer<float>& buffer, const Settings& s, const Transport& t)
{
    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (numSamples == 0) return;

    const auto& bk = bank.read();
    const int slotIndex = juce::jlimit (0, numBanks - 1, s.slot);
    const auto& slot = bk.slots[slotIndex];
    playingSlot.store (slotIndex, std::memory_order_relaxed);

    const double bpm = (t.bpm > 1.0 && t.bpm < 1000.0) ? t.bpm : 120.0;
    const double beatsPerSample = bpm / 60.0 / sampleRate;
    double ppq = t.playing ? t.ppq : freePpq;

    amount.setTargetValue (s.bypass ? 0.0f : juce::jlimit (0.0f, 1.0f, s.mix));
    outGain.setTargetValue (s.bypass ? 1.0f : juce::Decibels::decibelsToGain (s.outputDb));

    // Lissage a un pole : constante de temps en ms (plancher minuscule pour eviter les clics numeriques)
    const float tauMs = juce::jmax (0.05f, s.smoothMs);
    const float coef = 1.0f - std::exp (-1.0f / (tauMs * 0.001f * (float) sampleRate));
    const float swing = juce::jlimit (0.0f, 1.0f, s.swing);

    auto* l = buffer.getWritePointer (0);
    auto* r = numCh > 1 ? buffer.getWritePointer (1) : nullptr;

    float lastPhase = -1.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        int step; float local;
        locate (ppq, slot, swing, step, local);
        const float curve = slot.lookup (step, local);

        const float a = amount.getNextValue();
        const float target = 1.0f - a * (1.0f - curve);
        gainState += (target - gainState) * coef;
        const float g = gainState * outGain.getNextValue();

        const float inL = l[i], inR = r != nullptr ? r[i] : inL;
        l[i] = inL * g;
        if (r != nullptr) r[i] = inR * g;

        // Enveloppe pour l'affichage, rangee par position dans le pattern
        lastPhase = ((float) step + local) / (float) slot.numSteps;
        const int bin = juce::jlimit (0, numBins - 1, (int) (lastPhase * numBins));
        if (bin != lastBin)
        {
            if (lastBin >= 0)
            {
                inBins[lastBin].store (binIn, std::memory_order_relaxed);
                outBins[lastBin].store (binOut, std::memory_order_relaxed);
            }
            lastBin = bin;
            binIn = binOut = 0.0f;
        }
        binIn  = juce::jmax (binIn,  std::abs (inL),  std::abs (inR));
        binOut = juce::jmax (binOut, std::abs (l[i]), r != nullptr ? std::abs (r[i]) : 0.0f);

        ppq += beatsPerSample;
    }
    if (lastBin >= 0)
    {
        inBins[lastBin].store (binIn, std::memory_order_relaxed);
        outBins[lastBin].store (binOut, std::memory_order_relaxed);
    }

    // Recopie mono -> autres canaux eventuels
    for (int c = 2; c < numCh; ++c)
        buffer.copyFrom (c, 0, buffer, 0, 0, numSamples);

    freePpq = t.playing ? ppq : std::fmod (ppq, 4096.0);
    playhead.store (lastPhase, std::memory_order_relaxed);
    currentGain.store (gainState, std::memory_order_relaxed);
}

void ShaperEngine::renderCurve (float* dest, int n, const Settings& s, const Transport& t) noexcept
{
    if (n <= 0) return;
    const auto& bk = bank.read();
    const int slotIndex = juce::jlimit (0, numBanks - 1, s.slot);
    const auto& slot = bk.slots[slotIndex];
    playingSlot.store (slotIndex, std::memory_order_relaxed);

    const double bpm = (t.bpm > 1.0 && t.bpm < 1000.0) ? t.bpm : 120.0;
    const double beatsPerSample = bpm / 60.0 / sampleRate;
    double ppq = t.playing ? t.ppq : freePpq;

    const float tauMs = juce::jmax (0.05f, s.smoothMs);
    const float coef = 1.0f - std::exp (-1.0f / (tauMs * 0.001f * (float) sampleRate));
    const float swing = juce::jlimit (0.0f, 1.0f, s.swing);

    float lastPhase = -1.0f;
    for (int i = 0; i < n; ++i)
    {
        int step; float local;
        locate (ppq, slot, swing, step, local);
        const float curve = slot.lookup (step, local);
        gainState += (curve - gainState) * coef;
        dest[i] = gainState;
        lastPhase = ((float) step + local) / (float) slot.numSteps;
        ppq += beatsPerSample;
    }
    if (! std::isfinite (gainState)) gainState = 0.0f;
    freePpq = t.playing ? ppq : std::fmod (ppq, 4096.0);
    playhead.store (lastPhase, std::memory_order_relaxed);
    currentGain.store (gainState, std::memory_order_relaxed);
}

} // namespace shaper
