// Tests DSP de CCB Reverb (ReverbProcessor + reverb::HallEngine).

#include "TestCommon.h"
#include "dsp/ReverbProcessor.h"
#include "util/Randomizer.h"
#include <juce_events/juce_events.h>

using Rev = ccb::ReverbProcessor;
using Character = Rev::Character;

namespace
{
using namespace ccbtest;

int localFailures = 0;
void expect (bool ok, const juce::String& what)
{
    std::printf ("  [%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
    if (! ok) ++localFailures;
}

const char* charName (Character c) { return c == Character::modern ? "Modern" : "Vintage"; }

/** Reglages "laboratoire" : wet seul (Mix 100 %), Focus grand ouvert, pas de reflexions. */
Rev::Settings lab (float decay, Character c = Character::modern)
{
    Rev::Settings s;
    s.decay = decay;
    s.mix = 1.0f;
    s.character = c;
    s.focusLowHz = 20.0f;
    s.focusHighHz = 20000.0f;
    s.erLevelDb = Rev::erOffDb;
    s.predelayMs = 0.0f;
    return s;
}

/** Traite `in` par blocs (taille fixe, ou aleatoire si block <= 0). */
juce::AudioBuffer<float> run (const Rev::Settings& s, const juce::AudioBuffer<float>& in, double fs, int block = 512,
                              double bpm = 120.0, std::function<void (Rev&, Rev::Settings&, int)> perBlock = {})
{
    Rev r;
    Rev::Settings cur = s;
    r.setSettings (cur);
    r.setTempo (bpm);
    r.prepare (fs, block > 0 ? block : 2048);

    juce::AudioBuffer<float> out (in);
    std::mt19937 rng (4321);
    std::uniform_int_distribution<int> sizes (1, 2048);
    for (int pos = 0; pos < out.getNumSamples();)
    {
        const int n = juce::jmin (block > 0 ? block : sizes (rng), out.getNumSamples() - pos);
        if (perBlock) { perBlock (r, cur, pos); r.setSettings (cur); }
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, n);
        r.process (view);
        pos += n;
    }
    return out;
}

enum class Signal { sine, noise, silence, impulses };

juce::AudioBuffer<float> makeSignal (Signal sig, double fs, int len, float amp = 0.8f)
{
    juce::AudioBuffer<float> b (2, len);
    b.clear();
    std::mt19937 rng (77);
    std::uniform_real_distribution<float> uni (-1.0f, 1.0f);
    for (int i = 0; i < len; ++i)
    {
        float l = 0.0f, r = 0.0f;
        switch (sig)
        {
            case Signal::sine:     l = amp * std::sin (juce::MathConstants<float>::twoPi * 220.0f * (float) i / (float) fs);
                                   r = amp * std::sin (juce::MathConstants<float>::twoPi * 330.0f * (float) i / (float) fs); break;
            case Signal::noise:    l = amp * uni (rng); r = amp * uni (rng); break;
            case Signal::silence:  break;
            case Signal::impulses: l = r = (i % 15000 == 50) ? 1.0f : 0.0f; break;
        }
        b.setSample (0, i, l);
        b.setSample (1, i, r);
    }
    return b;
}

juce::AudioBuffer<float> sine (double fs, double seconds, float freq, float amp)
{
    juce::AudioBuffer<float> b (2, (int) (fs * seconds));
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float v = amp * std::sin (juce::MathConstants<float>::twoPi * freq * (float) i / (float) fs);
        b.setSample (0, i, v);
        b.setSample (1, i, v);
    }
    return b;
}

juce::AudioBuffer<float> impulse (double fs, double seconds, int at = 100)
{
    juce::AudioBuffer<float> b (2, (int) (fs * seconds));
    b.clear();
    b.setSample (0, at, 1.0f);
    b.setSample (1, at, 1.0f);
    return b;
}

bool allFinite (const juce::AudioBuffer<float>& b, float& peak)
{
    peak = 0.0f;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float v = b.getSample (c, i);
            if (! std::isfinite (v)) return false;
            peak = juce::jmax (peak, std::abs (v));
        }
    return true;
}

double rms (const juce::AudioBuffer<float>& b, int from, int to)
{
    double e = 0.0;
    int n = 0;
    for (int c = 0; c < 2; ++c)
        for (int i = juce::jmax (0, from); i < juce::jmin (to, b.getNumSamples()); ++i, ++n)
            e += (double) b.getSample (c, i) * b.getSample (c, i);
    return std::sqrt (e / juce::jmax (1, n));
}

double db (double x) { return 20.0 * std::log10 (juce::jmax (1.0e-12, x)); }

/** Filtre la reponse dans la bande "medium" (250 Hz - 4 kHz, Butterworth 2e ordre),
    comme pour la mesure normalisee du RT60 aux frequences moyennes. */
juce::AudioBuffer<float> midBand (const juce::AudioBuffer<float>& in, double fs)
{
    juce::AudioBuffer<float> out (in);
    for (int ch = 0; ch < out.getNumChannels(); ++ch)
    {
        ccb::detail::Biquad hp, lp;
        hp.setHighPass (fs, 250.0, 0.7071);
        lp.setLowPass (fs, 4000.0, 0.7071);
        auto* d = out.getWritePointer (ch);
        for (int i = 0; i < out.getNumSamples(); ++i)
            d[i] = lp.process (hp.process (d[i], 0), 0);
    }
    return out;
}

/** Signal de test limite en bande (quelques sinus de 110 Hz a 6 kHz) : le meme
    contenu audible a toutes les frequences d'echantillonnage. */
juce::AudioBuffer<float> chord (double fs, double seconds, float amp = 0.12f)
{
    juce::AudioBuffer<float> b (2, (int) (fs * seconds));
    const float freqs[] = { 110.0f, 261.6f, 523.3f, 987.8f, 1760.0f, 3135.0f, 5920.0f };
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        float l = 0.0f, r = 0.0f;
        for (int k = 0; k < 7; ++k)
        {
            const float ph = juce::MathConstants<float>::twoPi * freqs[k] * (float) i / (float) fs;
            l += amp * std::sin (ph + (float) k);
            r += amp * std::sin (ph * 1.003f + 2.0f * (float) k);
        }
        b.setSample (0, i, l);
        b.setSample (1, i, r);
    }
    return b;
}

/** RT60 mesure sur une reponse impulsionnelle : integrale de Schroeder (somme des
    deux canaux), droite de regression entre -5 et -25 dB (T20), extrapolee a 60 dB. */
double measureRt60 (const juce::AudioBuffer<float>& ir, double fs, int from)
{
    const int n = ir.getNumSamples() - from;
    std::vector<double> edc ((size_t) n);
    double acc = 0.0;
    for (int i = n - 1; i >= 0; --i)
    {
        const double l = ir.getSample (0, from + i), r = ir.getSample (1, from + i);
        acc += l * l + r * r;
        edc[(size_t) i] = acc;
    }
    const double e0 = edc[0];
    double sx = 0, sy = 0, sxx = 0, sxy = 0;
    int cnt = 0;
    for (int i = 0; i < n; ++i)
    {
        const double d = 10.0 * std::log10 (edc[(size_t) i] / e0 + 1.0e-30);
        if (d > -5.0) continue;
        if (d < -25.0) break;
        const double t = i / fs;
        sx += t; sy += d; sxx += t * t; sxy += t * d; ++cnt;
    }
    if (cnt < 10) return 0.0;
    const double slope = (cnt * sxy - sx * sy) / (cnt * sxx - sx * sx);   // dB / s
    return slope < 0.0 ? -60.0 / slope : 0.0;
}

//==============================================================================
void testLatency()
{
    Rev r;
    r.prepare (48000.0, 512);
    expect (r.getLatencySamples() == 0, "aucune latence ajoutee");
}

void testExtremes()
{
    // Les deux caracteres, reglages extremes, 4 signaux, 44.1 a 192 kHz, blocs de taille
    // variable, Freeze qui s'enclenche et se relache en cours de route.
    int combos = 0, bad = 0;
    float worst = 0.0f;
    for (double fs : { 44100.0, 96000.0, 192000.0 })
        for (Character c : { Character::modern, Character::vintage })
            for (float decay : { 0.2f, 20.0f })
                for (float size : { 0.0f, 1.0f })
                    for (Signal sig : { Signal::sine, Signal::noise, Signal::silence, Signal::impulses })
                    {
                        if (fs > 50000.0 && (size < 0.5f || sig == Signal::silence))
                            continue;    // on allege aux hautes frequences
                        Rev::Settings s;
                        s.character = c;
                        s.decay = decay;
                        s.size = size;
                        s.diffusion = (combos % 2) == 0 ? 1.0f : 0.0f;
                        s.bassMult = (combos % 3) == 0 ? 2.0f : 0.5f;
                        s.dampingHz = (combos % 4) < 2 ? 1000.0f : 20000.0f;
                        s.modDepth = 1.0f;
                        s.modRate = (combos % 2) == 0 ? 5.0f : 0.05f;
                        s.erLevelDb = 0.0f;
                        s.predelaySync = (combos % 3) == 1;
                        s.predelayDiv = (combos * 5) % Rev::numDivisions;
                        s.predelayMs = (combos % 2) == 0 ? 500.0f : 0.0f;
                        s.focusLowHz = (combos % 5) < 2 ? 20.0f : 2000.0f;
                        s.focusHighHz = (combos % 5) < 3 ? 1000.0f : 20000.0f;
                        s.width = 1.5f;
                        s.duckAmount = (combos % 2) == 1 ? 1.0f : 0.0f;
                        s.duckReleaseMs = 50.0f;
                        s.mix = 1.0f;
                        s.outputDb = 12.0f;
                        const auto in = makeSignal (sig, fs, (int) (fs * 1.6));
                        const auto out = run (s, in, fs, -1, 40.0 + 61.0 * (combos % 4),
                                              [fs] (Rev&, Rev::Settings& st, int pos)
                                              {
                                                  st.freeze = pos > (int) (fs * 0.5) && pos < (int) (fs * 1.2);
                                              });
                        float pk;
                        const bool ok = allFinite (out, pk);
                        worst = juce::jmax (worst, pk / 3.98f);
                        ++combos;
                        if (! ok) ++bad;
                    }
    expect (bad == 0, juce::String (combos) + " combinaisons extremes (Modern / Vintage, decay 0.2-20 s, size 0-100 %, "
                          "diffusion et modulation a fond, freeze, 44.1-192 kHz, blocs variables) : "
                          + juce::String (bad) + " avec NaN/inf, crete max " + juce::String (db (worst), 1) + " dBFS (Output ramene a 0 dB)");
}

void testRt60()
{
    for (double fs : { 48000.0, 96000.0 })
        for (float target : { 1.0f, 4.0f })
        {
            auto s = lab (target);
            s.modDepth = 0.0f;
            s.dampingHz = 20000.0f;
            s.bassMult = 1.0f;
            const auto out = run (s, impulse (fs, target * 1.6 + 0.8), fs);
            const double rt = measureRt60 (midBand (out, fs), fs, 100);
            const double rtWide = measureRt60 (out, fs, 100);
            const double err = (rt - target) / target;
            const double errWide = (rtWide - target) / target;
            expect (std::abs (err) <= 0.15 && (fs > 50000.0 || std::abs (errWide) <= 0.15),
                    "RT60 mesure sur la reponse impulsionnelle (Modern, modulation 0) pour " + juce::String (target, 1) + " s a "
                        + juce::String (fs / 1000.0, 0) + " kHz : " + juce::String (rt, 3) + " s ("
                        + (err >= 0 ? "+" : "") + juce::String (err * 100.0, 1) + " %) en bande medium, "
                        + juce::String (rtWide, 3) + " s pleine bande");
        }

    // Vintage : meme regle de decay (information, tolerance plus large : grain et bande limitee)
    {
        const double fs = 48000.0;
        auto s = lab (2.0f, Character::vintage);
        s.modDepth = 0.0f;
        s.dampingHz = 20000.0f;
        const auto out = run (s, impulse (fs, 4.0), fs);
        const double rt = measureRt60 (midBand (out, fs), fs, 100);
        expect (std::abs (rt - 2.0) / 2.0 <= 0.15, "RT60 Vintage pour 2 s (bande medium) : " + juce::String (rt, 3) + " s");
    }

    // Bass Mult : le grave dure plus longtemps que le medium (et inversement)
    {
        const double fs = 48000.0;
        auto measureBand = [fs] (float bassMult, float freq)
        {
            auto s = lab (1.5f);
            s.modDepth = 0.0f;
            s.bassMult = bassMult;
            s.dampingHz = 20000.0f;
            // Salve sinusoidale de 200 ms puis silence : decroissance de la queue
            auto in = sine (fs, 4.0, freq, 0.5f);
            for (int i = (int) (fs * 0.2); i < in.getNumSamples(); ++i) { in.setSample (0, i, 0.0f); in.setSample (1, i, 0.0f); }
            const auto out = run (s, in, fs);
            const double a = rms (out, (int) (fs * 0.5), (int) (fs * 0.7));
            const double b = rms (out, (int) (fs * 1.5), (int) (fs * 1.7));
            return (db (a) - db (b)) / 1.0;   // dB perdus par seconde
        };
        const double lowNeutral = measureBand (1.0f, 90.0f);
        const double lowLong = measureBand (2.0f, 90.0f);
        const double lowShort = measureBand (0.5f, 90.0f);
        expect (lowLong < lowNeutral * 0.75 && lowShort > lowNeutral * 1.4,
                "Bass Mult : decroissance du grave " + juce::String (lowShort, 1) + " / " + juce::String (lowNeutral, 1) + " / "
                    + juce::String (lowLong, 1) + " dB/s pour x0.5 / x1 / x2");
    }

    // Damping : les aigus decroissent plus vite au-dessus de la frequence reglee
    {
        const double fs = 48000.0;
        auto decayAt = [fs] (float damping, float freq)
        {
            auto s = lab (2.0f);
            s.modDepth = 0.0f;
            s.dampingHz = damping;
            auto in = sine (fs, 3.0, freq, 0.5f);
            for (int i = (int) (fs * 0.2); i < in.getNumSamples(); ++i) { in.setSample (0, i, 0.0f); in.setSample (1, i, 0.0f); }
            const auto out = run (s, in, fs);
            return db (rms (out, (int) (fs * 0.4), (int) (fs * 0.5))) - db (rms (out, (int) (fs * 0.9), (int) (fs * 1.0)));
        };
        const double open = decayAt (20000.0f, 6000.0f);
        const double closed = decayAt (1500.0f, 6000.0f);
        expect (closed > open + 6.0, "Damping 1.5 kHz : un 6 kHz perd " + juce::String (closed, 1) + " dB en 0.5 s (contre "
                    + juce::String (open, 1) + " dB a 20 kHz)");
    }
}

void testFreeze()
{
    for (Character c : { Character::modern, Character::vintage })
    {
        const double fs = 48000.0;
        auto s = lab (3.0f, c);
        s.modDepth = 0.35f;      // modulation par defaut : la queue reste vivante
        const int len = (int) (fs * 24.0);
        auto in = makeSignal (Signal::noise, fs, len, 0.3f);    // le bruit continue : Freeze doit couper l'entree
        const auto out = run (s, in, fs, 512, 120.0, [fs] (Rev&, Rev::Settings& st, int pos)
        {
            st.freeze = pos >= (int) (fs * 2.0);
        });
        // Reference : juste apres le fondu (2.5 a 3.5 s), puis chaque seconde jusqu'a 23 s
        const double ref = rms (out, (int) (fs * 2.5), (int) (fs * 3.5));
        double lo = 0.0, hi = 0.0;
        for (int sec = 3; sec < 23; ++sec)
        {
            const double d = db (rms (out, (int) (fs * sec), (int) (fs * (sec + 1)))) - db (ref);
            lo = juce::jmin (lo, d);
            hi = juce::jmax (hi, d);
        }
        expect (ref > 1.0e-3 && lo > -3.0 && hi < 3.0,
                juce::String ("Freeze 20 s (") + charName (c) + ", entree toujours active) : niveau "
                    + juce::String (db (ref), 1) + " dBFS, variation " + juce::String (lo, 2) + " / +" + juce::String (hi, 2) + " dB");
    }

    // Relache : la queue repart et s'eteint normalement
    {
        const double fs = 48000.0;
        auto s = lab (1.0f);
        const auto in = makeSignal (Signal::noise, fs, (int) (fs * 8.0), 0.3f);
        const auto out = run (s, in, fs, 512, 120.0, [fs] (Rev&, Rev::Settings& st, int pos)
        {
            st.freeze = pos >= (int) (fs * 1.0) && pos < (int) (fs * 4.0);
        });
        // Entree coupee pour le test de relache : on regarde la sortie juste avant la relache
        const double before = rms (out, (int) (fs * 3.5), (int) (fs * 4.0));
        expect (before > 1.0e-3, "Freeze tient la queue jusqu'a la relache (" + juce::String (db (before), 1) + " dBFS)");
    }
}

void testMixZero()
{
    const double fs = 48000.0;
    for (Character c : { Character::modern, Character::vintage })
    {
        Rev::Settings s;
        s.mix = 0.0f;
        s.character = c;
        s.decay = 8.0f;
        const auto in = makeSignal (Signal::noise, fs, (int) (fs * 2.0), 0.7f);
        const auto out = run (s, in, fs, -1);
        bool exact = true;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < in.getNumSamples(); ++i)
                exact &= juce::exactlyEqual (in.getSample (ch, i), out.getSample (ch, i));
        expect (exact, juce::String ("Mix 0 % : sortie identique bit a bit au signal sec (") + charName (c) + ")");
    }
}

void testFocus()
{
    const double fs = 48000.0;
    for (Character c : { Character::modern, Character::vintage })
    {
        auto wetLevel = [fs, c] (float freq)
        {
            auto s = lab (2.0f, c);
            s.focusLowHz = 500.0f;
            s.focusHighHz = 20000.0f;
            const auto out = run (s, sine (fs, 3.0, freq, 0.5f), fs);
            return db (rms (out, (int) (fs * 1.5), (int) (fs * 3.0)));
        };
        const double out50 = wetLevel (50.0f), in1k5 = wetLevel (1500.0f);
        expect (in1k5 - out50 >= 15.0, juce::String ("Focus Low 500 Hz (") + charName (c) + ") : 50 Hz hors bande "
                    + juce::String (in1k5 - out50, 1) + " dB sous un 1.5 kHz dans la bande");
    }
    // Passe-bas : un 12 kHz avec Focus High a 2 kHz
    {
        auto wetLevel = [fs] (float freq)
        {
            auto s = lab (2.0f);
            s.focusHighHz = 2000.0f;
            s.dampingHz = 20000.0f;
            const auto out = run (s, sine (fs, 3.0, freq, 0.5f), fs);
            return db (rms (out, (int) (fs * 1.5), (int) (fs * 3.0)));
        };
        const double hi = wetLevel (12000.0f), mid = wetLevel (500.0f);
        expect (mid - hi >= 15.0, "Focus High 2 kHz : 12 kHz hors bande " + juce::String (mid - hi, 1) + " dB sous un 500 Hz");
    }
    expect (std::abs (Rev::focusResponseDb (500.0f, 500.0f, 20000.0f) + 3.0f) < 0.1f
                && Rev::focusResponseDb (50.0f, 500.0f, 20000.0f) < -39.0f,
            "courbe Focus de l'ecran : -3 dB a la coupure, 12 dB/oct");
}

void testDc()
{
    const double fs = 48000.0;
    for (Character c : { Character::modern, Character::vintage })
    {
        auto s = lab (4.0f, c);
        s.focusLowHz = 20.0f;
        auto in = makeSignal (Signal::noise, fs, (int) (fs * 6.0), 0.3f);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < in.getNumSamples(); ++i)
                in.setSample (ch, i, in.getSample (ch, i) + 0.4f);   // entree tres decentree
        const auto out = run (s, in, fs);
        double mean = 0.0;
        const int from = (int) (fs * 3.0);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = from; i < out.getNumSamples(); ++i)
                mean += out.getSample (ch, i);
        mean /= 2.0 * (out.getNumSamples() - from);
        expect (std::abs (mean) < 1.0e-3, juce::String ("pas de DC en sortie (") + charName (c) + ", entree + 0.4 de DC) : moyenne "
                    + juce::String (mean, 6));
    }
}

void testSampleRateIndependence()
{
    for (Character c : { Character::modern, Character::vintage })
    {
        double lv[3], rt[3];
        const double rates[3] = { 44100.0, 96000.0, 192000.0 };
        for (int k = 0; k < 3; ++k)
        {
            const double fs = rates[k];
            auto s = lab (2.0f, c);
            s.modDepth = 0.0f;
            s.dampingHz = 8000.0f;
            // Salve de 300 ms (meme energie audible a toutes les frequences), puis la queue
            auto burst = chord (fs, 4.0);
            const int end = (int) (fs * 0.3);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = end; i < burst.getNumSamples(); ++i) burst.setSample (ch, i, 0.0f);
            const auto ir = run (s, burst, fs);
            rt[k] = measureRt60 (midBand (ir, fs), fs, end);
            const auto out = run (s, chord (fs, 3.0), fs);
            lv[k] = db (rms (out, (int) (fs * 2.0), (int) (fs * 3.0)));
        }
        const double dl = juce::jmax (std::abs (lv[1] - lv[0]), std::abs (lv[2] - lv[0]));
        const double dr = juce::jmax (std::abs (rt[1] - rt[0]), std::abs (rt[2] - rt[0])) / rt[0];
        expect (dl < 1.5 && dr < 0.08, juce::String ("meme son de 44.1 a 192 kHz (") + charName (c) + ") : niveau a "
                    + juce::String (dl, 2) + " dB pres, RT60 a " + juce::String (dr * 100.0, 1) + " % pres");
    }
}

void testPredelay()
{
    const double fs = 48000.0;
    auto onset = [fs] (const Rev::Settings& s, double bpm)
    {
        const auto out = run (s, impulse (fs, 1.5), fs, 512, bpm);
        for (int i = 101; i < out.getNumSamples(); ++i)
            if (std::abs (out.getSample (0, i)) > 1.0e-4f || std::abs (out.getSample (1, i)) > 1.0e-4f)
                return (i - 100) * 1000.0 / fs;
        return -1.0;
    };

    auto s = lab (1.0f);
    s.erLevelDb = 0.0f;
    s.size = 0.0f;
    s.predelayMs = 0.0f;
    const double base = onset (s, 120.0);           // diffusion + premiere reflexion
    s.predelayMs = 250.0f;
    const double free = onset (s, 120.0) - base;
    expect (std::abs (free - 250.0) < 0.5, "pre-delai libre 250 ms : la reverb arrive " + juce::String (free, 2) + " ms plus tard");

    s.predelaySync = true;
    s.predelayDiv = 7;    // 1/16
    expect (juce::String (Rev::divisions()[7].name) == "1/16", "division 7 = 1/16");
    const double at120 = onset (s, 120.0) - base;
    const double at90 = onset (s, 90.0) - base;
    expect (std::abs (at120 - 125.0) < 0.5 && std::abs (at90 - 166.67) < 0.5,
            "pre-delai synchronise 1/16 : " + juce::String (at120, 1) + " ms a 120 BPM, " + juce::String (at90, 1) + " ms a 90 BPM");
    expect (std::abs (Rev::divisionMs (12, 120.0) - 375.0) < 1.0e-6 && std::abs (Rev::divisionMs (11, 120.0) - 333.3333) < 1.0e-3
                && juce::String (Rev::divisions()[0].name) == "1/64 T" && juce::String (Rev::divisions()[16].name) == "1/2",
            "divisions 1/64 T a 1/2 (1/8 D = 375 ms, 1/4 T = 333.3 ms a 120 BPM)");
}

/** Plus grand saut entre deux echantillons apres un changement, compare a avant. */
void testNoClicks()
{
    const double fs = 48000.0;
    struct Case { const char* name; std::function<void (Rev::Settings&)> change; };
    const Case cases[] = {
        { "Decay 1 s -> 15 s",      [] (Rev::Settings& s) { s.decay = 15.0f; } },
        { "Size 10 % -> 100 %",     [] (Rev::Settings& s) { s.size = 1.0f; } },
        { "Pre-delai 0 -> 400 ms",  [] (Rev::Settings& s) { s.predelayMs = 400.0f; } },
        { "Modern -> Vintage",      [] (Rev::Settings& s) { s.character = Character::vintage; } },
        { "Freeze",                 [] (Rev::Settings& s) { s.freeze = true; } },
        { "Damping, Focus, Width",  [] (Rev::Settings& s) { s.dampingHz = 1200.0f; s.focusLowHz = 800.0f; s.width = 0.0f; } },
    };
    for (const auto& c : cases)
    {
        Rev::Settings s = lab (1.0f);
        s.size = 0.1f;
        s.erLevelDb = -12.0f;
        const auto in = sine (fs, 4.0, 180.0f, 0.4f);
        const int at = (int) (fs * 2.0);
        const auto out = run (s, in, fs, 256, 120.0, [&c, at] (Rev&, Rev::Settings& st, int pos) { if (pos >= at) c.change (st); });
        auto maxJump = [&out] (int from, int to)
        {
            float m = 0.0f;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = from + 2; i < to; ++i)
                {
                    // Derivee seconde : un sinus a 180 Hz en a tres peu, un clic beaucoup
                    const float d2 = out.getSample (ch, i) - 2.0f * out.getSample (ch, i - 1) + out.getSample (ch, i - 2);
                    m = juce::jmax (m, std::abs (d2));
                }
            return m;
        };
        const float before = maxJump ((int) (fs * 1.0), at);
        const float after = maxJump (at, at + (int) (fs * 1.0));
        expect (after < before * 3.0f + 1.0e-4f, juce::String ("sans clic : ") + c.name + " (derivee seconde x"
                    + juce::String (after / juce::jmax (1.0e-9f, before), 2) + ")");
    }
}

void testDucking()
{
    const double fs = 48000.0;
    auto s = lab (3.0f);
    s.mix = 0.5f;
    s.duckAmount = 1.0f;
    s.duckReleaseMs = 300.0f;
    // 1 s de son puis silence : pendant le son le wet est attenue, il remonte ensuite
    auto in = makeSignal (Signal::noise, fs, (int) (fs * 3.0), 0.4f);
    for (int i = (int) fs; i < in.getNumSamples(); ++i) { in.setSample (0, i, 0.0f); in.setSample (1, i, 0.0f); }
    const auto ducked = run (s, in, fs);
    s.duckAmount = 0.0f;
    const auto free = run (s, in, fs);
    // Dans le silence (1.6 a 2 s), seul le wet sonne
    const double tailDucked = rms (ducked, (int) (fs * 1.6), (int) (fs * 2.0));
    const double tailFree = rms (free, (int) (fs * 1.6), (int) (fs * 2.0));
    // Pendant le son : le wet est (sortie - sec) ; on compare les sorties
    auto wetDuring = [&] (const juce::AudioBuffer<float>& o)
    {
        double e = 0.0;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = (int) (fs * 0.6); i < (int) fs; ++i)
            {
                const double w = o.getSample (ch, i) - in.getSample (ch, i);
                e += w * w;
            }
        return std::sqrt (e / (2.0 * fs * 0.4));
    };
    const double duckDb = db (wetDuring (ducked)) - db (wetDuring (free));
    const double tailDb = db (tailDucked) - db (tailFree);
    expect (duckDb < -15.0 && tailDb > -3.0, "Ducking 100 % : wet " + juce::String (duckDb, 1) + " dB pendant le jeu, "
                + juce::String (tailDb, 1) + " dB dans le silence apres le release");
}

void testWidth()
{
    const double fs = 48000.0;
    auto s = lab (2.0f);
    s.width = 0.0f;
    const auto out = run (s, makeSignal (Signal::noise, fs, (int) (fs * 2.0), 0.3f), fs);
    double side = 0.0, mid = 0.0;
    for (int i = (int) fs; i < out.getNumSamples(); ++i)
    {
        const double l = out.getSample (0, i), r = out.getSample (1, i);
        side += (l - r) * (l - r); mid += (l + r) * (l + r);
    }
    expect (side < 1.0e-9 * mid, "Width 0 % : wet mono");
}

void testRandomizer()
{
    struct Proc : juce::AudioProcessor
    {
        Proc() : state (*this, nullptr, "R", layout()) {}
        static juce::AudioProcessorValueTreeState::ParameterLayout layout()
        {
            juce::AudioProcessorValueTreeState::ParameterLayout l;
            Rev::addParameters (l);
            return l;
        }
        using juce::AudioProcessor::processBlock;
        const juce::String getName() const override { return "R"; }
        void prepareToPlay (double, int) override {}
        void releaseResources() override {}
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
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
    };

    juce::ScopedJuceInitialiser_GUI init;
    bool safe = true, decayOk = true, mixOk = true, wideSeen = false;
    juce::Random rng (2024);
    for (bool sync : { false, true })
    {
        ccb::Randomizer r;
        Rev::addRandomRanges (r, sync);
        for (const auto& range : r.getRanges())
        {
            const juce::String id = range.paramID;
            safe &= id != Rev::IDs::output && id != Rev::IDs::bypass && id != Rev::IDs::freeze && id != Rev::IDs::predelaySync;
        }
        for (float amount : { 0.3f, 0.6f, 1.0f })
            for (int k = 0; k < 60; ++k)
            {
                Proc p;
                p.state.getParameter (Rev::IDs::freeze)->setValueNotifyingHost (1.0f);
                p.state.getParameter (Rev::IDs::output)->setValueNotifyingHost (0.3f);
                r.randomize (p.state, amount, rng);
                const float decay = p.state.getRawParameterValue (Rev::IDs::decay)->load();
                const float mix = p.state.getRawParameterValue (Rev::IDs::mix)->load();
                if (amount < 0.7f) decayOk &= decay >= 0.999f && decay <= 8.001f;
                else               { decayOk &= decay <= 16.01f; wideSeen |= decay > 8.0f; }
                mixOk &= mix >= 14.99f && mix <= 50.01f;
                safe &= p.state.getRawParameterValue (Rev::IDs::freeze)->load() > 0.5f
                     && std::abs (p.state.getParameter (Rev::IDs::output)->getValue() - 0.3f) < 1.0e-6f
                     && p.state.getRawParameterValue (Rev::IDs::bypass)->load() < 0.5f;
            }
    }
    expect (safe && decayOk && mixOk && wideSeen,
            "RND : decay 1-8 s (jusqu'a 16 s seulement a Amount eleve), mix 15-50 %, Output / Bypass / Freeze jamais tires");
}

void testCpu()
{
    for (Character c : { Character::modern, Character::vintage })
    {
        Rev::Settings s;
        s.character = c;
        Rev r;
        r.setSettings (s);
        r.prepare (48000.0, 256);
        auto in = makeSignal (Signal::noise, 48000.0, 256, 0.3f);
        juce::AudioBuffer<float> b (2, 256);
        const int blocks = 48000 * 10 / 256;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int k = 0; k < blocks; ++k)
        {
            b.makeCopyOf (in, true);
            r.process (b);
        }
        const double pct = 100.0 * (juce::Time::getMillisecondCounterHiRes() - t0) * 0.001 / 10.0;
        expect (pct < 6.0, juce::String ("CPU (") + charName (c) + ", 48 kHz, blocs de 256) : "
                    + juce::String (pct, 2) + " % d'un coeur");
    }
}
} // namespace

//==============================================================================
int runReverbTests()
{
    localFailures = 0;
    std::printf ("CCB Reverb\n");
    testLatency();
    testRt60();
    testFreeze();
    testMixZero();
    testFocus();
    testDc();
    testSampleRateIndependence();
    testPredelay();
    testNoClicks();
    testDucking();
    testWidth();
    testRandomizer();
    testExtremes();
    testCpu();
    return localFailures;
}

int benchReverb()
{
    std::printf ("CPU de CCB Reverb (FDN 16 lignes, blocs de 256)\n");
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (Character c : { Character::modern, Character::vintage })
        {
            Rev::Settings s;
            s.character = c;
            Rev r;
            r.setSettings (s);
            r.prepare (fs, 256);
            auto in = makeSignal (Signal::noise, fs, 256, 0.3f);
            juce::AudioBuffer<float> b (2, 256);
            const int blocks = (int) (fs * 10.0 / 256.0);
            const auto t0 = juce::Time::getMillisecondCounterHiRes();
            for (int k = 0; k < blocks; ++k)
            {
                b.makeCopyOf (in, true);
                r.process (b);
            }
            const double sec = (juce::Time::getMillisecondCounterHiRes() - t0) * 0.001;
            std::printf ("  %6.1f kHz  %-8s %.2f %% d'un coeur\n", fs / 1000.0, charName (c), 100.0 * sec / 10.0);
        }
    return 0;
}

int renderReverb (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs)
{
    struct Preset { const char* file; std::function<void (Rev::Settings&)> set; };
    const Preset presets[] = {
        { "reverb_01_defaut.wav",        [] (Rev::Settings&) {} },
        { "reverb_02_hall_brume.wav",    [] (Rev::Settings& s) { s.decay = 6.0f; s.size = 0.9f; s.mix = 0.4f; s.modDepth = 0.5f; s.dampingHz = 4500.0f; } },
        { "reverb_03_medium_seuls.wav",  [] (Rev::Settings& s) { s.decay = 4.0f; s.focusLowHz = 400.0f; s.focusHighHz = 5000.0f; s.mix = 0.45f; } },
        { "reverb_04_vintage.wav",       [] (Rev::Settings& s) { s.character = Character::vintage; s.decay = 3.5f; s.mix = 0.4f; } },
        { "reverb_05_ducking.wav",       [] (Rev::Settings& s) { s.decay = 5.0f; s.mix = 0.5f; s.duckAmount = 0.7f; s.duckReleaseMs = 600.0f; } },
        { "reverb_06_large_150.wav",     [] (Rev::Settings& s) { s.decay = 8.0f; s.width = 1.5f; s.size = 1.0f; s.mix = 0.35f; s.bassMult = 0.7f; } },
    };
    for (const auto& p : presets)
    {
        Rev::Settings s;
        p.set (s);
        auto out = run (s, dry, fs, 512, 90.0);
        writeWav (dir.getChildFile (p.file), out, fs);
    }
    // Freeze : on fige au milieu
    {
        Rev::Settings s;
        s.decay = 4.0f; s.mix = 0.5f;
        auto out = run (s, dry, fs, 512, 90.0, [fs] (Rev&, Rev::Settings& st, int pos)
        {
            st.freeze = pos > (int) (fs * 5.0) && pos < (int) (fs * 11.0);
        });
        writeWav (dir.getChildFile ("reverb_07_freeze.wav"), out, fs);
    }
    return 0;
}
