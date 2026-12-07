#include "RackSpectrum.h"

namespace ccb
{

RackSpectrum::RackSpectrum (Reader r, std::function<double()> sr) : reader (std::move (r)), rate (std::move (sr))
{
    ring.assign ((size_t) fftSize, 0.0f);
    fftData.assign ((size_t) fftSize * 2, 0.0f);
    pull.assign ((size_t) fftSize, 0.0f);
    spectrumDb.assign ((size_t) fftSize / 2, -120.0f);
    peakTrail.assign ((size_t) fftSize / 2, -120.0f);
}

void RackSpectrum::update()
{
    if (! reader) return;
    int got;
    while ((got = reader (pull.data(), (int) pull.size())) > 0)
    {
        for (int i = 0; i < got; ++i)
        {
            ring[(size_t) ringPos] = pull[(size_t) i];
            ringPos = (ringPos + 1) & (fftSize - 1);
        }
        gotData = true;
    }
    if (! gotData) return;

    for (int i = 0; i < fftSize; ++i)
        fftData[(size_t) i] = ring[(size_t) ((ringPos + i) & (fftSize - 1))];
    std::fill (fftData.begin() + fftSize, fftData.end(), 0.0f);
    window.multiplyWithWindowingTable (fftData.data(), (size_t) fftSize);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const float norm = 4.0f / fftSize;
    for (size_t b = 1; b < spectrumDb.size(); ++b)
    {
        const float db = juce::Decibels::gainToDecibels (fftData[b] * norm, -120.0f);
        auto& s = spectrumDb[b];
        s = db > s ? db : s + (db - s) * 0.16f;
        auto& p = peakTrail[b];
        p = s > p ? s : p - 0.35f;          // la trainee s'efface tres lentement (~10 dB/s)
    }
}

float RackSpectrum::bandValue (const std::vector<float>& v, double f0, double f1) const
{
    const double fs = rate ? rate() : 48000.0;
    if (fs <= 0.0) return -120.0f;
    int b0 = juce::jmax (1, (int) (f0 / fs * fftSize)), b1 = juce::jmax (b0, (int) (f1 / fs * fftSize));
    b1 = juce::jmin (b1, (int) v.size() - 1);
    float m = -120.0f;
    for (int b = b0; b <= b1; ++b) m = juce::jmax (m, v[(size_t) b]);
    return m + 3.0f * (float) std::log2 (juce::jmax (1.0, f0) / 1000.0);
}

float RackSpectrum::levelDb (double f0, double f1) const { return bandValue (spectrumDb, f0, f1); }
float RackSpectrum::peakDb (double f0, double f1) const  { return bandValue (peakTrail, f0, f1); }

juce::Path RackSpectrum::path (juce::Rectangle<float> a, float fLo, float fHi, float floorDb, float topDb, bool peaks, float step) const
{
    juce::Path p;
    if (! gotData) return p;
    const double fs = rate ? rate() : 48000.0;
    if (fs <= 0.0) return p;
    const auto& v = peaks ? peakTrail : spectrumDb;
    const float k = std::log (fHi / fLo);

    // Lissage par sixieme d'octave (moyenne en puissance) : une courbe qui coule,
    // pas une foret de pics
    std::vector<float> ys;
    for (float x = a.getX(); x <= a.getRight() + 0.01f; x += step)
    {
        const double f = fLo * std::exp ((x - a.getX()) / a.getWidth() * k);
        const double f0 = f * 0.9439, f1 = f * 1.0595;
        int b0 = juce::jmax (1, (int) (f0 / fs * fftSize)), b1 = juce::jmax (b0, (int) (f1 / fs * fftSize));
        b1 = juce::jmin (b1, (int) v.size() - 1);
        double pw = 0.0;
        for (int b = b0; b <= b1; ++b) pw += std::pow (10.0, v[(size_t) b] * 0.1);
        const float db = (float) (10.0 * std::log10 (juce::jmax (1.0e-12, pw / (b1 - b0 + 1)))) + 3.0f * (float) std::log2 (f / 1000.0);
        const float t = juce::jlimit (0.0f, 1.0f, (db - floorDb) / (topDb - floorDb));
        ys.push_back (a.getBottom() - t * a.getHeight());
    }
    for (int pass = 0; pass < 2; ++pass)
        for (size_t i = 1; i + 1 < ys.size(); ++i)
            ys[i] = 0.25f * ys[i - 1] + 0.5f * ys[i] + 0.25f * ys[i + 1];
    for (size_t i = 0; i < ys.size(); ++i)
    {
        const float x = a.getX() + (float) i * step;
        if (i == 0) p.startNewSubPath (x, ys[i]); else p.lineTo (x, ys[i]);
    }
    return p;
}

} // namespace ccb
