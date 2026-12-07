// Tests DSP de CCB Tape (TapeProcessor).

#include "TestCommon.h"
#include "dsp/TapeProcessor.h"

using Tape = ccb::TapeProcessor;

namespace
{
using namespace ccbtest;

enum class Signal { sine, loudSine, noise, silence };

juce::AudioBuffer<float> makeSignal (Signal sig, double fs, int len, float freq = 1000.0f, float amp = 0.25f)
{
    juce::AudioBuffer<float> b (2, len);
    std::mt19937 rng (1234);
    std::uniform_real_distribution<float> uni (-1.0f, 1.0f);
    for (int i = 0; i < len; ++i)
    {
        float l = 0.0f, r = 0.0f;
        switch (sig)
        {
            case Signal::sine:     l = r = amp * std::sin (juce::MathConstants<float>::twoPi * freq * (float) i / (float) fs); break;
            case Signal::loudSine: l = r = 4.0f * std::sin (juce::MathConstants<float>::twoPi * 110.0f * (float) i / (float) fs); break;
            case Signal::noise:    l = uni (rng); r = uni (rng); break;
            case Signal::silence:  break;
        }
        b.setSample (0, i, l);
        b.setSample (1, i, r);
    }
    return b;
}

/** Traite tout le tampon, avec des blocs de taille fixe (blockSize > 0)
    ou de tailles aleatoires entre 1 et maxBlock (blockSize == 0). */
juce::AudioBuffer<float> run (const Tape::Settings& s, const juce::AudioBuffer<float>& in,
                              double fs, int blockSize, int maxBlock = 1024, Tape* keep = nullptr)
{
    Tape local;
    Tape& tape = keep != nullptr ? *keep : local;
    tape.setSettings (s);
    tape.prepare (fs, maxBlock);

    auto out = in;
    std::mt19937 rng (99);
    std::uniform_int_distribution<int> sizes (1, maxBlock);
    int pos = 0;
    while (pos < out.getNumSamples())
    {
        const int n = juce::jmin (blockSize > 0 ? blockSize : sizes (rng), out.getNumSamples() - pos);
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, n);
        tape.process (view);
        pos += n;
    }
    return out;
}

bool allFinite (const juce::AudioBuffer<float>& b, float limit, float* peakOut = nullptr)
{
    float peak = 0.0f;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float v = b.getSample (c, i);
            if (! std::isfinite (v)) return false;
            peak = juce::jmax (peak, std::abs (v));
        }
    if (peakOut != nullptr) *peakOut = peak;
    return peak < limit;
}

Tape::Settings neutral()
{
    Tape::Settings s;
    s.drive = 0.0f; s.wow = 0.0f; s.flutter = 0.0f; s.stereoDrift = 0.0f;
    s.hiss = 0.0f; s.tone = 0.0f; s.mix = 1.0f; s.outputDb = 0.0f;
    s.speed = Tape::Speed::ips15;
    return s;
}

const char* osName (Tape::Oversampling o) { return o == Tape::Oversampling::x1 ? "1x" : o == Tape::Oversampling::x2 ? "2x" : "4x"; }

//==============================================================================
void testLatency()
{
    std::printf ("\nLatence annoncee\n");
    for (double fs : { 44100.0, 96000.0 })
        for (auto o : { Tape::Oversampling::x1, Tape::Oversampling::x2, Tape::Oversampling::x4 })
        {
            Tape t; auto s = neutral(); s.oversampling = o; t.setSettings (s); t.prepare (fs, 512);
            std::printf ("  %g Hz, %s : %d echantillons (%.2f ms)\n", fs, osName (o),
                         t.getLatencySamples(), 1000.0 * t.getLatencySamples() / fs);
            if (o == Tape::Oversampling::x1)
                check (t.getLatencySamples() == 0, "aucune latence en 1x");
        }
}

void testExtremes()
{
    std::printf ("\nAucune sortie NaN / inf, reglages extremes, 4 frequences, blocs aleatoires\n");
    int combos = 0, bad = 0;
    float worst = 0.0f;
    for (double fs : { 44100.0, 48000.0, 88200.0, 96000.0 })
        for (auto sig : { Signal::sine, Signal::loudSine, Signal::noise, Signal::silence })
        {
            const auto in = makeSignal (sig, fs, (int) (fs * 0.25), 100.0f, 1.0f);
            for (float drive : { 0.0f, 1.0f })
            for (float tone : { -1.0f, 1.0f })
            for (auto os : { Tape::Oversampling::x1, Tape::Oversampling::x2, Tape::Oversampling::x4 })
            for (auto sp : { Tape::Speed::ips7_5, Tape::Speed::ips15, Tape::Speed::ips30 })
            for (bool ag : { false, true })
            for (float rate : { 0.3f, 2.0f })
            {
                Tape::Settings s;
                s.drive = drive; s.tone = tone; s.oversampling = os; s.speed = sp; s.autoGain = ag;
                s.wow = 1.0f; s.flutter = 1.0f; s.wowRate = rate; s.stereoDrift = 1.0f; s.hiss = 1.0f;
                s.mix = 1.0f; s.outputDb = 12.0f;
                float peak = 0.0f;
                const auto out = run (s, in, fs, 0);
                ++combos;
                if (! allFinite (out, 100.0f, &peak)) ++bad;
                worst = juce::jmax (worst, peak);
            }
        }
    check (bad == 0, juce::String (combos) + " combinaisons, " + juce::String (bad)
                     + " en echec, crete max " + juce::String (juce::Decibels::gainToDecibels (worst), 1) + " dBFS");
}

void testMixZero()
{
    std::printf ("\nMix a 0 %% = signal dry (a la latence pres)\n");
    const double fs = 48000.0;
    const auto in = makeSignal (Signal::noise, fs, (int) fs);
    for (auto os : { Tape::Oversampling::x1, Tape::Oversampling::x2, Tape::Oversampling::x4 })
    {
        Tape::Settings s; // reglages par defaut, avec du souffle pour verifier qu'il ne fuit pas
        s.mix = 0.0f; s.outputDb = 0.0f; s.hiss = 1.0f; s.drive = 1.0f; s.oversampling = os;
        Tape t;
        const auto out = run (s, in, fs, 0, 1024, &t);
        const int lat = t.getLatencySamples();
        float maxDiff = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = lat; i < in.getNumSamples(); ++i)
                maxDiff = juce::jmax (maxDiff, std::abs (out.getSample (c, i) - in.getSample (c, i - lat)));
        check (maxDiff < 1.0e-6f, juce::String (osName (os)) + " : ecart max " + juce::String (maxDiff, 9)
                                  + " (latence " + juce::String (lat) + ")");
    }
}

void testTransparency()
{
    std::printf ("\nDrive 0, wow/flutter 0, hiss 0 : sortie tres proche de l'entree (sinus 1 kHz, -12 dBFS)\n");
    const double fs = 48000.0;
    const auto in = makeSignal (Signal::sine, fs, (int) fs);
    for (bool ag : { true, false })
        for (auto os : { Tape::Oversampling::x1, Tape::Oversampling::x2, Tape::Oversampling::x4 })
        {
            auto s = neutral(); s.oversampling = os; s.autoGain = ag;
            Tape t;
            const auto out = run (s, in, fs, 512, 512, &t);
            const int lat = t.getLatencySamples();
            const int start = (int) fs / 2, len = (int) fs / 2 - lat;
            double num = 0.0, ea = 0.0, eb = 0.0;
            for (int i = start; i < start + len; ++i)
            {
                const double a = in.getSample (0, i), b = out.getSample (0, i + lat);
                num += a * b; ea += a * a; eb += b * b;
            }
            const double corr = num / std::sqrt (ea * eb);
            const double diffDb = 20.0 * std::log10 (std::sqrt (eb / ea));
            check (std::abs (diffDb) < 0.5 && corr > 0.99,
                   juce::String (osName (os)) + (ag ? ", auto gain" : ", sans auto gain")
                   + " : niveau " + juce::String (diffDb, 3) + " dB, correlation " + juce::String (corr, 5));
        }
}

void testDc()
{
    std::printf ("\nPas de derive du niveau DC (10 s, drive 100 %%, asymetrie maximale)\n");
    const double fs = 48000.0;
    for (auto sig : { Signal::noise, Signal::sine })
        for (bool ag : { true, false })
        {
            Tape::Settings s; s.drive = 1.0f; s.autoGain = ag; s.hiss = 0.5f;
            const auto in = makeSignal (sig, fs, (int) (fs * 10), 220.0f, 0.5f);
            const auto out = run (s, in, fs, 256);
            double worst = 0.0;
            for (int sec = 1; sec < 10; ++sec)
                for (int c = 0; c < 2; ++c)
                {
                    double m = 0.0;
                    for (int i = 0; i < (int) fs; ++i) m += out.getSample (c, sec * (int) fs + i);
                    worst = juce::jmax (worst, std::abs (m / fs));
                }
            check (worst < 1.0e-3, juce::String (sig == Signal::noise ? "bruit" : "sinus") + (ag ? ", auto gain" : "")
                                   + " : DC max par seconde " + juce::String (worst, 7));
        }
}

void testBlockSizeIndependence()
{
    std::printf ("\nMeme rendu quelle que soit la taille de bloc (l'export sonne comme l'ecoute)\n");
    const double fs = 44100.0;
    const auto in = makeSignal (Signal::noise, fs, (int) fs);
    for (auto os : { Tape::Oversampling::x1, Tape::Oversampling::x4 })
    {
        Tape::Settings s; s.hiss = 0.5f; s.wow = 0.8f; s.flutter = 0.8f; s.stereoDrift = 0.7f; s.oversampling = os;
        const auto a = run (s, in, fs, 512, 512);
        const auto b = run (s, in, fs, 0, 512);
        float maxDiff = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < in.getNumSamples(); ++i)
                maxDiff = juce::jmax (maxDiff, std::abs (a.getSample (c, i) - b.getSample (c, i)));
        check (maxDiff < 1.0e-5f, juce::String (osName (os)) + " : ecart max " + juce::String (maxDiff, 9));
    }
}

void testDriveAddsHarmonics()
{
    std::printf ("\nLe drive colore bien le son (harmoniques paires et impaires)\n");
    const double fs = 48000.0;
    const auto in = makeSignal (Signal::sine, fs, (int) fs, 1000.0f, 0.5f);
    auto s = neutral(); s.drive = 0.8f; s.oversampling = Tape::Oversampling::x4;
    const auto out = run (s, in, fs, 512);
    auto harmonic = [&] (int h)
    {
        double re = 0.0, im = 0.0;
        const int start = (int) fs / 2, len = (int) fs / 2;
        for (int i = start; i < start + len; ++i)
        {
            const double ph = juce::MathConstants<double>::twoPi * 1000.0 * h * i / fs;
            re += out.getSample (0, i) * std::cos (ph); im += out.getSample (0, i) * std::sin (ph);
        }
        return 2.0 * std::sqrt (re * re + im * im) / len;
    };
    const double h1 = harmonic (1), h2 = harmonic (2), h3 = harmonic (3);
    check (h2 / h1 > 1.0e-3 && h3 / h1 > 1.0e-3,
           "H2 " + juce::String (juce::Decibels::gainToDecibels (h2 / h1), 1) + " dB, H3 "
           + juce::String (juce::Decibels::gainToDecibels (h3 / h1), 1) + " dB sous le fondamental");
}

void testRandomizer()
{
    std::printf ("\nRandomisation (Amount)\n");
    juce::Random rng (42);
    bool zeroKeeps = true, fullInRange = true, smallIsSmall = true, discreteOk = true;
    for (int i = 0; i < 2000; ++i)
    {
        const float cur = rng.nextFloat() * 100.0f;
        zeroKeeps   &= juce::exactlyEqual (ccb::Randomizer::pick (cur, 10.0f, 80.0f, 0.0f, false, rng), cur);
        const float full = ccb::Randomizer::pick (cur, 10.0f, 80.0f, 1.0f, false, rng);
        fullInRange &= full >= 10.0f && full <= 80.0f;
        smallIsSmall &= std::abs (ccb::Randomizer::pick (cur, 10.0f, 80.0f, 0.1f, false, rng) - cur) <= 0.1f * 100.0f;
        const float d = ccb::Randomizer::pick (1.0f, 0.0f, 2.0f, 1.0f, true, rng);
        discreteOk &= juce::exactlyEqual (d, 0.0f) || juce::exactlyEqual (d, 1.0f) || juce::exactlyEqual (d, 2.0f);
    }
    check (zeroKeeps, "Amount 0 % : rien ne bouge");
    check (fullInRange, "Amount 100 % : tirage toujours dans la plage musicale");
    check (smallIsSmall, "Amount 10 % : petite variation autour du reglage");
    check (discreteOk, "Choix (vitesse) : toujours une valeur valide");

    ccb::Randomizer r;
    ccb::TapeProcessor::addRandomRanges (r);
    bool safe = true;
    for (const auto& range : r.getRanges())
        safe &= range.paramID != Tape::IDs::output && range.paramID != Tape::IDs::bypass
             && range.paramID != Tape::IDs::oversampling && range.paramID != Tape::IDs::autoGain;
    check (safe, "Output, Bypass, Oversampling et Auto Gain ne sont jamais tires au sort");
}

int render (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs)
{
    struct Preset { const char* file; std::function<void (Tape::Settings&)> set; };
    const Preset presets[] = {
        { "01_tape_defaut.wav",       [] (Tape::Settings&) {} },
        { "02_tape_chaude_15ips.wav", [] (Tape::Settings& s) { s.drive = 0.65f; s.wow = 0.3f; s.flutter = 0.25f; s.hiss = 0.2f; } },
        { "03_cassette_usee_7ips.wav",[] (Tape::Settings& s) { s.drive = 0.8f; s.speed = Tape::Speed::ips7_5; s.wow = 0.75f;
                                                               s.wowRate = 0.5f; s.flutter = 0.5f; s.stereoDrift = 0.6f;
                                                               s.hiss = 0.45f; s.tone = -0.3f; } },
        { "04_master_30ips.wav",      [] (Tape::Settings& s) { s.drive = 0.45f; s.speed = Tape::Speed::ips30; s.wow = 0.05f;
                                                               s.flutter = 0.05f; s.tone = 0.15f; s.oversampling = Tape::Oversampling::x4; } },
    };

    for (const auto& p : presets)
    {
        Tape::Settings s;
        p.set (s);
        Tape t;
        auto out = run (s, dry, fs, 512, 512, &t);
        // on retire la latence pour que les fichiers soient alignes avec le sec
        const int lat = t.getLatencySamples();
        juce::AudioBuffer<float> aligned (2, out.getNumSamples() - lat);
        for (int c = 0; c < 2; ++c) aligned.copyFrom (c, 0, out, c, lat, aligned.getNumSamples());
        writeWav (dir.getChildFile (p.file), aligned, fs);
        std::printf ("  %s (latence %d)\n", p.file, lat);
    }
    return 0;
}
} // namespace

namespace ccbtest
{
void runTapeTests()
{
    std::printf ("CCB Tests - TapeProcessor\n");
    testLatency();
    testMixZero();
    testTransparency();
    testDc();
    testBlockSizeIndependence();
    testDriveAddsHarmonics();
    testRandomizer();
    testExtremes();
}

void renderTape (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs)
{
    render (dir, dry, fs);
}
} // namespace ccbtest
