// Tests DSP de CCB Filter (appeles par l'executable CCBTests).

#include "TestCommon.h"
#include "dsp/FilterProcessor.h"
#include <cmath>
#include <cstdio>
#include <functional>
#include <random>


using Filt = ccb::FilterProcessor;

namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::printf ("  [%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
    if (! ok) ++failures;
}

enum class Sig { sine, loudSine, noise, silence, impulses };

juce::AudioBuffer<float> makeSig (Sig sig, double fs, int len, double freq = 1000.0, float amp = 0.25f)
{
    juce::AudioBuffer<float> b (2, len);
    b.clear();
    std::mt19937 rng (777);
    std::uniform_real_distribution<float> uni (-1.0f, 1.0f);
    for (int i = 0; i < len; ++i)
    {
        float l = 0.0f, r = 0.0f;
        switch (sig)
        {
            case Sig::sine:     l = r = amp * (float) std::sin (juce::MathConstants<double>::twoPi * freq * i / fs); break;
            case Sig::loudSine: l = r = 4.0f * (float) std::sin (juce::MathConstants<double>::twoPi * 110.0 * i / fs); break;
            case Sig::noise:    l = uni (rng); r = uni (rng); break;
            case Sig::impulses: l = r = (i % 4800 == 0) ? 1.0f : 0.0f; break;
            case Sig::silence:  break;
        }
        b.setSample (0, i, l);
        b.setSample (1, i, r);
    }
    return b;
}

/** blockSize > 0 : blocs fixes ; 0 : tailles aleatoires. onBlock permet de
    changer les reglages a chaque bloc (balayages d'automation). */
juce::AudioBuffer<float> run (const Filt::Settings& s, const juce::AudioBuffer<float>& in, double fs,
                              int blockSize, int maxBlock = 1024, Filt* keep = nullptr,
                              std::function<void (Filt::Settings&, int)> onBlock = {})
{
    auto local = std::make_unique<Filt>();
    Filt& f = keep != nullptr ? *keep : *local;
    f.setSettings (s);
    f.prepare (fs, maxBlock);

    auto out = in;
    std::mt19937 rng (99);
    std::uniform_int_distribution<int> sizes (1, maxBlock);
    int pos = 0, blockIndex = 0;
    auto cur = s;
    while (pos < out.getNumSamples())
    {
        if (onBlock) { onBlock (cur, blockIndex); f.setSettings (cur); }
        const int n = juce::jmin (blockSize > 0 ? blockSize : sizes (rng), out.getNumSamples() - pos);
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, n);
        f.process (view);
        pos += n;
        ++blockIndex;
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

/** Amplitude d'une frequence (DFT sur un bin, en double), sur [start, start+len). */
double amplitudeAt (const juce::AudioBuffer<float>& b, int ch, double freq, double fs, int start, int len)
{
    double re = 0.0, im = 0.0;
    for (int i = start; i < start + len; ++i)
    {
        const double ph = juce::MathConstants<double>::twoPi * freq * i / fs;
        re += b.getSample (ch, i) * std::cos (ph);
        im += b.getSample (ch, i) * std::sin (ph);
    }
    return 2.0 * std::sqrt (re * re + im * im) / len;
}

Filt::Settings clean()
{
    Filt::Settings s;
    s.mode = Filt::Mode::clean;
    s.drive = 0.0f; s.hpRes = s.lpRes = 0.0f; s.drift = 0.0f; s.spread = 0.0f;
    s.mix = 1.0f; s.outputDb = 0.0f;
    return s;
}

const char* osName (Filt::Oversampling o) { return o == Filt::Oversampling::x1 ? "1x" : o == Filt::Oversampling::x2 ? "2x" : "4x"; }
const char* modeName (Filt::Mode m) { return m == Filt::Mode::ladder ? "Ladder" : m == Filt::Mode::diode ? "Diode" : "Clean"; }

/** Gain (dB) d'un sinus a travers le filtre, sur un tampon de 1 s (mesure sur la 2e moitie). */
double gainDb (const Filt::Settings& s, double freq, double fs = 48000.0)
{
    const int len = (int) fs;
    const auto in = makeSig (Sig::sine, fs, len, freq, 0.25f);
    Filt f;
    const auto out = run (s, in, fs, 512, 512, &f);
    const int lat = f.getLatencySamples();
    const int start = len / 2, n = len / 2 - lat - 1;
    const double a = amplitudeAt (out, 0, freq, fs, start + lat, n);
    const double b = amplitudeAt (in, 0, freq, fs, start, n);
    return 20.0 * std::log10 (juce::jmax (1.0e-30, a / b));
}

//==============================================================================
void testLatency()
{
    std::printf ("\n[Filter] Latence annoncee\n");
    for (double fs : { 44100.0, 96000.0 })
        for (auto o : { Filt::Oversampling::x1, Filt::Oversampling::x2, Filt::Oversampling::x4 })
        {
            Filt f; auto s = clean(); s.oversampling = o; f.setSettings (s); f.prepare (fs, 512);
            std::printf ("  %g Hz, %s : %d echantillons (%.2f ms)\n", fs, osName (o),
                         f.getLatencySamples(), 1000.0 * f.getLatencySamples() / fs);
            if (o == Filt::Oversampling::x1)
                check (f.getLatencySamples() == 0, "aucune latence en 1x");
        }
}

void testSlopes()
{
    std::printf ("\n[Filter] Pente mesuree (Clean, resonance 0), sur l'octave ou l'attenuation atteint ~24 dB\n");
    const double fs = 48000.0;
    auto measure = [&] (bool highPass, double slopeDb)
    {
        auto s = clean();
        const double N = slopeDb / 6.0;
        const double fc = highPass ? 5000.0 : 200.0;
        const double f1 = highPass ? fc / std::pow (2.0, 4.0 / N) : fc * std::pow (2.0, 4.0 / N);
        const double f2 = highPass ? f1 / 2.0 : f1 * 2.0;
        if (highPass) { s.lpOn = false; s.hpOn = true; s.hpFreq = (float) fc; s.hpSlope = (float) slopeDb; }
        else          { s.hpOn = false; s.lpOn = true; s.lpFreq = (float) fc; s.lpSlope = (float) slopeDb; }
        return gainDb (s, f1, fs) - gainDb (s, f2, fs);
    };

    for (bool highPass : { false, true })
    {
        for (double sl : { 6.0, 12.0, 24.0, 30.0, 48.0, 72.0 })
        {
            const double m = measure (highPass, sl);
            check (std::abs (m - sl) <= 2.0, juce::String (highPass ? "HP " : "LP ") + juce::String (sl, 0)
                                             + " dB/oct : mesure " + juce::String (m, 2) + " dB/oct");
        }
        // Valeurs intermediaires : la pente est bien continue
        for (double sl : { 27.0, 41.0 })
        {
            const double m = measure (highPass, sl);
            const double lo = std::floor (sl / 6.0) * 6.0, hi = lo + 6.0;
            check (m > lo && m < hi && std::abs (m - sl) <= 2.0,
                   juce::String (highPass ? "HP " : "LP ") + juce::String (sl, 0) + " dB/oct : mesure "
                   + juce::String (m, 2) + " (entre " + juce::String (lo, 0) + " et " + juce::String (hi, 0) + ")");
        }
    }

    // Coupure juste : -3 dB a la frequence reglee, quelle que soit la pente et la frequence d'echantillonnage
    double worst = 0.0;
    for (double rate : { 44100.0, 96000.0 })
        for (double sl : { 12.0, 30.0, 72.0 })
            for (bool highPass : { false, true })
            {
                auto s = clean();
                if (highPass) { s.lpOn = false; s.hpFreq = 1000.0f; s.hpSlope = (float) sl; }
                else          { s.hpOn = false; s.lpFreq = 1000.0f; s.lpSlope = (float) sl; }
                worst = juce::jmax (worst, std::abs (gainDb (s, 1000.0, rate) + 3.01));
            }
    check (worst < 0.5, "gain a la coupure = -3 dB (ecart max " + juce::String (worst, 3) + " dB, 44.1 et 96 kHz)");
}

void testIdentity()
{
    std::printf ("\n[Filter] Filtres coupes, drive 0, Clean : sortie = entree (a la latence pres)\n");
    const double fs = 48000.0;
    for (auto os : { Filt::Oversampling::x1, Filt::Oversampling::x2, Filt::Oversampling::x4 })
    {
        auto s = clean(); s.hpOn = s.lpOn = false; s.oversampling = os;
        // 1x : bruit blanc, identite exacte. 2x/4x : bruit limite sous 18 kHz (filtres de
        // suréchantillonnage), l'ecart residuel est mesure.
        auto in = makeSig (Sig::noise, fs, (int) fs);
        if (os != Filt::Oversampling::x1)
        {
            juce::dsp::IIR::Filter<float> f1, f2, f3, f4;
            auto co = juce::dsp::IIR::Coefficients<float>::makeLowPass (fs, 16000.0);
            f1.coefficients = f2.coefficients = f3.coefficients = f4.coefficients = co;
            for (int i = 0; i < in.getNumSamples(); ++i)
            {
                in.setSample (0, i, 0.5f * f3.processSample (f1.processSample (in.getSample (0, i))));
                in.setSample (1, i, 0.5f * f4.processSample (f2.processSample (in.getSample (1, i))));
            }
        }
        Filt f;
        const auto out = run (s, in, fs, 0, 1024, &f);
        const int lat = f.getLatencySamples();
        double err = 0.0, ref = 0.0; float maxDiff = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = 2000 + lat; i < in.getNumSamples(); ++i)
            {
                const float d = out.getSample (c, i) - in.getSample (c, i - lat);
                maxDiff = juce::jmax (maxDiff, std::abs (d));
                err += (double) d * d; ref += (double) in.getSample (c, i - lat) * in.getSample (c, i - lat);
            }
        const double resDb = 10.0 * std::log10 (juce::jmax (1.0e-30, err / ref));
        if (os == Filt::Oversampling::x1)
            check (maxDiff < 1.0e-6f, "1x : ecart max " + juce::String (maxDiff, 9));
        else
            check (resDb < -60.0, juce::String (osName (os)) + " : residu " + juce::String (resDb, 1)
                                  + " dB (filtres de suréchantillonnage), latence " + juce::String (lat));
    }

    std::printf ("\n[Filter] Reglages par defaut (HP 20 Hz, LP 20 kHz, Ladder) : quasi neutre\n");
    for (double freq : { 100.0, 1000.0, 8000.0 })
    {
        Filt::Settings s;  // defauts du plugin
        const double g = gainDb (s, freq);
        check (std::abs (g) < 0.5, juce::String (freq, 0) + " Hz : " + juce::String (g, 3) + " dB");
    }
}

void testMixZero()
{
    std::printf ("\n[Filter] Mix a 0 %% = signal dry (a la latence pres)\n");
    const double fs = 48000.0;
    const auto in = makeSig (Sig::noise, fs, (int) fs);
    for (auto os : { Filt::Oversampling::x1, Filt::Oversampling::x2, Filt::Oversampling::x4 })
    {
        Filt::Settings s; s.mix = 0.0f; s.drive = 1.0f; s.lpRes = 1.0f; s.lpFreq = 500.0f; s.lpSlope = 72.0f;
        s.mode = Filt::Mode::diode; s.oversampling = os;
        Filt f;
        const auto out = run (s, in, fs, 0, 1024, &f);
        const int lat = f.getLatencySamples();
        float maxDiff = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = lat; i < in.getNumSamples(); ++i)
                maxDiff = juce::jmax (maxDiff, std::abs (out.getSample (c, i) - in.getSample (c, i - lat)));
        check (maxDiff < 1.0e-6f, juce::String (osName (os)) + " : ecart max " + juce::String (maxDiff, 9));
    }
}

void testDc()
{
    std::printf ("\n[Filter] Pas de DC en sortie (10 s, drive 100 %%, resonance 60 %%)\n");
    const double fs = 48000.0;
    for (auto mode : { Filt::Mode::ladder, Filt::Mode::diode })
        for (auto sig : { Sig::noise, Sig::sine })
            for (bool hpOn : { true, false })
            {
                Filt::Settings s; s.mode = mode; s.drive = 1.0f; s.lpRes = 0.6f; s.lpFreq = 3000.0f; s.hpOn = hpOn;
                auto in = makeSig (sig, fs, (int) (fs * 10), 220.0, 0.5f);
                // entree sans aucune composante continue (on retire la moyenne de chaque seconde)
                for (int c = 0; c < 2; ++c)
                    for (int sec = 0; sec < 10; ++sec)
                    {
                        double mi = 0.0;
                        for (int i = 0; i < (int) fs; ++i) mi += in.getSample (c, sec * (int) fs + i);
                        mi /= fs;
                        for (int i = 0; i < (int) fs; ++i) in.setSample (c, sec * (int) fs + i, in.getSample (c, sec * (int) fs + i) - (float) mi);
                    }
                const auto out = run (s, in, fs, 256);
                                // Composante continue = moyenne sur 9 s (apres la premiere seconde)
                double worst = 0.0;
                for (int c = 0; c < 2; ++c)
                {
                    double m = 0.0;
                    for (int i = (int) fs; i < 10 * (int) fs; ++i) m += out.getSample (c, i);
                    worst = juce::jmax (worst, std::abs (m / (9.0 * fs)));
                }
                check (worst < 2.0e-4, juce::String (modeName (mode)) + ", " + (sig == Sig::noise ? "bruit" : "sinus")
                                       + (hpOn ? ", HP actif" : ", HP coupe") + " : DC en sortie " + juce::String (worst, 7));
            }
}

void testExtremes()
{
    std::printf ("\n[Filter] Aucune sortie NaN / inf : reglages extremes, 4 frequences, blocs aleatoires\n");
    int combos = 0, bad = 0;
    float worst = 0.0f;
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (auto sig : { Sig::sine, Sig::loudSine, Sig::noise, Sig::silence, Sig::impulses })
        {
            const auto in = makeSig (sig, fs, (int) (fs * 0.12), 100.0, 1.0f);
            for (auto mode : { Filt::Mode::ladder, Filt::Mode::diode, Filt::Mode::clean })
            for (auto os : { Filt::Oversampling::x1, Filt::Oversampling::x2, Filt::Oversampling::x4 })
            for (int preset = 0; preset < 4; ++preset)
            for (float drive : { 0.0f, 1.0f })
            {
                Filt::Settings s;
                s.mode = mode; s.oversampling = os; s.drive = drive; s.outputDb = 12.0f;
                s.hpRes = s.lpRes = 1.0f; s.hpSlope = s.lpSlope = 72.0f;
                s.drift = 1.0f; s.spread = 1.0f; s.resComp = 1.0f; s.autoGain = (preset % 2) == 0;
                switch (preset)
                {
                    case 0: s.hpFreq = 10.0f;    s.lpFreq = 22000.0f; break;   // coupures aux extremes
                    case 1: s.hpFreq = 20000.0f; s.lpFreq = 22000.0f; s.lpSlope = 6.0f; break;
                    case 2: s.hpFreq = 10.0f;    s.lpFreq = 20.0f;    s.hpSlope = 6.0f; break;
                    default: s.hpFreq = 500.0f;  s.lpFreq = 600.0f;   s.resComp = 0.0f; s.spread = -1.0f; break;
                }
                float peak = 0.0f;
                const auto out = run (s, in, fs, 0);
                ++combos;
                if (! allFinite (out, 100.0f, &peak)) ++bad;
                worst = juce::jmax (worst, peak);
            }
        }
    check (bad == 0, juce::String (combos) + " combinaisons, " + juce::String (bad) + " en echec, crete max "
                     + juce::String (juce::Decibels::gainToDecibels (worst), 1) + " dBFS");

    std::printf ("\n[Filter] Balayages rapides de frequence, pente, resonance et mode (automation)\n");
    combos = bad = 0; worst = 0.0f;
    for (double fs : { 44100.0, 192000.0 })
        for (auto os : { Filt::Oversampling::x1, Filt::Oversampling::x2, Filt::Oversampling::x4 })
            for (auto sig : { Sig::noise, Sig::loudSine, Sig::impulses })
            {
                const auto in = makeSig (sig, fs, (int) (fs * 1.0), 100.0, 1.0f);
                std::mt19937 rng (5);
                std::uniform_real_distribution<float> u01 (0.0f, 1.0f);
                Filt::Settings s; s.oversampling = os; s.outputDb = 12.0f;
                const auto out = run (s, in, fs, 0, 512, nullptr, [&] (Filt::Settings& c, int b)
                {
                    // un nouveau reglage a chaque bloc, souvent aux extremes
                    c.hpFreq = 10.0f * std::pow (2000.0f, u01 (rng));
                    c.lpFreq = 20.0f * std::pow (1100.0f, u01 (rng));
                    c.hpSlope = u01 (rng) < 0.3f ? 72.0f : 6.0f + 66.0f * u01 (rng);
                    c.lpSlope = u01 (rng) < 0.3f ? 6.0f : 6.0f + 66.0f * u01 (rng);
                    c.hpRes = u01 (rng) < 0.5f ? 1.0f : u01 (rng);
                    c.lpRes = u01 (rng) < 0.5f ? 1.0f : u01 (rng);
                    c.drive = u01 (rng);
                    c.drift = u01 (rng); c.spread = 2.0f * u01 (rng) - 1.0f;
                    if (b % 7 == 0) c.mode = static_cast<Filt::Mode> (b / 7 % 3);
                    if (b % 11 == 0) c.hpOn = ! c.hpOn;
                    if (b % 13 == 0) c.lpOn = ! c.lpOn;
                });
                float peak = 0.0f;
                ++combos;
                if (! allFinite (out, 100.0f, &peak)) ++bad;
                worst = juce::jmax (worst, peak);
            }
    check (bad == 0, juce::String (combos) + " balayages, " + juce::String (bad) + " en echec, crete max "
                     + juce::String (juce::Decibels::gainToDecibels (worst), 1) + " dBFS");
}

void testResonance()
{
    std::printf ("\n[Filter] Resonance\n");
    auto s = clean(); s.hpOn = false; s.lpFreq = 1000.0f; s.lpSlope = 24.0f;
    s.lpRes = 1.0f;
    const double peak = gainDb (s, 1000.0);
    check (peak > 25.0 && peak < 40.0, "100 %, 24 dB/oct : pic a la coupure " + juce::String (peak, 1) + " dB (juste avant l'oscillation)");

    for (double sl : { 6.0, 12.0 })
    {
        s.lpSlope = (float) sl; s.lpRes = 0.7f;
        const double p = gainDb (s, 1000.0);
        check (p > 15.0, juce::String (sl, 0) + " dB/oct, 70 % : la pente douce resonne aussi (" + juce::String (p, 1) + " dB)");
    }

    s.lpSlope = 24.0f; s.lpRes = 0.6f; s.resComp = 1.0f;
    const double bass = gainDb (s, 100.0);
    check (std::abs (bass) < 0.5, "Res Comp 100 % : le grave ne s'effondre pas (" + juce::String (bass, 2) + " dB a 100 Hz)");
    s.resComp = 0.0f;
    const double bass0 = gainDb (s, 100.0);
    check (bass0 < -6.0, "Res Comp 0 % : perte de grave facon ladder brut (" + juce::String (bass0, 2) + " dB)");

    // La courbe affichee (calcul analytique) correspond au son
    auto t = clean(); t.hpOn = false; t.lpFreq = 1500.0f; t.lpSlope = 27.0f; t.lpRes = 0.5f; t.resComp = 0.7f;
    double worst = 0.0;
    for (double f : { 200.0, 800.0, 1300.0, 1500.0, 1800.0, 3000.0 })
    {
        const double meas = gainDb (t, f);
        const double ana = 20.0 * std::log10 (ccb::filtermath::magnitude (false, f, 1500.0, 27.0, 0.5, 0.7, 96000.0));
        worst = juce::jmax (worst, std::abs (meas - ana));
    }
    check (worst < 0.5, "courbe affichee = reponse mesuree (ecart max " + juce::String (worst, 3) + " dB)");
}

void testCharacter()
{
    std::printf ("\n[Filter] Caractere : Ladder et Diode colorent, Clean non\n");
    const double fs = 48000.0;
    const auto in = makeSig (Sig::sine, fs, (int) fs, 220.0, 0.5f);
    for (auto mode : { Filt::Mode::ladder, Filt::Mode::diode, Filt::Mode::clean })
    {
        Filt::Settings s; s.mode = mode; s.drive = 0.7f; s.lpRes = 0.3f; s.lpFreq = 5000.0f; s.oversampling = Filt::Oversampling::x4;
        const auto out = run (s, in, fs, 512);
        const int st = (int) fs / 2, len = (int) fs / 2;   // nombre entier de periodes
        const double h1 = amplitudeAt (out, 0, 220.0, fs, st, len);
        const double h2 = amplitudeAt (out, 0, 440.0, fs, st, len);
        const double h3 = amplitudeAt (out, 0, 660.0, fs, st, len);
        const double d2 = juce::Decibels::gainToDecibels (h2 / h1), d3 = juce::Decibels::gainToDecibels (h3 / h1);
        const juce::String info = juce::String (modeName (mode)) + " : H2 " + juce::String (d2, 1) + " dB, H3 " + juce::String (d3, 1) + " dB";
        if (mode == Filt::Mode::clean)      check (d2 < -90.0 && d3 < -90.0, info + " (lineaire)");
        else if (mode == Filt::Mode::ladder) check (d3 > -50.0 && d2 < d3, info + " (impaires surtout)");
        else                                 check (d2 > -50.0 && d3 > -50.0, info + " (paires et impaires)");
    }

    // Auto gain : le niveau reste proche quel que soit le drive
    double lo = 1.0e9, hi = -1.0e9;
    for (auto mode : { Filt::Mode::ladder, Filt::Mode::diode })
        for (float d : { 0.0f, 0.5f, 1.0f })
        {
            Filt::Settings s; s.mode = mode; s.drive = d;
            const auto noise = makeSig (Sig::noise, fs, (int) fs);
            juce::AudioBuffer<float> quiet (noise);
            quiet.applyGain (0.25f);
            const auto out = run (s, quiet, fs, 512);
            double e = 0.0, ei = 0.0;
            for (int i = (int) fs / 2; i < (int) fs; ++i) { e += out.getSample (0, i) * out.getSample (0, i); ei += quiet.getSample (0, i) * quiet.getSample (0, i); }
            const double db = 10.0 * std::log10 (e / ei);
            lo = juce::jmin (lo, db); hi = juce::jmax (hi, db);
        }
    check (lo > -4.0 && hi < 4.0, "Auto gain : niveau entre " + juce::String (lo, 1) + " et " + juce::String (hi, 1) + " dB (drive 0 a 100 %)");
}

void testStereoAndDeterminism()
{
    std::printf ("\n[Filter] Stereo et rendu deterministe\n");
    const double fs = 44100.0;
    auto in = makeSig (Sig::noise, fs, (int) fs);
    in.copyFrom (1, 0, in, 0, 0, in.getNumSamples());   // L = R

    auto s = clean(); s.lpFreq = 2000.0f;
    auto diffLR = [&] (const Filt::Settings& st)
    {
        const auto out = run (st, in, fs, 512);
        double d = 0.0;
        for (int i = 0; i < out.getNumSamples(); ++i) d = juce::jmax (d, (double) std::abs (out.getSample (0, i) - out.getSample (1, i)));
        return d;
    };
    check (diffLR (s) < 1.0e-6, "Spread 0, Drift 0 : L et R identiques");
    s.spread = 0.6f;
    check (diffLR (s) > 1.0e-3, "Spread 60 % : L et R differents (elargissement)");
    s.spread = 0.0f; s.drift = 1.0f;
    check (diffLR (s) > 1.0e-4, "Drift 100 % : L et R derivent differemment");

    for (auto os : { Filt::Oversampling::x1, Filt::Oversampling::x4 })
    {
        Filt::Settings t; t.drift = 0.8f; t.spread = 0.3f; t.lpRes = 0.6f; t.lpFreq = 3000.0f; t.drive = 0.5f; t.oversampling = os;
        const auto a = run (t, in, fs, 512, 512);
        const auto b = run (t, in, fs, 0, 512);
        float maxDiff = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < in.getNumSamples(); ++i)
                maxDiff = juce::jmax (maxDiff, std::abs (a.getSample (c, i) - b.getSample (c, i)));
        check (maxDiff < 1.0e-5f, juce::String (osName (os)) + " : meme rendu quelle que soit la taille de bloc (ecart "
                                  + juce::String (maxDiff, 9) + ")");
    }
}

void testNoClicks()
{
    std::printf ("\n[Filter] Pas de clic : sauts brutaux de pente, frequence et resonance en automation\n");
    const double fs = 48000.0;
    for (auto mode : { Filt::Mode::clean, Filt::Mode::ladder })
        for (int what = 0; what < 4; ++what)
        {
            const auto in = makeSig (Sig::sine, fs, (int) fs * 2, 150.0, 0.5f);
            auto s = clean(); s.mode = mode; s.hpOn = false; s.lpFreq = 2000.0f; s.lpSlope = 24.0f;
            auto hfPeak = [&] (bool sweep, bool alt0)
            {
                const auto out = run (s, in, fs, 64, 64, nullptr, [what, sweep, alt0] (Filt::Settings& c, int b)
                {
                    const bool alt = sweep ? ((b / 40) % 2) == 1 : alt0;   // un saut toutes les 53 ms
                    if (what == 0) c.lpSlope = alt ? 72.0f : 6.0f;
                    if (what == 1) c.lpFreq = alt ? 600.0f : 8000.0f;
                    if (what == 2) { c.lpRes = alt ? 0.8f : 0.0f; c.lpFreq = 3000.0f; }
                    if (what == 3) { c.mode = alt ? Filt::Mode::diode : Filt::Mode::clean; c.drive = 0.4f; c.lpSlope = 12.0f; }
                });
                // Un clic = energie large bande : on regarde ce qui depasse 5 kHz
                juce::dsp::IIR::Filter<float> h1, h2, h3;
                h1.coefficients = h2.coefficients = h3.coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (fs, 5000.0);
                float peak = 0.0f;
                for (int i = 0; i < out.getNumSamples(); ++i)
                {
                    const float v = h3.processSample (h2.processSample (h1.processSample (out.getSample (0, i))));
                    if (i > 4800) peak = juce::jmax (peak, std::abs (v));
                }
                return peak;
            };
            // Reference : les deux reglages tenus sans automation (harmoniques normales de la saturation)
            const float ref = juce::jmax (hfPeak (false, false), hfPeak (false, true));
            const float peak = hfPeak (true, false);
            const char* names[] = { "pente 6 <-> 72 dB/oct", "frequence 600 Hz <-> 8 kHz", "resonance 0 <-> 80 %", "mode Clean <-> Diode (fondu 20 ms)" };
            check (peak < 1.5f * ref + 1.0e-4f, juce::String (modeName (mode)) + ", " + names[what] + " : crete > 5 kHz "
                   + juce::String (juce::Decibels::gainToDecibels (peak), 1) + " dBFS (sans automation : "
                   + juce::String (juce::Decibels::gainToDecibels (ref), 1) + " dBFS)");
        }
}

void testRandomizer()
{
    std::printf ("\n[Filter] Randomisation\n");
    ccb::Randomizer r;
    Filt::addRandomRanges (r);
    bool safe = true, hpOk = false, lpOk = false;
    for (const auto& range : r.getRanges())
    {
        safe &= range.paramID != Filt::IDs::output && range.paramID != Filt::IDs::bypass
             && range.paramID != Filt::IDs::oversampling && range.paramID != Filt::IDs::autoGain;
        if (range.paramID == Filt::IDs::hpFreq) hpOk = range.max <= 1000.0f && range.wideMax <= 1000.0f && range.fullRangeAtMaxAmount && range.logarithmic;
        if (range.paramID == Filt::IDs::lpFreq) lpOk = range.min >= 800.0f && range.wideMin >= 800.0f && range.fullRangeAtMaxAmount && range.logarithmic;
    }
    check (safe, "Output, Bypass, Oversampling et Auto Gain ne sont jamais tires au sort");
    check (hpOk, "HP tire sous 1 kHz (plage complete seulement a Amount 100 %)");
    check (lpOk, "LP tire au-dessus de 800 Hz (plage complete seulement a Amount 100 %)");
}

//==============================================================================
int render (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs)
{
    dir.createDirectory();

    struct Preset { const char* file; std::function<void (Filt::Settings&)> set; };
    const Preset presets[] = {
        { "10_filter_defaut.wav",          [] (Filt::Settings&) {} },
        { "11_filter_ladder_chaud.wav",    [] (Filt::Settings& s) { s.lpFreq = 1800.0f; s.lpRes = 0.55f; s.lpSlope = 24.0f; s.drive = 0.5f; } },
        { "12_filter_diode_acide.wav",     [] (Filt::Settings& s) { s.mode = Filt::Mode::diode; s.lpFreq = 1200.0f; s.lpRes = 0.75f;
                                                                    s.lpSlope = 18.0f; s.drive = 0.7f; s.hpFreq = 120.0f; } },
        { "13_filter_clean_bande.wav",     [] (Filt::Settings& s) { s.mode = Filt::Mode::clean; s.hpFreq = 300.0f; s.hpSlope = 48.0f;
                                                                    s.lpFreq = 3000.0f; s.lpSlope = 48.0f; } },
        { "14_filter_reve_drift.wav",      [] (Filt::Settings& s) { s.lpFreq = 2500.0f; s.lpRes = 0.4f; s.lpSlope = 30.0f; s.drift = 1.0f;
                                                                    s.spread = 0.5f; s.drive = 0.3f; } },
    };

    for (const auto& p : presets)
    {
        Filt::Settings s;
        p.set (s);
        Filt f;
        auto out = run (s, dry, fs, 512, 512, &f);
        const int lat = f.getLatencySamples();
        juce::AudioBuffer<float> aligned (2, out.getNumSamples() - lat);
        for (int c = 0; c < 2; ++c) aligned.copyFrom (c, 0, out, c, lat, aligned.getNumSamples());
        ccbtest::writeWav (dir.getChildFile (p.file), aligned, fs);
        std::printf ("  %s (latence %d)\n", p.file, lat);
    }

    // Balayage du LP de 200 Hz a 12 kHz sur 16 s : la resonance chante
    {
        Filt::Settings s; s.lpRes = 0.7f; s.lpSlope = 24.0f; s.drive = 0.4f;
        Filt f;
        auto out = run (s, dry, fs, 256, 256, &f, [] (Filt::Settings& c, int b)
        {
            const double t = b * 256.0 / 48000.0;
            const double ph = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * t / 8.0);
            c.lpFreq = (float) (200.0 * std::pow (60.0, ph));
        });
        ccbtest::writeWav (dir.getChildFile ("15_filter_balayage_resonant.wav"), out, fs);
        std::printf ("  15_filter_balayage_resonant.wav\n");
    }
    return 0;
}
} // namespace

int runFilterTests()
{
    failures = 0;
    std::printf ("\nCCB Tests - FilterProcessor\n");
    testLatency();
    testSlopes();
    testIdentity();
    testMixZero();
    testResonance();
    testCharacter();
    testStereoAndDeterminism();
    testDc();
    testNoClicks();
    testRandomizer();
    testExtremes();
    std::printf ("\n[Filter] %d echec%s\n", failures, failures > 1 ? "s" : "");
    return failures;
}

int renderFilter (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs) { return render (dir, dry, fs); }
