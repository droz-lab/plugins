#include "GranularWarp.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <cmath>
#include <complex>

namespace ccb::granular
{

//==============================================================================
// Carte des marqueurs

double WarpMap::srcAtBeat (double beat) const noexcept
{
    if (markers.size() < 2)
        return beat * 0.5;
    size_t k = 0;
    while (k + 2 < markers.size() && beat > markers[k + 1].beat)
        ++k;
    const auto& a = markers[k];
    const auto& b = markers[k + 1];
    const double span = juce::jmax (1.0e-9, b.beat - a.beat);
    return a.src + (beat - a.beat) / span * (b.src - a.src);
}

double WarpMap::beatAtSrc (double src) const noexcept
{
    if (markers.size() < 2)
        return src * 2.0;
    size_t k = 0;
    while (k + 2 < markers.size() && src > markers[k + 1].src)
        ++k;
    const auto& a = markers[k];
    const auto& b = markers[k + 1];
    const double span = juce::jmax (1.0e-9, b.src - a.src);
    return a.beat + (src - a.src) / span * (b.beat - a.beat);
}

std::vector<WarpMarker> WarpMap::defaults (double lengthSeconds, double bpm)
{
    return { { 0.0, 0.0 }, { lengthSeconds, lengthSeconds * bpm / 60.0 } };
}

std::vector<WarpMarker> WarpMap::sanitise (std::vector<WarpMarker> m, double len)
{
    if (len <= 0.0)
        return {};
    if (m.size() < 2)
        return defaults (len, 120.0);
    std::sort (m.begin(), m.end(), [] (const WarpMarker& a, const WarpMarker& b) { return a.src < b.src; });
    m.front() = { 0.0, 0.0 };
    m.back().src = len;
    std::vector<WarpMarker> out { m.front() };
    for (size_t i = 1; i < m.size(); ++i)
    {
        const bool last = i == m.size() - 1;
        if (m[i].src > out.back().src + 1.0e-4 && m[i].beat > out.back().beat + 1.0e-4)
            out.push_back (m[i]);
        else if (last)   // la fin du sample reste toujours un marqueur
        {
            if (out.size() > 1) out.pop_back();
            out.push_back ({ len, juce::jmax (out.back().beat + 0.01, m[i].beat) });
        }
    }
    return out;
}

//==============================================================================
// Analyse : attaques et tempo

WarpAnalysis analyseSample (const SampleData& s)
{
    WarpAnalysis a;
    const int n = s.numFrames(), chans = s.audio.getNumChannels();
    const double fs = s.sampleRate;
    if (n < 2048 || fs <= 0.0)
        return a;

    constexpr int hop = 256, win = 1024;
    const int frames = (n - win) / hop;
    if (frames < 8)
        return a;

    // Energie par trame (signal + sa derivee, pour ne rater ni les graves ni les claquements)
    std::vector<float> energy ((size_t) frames, 0.0f);
    for (int f = 0; f < frames; ++f)
    {
        double e = 0.0;
        for (int c = 0; c < chans; ++c)
        {
            const float* d = s.audio.getReadPointer (c) + f * hop;
            for (int i = 1; i < win; ++i)
            {
                const float dx = d[i] - d[i - 1];
                e += (double) d[i] * d[i] + 4.0 * (double) dx * dx;
            }
        }
        energy[(size_t) f] = (float) (e / (win * chans));
    }

    // Force d'attaque : hausse de l'energie (en log) par rapport aux trames precedentes
    std::vector<float> onset ((size_t) frames, 0.0f);
    for (int f = 0; f < frames; ++f)
    {
        float prev = 0.0f;
        for (int k = 1; k <= 4; ++k)
            prev += f - k >= 0 ? energy[(size_t) (f - k)] : 0.0f;
        prev *= 0.25f;
        onset[(size_t) f] = juce::jmax (0.0f, std::log (energy[(size_t) f] + 1.0e-9f) - std::log (prev + 1.0e-9f));
    }

    double mean = 0.0, sq = 0.0;
    for (float o : onset) { mean += o; sq += (double) o * o; }
    mean /= frames;
    const double sd = std::sqrt (juce::jmax (0.0, sq / frames - mean * mean));
    const float threshold = (float) (mean + 0.5 * sd);
    float maxEnergy = 0.0f;
    for (float e : energy) maxEnergy = juce::jmax (maxEnergy, e);

    const int minGap = (int) (0.05 * fs / hop);
    int last = -minGap;
    for (int f = 0; f < frames; ++f)
    {
        const float o = onset[(size_t) f];
        if (o < threshold || o < 1.0f || f - last < minGap || energy[(size_t) f] < maxEnergy * 1.0e-3f)
            continue;
        bool peak = true;
        for (int d = -3; d <= 3 && peak; ++d)
            if (d != 0 && f + d >= 0 && f + d < frames && onset[(size_t) (f + d)] > o) peak = false;
        if (peak)
        {
            a.transients.push_back ((f * hop + win * 0.5) / fs);
            last = f;
        }
    }

    // Tempo : autocorrelation de la force d'attaque entre 60 et 200 BPM
    const double framesPerSec = fs / hop;
    double bestScore = 0.0, bestBpm = 0.0;
    for (double bpm = 60.0; bpm <= 200.0; bpm += 0.5)
    {
        const double lag = 60.0 / bpm * framesPerSec;
        const int l0 = (int) lag;
        const double fr = lag - l0;
        double score = 0.0;
        for (int f = 0; f + l0 + 1 < frames; ++f)
            score += onset[(size_t) f] * ((1.0 - fr) * onset[(size_t) (f + l0)] + fr * onset[(size_t) (f + l0 + 1)]);
        score /= juce::jmax (1, frames - l0);
        if (score > bestScore) { bestScore = score; bestBpm = bpm; }
    }
    double bpm = bestBpm > 0.0 && a.transients.size() >= 3 ? bestBpm : 120.0;
    while (bpm < 80.0) bpm *= 2.0;
    while (bpm > 160.0) bpm *= 0.5;

    // Boucle : on ajuste pour tomber sur un nombre entier de temps
    const double len = s.lengthSeconds();
    const double beats = len * bpm / 60.0;
    const double whole = std::round (beats);
    if (whole >= 1.0 && std::abs (beats - whole) / whole < 0.06)
        bpm = whole * 60.0 / len;
    a.bpm = juce::jlimit (40.0, 300.0, bpm);
    return a;
}

//==============================================================================
// Rendu du warp

namespace
{
    float readLinear (const float* d, int n, double pos) noexcept
    {
        const int i = (int) std::floor (pos);
        if (i < 0 || i + 1 >= n)
            return (i >= 0 && i < n) ? d[i] : 0.0f;
        const float f = (float) (pos - i);
        return d[i] + f * (d[i + 1] - d[i]);
    }

    std::vector<float> hann (int n)
    {
        std::vector<float> w ((size_t) n);
        for (int i = 0; i < n; ++i)
            w[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) n);
        return w;
    }

    struct Ctx
    {
        const SampleData& src;
        const WarpMap& map;
        double fs, hostBpm;
        int outLen;
        double srcPosAt (double outSample) const   // en echantillons du sample
        {
            return map.srcAtBeat (outSample / fs * hostBpm / 60.0) * fs;
        }
        double outPosAt (double srcSample) const
        {
            return map.beatAtSrc (srcSample / fs) * 60.0 / hostBpm * fs;
        }
    };

    // --- Beats : tranches aux attaques, jouees a vitesse normale, posees sur leur temps
    void renderBeats (const Ctx& c, juce::AudioBuffer<float>& out, const std::vector<double>& transients)
    {
        const int n = c.src.numFrames();
        std::vector<double> cuts { 0.0 };
        for (double t : transients) cuts.push_back (t * c.fs);
        for (auto& m : c.map.get()) cuts.push_back (m.src * c.fs);
        std::sort (cuts.begin(), cuts.end());
        std::vector<double> slices;
        for (double x : cuts)
            if (x < n && (slices.empty() || x - slices.back() > 0.01 * c.fs))
                slices.push_back (x);
        slices.push_back ((double) n);

        const int fadeIn = (int) (0.001 * c.fs), fadeOut = (int) (0.004 * c.fs);
        for (int ch = 0; ch < out.getNumChannels(); ++ch)
        {
            const float* d = c.src.audio.getReadPointer (juce::jmin (ch, c.src.audio.getNumChannels() - 1));
            float* o = out.getWritePointer (ch);
            for (size_t i = 0; i + 1 < slices.size(); ++i)
            {
                const int s0 = (int) slices[i];
                const int o0 = (int) std::round (c.outPosAt (slices[i]));
                const int o1 = (int) std::round (c.outPosAt (slices[i + 1]));
                const int len = juce::jmin ((int) (slices[i + 1] - slices[i]), o1 - o0);
                for (int k = 0; k < len; ++k)
                {
                    const int oi = o0 + k, si = s0 + k;
                    if (oi < 0 || oi >= c.outLen || si >= n) continue;
                    float g = 1.0f;
                    if (k < fadeIn && i > 0) g = (float) k / (float) fadeIn;
                    if (len - k < fadeOut) g *= (float) (len - k) / (float) fadeOut;
                    o[oi] += d[si] * g;
                }
            }
        }
    }

    // --- Texture : grains longs superposes, position un peu floue
    void renderTexture (const Ctx& c, juce::AudioBuffer<float>& out)
    {
        const int g = juce::jmax (64, (int) (0.09 * c.fs)), hop = g / 4;
        const auto w = hann (g);
        juce::Random rnd (1234);
        const int n = c.src.numFrames();
        for (int o0 = -g; o0 < c.outLen; o0 += hop)
        {
            const double centre = c.srcPosAt (o0 + g * 0.5) + (rnd.nextDouble() - 0.5) * 0.5 * g;
            const double start = centre - g * 0.5;
            for (int ch = 0; ch < out.getNumChannels(); ++ch)
            {
                const float* d = c.src.audio.getReadPointer (juce::jmin (ch, c.src.audio.getNumChannels() - 1));
                float* o = out.getWritePointer (ch);
                for (int k = 0; k < g; ++k)
                {
                    const int oi = o0 + k;
                    if (oi >= 0 && oi < c.outLen)
                        o[oi] += 0.65f * w[(size_t) k] * readLinear (d, n, start + k);
                }
            }
        }
    }

    // --- Tones : WSOLA (on cale chaque fenetre sur la forme d'onde la plus ressemblante)
    void renderTones (const Ctx& c, juce::AudioBuffer<float>& out)
    {
        const int N = juce::jmax (128, (int) (0.04 * c.fs)), hop = N / 2, tol = N / 4;
        const auto w = hann (N);
        const int n = c.src.numFrames(), chans = c.src.audio.getNumChannels();
        std::vector<float> mono ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            float v = 0.0f;
            for (int ch = 0; ch < chans; ++ch) v += c.src.audio.getSample (ch, i);
            mono[(size_t) i] = v;
        }
        auto at = [&] (int i) { return (i >= 0 && i < n) ? mono[(size_t) i] : 0.0f; };

        int prevStart = (int) c.srcPosAt (0.0) - N / 2;
        for (int o0 = 0; o0 < c.outLen + N; o0 += hop)
        {
            const int target = (int) c.srcPosAt (o0 + N * 0.5) - N / 2;
            int best = target;
            if (o0 > 0)
            {
                const int natural = prevStart + hop;
                double bestCorr = -1.0e30;
                for (int dlt = -tol; dlt <= tol; dlt += 2)
                {
                    const int cand = target + dlt;
                    double corr = 0.0;
                    for (int k = 0; k < N / 2; k += 2)
                        corr += (double) at (cand + k) * at (natural + k);
                    if (corr > bestCorr) { bestCorr = corr; best = cand; }
                }
            }
            prevStart = best;
            for (int ch = 0; ch < out.getNumChannels(); ++ch)
            {
                const float* d = c.src.audio.getReadPointer (juce::jmin (ch, chans - 1));
                float* o = out.getWritePointer (ch);
                for (int k = 0; k < N; ++k)
                {
                    const int oi = o0 - N / 2 + k, si = best + k;
                    if (oi >= 0 && oi < c.outLen && si >= 0 && si < n)
                        o[oi] += w[(size_t) k] * d[si];
                }
            }
        }
    }

    // --- Complex : vocodeur de phase (hauteur et timbre gardes, transitoires adoucies)
    void renderComplex (const Ctx& c, juce::AudioBuffer<float>& out)
    {
        constexpr int order = 12, N = 1 << order, hop = N / 4, bins = N / 2 + 1;
        juce::dsp::FFT fft (order);
        const auto w = hann (N);
        const int n = c.src.numFrames();
        std::vector<float> a ((size_t) N * 2), b ((size_t) N * 2), y ((size_t) N * 2);
        std::vector<double> phase ((size_t) bins);
        const double twoPi = juce::MathConstants<double>::twoPi;

        for (int ch = 0; ch < out.getNumChannels(); ++ch)
        {
            const float* d = c.src.audio.getReadPointer (juce::jmin (ch, c.src.audio.getNumChannels() - 1));
            float* o = out.getWritePointer (ch);
            bool first = true;
            for (int o0 = -N; o0 < c.outLen; o0 += hop)
            {
                const double centre = c.srcPosAt (o0 + N * 0.5);
                const double s1 = centre - N * 0.5, s0 = s1 - hop;
                std::fill (a.begin(), a.end(), 0.0f);
                std::fill (b.begin(), b.end(), 0.0f);
                for (int k = 0; k < N; ++k)
                {
                    a[(size_t) k] = readLinear (d, n, s0 + k) * w[(size_t) k];
                    b[(size_t) k] = readLinear (d, n, s1 + k) * w[(size_t) k];
                }
                fft.performRealOnlyForwardTransform (a.data(), true);
                fft.performRealOnlyForwardTransform (b.data(), true);
                for (int k = 0; k < bins; ++k)
                {
                    const std::complex<double> A (a[(size_t) k * 2], a[(size_t) k * 2 + 1]);
                    const std::complex<double> B (b[(size_t) k * 2], b[(size_t) k * 2 + 1]);
                    const double expected = twoPi * k * hop / N;
                    double dphi = std::arg (B) - std::arg (A) - expected;
                    dphi -= twoPi * std::round (dphi / twoPi);
                    if (first) phase[(size_t) k] = std::arg (B);
                    else phase[(size_t) k] += expected + dphi;
                    const double mag = std::abs (B);
                    y[(size_t) k * 2] = (float) (mag * std::cos (phase[(size_t) k]));
                    y[(size_t) k * 2 + 1] = (float) (mag * std::sin (phase[(size_t) k]));
                }
                first = false;
                fft.performRealOnlyInverseTransform (y.data());
                for (int k = 0; k < N; ++k)
                {
                    const int oi = o0 + k;
                    if (oi >= 0 && oi < c.outLen)
                        o[oi] += y[(size_t) k] * w[(size_t) k] / 1.5f;   // somme des fenetres^2 a 75 % = 1.5
                }
            }
        }
    }
}

SampleData::Ptr renderWarp (const SampleData& source, const WarpMap& map, WarpMode mode, double hostBpm,
                            const std::vector<double>& transients)
{
    if (source.numFrames() < 64 || map.get().size() < 2 || hostBpm <= 0.0)
        return nullptr;

    const double fs = source.sampleRate;
    const double seconds = juce::jmin (maxSampleSeconds, map.totalBeats() * 60.0 / hostBpm);
    const int outLen = juce::jmax (64, (int) (seconds * fs));

    SampleData::Ptr r = new SampleData();
    r->audio.setSize (source.audio.getNumChannels(), outLen);
    r->audio.clear();
    r->sampleRate = fs;
    r->name = source.name;
    r->path = source.path;
    r->warpTempo = hostBpm;

    const Ctx c { source, map, fs, hostBpm, outLen };
    switch (mode)
    {
        case WarpMode::beats:   renderBeats (c, r->audio, transients); break;
        case WarpMode::tones:   renderTones (c, r->audio); break;
        case WarpMode::texture: renderTexture (c, r->audio); break;
        case WarpMode::complex: renderComplex (c, r->audio); break;
    }
    r->computePeaks();
    return r;
}

} // namespace ccb::granular
