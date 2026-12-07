#pragma once

#include <juce_dsp/juce_dsp.h>
#include <juce_graphics/juce_graphics.h>
#include <functional>
#include <vector>

namespace ccb
{

/** Analyseur de spectre partage par les ecrans du rack (tranche Filter, EQ, sortie).
    Lit une prise de signal (mono), FFT 4096 points, persistance "phosphore"
    (monte vite, retombe lentement) et trainee des maximums qui s'efface tres lentement. */
class RackSpectrum
{
public:
    using Reader = std::function<int (float*, int)>;
    RackSpectrum (Reader reader, std::function<double()> sampleRate);

    /** A appeler a chaque image (~30 / s). */
    void update();
    bool hasData() const noexcept { return gotData; }

    /** Niveau (dB, pondere +3 dB/oct : un bruit rose parait plat) entre deux frequences. */
    float levelDb (double f0, double f1) const;
    float peakDb (double f0, double f1) const;

    /** Courbe prete a dessiner sur un axe log [fLo, fHi] (0 = bas, 1 = haut de [floorDb, topDb]). */
    juce::Path path (juce::Rectangle<float> area, float fLo, float fHi, float floorDb, float topDb, bool peaks, float step = 2.0f) const;

private:
    float bandValue (const std::vector<float>& v, double f0, double f1) const;

    static constexpr int fftOrder = 12, fftSize = 1 << fftOrder;
    Reader reader;
    std::function<double()> rate;
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::vector<float> ring, fftData, pull, spectrumDb, peakTrail;
    int ringPos = 0;
    bool gotData = false;
};

} // namespace ccb
