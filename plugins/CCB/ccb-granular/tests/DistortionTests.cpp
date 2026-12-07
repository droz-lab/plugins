// Tests DSP de CCB Distortion (DistortionProcessor).

#include "TestCommon.h"
#include "dsp/DistortionProcessor.h"
#include <set>

using Dist = ccb::DistortionProcessor;

namespace
{
using namespace ccbtest;

enum class Signal { sine, loudSine, noise, silence };

juce::AudioBuffer<float> makeSignal (Signal sig, double fs, int len, float freq = 1000.0f, float amp = 0.25f)
{
    juce::AudioBuffer<float> b (2, len);
    std::mt19937 rng (4321);
    std::uniform_real_distribution<float> uni (-1.0f, 1.0f);
    for (int i = 0; i < len; ++i)
    {
        float l = 0.0f, r = 0.0f;
        const float ph = juce::MathConstants<float>::twoPi * (float) ((double) i * freq / fs);
        switch (sig)
        {
            case Signal::sine:     l = r = amp * std::sin (ph); break;
            case Signal::loudSine: l = r = 4.0f * std::sin (juce::MathConstants<float>::twoPi * (float) (i * 110.0 / fs)); break;
            case Signal::noise:    l = uni (rng); r = uni (rng); break;
            case Signal::silence:  break;
        }
        b.setSample (0, i, l);
        b.setSample (1, i, r);
    }
    return b;
}

/** Traite tout le tampon, avec des blocs de taille fixe (blockSize > 0)
    ou de tailles aleatoires entre 1 et maxBlock (blockSize == 0).
    onBlock (pos) permet de changer les reglages en cours de route. */
juce::AudioBuffer<float> run (const Dist::Settings& s, const juce::AudioBuffer<float>& in,
                              double fs, int blockSize, int maxBlock = 1024, Dist* keep = nullptr,
                              std::function<void (Dist&, int)> onBlock = {})
{
    Dist local;
    Dist& d = keep != nullptr ? *keep : local;
    d.setSettings (s);
    d.prepare (fs, maxBlock);

    auto out = in;
    std::mt19937 rng (77);
    std::uniform_int_distribution<int> sizes (1, maxBlock);
    int pos = 0;
    while (pos < out.getNumSamples())
    {
        if (onBlock) onBlock (d, pos);
        const int n = juce::jmin (blockSize > 0 ? blockSize : sizes (rng), out.getNumSamples() - pos);
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, n);
        d.process (view);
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

double rms (const juce::AudioBuffer<float>& b, int ch, int start, int len)
{
    double s = 0.0;
    for (int i = start; i < start + len; ++i) s += (double) b.getSample (ch, i) * b.getSample (ch, i);
    return std::sqrt (s / len);
}

const char* modeName (Dist::Mode m)        { static const char* n[] = { "Soft", "Tube", "Diode", "Fuzz", "Fold" }; return n[(int) m]; }
const char* osName (Dist::Oversampling o)  { static const char* n[] = { "1x", "2x", "4x", "8x" }; return n[(int) o]; }

constexpr Dist::Mode allModes[] = { Dist::Mode::soft, Dist::Mode::tube, Dist::Mode::diode, Dist::Mode::fuzz, Dist::Mode::fold };
constexpr Dist::Oversampling allOS[] = { Dist::Oversampling::x1, Dist::Oversampling::x2, Dist::Oversampling::x4, Dist::Oversampling::x8 };

//==============================================================================
void testLatency()
{
    std::printf ("\nLatence annoncee\n");
    for (double fs : { 44100.0, 192000.0 })
        for (auto o : allOS)
        {
            Dist d; Dist::Settings s; s.oversampling = o; d.setSettings (s); d.prepare (fs, 512);
            std::printf ("  %g Hz, %s : %d echantillons (%.2f ms)\n", fs, osName (o),
                         d.getLatencySamples(), 1000.0 * d.getLatencySamples() / fs);
            if (o == Dist::Oversampling::x1)
                check (d.getLatencySamples() == 0, "aucune latence en 1x");
        }
}

void testExtremes()
{
    std::printf ("\nAucune sortie NaN / inf : chaque mode, reglages extremes, 44.1 a 192 kHz, blocs aleatoires\n");
    for (auto m : allModes)
    {
        int combos = 0, bad = 0;
        float worst = 0.0f;
        for (double fs : { 44100.0, 96000.0, 192000.0 })
            for (auto sig : { Signal::sine, Signal::loudSine, Signal::noise, Signal::silence })
            {
                const auto in = makeSignal (sig, fs, (int) (fs * 0.1), 100.0f, 1.0f);
                for (float drive : { 0.0f, 1.0f })
                for (float character : { 0.0f, 1.0f })
                for (float bias : { -1.0f, 1.0f })
                for (auto os : { Dist::Oversampling::x1, Dist::Oversampling::x8 })
                for (int extreme = 0; extreme < 2; ++extreme)
                {
                    Dist::Settings s;
                    s.mode = m; s.drive = drive; s.character = character; s.bias = bias; s.oversampling = os;
                    s.tightHz    = extreme ? 500.0f : 20.0f;
                    s.downsample = extreme ? 1.0f : 0.0f;
                    s.tone       = extreme ? 1.0f : -1.0f;
                    s.lowpassHz  = extreme ? 2000.0f : 20000.0f;
                    s.autoGain   = extreme == 0;
                    s.outputDb   = 12.0f;
                    float peak = 0.0f;
                    const auto out = run (s, in, fs, 0);
                    ++combos;
                    if (! allFinite (out, 100.0f, &peak)) ++bad;
                    worst = juce::jmax (worst, peak);
                }
            }
        check (bad == 0, juce::String (modeName (m)) + " : " + juce::String (combos) + " combinaisons, "
                         + juce::String (bad) + " en echec, crete max "
                         + juce::String (juce::Decibels::gainToDecibels (worst), 1) + " dBFS");
    }
}

void testMixZero()
{
    std::printf ("\nMix a 0 %% = signal dry (a la latence pres)\n");
    const double fs = 48000.0;
    const auto in = makeSignal (Signal::noise, fs, (int) fs);
    for (auto os : allOS)
    {
        Dist::Settings s;
        s.mix = 0.0f; s.drive = 1.0f; s.mode = Dist::Mode::fuzz; s.bias = 0.7f; s.downsample = 0.8f;
        s.oversampling = os;
        Dist d;
        const auto out = run (s, in, fs, 0, 1024, &d);
        const int lat = d.getLatencySamples();
        float maxDiff = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = lat; i < in.getNumSamples(); ++i)
                maxDiff = juce::jmax (maxDiff, std::abs (out.getSample (c, i) - in.getSample (c, i - lat)));
        check (maxDiff < 1.0e-6f, juce::String (osName (os)) + " : ecart max " + juce::String (maxDiff, 9)
                                  + " (latence " + juce::String (lat) + ")");
    }
}

void testPhaseAligned()
{
    std::printf ("\nLe signal traite est aligne avec le dry (Mix sans effet de phase)\n");
    const double fs = 48000.0;
    // bruit faible, limite a ~6 kHz (les filtres d'oversampling coupent pres de Nyquist)
    auto in = makeSignal (Signal::noise, fs, (int) fs);
    {
        ccb::detail::Biquad lp; lp.setLowPass (fs, 6000.0, 0.707);
        for (int c = 0; c < 2; ++c)
        {
            lp.reset();
            for (int i = 0; i < in.getNumSamples(); ++i) in.setSample (c, i, 0.05f * lp.process (in.getSample (c, i), 0));
        }
    }
    for (auto os : allOS)
    {
        Dist::Settings s; // drive 0, Soft : quasi lineaire sur un signal faible
        s.drive = 0.0f; s.mode = Dist::Mode::soft; s.character = 0.0f; s.oversampling = os;
        Dist d;
        const auto out = run (s, in, fs, 512, 512, &d);
        const int lat = d.getLatencySamples();
        // correlation a la latence annoncee, comparee aux decalages voisins
        auto corrAt = [&] (int lag)
        {
            double num = 0.0, ea = 0.0, eb = 0.0;
            for (int i = 4096; i < in.getNumSamples() - 64; ++i)
            {
                const double a = in.getSample (0, i - lag), b = out.getSample (0, i);
                num += a * b; ea += a * a; eb += b * b;
            }
            return num / std::sqrt (ea * eb);
        };
        const double c0 = corrAt (lat), cm = corrAt (lat - 1), cp = corrAt (lat + 1);
        check (c0 > 0.98 && c0 > cm && c0 > cp,
               juce::String (osName (os)) + " : correlation " + juce::String (c0, 4) + " a " + juce::String (lat)
               + " echantillons (voisins " + juce::String (cm, 3) + " / " + juce::String (cp, 3) + ")");
    }
}

void testNoDc()
{
    std::printf ("\nPas de DC en sortie, quel que soit le bias (5 s, drive fort)\n");
    const double fs = 48000.0;
    const auto sine  = makeSignal (Signal::sine,  fs, (int) (fs * 5), 220.0f, 0.5f);
    const auto noise = makeSignal (Signal::noise, fs, (int) (fs * 5));
    for (auto m : allModes)
    {
        double worst = 0.0;
        for (float bias : { -1.0f, -0.5f, 0.5f, 1.0f })
            for (const auto* in : { &sine, &noise })
            {
                Dist::Settings s; s.mode = m; s.bias = bias; s.drive = 0.7f; s.character = 0.8f;
                s.oversampling = Dist::Oversampling::x2;
                const auto out = run (s, *in, fs, 256);
                for (int sec = 1; sec < 5; ++sec)
                    for (int c = 0; c < 2; ++c)
                    {
                        double mean = 0.0;
                        for (int i = 0; i < (int) fs; ++i) mean += out.getSample (c, sec * (int) fs + i);
                        worst = juce::jmax (worst, std::abs (mean / fs));
                    }
            }
        check (worst < 1.0e-3, juce::String (modeName (m)) + " : DC max par seconde " + juce::String (worst, 7));
    }
}

void testAutoGain()
{
    std::printf ("\nAuto gain : sinus 1 kHz a -12 dBFS, RMS de sortie a +-3 dB de l'entree, drive 0 a 100 %%\n");
    for (double fs : { 44100.0, 96000.0 })
    {
        const auto in = makeSignal (Signal::sine, fs, (int) (fs * 0.5), 1000.0f, 0.25f);
        const double inRms = rms (in, 0, (int) (fs * 0.25), (int) (fs * 0.2));
        for (auto m : allModes)
        {
            double lo = 1.0e9, hi = -1.0e9;
            for (float character : { 0.0f, 0.5f, 1.0f })
                for (int step = 0; step <= 20; ++step)
                {
                    Dist::Settings s; s.mode = m; s.character = character; s.drive = (float) step / 20.0f;
                    s.autoGain = true;
                    const auto out = run (s, in, fs, 512);
                    const double db = 20.0 * std::log10 (rms (out, 0, (int) (fs * 0.25), (int) (fs * 0.2)) / inRms);
                    lo = juce::jmin (lo, db); hi = juce::jmax (hi, db);
                }
            check (lo > -3.0 && hi < 3.0, juce::String (fs / 1000.0, 1) + " kHz, " + modeName (m)
                                          + " : ecart de " + juce::String (lo, 2) + " a " + juce::String (hi, 2) + " dB");
        }
    }
}

void testBlockSizeIndependence()
{
    std::printf ("\nMeme rendu quelle que soit la taille de bloc (l'export sonne comme l'ecoute)\n");
    const double fs = 44100.0;
    const auto in = makeSignal (Signal::noise, fs, (int) fs);
    for (auto os : { Dist::Oversampling::x1, Dist::Oversampling::x8 })
    {
        Dist::Settings s; s.drive = 0.6f; s.mode = Dist::Mode::fold; s.bias = 0.3f; s.downsample = 0.5f;
        s.tone = 0.4f; s.lowpassHz = 8000.0f; s.tightHz = 150.0f; s.oversampling = os;
        const auto a = run (s, in, fs, 512, 512);
        const auto b = run (s, in, fs, 0, 512);
        float maxDiff = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < in.getNumSamples(); ++i)
                maxDiff = juce::jmax (maxDiff, std::abs (a.getSample (c, i) - b.getSample (c, i)));
        check (maxDiff < 1.0e-5f, juce::String (osName (os)) + " : ecart max " + juce::String (maxDiff, 9));
    }
}

void testModeSwitchClickFree()
{
    std::printf ("\nChangement de mode sans clic (fondu enchaine)\n");
    const double fs = 48000.0;
    const auto in = makeSignal (Signal::sine, fs, (int) (fs * 1.2), 110.0f, 0.5f);
    // Pire saut d'un echantillon au suivant : pendant les changements de mode,
    // il ne doit pas depasser nettement celui du regime etabli des deux modes.
    auto maxStep = [] (const juce::AudioBuffer<float>& b, int from, int to)
    {
        float m = 0.0f;
        for (int i = from + 1; i < to; ++i) m = juce::jmax (m, std::abs (b.getSample (0, i) - b.getSample (0, i - 1)));
        return m;
    };
    for (auto a : allModes)
        for (auto b : allModes)
        {
            if (a == b) continue;
            Dist::Settings s; s.mode = a; s.drive = 0.6f; s.oversampling = Dist::Oversampling::x2;
            const int switchAt = (int) (fs * 0.6);
            const auto out = run (s, in, fs, 128, 128, nullptr, [&] (Dist& d, int pos)
            {
                if (pos == switchAt) { auto t = d.readSettings(); t.mode = b; d.setSettings (t); }
            });
            const float steady = juce::jmax (maxStep (out, (int) (fs * 0.3), switchAt),
                                             maxStep (out, (int) (fs * 0.9), out.getNumSamples()));
            const float during = maxStep (out, switchAt, switchAt + (int) (fs * 0.05));
            if (! (during <= steady * 1.25f + 1.0e-4f))
                check (false, juce::String (modeName (a)) + " -> " + modeName (b) + " : saut " + juce::String (during, 4)
                              + " contre " + juce::String (steady, 4) + " en regime etabli");
        }
    check (true, "20 transitions verifiees (un probleme s'afficherait au-dessus)");
}

void testModesSoundDifferent()
{
    std::printf ("\nChaque mode a sa couleur (harmoniques paires / impaires, sinus 220 Hz, drive 50 %%)\n");
    const double fs = 48000.0;
    const auto in = makeSignal (Signal::sine, fs, (int) fs, 250.0f, 0.25f);
    for (auto m : allModes)
    {
        Dist::Settings s; s.mode = m; s.drive = 0.5f; s.oversampling = Dist::Oversampling::x8;
        const auto out = run (s, in, fs, 512);
        auto harmonic = [&] (int h)
        {
            double re = 0.0, im = 0.0;
            const int start = (int) fs / 2, len = (int) fs / 2;
            for (int i = start; i < start + len; ++i)
            {
                const double ph = juce::MathConstants<double>::twoPi * 250.0 * h * i / fs;
                re += out.getSample (0, i) * std::cos (ph); im += out.getSample (0, i) * std::sin (ph);
            }
            return 2.0 * std::sqrt (re * re + im * im) / len;
        };
        const double h1 = harmonic (1);
        auto rel = [&] (int h) { return juce::Decibels::gainToDecibels (harmonic (h) / h1, -120.0); };
        std::printf ("  %-5s : H2 %6.1f dB   H3 %6.1f dB   H5 %6.1f dB\n", modeName (m), rel (2), rel (3), rel (5));
        if (m == Dist::Mode::tube)
            check (rel (2) > rel (3), "Tube : harmoniques paires dominantes (H2 > H3)");
        else if (m == Dist::Mode::soft)
            check (rel (2) < -60.0 && rel (3) > -40.0, "Soft sans bias : symetrique (pas de H2), H3 present");
    }
}

void testRandomizer()
{
    std::printf ("\nRandomisation (RND + Amount)\n");
    ccb::Randomizer r;
    Dist::addRandomRanges (r);
    bool safe = true;
    for (const auto& range : r.getRanges())
        safe &= range.paramID != Dist::IDs::output && range.paramID != Dist::IDs::bypass
             && range.paramID != Dist::IDs::oversampling && range.paramID != Dist::IDs::autoGain;
    check (safe, "Output, Bypass, Oversampling et Auto Gain ne sont jamais tires au sort");

    // Sur un vrai jeu de parametres : drive jamais a fond sous 100 %, toute la course a 100 %
    struct Host : juce::AudioProcessor
    {
        Host() : state (*this, nullptr, "T", layout()) {}
        static juce::AudioProcessorValueTreeState::ParameterLayout layout()
        { juce::AudioProcessorValueTreeState::ParameterLayout l; Dist::addParameters (l); return l; }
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

    juce::Random rng (7);
    auto* drive = host.state.getRawParameterValue (Dist::IDs::drive);
    auto* out = host.state.getRawParameterValue (Dist::IDs::output);
    const float outStart = out->load();   // defaut 0 dB (a l'arrondi flottant pres selon la machine)
    float maxBelow = 0.0f, maxFull = 0.0f;
    std::set<int> modes;
    for (int i = 0; i < 400; ++i)
    {
        r.randomize (host.state, 0.9f, rng);
        maxBelow = juce::jmax (maxBelow, drive->load());
        modes.insert ((int) host.state.getRawParameterValue (Dist::IDs::mode)->load());
    }
    for (int i = 0; i < 400; ++i)
    {
        r.randomize (host.state, 1.0f, rng);
        maxFull = juce::jmax (maxFull, drive->load());
    }
    check (maxBelow <= 70.0f + 0.01f, "Amount 90 % : drive max tire " + juce::String (maxBelow, 1) + " % (jamais a fond)");
    check (maxFull > 90.0f, "Amount 100 % : drive peut monter jusqu'a " + juce::String (maxFull, 1) + " %");
    check (modes.size() == 5, "le mode est bien tire au sort (" + juce::String ((int) modes.size()) + " modes vus)");
    check (juce::exactlyEqual (out->load(), outStart) && std::abs (outStart) < 1.0e-3f, "Output n'a pas bouge");
}

void reportCpu()
{
    std::printf ("\nCharge de calcul (information, depend de la machine) : 2 s de bruit stereo\n");
    for (double fs : { 48000.0, 192000.0 })
        for (auto os : { Dist::Oversampling::x4, Dist::Oversampling::x8 })
        {
            const auto in = makeSignal (Signal::noise, fs, (int) (fs * 2));
            Dist::Settings s; s.mode = Dist::Mode::fold; s.drive = 0.6f; s.downsample = 0.3f; s.oversampling = os;
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            run (s, in, fs, 256, 256);
            const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
            std::printf ("  %g kHz, %s : %.1f %% d'un coeur\n", fs / 1000.0, osName (os), ms / 20.0);
        }
}

//==============================================================================
int render (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs)
{
    struct Preset { const char* file; std::function<void (Dist::Settings&)> set; };
    const Preset presets[] = {
        { "11_dist_defaut_tube.wav",     [] (Dist::Settings&) {} },
        { "12_dist_soft_chaleur.wav",    [] (Dist::Settings& s) { s.mode = Dist::Mode::soft; s.drive = 0.25f; s.character = 0.2f; } },
        { "13_dist_tube_bias.wav",       [] (Dist::Settings& s) { s.mode = Dist::Mode::tube; s.drive = 0.5f; s.bias = 0.4f; s.tone = -0.2f; } },
        { "14_dist_diode_crunch.wav",    [] (Dist::Settings& s) { s.mode = Dist::Mode::diode; s.drive = 0.6f; s.character = 0.6f;
                                                                  s.tightHz = 120.0f; s.lowpassHz = 9000.0f; } },
        { "15_dist_fuzz.wav",            [] (Dist::Settings& s) { s.mode = Dist::Mode::fuzz; s.drive = 0.7f; s.character = 0.5f;
                                                                  s.tightHz = 90.0f; s.lowpassHz = 7000.0f; s.mix = 0.7f; } },
        { "16_dist_fold_metal.wav",      [] (Dist::Settings& s) { s.mode = Dist::Mode::fold; s.drive = 0.45f; s.character = 0.7f;
                                                                  s.oversampling = Dist::Oversampling::x8; } },
        { "17_dist_diode_downsample.wav",[] (Dist::Settings& s) { s.mode = Dist::Mode::diode; s.drive = 0.45f; s.downsample = 0.45f;
                                                                  s.tone = -0.3f; } },
    };

    for (const auto& p : presets)
    {
        Dist::Settings s;
        p.set (s);
        Dist d;
        auto out = run (s, dry, fs, 512, 512, &d);
        const int lat = d.getLatencySamples();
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
void runDistortionTests()
{
    std::printf ("CCB Tests - DistortionProcessor\n");
    testLatency();
    testMixZero();
    testPhaseAligned();
    testNoDc();
    testAutoGain();
    testBlockSizeIndependence();
    testModeSwitchClickFree();
    testModesSoundDifferent();
    testRandomizer();
    testExtremes();
    reportCpu();
}

void renderDistortion (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs)
{
    render (dir, dry, fs);
}
} // namespace ccbtest
