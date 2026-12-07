#include "GranularTonal.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <complex>

namespace ccb::granular
{

std::vector<float> computePeaksOf (const juce::AudioBuffer<float>& audio, int numPeaks)
{
    std::vector<float> peaks ((size_t) numPeaks * 2, 0.0f);
    const int n = audio.getNumSamples(), chans = audio.getNumChannels();
    if (n <= 0 || chans <= 0)
        return peaks;
    for (int p = 0; p < numPeaks; ++p)
    {
        const int a = (int) ((int64_t) p * n / numPeaks);
        const int b = juce::jmax (a + 1, (int) ((int64_t) (p + 1) * n / numPeaks));
        float lo = 0.0f, hi = 0.0f;
        for (int c = 0; c < chans; ++c)
        {
            const auto r = juce::FloatVectorOperations::findMinAndMax (audio.getReadPointer (c, a), juce::jmin (b, n) - a);
            lo = juce::jmin (lo, r.getStart());
            hi = juce::jmax (hi, r.getEnd());
        }
        peaks[(size_t) p * 2] = lo;
        peaks[(size_t) p * 2 + 1] = hi;
    }
    return peaks;
}

namespace
{
    // Constantes hors de la fonction : MSVC refuse de les capturer implicitement dans les lambdas
    constexpr int order = 11, N = 1 << order, hop = N / 4, bins = N / 2 + 1;
    constexpr int timeLen = 17, freqLen = 17;      // longueurs des medianes (trames, cases)
    constexpr float margin = 2.0f;                 // le tonal doit depasser les transitoires de x2
    constexpr int half = timeLen / 2;
}

SampleLayers::Ptr separateLayers (const SampleData& s, const std::atomic<bool>* cancel)
{

    const int n = s.numFrames(), chans = s.audio.getNumChannels();
    SampleLayers::Ptr out = new SampleLayers();
    out->source = &s;
    out->tonal.setSize (chans, juce::jmax (1, n));
    out->tonal.clear();
    if (n < N)
    {
        out->transient.makeCopyOf (s.audio);
        out->tonalPeaks = computePeaksOf (out->tonal);
        out->transientPeaks = computePeaksOf (out->transient);
        return out;
    }

    juce::dsp::FFT fft (order);
    std::vector<float> win ((size_t) N);
    for (int i = 0; i < N; ++i)
        win[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) N);

    // Trames centrees sur t * hop (le debut et la fin sont completes par des zeros)
    const int frames = n / hop + 2;
    auto frameStart = [] (int t) { return t * hop - N / 2; };
    std::vector<float> buf ((size_t) N * 2);

    // Magnitudes du melange mono, dans une fenetre glissante de timeLen trames
    std::vector<std::vector<float>> ring ((size_t) timeLen, std::vector<float> ((size_t) bins, 0.0f));
    auto monoMagnitude = [&] (int t, std::vector<float>& dest)
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        const int st = frameStart (t);
        if (t >= 0 && t < frames)
            for (int i = 0; i < N; ++i)
            {
                const int si = st + i;
                if (si < 0 || si >= n) continue;
                float v = 0.0f;
                for (int c = 0; c < chans; ++c) v += s.audio.getSample (c, si);
                buf[(size_t) i] = v * win[(size_t) i];
            }
        fft.performRealOnlyForwardTransform (buf.data(), true);
        for (int k = 0; k < bins; ++k)
            dest[(size_t) k] = std::hypot (buf[(size_t) k * 2], buf[(size_t) k * 2 + 1]);
    };
    for (int j = 0; j < timeLen; ++j)
        monoMagnitude (j - half, ring[(size_t) j]);   // trames -half .. +half

    std::vector<float> mask ((size_t) bins), tmp ((size_t) timeLen), tmpF ((size_t) freqLen);
    for (int t = 0; t < frames; ++t)
    {
        if (cancel != nullptr && cancel->load())
            return nullptr;

        const auto& cur = ring[(size_t) ((t + half) % timeLen)];
        for (int k = 0; k < bins; ++k)
        {
            for (int j = 0; j < timeLen; ++j) tmp[(size_t) j] = ring[(size_t) j][(size_t) k];
            std::nth_element (tmp.begin(), tmp.begin() + half, tmp.end());
            const float h = tmp[(size_t) half];
            int m = 0;
            for (int d = -freqLen / 2; d <= freqLen / 2; ++d)
            {
                const int kk = k + d;
                tmpF[(size_t) m++] = (kk >= 0 && kk < bins) ? cur[(size_t) kk] : 0.0f;
            }
            std::nth_element (tmpF.begin(), tmpF.begin() + freqLen / 2, tmpF.end());
            const float p = tmpF[(size_t) (freqLen / 2)] * margin;
            const float h2 = h * h, p2 = p * p;
            mask[(size_t) k] = h2 + p2 > 1.0e-20f ? h2 / (h2 + p2) : 0.0f;
        }

        // Chaque canal : masque applique, retour au temps, addition-recouvrement
        const int st = frameStart (t);
        for (int c = 0; c < chans; ++c)
        {
            std::fill (buf.begin(), buf.end(), 0.0f);
            for (int i = 0; i < N; ++i)
            {
                const int si = st + i;
                if (si >= 0 && si < n) buf[(size_t) i] = s.audio.getSample (c, si) * win[(size_t) i];
            }
            fft.performRealOnlyForwardTransform (buf.data(), true);
            for (int k = 0; k < bins; ++k)
            {
                buf[(size_t) k * 2] *= mask[(size_t) k];
                buf[(size_t) k * 2 + 1] *= mask[(size_t) k];
            }
            fft.performRealOnlyInverseTransform (buf.data());
            float* o = out->tonal.getWritePointer (c);
            for (int i = 0; i < N; ++i)
            {
                const int si = st + i;
                if (si >= 0 && si < n)
                    o[si] += buf[(size_t) i] * win[(size_t) i] * (1.0f / 1.5f);   // somme des fenetres^2 a 75 % = 1.5
            }
        }

        // La fenetre glisse d'une trame
        monoMagnitude (t + half + 1, ring[(size_t) ((t) % timeLen)]);
    }

    // Transitoires = original - tonal (la somme redonne exactement le sample)
    out->transient.makeCopyOf (s.audio);
    for (int c = 0; c < chans; ++c)
        juce::FloatVectorOperations::subtract (out->transient.getWritePointer (c), out->tonal.getReadPointer (c), n);

    out->tonalPeaks = computePeaksOf (out->tonal);
    out->transientPeaks = computePeaksOf (out->transient);
    return out;
}

} // namespace ccb::granular
