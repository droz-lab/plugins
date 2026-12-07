// Tests DSP de CCB Crush (CrushProcessor).

#include "TestCommon.h"
#include "dsp/CrushProcessor.h"
#include <chrono>
#include <set>

using Crush = ccb::CrushProcessor;
using Mode = Crush::Mode;

namespace
{
using namespace ccbtest;

enum class Sig { sine, noise, silence, impulses, loud };

juce::AudioBuffer<float> makeSignal (Sig s, double fs, double seconds, float freq = 220.0f)
{
    const int len = (int) (fs * seconds);
    juce::AudioBuffer<float> b (2, len);
    b.clear();
    std::mt19937 gen (1234);
    std::uniform_real_distribution<float> u (-1.0f, 1.0f);
    for (int i = 0; i < len; ++i)
    {
        float l = 0.0f, r = 0.0f;
        switch (s)
        {
            case Sig::sine:     l = r = 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * freq * i / fs); break;
            case Sig::noise:    l = 0.3f * u (gen); r = 0.3f * u (gen); break;
            case Sig::silence:  break;
            case Sig::impulses: l = r = (i % (int) (fs * 0.05)) == 0 ? 1.0f : 0.0f; break;
            case Sig::loud:     l = r = 1.4f * (float) std::sin (juce::MathConstants<double>::twoPi * freq * i / fs) + 0.2f * u (gen); break;
        }
        b.setSample (0, i, l);
        b.setSample (1, i, r);
    }
    return b;
}

/** Traite un signal par blocs (taille fixe, ou variable si varBlocks). */
juce::AudioBuffer<float> run (Crush& c, const Crush::Settings& s, const juce::AudioBuffer<float>& in, double fs,
                              int block = 512, bool varBlocks = false)
{
    c.setSettings (s);
    c.prepare (fs, block);
    juce::AudioBuffer<float> out (in);
    std::mt19937 gen (99);
    int pos = 0;
    const int len = out.getNumSamples();
    while (pos < len)
    {
        int n = varBlocks ? 1 + (int) (gen() % (unsigned) (2 * block)) : block;
        n = juce::jmin (n, len - pos);
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, n);
        c.process (view);
        pos += n;
    }
    return out;
}

bool allFinite (const juce::AudioBuffer<float>& b, float& peak)
{
    peak = 0.0f;
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float v = b.getSample (ch, i);
            if (! std::isfinite (v)) return false;
            peak = juce::jmax (peak, std::abs (v));
        }
    return true;
}

double rmsOf (const juce::AudioBuffer<float>& b, int ch, int from, int to)
{
    double s = 0.0;
    for (int i = from; i < to; ++i) s += (double) b.getSample (ch, i) * b.getSample (ch, i);
    return std::sqrt (s / juce::jmax (1, to - from));
}

//==============================================================================
void testLatency()
{
    std::printf ("\nLatence\n");
    Crush c;
    c.prepare (48000.0, 512);
    check (c.getLatencySamples() == 0, "aucune latence ajoutee");
}

void testExtremes()
{
    std::printf ("\nReglages extremes (sinus, bruit, silence, impulsions ; 3 modes ; 44,1 a 192 kHz)\n");
    std::mt19937 gen (2024);
    bool ok = true;
    float worstPeak = 0.0f;
    int runs = 0;
    for (double fs : { 44100.0, 96000.0, 192000.0 })
        for (Sig sig : { Sig::sine, Sig::noise, Sig::silence, Sig::impulses, Sig::loud })
        {
            const auto in = makeSignal (sig, fs, 0.25);
            for (int m = 0; m < 3; ++m)
                for (int k = 0; k < 6; ++k)
                {
                    auto pick = [&gen] (float a, float b) { return (gen() & 1u) ? a : b; };
                    Crush::Settings s;
                    s.mode    = (Mode) m;
                    s.bits    = k == 0 ? 1.0f : pick (1.0f, 24.0f);
                    s.rateHz  = k == 0 ? Crush::minRateHz : pick (Crush::minRateHz, Crush::maxRateHz);
                    s.driveDb = pick (0.0f, Crush::maxDriveDb);
                    s.alias   = pick (0.0f, 1.0f);
                    s.jitter  = k == 1 ? 1.0f : pick (0.0f, 1.0f);
                    s.wander  = k == 1 ? 1.0f : pick (0.0f, 1.0f);
                    s.spread  = pick (0.0f, 1.0f);
                    s.dither  = (gen() & 1u) != 0;
                    s.gate    = pick (0.0f, 1.0f);
                    s.mix     = pick (0.0f, 1.0f);
                    s.outputDb = pick (Crush::minOutputDb, Crush::maxOutputDb);
                    Crush c;
                    const auto out = run (c, s, in, fs, 256, true);
                    float peak;
                    ok &= allFinite (out, peak);
                    worstPeak = juce::jmax (worstPeak, peak);
                    ++runs;
                }
        }
    check (ok, "aucun NaN / inf sur " + juce::String (runs) + " combinaisons extremes");
    check (worstPeak < 40.0f, "sortie bornee (crete max " + juce::String (worstPeak, 2) + ")");
}

void testTransparent()
{
    std::printf ("\nTransparence (24 bits, rate max, Alias 0, Drive 0, Jitter 0, Wander 0, Linear)\n");
    for (double fs : { 44100.0, 48000.0, 192000.0 })
    {
        Crush::Settings s;
        s.bits = 24.0f; s.rateHz = Crush::maxRateHz; s.alias = 0.0f; s.driveDb = 0.0f;
        s.jitter = 0.0f; s.wander = 0.0f; s.mode = Mode::linear;
        const auto in = makeSignal (Sig::sine, fs, 0.5, 997.0f);
        Crush c;
        const auto out = run (c, s, in, fs, 512, true);
        double err = 0.0, ref = 0.0;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = (int) (0.1 * fs); i < in.getNumSamples(); ++i)
            {
                const double d = out.getSample (ch, i) - in.getSample (ch, i);
                err += d * d; ref += (double) in.getSample (ch, i) * in.getSample (ch, i);
            }
        const double db = 10.0 * std::log10 ((err + 1e-30) / ref);
        check (db < -80.0, "a " + juce::String (fs / 1000.0, 1) + " kHz : difference " + juce::String (db, 1) + " dB (< -80 dB)");
    }
}

void testLevels()
{
    std::printf ("\nQuantification\n");
    Crush::Settings s;
    s.mode = Mode::linear; s.bits = 4.0f; s.dither = false; s.jitter = 0.0f; s.driveDb = 0.0f;
    s.wander = 0.0f; s.alias = 1.0f; s.rateHz = Crush::maxRateHz; s.levelCompensation = false;
    const double fs = 48000.0;
    auto in = makeSignal (Sig::loud, fs, 1.0);
    Crush c;
    const auto out = run (c, s, in, fs);
    std::set<float> values;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = (int) (0.1 * fs); i < out.getNumSamples(); ++i)
            values.insert (out.getSample (ch, i));
    check (values.size() <= 16 && values.size() >= 12, "Linear 4 bits : " + juce::String ((int) values.size()) + " niveaux distincts (<= 16)");

    // Bits fractionnaires : le pas varie de facon continue
    const float a = Crush::quantizeLinear (0.3f, 8.0f), b = Crush::quantizeLinear (0.3f, 8.5f);
    check (std::abs (a - 0.3f) < 1.0f / 127.0f && std::abs (b - 0.3f) < 1.0f / 180.0f, "bits fractionnaires : erreur bornee par le demi-pas");
    int distinct8 = 0, distinct85 = 0;
    {
        std::set<float> v8, v85;
        for (int i = -2000; i <= 2000; ++i) { v8.insert (Crush::quantizeLinear (i / 2000.0f, 8.0f)); v85.insert (Crush::quantizeLinear (i / 2000.0f, 8.5f)); }
        distinct8 = (int) v8.size(); distinct85 = (int) v85.size();
    }
    check (distinct85 > distinct8 && distinct85 <= 363, "8,5 bits : plus de niveaux que 8 bits (zero compris : " + juce::String (distinct8) + " -> " + juce::String (distinct85) + ")");
    check (juce::exactlyEqual (Crush::quantizeLinear (0.0f, 1.0f), 0.0f) && juce::exactlyEqual (Crush::quantizeMuLaw (0.0f, 3.0f), 0.0f),
           "le silence reste silencieux (zero exact)");
    check (juce::exactlyEqual (Crush::quantizeLinear (0.2f, 1.0f), 0.5f) && juce::exactlyEqual (Crush::quantizeLinear (-0.01f, 1.0f), -0.5f),
           "1 bit = signe (onde carree)");

    // mu-law : pas plus fins pres de zero
    const float small = 0.01f;
    check (std::abs (Crush::quantizeMuLaw (small, 6.0f) - small) < std::abs (Crush::quantizeLinear (small, 6.0f) - small),
           "mu-law conserve mieux les details faibles que Linear");
}

void testHold()
{
    std::printf ("\nEchantillonneur-bloqueur\n");
    Crush::Settings s;
    s.rateHz = 1000.0f; s.alias = 1.0f; s.jitter = 0.0f; s.wander = 0.0f; s.bits = 24.0f;
    const double fs = 48000.0;
    auto in = makeSignal (Sig::noise, fs, 1.0);
    Crush c;
    const auto out = run (c, s, in, fs);
    std::vector<int> runs;
    int len = 1;
    for (int i = (int) (0.2 * fs) + 1; i < out.getNumSamples(); ++i)
    {
        const float a = out.getSample (0, i - 1), b = out.getSample (0, i);
        if (std::abs (a - b) <= 2.0e-4f) ++len;
        else { runs.push_back (len); len = 1; }
    }
    bool ok = runs.size() > 10;
    int mn = 9999, mx = 0;
    for (size_t i = 1; i < runs.size(); ++i) { mn = juce::jmin (mn, runs[i]); mx = juce::jmax (mx, runs[i]); }
    ok &= mn >= 47 && mx <= 49;
    check (ok, "Rate 1 kHz a 48 kHz : paliers de " + juce::String (mn) + " a " + juce::String (mx) + " echantillons (~48)");

    // Meme reglage en Hz -> meme paliers en secondes, quelle que soit la frequence de l'hote
    bool sr = true;
    for (double f : { 44100.0, 96000.0, 192000.0 })
    {
        Crush c2;
        const auto o = run (c2, s, makeSignal (Sig::noise, f, 0.5), f);
        int changes = 0;
        for (int i = (int) (0.1 * f) + 1; i < o.getNumSamples(); ++i)
            if (std::abs (o.getSample (0, i) - o.getSample (0, i - 1)) > 2.0e-4f)
                ++changes;
        const double perSec = changes / 0.4;
        sr &= std::abs (perSec - 1000.0) < 15.0;
    }
    check (sr, "1000 paliers par seconde a 44,1 / 96 / 192 kHz");

    // Rate continu : 1000 Hz et 1100 Hz donnent des paliers differents (pas de paliers de reglage)
    s.rateHz = 1037.5f;
    Crush c3;
    const auto o3 = run (c3, s, in, fs);
    int changes = 0;
    for (int i = (int) (0.2 * fs) + 1; i < o3.getNumSamples(); ++i)
        if (std::abs (o3.getSample (0, i) - o3.getSample (0, i - 1)) > 2.0e-4f) ++changes;
    check (std::abs (changes / 0.8 - 1037.5) < 15.0, "Rate fractionnaire (1037,5 Hz) respecte : " + juce::String (changes / 0.8, 1) + " paliers/s");
}

void testMixZero()
{
    std::printf ("\nMix\n");
    Crush::Settings s;
    s.mix = 0.0f; s.bits = 2.0f; s.rateHz = 800.0f; s.driveDb = 24.0f; s.jitter = 1.0f; s.wander = 1.0f;
    s.mode = Mode::sampler; s.dither = true; s.gate = 0.5f; s.spread = 1.0f;
    const double fs = 48000.0;
    const auto in = makeSignal (Sig::noise, fs, 0.5);
    Crush c;
    const auto out = run (c, s, in, fs, 300, true);
    bool exact = true;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < in.getNumSamples(); ++i)
            exact &= juce::exactlyEqual (out.getSample (ch, i), in.getSample (ch, i));
    check (exact, "Mix 0 % : signal d'origine exact");
}

void testNoDc()
{
    std::printf ("\nComposante continue\n");
    const double fs = 48000.0;
    auto in = makeSignal (Sig::sine, fs, 2.0, 173.0f);
    auto nz = makeSignal (Sig::noise, fs, 2.0);
    for (int ch = 0; ch < 2; ++ch) in.addFrom (ch, 0, nz, ch, 0, in.getNumSamples(), 0.3f);
    double worst = 0.0;
    for (int m = 0; m < 3; ++m)
        for (float b : { 2.0f, 5.5f, 12.0f })
        {
            Crush::Settings s;
            s.mode = (Mode) m; s.bits = b; s.rateHz = 3000.0f; s.driveDb = 12.0f; s.jitter = 0.6f; s.wander = 0.5f;
            s.dither = true; s.spread = 0.5f;
            Crush c;
            const auto out = run (c, s, in, fs);
            for (int ch = 0; ch < 2; ++ch)
            {
                double sum = 0.0;
                for (int i = (int) (0.2 * fs); i < out.getNumSamples(); ++i) sum += out.getSample (ch, i);
                worst = juce::jmax (worst, std::abs (sum / (out.getNumSamples() - (int) (0.2 * fs))));
            }
        }
    check (worst < 0.003, "pas de DC en sortie (pire moyenne " + juce::String (worst, 5) + ")");
}

void testLevelCompensation()
{
    std::printf ("\nCompensation de niveau\n");
    const double fs = 48000.0;
    const auto in = makeSignal (Sig::sine, fs, 1.5, 220.0f);
    const double ref = rmsOf (in, 0, (int) (0.8 * fs), in.getNumSamples());
    double worst = 0.0;
    for (float b : { 1.0f, 1.5f, 2.0f, 3.0f, 6.0f, 12.0f })
        for (float d : { 0.0f, 18.0f })
        {
            Crush::Settings s;
            s.bits = b; s.rateHz = 6000.0f; s.driveDb = d;
            Crush c;
            const auto out = run (c, s, in, fs);
            const double db = 20.0 * std::log10 (rmsOf (out, 0, (int) (0.8 * fs), out.getNumSamples()) / ref);
            worst = juce::jmax (worst, std::abs (db));
        }
    check (worst < 3.0, "1 a 12 bits, Drive 0 / +18 dB : ecart de niveau max " + juce::String (worst, 2) + " dB (< 3 dB)");
}

void testStereoAndWander()
{
    std::printf ("\nSpread, Wander, Gate\n");
    const double fs = 48000.0;
    const auto in = makeSignal (Sig::sine, fs, 1.0, 330.0f);
    {
        Crush::Settings s; s.bits = 6.0f; s.rateHz = 3000.0f; s.jitter = 0.5f;
        Crush c;
        const auto out = run (c, s, in, fs);
        bool same = true;
        for (int i = 0; i < out.getNumSamples(); ++i) same &= juce::exactlyEqual (out.getSample (0, i), out.getSample (1, i));
        check (same, "Spread 0 : entree mono -> sortie mono (meme avec Jitter)");
        s.spread = 1.0f;
        Crush c2;
        const auto o2 = run (c2, s, in, fs);
        double diff = 0.0;
        for (int i = 0; i < o2.getNumSamples(); ++i) diff += std::abs (o2.getSample (0, i) - o2.getSample (1, i));
        check (diff / o2.getNumSamples() > 0.005, "Spread 100 % : gauche et droite differents");
    }
    {
        Crush::Settings s; s.bits = 10.0f; s.rateHz = 5000.0f; s.wander = 1.0f;
        Crush c;
        c.setSettings (s);
        c.prepare (fs, 512);
        juce::AudioBuffer<float> b (2, 512);
        float minB = 99.0f, maxB = 0.0f, minR = 1.0e9f, maxR = 0.0f;
        for (int k = 0; k < (int) (12.0 * fs / 512); ++k)
        {
            b.clear();
            c.process (b);
            minB = juce::jmin (minB, c.getEffectiveBits()); maxB = juce::jmax (maxB, c.getEffectiveBits());
            minR = juce::jmin (minR, c.getEffectiveRateHz()); maxR = juce::jmax (maxR, c.getEffectiveRateHz());
        }
        check (maxB - minB > 2.0f && maxB - minB <= 10.01f, "Wander : les bits derivent (" + juce::String (minB, 1) + " a " + juce::String (maxB, 1) + ")");
        check (maxR / minR > 1.5f, "Wander : le rate derive (" + juce::String (minR, 0) + " a " + juce::String (maxR, 0) + " Hz)");
        s.wander = 0.0f;
        Crush c2; c2.setSettings (s); c2.prepare (fs, 512);
        for (int k = 0; k < 50; ++k) { b.clear(); c2.process (b); }
        check (std::abs (c2.getEffectiveBits() - 10.0f) < 1.0e-3f && std::abs (c2.getEffectiveRateHz() - 5000.0f) < 1.0f,
               "Wander 0 : le point effectif reste sur le reglage");
    }
    {
        // Gate : grésillement de fond a 2 bits sur un signal tres faible
        auto quiet = makeSignal (Sig::noise, fs, 1.0);
        quiet.applyGain (0.0005f);   // ~ -70 dB
        Crush::Settings s; s.bits = 2.0f; s.rateHz = 4000.0f; s.dither = true; s.gate = 0.0f;
        Crush c; const auto o1 = run (c, s, quiet, fs);
        s.gate = 0.6f;
        Crush c2; const auto o2 = run (c2, s, quiet, fs);
        const double r1 = rmsOf (o1, 0, (int) (0.3 * fs), o1.getNumSamples());
        const double r2 = rmsOf (o2, 0, (int) (0.3 * fs), o2.getNumSamples());
        check (r2 < r1 * 0.05 + 1.0e-7, "Gate : le grésillement de fond est coupe dans les silences");
    }
}

void testBlockIndependence()
{
    std::printf ("\nTampons variables\n");
    const double fs = 48000.0;
    const auto in = makeSignal (Sig::sine, fs, 1.0, 440.0f);
    Crush::Settings s; s.bits = 7.3f; s.rateHz = 7000.0f; s.alias = 0.3f; s.mode = Mode::muLaw;
    Crush a, b;
    const auto o1 = run (a, s, in, fs, 512, false);
    const auto o2 = run (b, s, in, fs, 512, true);
    double err = 0.0, ref = 0.0;
    for (int i = (int) (0.3 * fs); i < in.getNumSamples(); ++i)
    {
        const double d = o1.getSample (0, i) - o2.getSample (0, i);
        err += d * d; ref += (double) o1.getSample (0, i) * o1.getSample (0, i);
    }
    const double db = 10.0 * std::log10 ((err + 1e-30) / ref);
    check (db < -50.0, "blocs fixes ou variables (1 a 1024) : meme resultat (" + juce::String (db, 1) + " dB)");
}

void testModeSwitch()
{
    std::printf ("\nChangement de mode\n");
    const double fs = 48000.0;
    const auto in = makeSignal (Sig::sine, fs, 0.6, 110.0f);
    Crush c;
    Crush::Settings s; s.bits = 6.0f; s.rateHz = 12000.0f; s.alias = 0.0f;
    c.setSettings (s);
    c.prepare (fs, 256);
    juce::AudioBuffer<float> out (in);
    float maxJump = 0.0f, steadyJump = 0.0f, prev = 0.0f;
    for (int pos = 0, blk = 0; pos < out.getNumSamples(); pos += 256, ++blk)
    {
        if (blk % 20 == 10) { s.mode = (Mode) ((blk / 20) % 3); c.setSettings (s); }
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, juce::jmin (256, out.getNumSamples() - pos));
        c.process (view);
        for (int i = 0; i < view.getNumSamples(); ++i)
        {
            const float v = view.getSample (0, i);
            const float j = std::abs (v - prev);
            if (blk < 10) steadyJump = juce::jmax (steadyJump, j);
            else          maxJump = juce::jmax (maxJump, j);
            prev = v;
        }
    }
    check (maxJump < juce::jmax (0.12f, steadyJump * 2.5f), "fondu entre modes, sans clic (saut max " + juce::String (maxJump, 3)
                                                             + ", regime etabli " + juce::String (steadyJump, 3) + ")");
}

void testRandomizer()
{
    std::printf ("\nRandomisation (RND + Amount)\n");
    ccb::Randomizer r;
    Crush::addRandomRanges (r);
    bool safe = true;
    for (const auto& range : r.getRanges())
        safe &= range.paramID != Crush::IDs::output && range.paramID != Crush::IDs::bypass && range.paramID != Crush::IDs::gate;
    check (safe, "Output, Bypass et Gate ne sont jamais tires au sort");

    struct Host : juce::AudioProcessor
    {
        Host() : state (*this, nullptr, "T", layout()) {}
        static juce::AudioProcessorValueTreeState::ParameterLayout layout()
        { juce::AudioProcessorValueTreeState::ParameterLayout l; Crush::addParameters (l); return l; }
        const juce::String getName() const override { return "T"; }
        void prepareToPlay (double, int) override {}
        void releaseResources() override {}
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
        using juce::AudioProcessor::processBlock;
        double getTailLengthSeconds() const override { return 0.0; }
        bool acceptsMidi() const override { return false; }
        bool producesMidi() const override { return false; }
        juce::AudioProcessorEditor* createEditor() override { return nullptr; }
        bool hasEditor() const override { return false; }
        int getNumPrograms() override { return 1; }
        int getCurrentProgram() override { return 0; }
        void setCurrentProgram (int) override {}
        const juce::String getProgramName (int) override { return {}; }
        void changeProgramName (int, const juce::String&) override {}
        void getStateInformation (juce::MemoryBlock&) override {}
        void setStateInformation (const void*, int) override {}
        juce::AudioProcessorValueTreeState state;
    } host;

    juce::Random rng (11);
    auto* bits = host.state.getRawParameterValue (Crush::IDs::bits);
    auto* rate = host.state.getRawParameterValue (Crush::IDs::rate);
    auto* out = host.state.getRawParameterValue (Crush::IDs::output);
    auto* gate = host.state.getRawParameterValue (Crush::IDs::gate);
    // Valeurs de depart (0 dB / 0 %, a l'arrondi flottant pres selon la machine)
    const float outStart = out->load(), gateStart = gate->load();
    bool musical = true, untouched = true;
    float minBitsWide = 99.0f, minRateWide = 1.0e9f;
    for (int i = 0; i < 300; ++i)
    {
        r.randomize (host.state, 0.6f, rng);
        musical &= *bits >= 5.99f && *bits <= 14.01f && *rate >= 3999.0f && *rate <= 22001.0f;
        untouched &= juce::exactlyEqual (out->load(), outStart) && juce::exactlyEqual (gate->load(), gateStart);
    }
    for (int i = 0; i < 300; ++i)
    {
        r.randomize (host.state, 1.0f, rng);
        minBitsWide = juce::jmin (minBitsWide, bits->load());
        minRateWide = juce::jmin (minRateWide, rate->load());
        untouched &= juce::exactlyEqual (out->load(), outStart) && juce::exactlyEqual (gate->load(), gateStart);
    }
    check (musical, "Amount 60 % : Bits entre 6 et 14, Rate entre 4 et 22 kHz");
    check (minBitsWide < 3.0f && minBitsWide >= 1.99f && minRateWide < 800.0f && minRateWide >= 499.0f,
           "Amount 100 % : jusqu'a 2 bits et 500 Hz (min " + juce::String (minBitsWide, 1) + " bit, " + juce::String (minRateWide, 0) + " Hz)");
    check (untouched && std::abs (outStart) < 1.0e-3f && std::abs (gateStart) < 1.0e-3f, "Output et Gate restent intacts");

    // Les parametres affichent et relisent leurs valeurs (saisie au clavier)
    auto* rp = host.state.getParameter (Crush::IDs::rate);
    const float v1 = rp->convertFrom0to1 (rp->getValueForText ("11.2k"));
    const float v2 = rp->convertFrom0to1 (rp->getValueForText ("850 Hz"));
    check (std::abs (v1 - 11200.0f) < 20.0f && std::abs (v2 - 850.0f) < 2.0f, "saisie du Rate au clavier (11.2k, 850 Hz)");
}

void reportCpu()
{
    std::printf ("\nCPU\n");
    const double fs = 48000.0;
    const auto in = makeSignal (Sig::noise, fs, 10.0);
    Crush::Settings s; s.bits = 5.5f; s.rateHz = 6000.0f; s.jitter = 0.5f; s.wander = 0.5f; s.mode = Mode::muLaw;
    s.dither = true; s.spread = 0.5f; s.gate = 0.3f; s.driveDb = 6.0f; s.alias = 0.4f;
    Crush c;
    const auto t0 = std::chrono::steady_clock::now();
    run (c, s, in, fs, 256);
    const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    const double pct = 100.0 * sec / 10.0;
    std::printf ("  10 s de stereo a 48 kHz traitees en %.1f ms (%.2f %% d'un coeur)\n", sec * 1000.0, pct);
    check (pct < 5.0, "CPU leger (< 5 % d'un coeur)");
}
} // namespace

namespace ccbtest
{
void runCrushTests()
{
    std::printf ("CCB Tests - CrushProcessor\n");
    testLatency();
    testTransparent();
    testLevels();
    testHold();
    testMixZero();
    testNoDc();
    testLevelCompensation();
    testStereoAndWander();
    testBlockIndependence();
    testModeSwitch();
    testRandomizer();
    testExtremes();
    reportCpu();
}

void renderCrush (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs)
{
    struct Preset { const char* file; Crush::Settings s; };
    std::vector<Preset> presets;
    { Crush::Settings s; s.bits = 12.0f; s.rateHz = 26000.0f; s.alias = 0.2f; s.mode = Mode::sampler; s.driveDb = 4.0f;
      presets.push_back ({ "21_crush_vieux_sampler.wav", s }); }
    { Crush::Settings s; s.bits = 8.0f; s.rateHz = 8000.0f; s.mode = Mode::muLaw; s.alias = 0.4f; s.jitter = 0.2f;
      presets.push_back ({ "22_crush_telephone_mulaw.wav", s }); }
    { Crush::Settings s; s.bits = 6.0f; s.rateHz = 5000.0f; s.alias = 0.8f; s.jitter = 0.5f; s.wander = 0.6f; s.spread = 0.6f;
      presets.push_back ({ "23_crush_vivant_wander.wav", s }); }
    { Crush::Settings s; s.bits = 2.5f; s.rateHz = 1200.0f; s.alias = 1.0f; s.driveDb = 12.0f; s.gate = 0.3f;
      presets.push_back ({ "24_crush_destruction.wav", s }); }
    for (auto& p : presets)
    {
        Crush c;
        const auto out = run (c, p.s, dry, fs);
        writeWav (dir.getChildFile (p.file), out, fs);
        std::printf ("  %s\n", p.file);
    }
}
} // namespace ccbtest
