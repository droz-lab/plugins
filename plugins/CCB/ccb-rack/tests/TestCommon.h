#pragma once

// Outils communs aux tests DSP de la suite CCB.

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <cmath>
#include <cstdio>
#include <functional>
#include <random>

namespace ccbtest
{
inline int failures = 0;

inline void check (bool ok, const juce::String& what)
{
    std::printf ("  [%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
    if (! ok) ++failures;
}

//==============================================================================
// Rendus d'ecoute : un synthe "trop propre" (accords en dents de scie + basse)
inline juce::AudioBuffer<float> makeCleanSynth (double fs, double seconds)
{
    const int len = (int) (fs * seconds);
    juce::AudioBuffer<float> b (2, len);
    b.clear();
    const double chords[4][4] = { { 57, 60, 64, 69 }, { 53, 57, 60, 65 }, { 48, 52, 55, 60 }, { 55, 59, 62, 67 } };
    const double bass[4] = { 33, 29, 36, 31 };
    const double beat = 60.0 / 90.0; // 90 BPM
    auto mtof = [] (double m) { return 440.0 * std::pow (2.0, (m - 69.0) / 12.0); };

    auto saw = [&] (double f, double t)   // dent de scie limitee en bande (additive)
    {
        double v = 0.0;
        for (int h = 1; h * f < 0.45 * fs && h < 60; ++h)
            v += std::sin (juce::MathConstants<double>::twoPi * f * h * t) / h;
        return v * 0.55;
    };

    for (int i = 0; i < len; ++i)
    {
        const double t = i / fs;
        const int bar = (int) (t / (4 * beat)) % 4;
        const double tb = std::fmod (t, beat);
        const double padEnv = std::min (1.0, std::fmod (t, 4 * beat) / 0.02) * std::exp (-std::fmod (t, 4 * beat) * 0.35);
        const double bassEnv = std::min (1.0, tb / 0.005) * std::exp (-tb * 4.0);
        double l = 0.0, r = 0.0;
        for (int n = 0; n < 4; ++n)
        {
            const double f = mtof (chords[bar][n]);
            l += saw (f * 1.002, t); r += saw (f * 0.998, t);
        }
        const double bs = std::sin (juce::MathConstants<double>::twoPi * mtof (bass[bar]) * t);
        l = 0.07 * padEnv * l + 0.3 * bassEnv * bs;
        r = 0.07 * padEnv * r + 0.3 * bassEnv * bs;
        b.setSample (0, i, (float) l);
        b.setSample (1, i, (float) r);
    }
    return b;
}

inline bool writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double fs)
{
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> os = std::make_unique<juce::FileOutputStream> (f);
    juce::WavAudioFormat wav;
    const auto opts = juce::AudioFormatWriterOptions().withSampleRate (fs).withNumChannels (2).withBitsPerSample (24);
    auto writer = wav.createWriterFor (os, opts);
    return writer != nullptr && writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

// Une fonction par brique (definies dans <Brique>Tests.cpp)
void runTapeTests();
void renderTape (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs);
void runDistortionTests();
void renderDistortion (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs);
void runDelayTests();
void renderDelay (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs);
void runCrushTests();
void renderCrush (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs);
} // namespace ccbtest

// CCB Comp (CompTests.cpp) : renvoient leur propre nombre d'echecs.
int runCompTests();
int renderComp (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs);

// CCB Noise (NoiseTests.cpp) : renvoient leur propre nombre d'echecs.
// CCB Filter (FilterTests.cpp)
int runFilterTests();
int renderFilter (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs);

// CCB Reverb (ReverbTests.cpp)
int runReverbTests();
int runRackTests();
int dumpRackParams();
int measureMultiband();
int measureDelay();
int renderReverb (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs);
int benchReverb();

int runNoiseTests();
int renderNoise (const juce::File& dir);
int benchNoise();
