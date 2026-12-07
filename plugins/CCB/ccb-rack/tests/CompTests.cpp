// Tests DSP de CCB Comp (appeles par l'executable CCBTests, voir TapeTests.cpp).

#include "dsp/CompProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cmath>
#include <cstdio>
#include <functional>
#include <random>

using Comp = ccb::CompProcessor;
using Mode = Comp::Mode;

namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::printf ("  [%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
    if (! ok) ++failures;
}

const char* modeName (Mode m) { return m == Mode::opto ? "Opto" : m == Mode::vca ? "VCA" : "FET"; }

float dbToAmp (float db) { return std::pow (10.0f, db / 20.0f); }

/** Sinus stereo dont l'amplitude (dBFS crete) suit une liste de paliers {duree, dB}. */
juce::AudioBuffer<float> steppedSine (double fs, std::initializer_list<std::pair<double, float>> steps, float freq = 1000.0f)
{
    int len = 0;
    for (auto& s : steps) len += (int) (s.first * fs);
    juce::AudioBuffer<float> b (2, len);
    int pos = 0;
    for (auto& s : steps)
    {
        const int n = (int) (s.first * fs);
        const float a = s.second <= -200.0f ? 0.0f : dbToAmp (s.second);
        for (int i = 0; i < n; ++i, ++pos)
        {
            const float v = a * std::sin (juce::MathConstants<float>::twoPi * freq * (float) pos / (float) fs);
            b.setSample (0, pos, v);
            b.setSample (1, pos, v);
        }
    }
    return b;
}

enum class Signal { sine, loudSine, noise, silence, impulses };

juce::AudioBuffer<float> makeSignal (Signal sig, double fs, int len)
{
    juce::AudioBuffer<float> b (2, len);
    std::mt19937 rng (777);
    std::uniform_real_distribution<float> uni (-1.0f, 1.0f);
    for (int i = 0; i < len; ++i)
    {
        float l = 0.0f, r = 0.0f;
        switch (sig)
        {
            case Signal::sine:     l = r = 0.5f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * (float) i / (float) fs); break;
            case Signal::loudSine: l = 4.0f * std::sin (juce::MathConstants<float>::twoPi * 55.0f * (float) i / (float) fs); r = -l; break;
            case Signal::noise:    l = uni (rng); r = uni (rng); break;
            case Signal::impulses: l = r = (i % 4800 == 0) ? 1.0f : 0.0f; break;
            case Signal::silence:  break;
        }
        b.setSample (0, i, l);
        b.setSample (1, i, r);
    }
    return b;
}

/** Traite tout le tampon par blocs (taille fixe, ou aleatoire entre 1 et maxBlock si blockSize == 0).
    onBlock(pos, comp) est appele apres chaque bloc (mesures, changements de reglages). */
juce::AudioBuffer<float> run (Comp& comp, const Comp::Settings& s, const juce::AudioBuffer<float>& in, double fs,
                              int blockSize, int maxBlock = 1024,
                              std::function<void (int, Comp&)> onBlock = {})
{
    comp.setSettings (s);
    comp.prepare (fs, maxBlock);
    auto out = in;
    std::mt19937 rng (99);
    std::uniform_int_distribution<int> sizes (1, maxBlock);
    int pos = 0;
    while (pos < out.getNumSamples())
    {
        const int n = juce::jmin (blockSize > 0 ? blockSize : sizes (rng), out.getNumSamples() - pos);
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, n);
        comp.process (view);
        pos += n;
        if (onBlock) onBlock (pos, comp);
    }
    return out;
}

double rms (const juce::AudioBuffer<float>& b, int ch, int start, int len)
{
    double e = 0.0;
    for (int i = start; i < start + len; ++i) e += (double) b.getSample (ch, i) * b.getSample (ch, i);
    return std::sqrt (e / juce::jmax (1, len));
}

/** Reglages "propres" : couleur 0, pour mesurer la dynamique seule. */
Comp::Settings clean (Mode m)
{
    Comp::Settings s;
    s.mode = m; s.color = 0.0f; s.mix = 1.0f; s.outputDb = 0.0f; s.makeupDb = 0.0f;
    s.autoMakeup = false; s.scHpfHz = 20.0f; s.stereoLink = 1.0f; s.kneeDb = 0.0f; s.detect = 0.0f;
    return s;
}

//==============================================================================
void testLatency()
{
    std::printf ("\nLatence annoncee (suréchantillonnage 2x de la couleur)\n");
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        Comp c; c.setSettings (clean (Mode::vca)); c.prepare (fs, 512);
        check (c.getLatencySamples() > 0 && c.getLatencySamples() < 200,
               juce::String (fs / 1000.0, 1) + " kHz : " + juce::String (c.getLatencySamples()) + " echantillons");
    }
}

void testExtremes()
{
    std::printf ("\nAucune sortie NaN / inf : 3 modeles, reglages extremes (All Buttons compris), 5 signaux, 44.1 a 192 kHz\n");
    int combos = 0, bad = 0;
    float worst = 0.0f;
    for (double fs : { 44100.0, 96000.0, 192000.0 })
        for (auto sig : { Signal::sine, Signal::loudSine, Signal::noise, Signal::silence, Signal::impulses })
        {
            const auto in = makeSignal (sig, fs, (int) (fs * 0.2));
            for (auto m : { Mode::opto, Mode::vca, Mode::fet })
            for (float thr : { -60.0f, 0.0f })
            for (float ratio : { 1.0f, 20.0f })
            for (float t : { 0.0f, 1.0f })
            for (bool abm : { false, true })
            for (bool extreme : { false, true })
            {
                Comp::Settings s;
                s.mode = m; s.thresholdDb = thr; s.ratio = ratio; s.allButtons = abm;
                s.attack = t; s.release = 1.0f - t; s.autoRelease = extreme;
                s.kneeDb = extreme ? 24.0f : 0.0f; s.detect = extreme ? 1.0f : 0.0f;
                s.scHpfHz = extreme ? 500.0f : 20.0f; s.stereoLink = extreme ? 0.0f : 1.0f;
                s.color = extreme ? 1.0f : 0.0f; s.makeupDb = extreme ? 24.0f : 0.0f; s.autoMakeup = extreme;
                s.mix = extreme ? 0.5f : 1.0f; s.outputDb = extreme ? 12.0f : -24.0f;
                Comp c;
                const auto out = run (c, s, in, fs, 0);
                ++combos;
                float peak = 0.0f;
                bool ok = std::isfinite (c.getGainReductionDb());
                for (int ch = 0; ch < 2 && ok; ++ch)
                    for (int i = 0; i < out.getNumSamples(); ++i)
                    {
                        const float v = out.getSample (ch, i);
                        if (! std::isfinite (v)) { ok = false; break; }
                        peak = juce::jmax (peak, std::abs (v));
                    }
                if (! ok || peak > 1.0e4f) ++bad;
                worst = juce::jmax (worst, peak);
            }
        }
    check (bad == 0, juce::String (combos) + " combinaisons, " + juce::String (bad) + " en echec, crete max "
                     + juce::String (juce::Decibels::gainToDecibels (worst), 1) + " dBFS");
}

void testVcaStaticGr()
{
    std::printf ("\nVCA 4:1, genou 0, couleur 0 : sinus 20 dB au-dessus du seuil -> ~15 dB de reduction\n");
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        auto s = clean (Mode::vca);
        s.thresholdDb = -30.0f; s.ratio = 4.0f;
        s.attack = Comp::attackPositionForMs (Mode::vca, 1.0f);
        s.release = Comp::releasePositionForMs (Mode::vca, 50.0f);
        const auto in = steppedSine (fs, { { 1.0, -10.0f } });
        Comp c;
        const auto out = run (c, s, in, fs, 256, 512);
        const int len = (int) (fs * 0.25), start = in.getNumSamples() - len;
        const double grMeasured = 20.0 * std::log10 (rms (in, 0, start, len) / rms (out, 0, start, len));
        const float grMeter = c.getGainReductionDb();
        check (std::abs (grMeasured - 15.0) <= 1.0 && std::abs (grMeter - 15.0f) <= 1.0f,
               juce::String (fs / 1000.0, 1) + " kHz : mesuree " + juce::String (grMeasured, 2) + " dB, vu-metre "
               + juce::String (grMeter, 2) + " dB");
    }
}

void testUnityRatio()
{
    std::printf ("\nVCA ratio 1:1 : aucune reduction de gain\n");
    const double fs = 48000.0;
    for (float lvl : { -40.0f, -10.0f, 0.0f })
    {
        auto s = clean (Mode::vca);
        s.thresholdDb = -60.0f; s.ratio = 1.0f; s.kneeDb = 12.0f;
        const auto in = steppedSine (fs, { { 0.5, lvl } });
        Comp c;
        const auto out = run (c, s, in, fs, 512);
        const int len = (int) (fs * 0.2), start = in.getNumSamples() - len;
        const double diff = 20.0 * std::log10 (rms (out, 0, start, len) / rms (in, 0, start, len));
        check (std::abs (diff) < 0.05 && c.getGainReductionDb() < 0.01f,
               "sinus " + juce::String (lvl, 0) + " dBFS : ecart " + juce::String (diff, 4) + " dB, GR "
               + juce::String (c.getGainReductionDb(), 4) + " dB");
    }
}

void testMixZero()
{
    std::printf ("\nMix a 0 %% = signal dry (a la latence pres)\n");
    const double fs = 48000.0;
    const auto in = makeSignal (Signal::noise, fs, (int) fs);
    for (auto m : { Mode::opto, Mode::vca, Mode::fet })
    {
        Comp::Settings s;
        s.mode = m; s.mix = 0.0f; s.color = 1.0f; s.thresholdDb = -40.0f; s.ratio = 20.0f;
        s.makeupDb = 12.0f; s.autoMakeup = true; s.allButtons = true;
        Comp c;
        const auto out = run (c, s, in, fs, 0, 1024);
        const int lat = c.getLatencySamples();
        float maxDiff = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = lat; i < in.getNumSamples(); ++i)
                maxDiff = juce::jmax (maxDiff, std::abs (out.getSample (ch, i) - in.getSample (ch, i - lat)));
        check (maxDiff < 1.0e-6f, juce::String (modeName (m)) + " : ecart max " + juce::String (maxDiff, 9)
                                  + " (latence " + juce::String (lat) + ")");
    }
}

/** Mesure le temps (ms) pour que la GR fasse 63 % du chemin entre deux paliers. */
void testVcaTimes()
{
    std::printf ("\nVCA : temps d'attaque et de release conformes aux reglages (+/- 20 %%, 63 %% du chemin)\n");
    const double fs = 48000.0;
    constexpr int blk = 8;
    for (float attackMs : { 1.0f, 10.0f, 50.0f })
    {
        auto s = clean (Mode::vca);
        s.thresholdDb = -30.0f; s.ratio = 4.0f;
        s.attack = Comp::attackPositionForMs (Mode::vca, attackMs);
        s.release = Comp::releasePositionForMs (Mode::vca, 500.0f);
        // 4 kHz : la detection voit la premiere crete apres 62 us (a 1 kHz, 250 us
        // s'ajouteraient a l'attaque de 1 ms, ce qui fausserait la mesure du reglage).
        const auto in = steppedSine (fs, { { 0.5, -50.0f }, { 1.0, -10.0f } }, 4000.0f);
        const int stepAt = (int) (0.5 * fs);
        double reached = -1.0;
        Comp c;
        run (c, s, in, fs, blk, blk, [&] (int pos, Comp& cc)
        {
            if (reached < 0.0 && pos > stepAt && cc.getGainReductionDb() >= 0.632f * 15.0f)
                reached = 1000.0 * (pos - blk * 0.5 - stepAt) / fs;
        });
        check (reached > 0.0 && std::abs (reached - attackMs) <= 0.2 * attackMs,
               "attaque " + juce::String (attackMs, 0) + " ms : mesuree " + juce::String (reached, 2) + " ms");
    }
    for (float releaseMs : { 50.0f, 200.0f, 1000.0f })
    {
        auto s = clean (Mode::vca);
        s.thresholdDb = -30.0f; s.ratio = 4.0f;
        s.attack = Comp::attackPositionForMs (Mode::vca, 1.0f);
        s.release = Comp::releasePositionForMs (Mode::vca, releaseMs);
        const auto in = steppedSine (fs, { { 1.0, -10.0f }, { 4.0, -60.0f } });
        const int stepAt = (int) (1.0 * fs);
        double reached = -1.0;
        float start = 0.0f;
        Comp c;
        run (c, s, in, fs, blk, blk, [&] (int pos, Comp& cc)
        {
            if (pos <= stepAt) start = cc.getGainReductionDb();
            else if (reached < 0.0 && cc.getGainReductionDb() <= 0.368f * start)
                reached = 1000.0 * (pos - blk * 0.5 - stepAt) / fs;
        });
        check (reached > 0.0 && std::abs (reached - releaseMs) <= 0.2 * releaseMs,
               "release " + juce::String (releaseMs, 0) + " ms : mesuree " + juce::String (reached, 1)
               + " ms (depart " + juce::String (start, 1) + " dB)");
    }
}

/** Opto : la release apres une compression longue est plus lente qu'apres une breve. */
void testOptoMemory()
{
    std::printf ("\nOpto : memoire de la cellule (release plus lente apres une longue compression)\n");
    const double fs = 48000.0;
    auto releaseTime = [&] (double burstSeconds, float& grAtEnd)
    {
        auto s = clean (Mode::opto);
        s.thresholdDb = -30.0f; s.ratio = 20.0f; s.attack = 0.5f; s.release = 0.5f;
        const auto in = steppedSine (fs, { { burstSeconds, -6.0f }, { 12.0, -200.0f } });
        const int stepAt = (int) (burstSeconds * fs);
        double t = -1.0;
        Comp c;
        run (c, s, in, fs, 64, 64, [&] (int pos, Comp& cc)
        {
            if (pos <= stepAt) grAtEnd = cc.getGainReductionDb();
            else if (t < 0.0 && cc.getGainReductionDb() <= 0.1f * grAtEnd)
                t = (double) (pos - stepAt) / fs;
        });
        return t;
    };
    float grShort = 0.0f, grLong = 0.0f;
    const double tShort = releaseTime (0.4, grShort);
    const double tLong  = releaseTime (8.0, grLong);
    check (tShort > 0.0 && tLong > 1.5 * tShort,
           "retour a 10 % de la GR : apres 0.4 s -> " + juce::String (tShort, 2) + " s (GR " + juce::String (grShort, 1)
           + " dB), apres 8 s -> " + juce::String (tLong, 2) + " s (GR " + juce::String (grLong, 1) + " dB)");

    // Release en deux temps : une bonne partie de la GR part vite, le reste lentement
    {
        auto s = clean (Mode::opto);
        s.thresholdDb = -30.0f; s.ratio = 20.0f; s.attack = 0.5f; s.release = 0.5f;
        const auto in = steppedSine (fs, { { 2.0, -6.0f }, { 3.0, -200.0f } });
        const int stepAt = (int) (2.0 * fs);
        float g0 = 0.0f, g150 = -1.0f, g1000 = -1.0f;
        Comp c;
        run (c, s, in, fs, 64, 64, [&] (int pos, Comp& cc)
        {
            if (pos <= stepAt) g0 = cc.getGainReductionDb();
            else if (g150 < 0.0f && pos >= stepAt + (int) (0.15 * fs)) g150 = cc.getGainReductionDb();
            else if (g1000 < 0.0f && pos >= stepAt + (int) (1.0 * fs)) g1000 = cc.getGainReductionDb();
        });
        check (g150 < 0.7f * g0 && g150 > 0.25f * g0 && g1000 > 0.05f * g0,
               "deux temps : " + juce::String (g0, 1) + " dB -> " + juce::String (g150, 1) + " dB a 150 ms -> "
               + juce::String (g1000, 1) + " dB a 1 s");
    }
}

void testModelCharacter()
{
    std::printf ("\nCaractere des modeles (couleur 100 %%, sinus 200 Hz, -10 dBFS)\n");
    const double fs = 48000.0;
    for (auto m : { Mode::opto, Mode::vca, Mode::fet })
    {
        auto s = clean (m);
        s.thresholdDb = -20.0f; s.ratio = 4.0f; s.color = 1.0f; s.autoMakeup = true;
        const auto in = steppedSine (fs, { { 1.5, -10.0f } }, 200.0f);
        Comp c;
        const auto out = run (c, s, in, fs, 512);
        auto harmonic = [&] (int h)
        {
            double re = 0.0, im = 0.0;
            const int len = (int) fs / 2, start = out.getNumSamples() - len;
            for (int i = start; i < start + len; ++i)
            {
                const double ph = juce::MathConstants<double>::twoPi * 200.0 * h * i / fs;
                re += out.getSample (0, i) * std::cos (ph); im += out.getSample (0, i) * std::sin (ph);
            }
            return 2.0 * std::sqrt (re * re + im * im) / len;
        };
        const double h1 = harmonic (1), h2 = harmonic (2) / h1, h3 = harmonic (3) / h1;
        const bool ok = m == Mode::opto ? h2 > h3 : h3 > h2;   // tube : paires ; VCA/FET : impaires
        check (ok && h2 + h3 > 1.0e-3, juce::String (modeName (m)) + " : H2 " + juce::String (juce::Decibels::gainToDecibels (h2), 1)
                                       + " dB, H3 " + juce::String (juce::Decibels::gainToDecibels (h3), 1) + " dB, GR "
                                       + juce::String (c.getGainReductionDb(), 1) + " dB");
    }
}

void testModeSwitchNoClick()
{
    std::printf ("\nChangement de modele : ni clic ni saut de gain\n");
    const double fs = 48000.0;
    const auto in = steppedSine (fs, { { 3.0, -8.0f } }, 110.0f);
    const int blk = 256;
    auto s = clean (Mode::vca);
    s.thresholdDb = -24.0f; s.ratio = 4.0f; s.color = 0.4f;
    s.attack = 0.5f; s.release = 0.5f;
    Mode order[] = { Mode::vca, Mode::opto, Mode::fet, Mode::vca, Mode::fet, Mode::opto };
    int stage = 0;
    Comp c;
    const auto out = run (c, s, in, fs, blk, blk, [&] (int pos, Comp& cc)
    {
        const int st = juce::jmin (5, pos / (int) (0.5 * fs));
        if (st != stage) { stage = st; auto ss = s; ss.mode = order[st]; cc.setSettings (ss); }
    });
    // Ecart max entre echantillons voisins, rapporte a celui d'un sinus pur de meme crete
    float worst = 0.0f; int worstAt = 0;
    for (int i = (int) (0.3 * fs); i < out.getNumSamples(); ++i)
    {
        const float d = std::abs (out.getSample (0, i) - out.getSample (0, i - 1));
        float peak = 1.0e-6f;
        for (int k = juce::jmax (0, i - 600); k < juce::jmin (out.getNumSamples(), i + 600); k += 7)
            peak = juce::jmax (peak, std::abs (out.getSample (0, k)));
        const float r = d / (peak * juce::MathConstants<float>::twoPi * 110.0f / (float) fs);
        if (r > worst) { worst = r; worstAt = i; }
    }
    std::printf ("  (pire a %.3f s)\n", worstAt / fs);
    check (worst < 1.15f, "pente max / pente d'un sinus propre : " + juce::String (worst, 3) + " (1 = parfait)");
}

void testBlockSizeIndependence()
{
    std::printf ("\nMeme rendu quelle que soit la taille de bloc\n");
    const double fs = 44100.0;
    const auto in = makeSignal (Signal::noise, fs, (int) fs);
    for (auto m : { Mode::opto, Mode::vca, Mode::fet })
    {
        Comp::Settings s; s.mode = m; s.thresholdDb = -24.0f; s.color = 0.8f; s.allButtons = m == Mode::fet;
        Comp a, b;
        const auto x = run (a, s, in, fs, 512, 512);
        const auto y = run (b, s, in, fs, 0, 512);
        float maxDiff = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < in.getNumSamples(); ++i)
                maxDiff = juce::jmax (maxDiff, std::abs (x.getSample (ch, i) - y.getSample (ch, i)));
        check (maxDiff < 1.0e-4f, juce::String (modeName (m)) + " : ecart max " + juce::String (maxDiff, 7));
    }
}

void testStereoLink()
{
    std::printf ("\nStereo Link : 100 %% = meme reduction a gauche et a droite, 0 %% = independant\n");
    const double fs = 48000.0;
    juce::AudioBuffer<float> in (2, (int) fs);
    for (int i = 0; i < in.getNumSamples(); ++i)
    {
        const float v = std::sin (juce::MathConstants<float>::twoPi * 500.0f * (float) i / (float) fs);
        in.setSample (0, i, 0.5f * v);     // gauche fort
        in.setSample (1, i, 0.01f * v);    // droite tres faible
    }
    for (float link : { 0.0f, 1.0f })
    {
        auto s = clean (Mode::vca);
        s.thresholdDb = -20.0f; s.ratio = 8.0f; s.stereoLink = link;
        Comp c;
        const auto out = run (c, s, in, fs, 512);
        const int len = (int) fs / 4, start = in.getNumSamples() - len;
        const double grL = 20.0 * std::log10 (rms (in, 0, start, len) / rms (out, 0, start, len));
        const double grR = 20.0 * std::log10 (rms (in, 1, start, len) / rms (out, 1, start, len));
        const bool ok = link > 0.5f ? std::abs (grL - grR) < 0.2 : (grR < 0.2 && grL > 5.0);
        check (ok, "link " + juce::String (link * 100.0f, 0) + " % : GR gauche " + juce::String (grL, 2)
                   + " dB, droite " + juce::String (grR, 2) + " dB");
    }
}

void testRandomRanges()
{
    std::printf ("\nRandomisation : Output, Bypass, Auto Makeup et Stereo Link jamais tires\n");
    ccb::Randomizer r;
    Comp::addRandomRanges (r);
    bool safe = true, abmGated = false;
    for (const auto& range : r.getRanges())
    {
        safe &= range.paramID != Comp::IDs::output && range.paramID != Comp::IDs::bypass
             && range.paramID != Comp::IDs::autoMakeup && range.paramID != Comp::IDs::stereoLink;
        if (range.paramID == Comp::IDs::allButtons) abmGated = range.minAmount >= 0.5f;
        if (range.paramID == Comp::IDs::threshold) safe &= range.min >= -31.0f && range.max <= -5.0f;
    }
    check (safe, "plages sures (threshold entre -30 et -6 dB)");
    check (abmGated, "All Buttons reserve aux Amount eleves");
}

//==============================================================================
bool writeWav (const juce::File& f, const juce::AudioBuffer<float>& b, double fs)
{
    f.deleteFile();
    std::unique_ptr<juce::OutputStream> os = std::make_unique<juce::FileOutputStream> (f);
    juce::WavAudioFormat wav;
    const auto opts = juce::AudioFormatWriterOptions().withSampleRate (fs).withNumChannels (2).withBitsPerSample (24);
    auto writer = wav.createWriterFor (os, opts);
    return writer != nullptr && writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}
} // namespace

//==============================================================================
int runCompTests()
{
    std::printf ("\n==== CCB Tests - CompProcessor ====\n");
    failures = 0;
    testLatency();
    testVcaStaticGr();
    testUnityRatio();
    testMixZero();
    testVcaTimes();
    testOptoMemory();
    testModelCharacter();
    testModeSwitchNoClick();
    testBlockSizeIndependence();
    testStereoLink();
    testRandomRanges();
    testExtremes();
    return failures;
}

int renderComp (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs)
{
    struct Preset { const char* file; std::function<void (Comp::Settings&)> set; };
    const Preset presets[] = {
        { "11_comp_opto_colle.wav",   [] (Comp::Settings& s) { s.mode = Mode::opto; s.thresholdDb = -26.0f; s.ratio = 4.0f;
                                                               s.color = 0.5f; s.autoMakeup = true; } },
        { "12_comp_vca_bus.wav",      [] (Comp::Settings& s) { s.mode = Mode::vca; s.thresholdDb = -24.0f; s.ratio = 4.0f;
                                                               s.attack = Comp::attackPositionForMs (Mode::vca, 10.0f);
                                                               s.autoRelease = true; s.scHpfHz = 90.0f; s.autoMakeup = true; } },
        { "13_comp_fet_grain.wav",    [] (Comp::Settings& s) { s.mode = Mode::fet; s.thresholdDb = -28.0f; s.ratio = 8.0f;
                                                               s.color = 0.6f; s.autoMakeup = true; } },
        { "14_comp_fet_allbuttons.wav",[] (Comp::Settings& s) { s.mode = Mode::fet; s.thresholdDb = -24.0f; s.allButtons = true;
                                                               s.color = 0.5f; s.mix = 0.6f; s.autoMakeup = true; } },
    };
    for (const auto& p : presets)
    {
        Comp::Settings s;
        p.set (s);
        Comp c;
        auto out = run (c, s, dry, fs, 512, 512);
        const int lat = c.getLatencySamples();
        juce::AudioBuffer<float> aligned (2, out.getNumSamples() - lat);
        for (int ch = 0; ch < 2; ++ch) aligned.copyFrom (ch, 0, out, ch, lat, aligned.getNumSamples());
        writeWav (dir.getChildFile (p.file), aligned, fs);
        std::printf ("  %s (latence %d)\n", p.file, lat);
    }
    return 0;
}
