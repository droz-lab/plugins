// Tests DSP de CCB Delay (DelayProcessor).

#include "TestCommon.h"
#include "dsp/DelayProcessor.h"
#include "util/Randomizer.h"

using Dly = ccb::DelayProcessor;
using Mode = Dly::Mode;

namespace
{
using namespace ccbtest;

const char* modeName (Mode m) { return m == Mode::stereo ? "Stereo" : m == Mode::pingPong ? "Ping-Pong" : "Mid-Side"; }

/** Reglages "laboratoire" : Age 0, Tone neutre, sec coupe (Mix 100 %), temps libre. */
Dly::Settings lab (float timeMs, float fb, Mode m = Mode::stereo)
{
    Dly::Settings s;
    s.sync = false;
    s.timeMs = timeMs;
    s.feedback = fb;
    s.tone = 0.0f;
    s.age = 0.0f;
    s.mix = 1.0f;
    s.mode = m;
    return s;
}

/** Traite `in` par blocs (taille fixe, ou aleatoire si block <= 0). */
juce::AudioBuffer<float> run (const Dly::Settings& s, const juce::AudioBuffer<float>& in, double fs,
                              int block = 512, double bpm = 120.0, Dly* external = nullptr,
                              std::function<void (Dly&, int)> perBlock = {})
{
    Dly local;
    Dly& d = external != nullptr ? *external : local;
    d.setSettings (s);
    d.setTempo (bpm);
    d.prepare (fs, block > 0 ? block : 2048);

    juce::AudioBuffer<float> out (in);
    std::mt19937 rng (1234);
    std::uniform_int_distribution<int> sizes (1, 2048);
    for (int pos = 0; pos < out.getNumSamples();)
    {
        const int n = juce::jmin (block > 0 ? block : sizes (rng), out.getNumSamples() - pos);
        if (perBlock) perBlock (d, pos);
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, n);
        d.process (view);
        pos += n;
    }
    return out;
}

juce::AudioBuffer<float> impulse (double fs, double seconds, int at = 100, float amp = 1.0f, bool leftOnly = false)
{
    juce::AudioBuffer<float> b (2, (int) (fs * seconds));
    b.clear();
    b.setSample (0, at, amp);
    if (! leftOnly) b.setSample (1, at, amp);
    return b;
}

enum class Signal { sine, noise, silence, impulses };

juce::AudioBuffer<float> makeSignal (Signal sig, double fs, int len)
{
    juce::AudioBuffer<float> b (2, len);
    b.clear();
    std::mt19937 rng (99);
    std::uniform_real_distribution<float> uni (-1.0f, 1.0f);
    for (int i = 0; i < len; ++i)
    {
        float l = 0.0f, r = 0.0f;
        switch (sig)
        {
            case Signal::sine:     l = 0.8f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * (float) i / (float) fs);
                                   r = 0.8f * std::sin (juce::MathConstants<float>::twoPi * 330.0f * (float) i / (float) fs); break;
            case Signal::noise:    l = 0.9f * uni (rng); r = 0.9f * uni (rng); break;
            case Signal::silence:  break;
            case Signal::impulses: l = r = (i % 9000 == 50) ? 1.0f : 0.0f; break;
        }
        b.setSample (0, i, l);
        b.setSample (1, i, r);
    }
    return b;
}

float peakIn (const juce::AudioBuffer<float>& b, int ch, int from, int to)
{
    float p = 0.0f;
    for (int i = juce::jmax (0, from); i < juce::jmin (to, b.getNumSamples()); ++i)
        p = juce::jmax (p, std::abs (b.getSample (ch, i)));
    return p;
}

int argPeak (const juce::AudioBuffer<float>& b, int ch, int from, int to)
{
    int best = from;
    float p = -1.0f;
    for (int i = juce::jmax (0, from); i < juce::jmin (to, b.getNumSamples()); ++i)
        if (std::abs (b.getSample (ch, i)) > p) { p = std::abs (b.getSample (ch, i)); best = i; }
    return best;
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

//==============================================================================
void testLatency()
{
    Dly d;
    d.prepare (48000.0, 512);
    check (d.getLatencySamples() == 0, "aucune latence ajoutee");
}

void testExtremes()
{
    // Tous les modes, reglages extremes, 4 signaux, plusieurs frequences d'echantillonnage
    // et des tailles de blocs variables : jamais de NaN / inf, niveau borne.
    int combos = 0, bad = 0;
    float worst = 0.0f;
    for (double fs : { 44100.0, 96000.0, 192000.0 })
        for (Mode m : { Mode::stereo, Mode::pingPong, Mode::midSide })
            for (float fb : { 0.0f, 1.1f })
                for (float tone : { -1.0f, 0.0f, 1.0f })
                    for (float age : { 0.0f, 1.0f })
                        for (Signal sig : { Signal::sine, Signal::noise, Signal::silence, Signal::impulses })
                        {
                            if (fs > 50000.0 && (juce::exactlyEqual (tone, 0.0f) || sig == Signal::silence))
                                continue;    // on allege aux hautes frequences
                            Dly::Settings s;
                            s.mode = m; s.feedback = fb; s.tone = tone; s.age = age;
                            s.sync = (combos % 2) == 0;
                            s.division = (combos * 7) % Dly::numDivisions;
                            s.timeMs = (combos % 3) == 0 ? 1.0f : 2000.0f;
                            s.width = (combos % 4) < 2 ? 0.0f : 1.5f;
                            s.msFocus = (combos % 5) < 2 ? -1.0f : 1.0f;
                            s.offset = (combos % 3) == 1 ? -0.5f : 0.5f;
                            s.duck = (combos % 2) == 1 ? 1.0f : 0.0f;
                            s.timeChange = (combos % 4) == 3 ? Dly::TimeChange::jump : Dly::TimeChange::tape;
                            s.mix = 1.0f;
                            s.outputDb = 12.0f;
                            const auto in = makeSignal (sig, fs, (int) (fs * 0.8));
                            const auto out = run (s, in, fs, -1, 60.0 + 37.0 * (combos % 5));
                            float pk;
                            const bool ok = allFinite (out, pk);
                            worst = juce::jmax (worst, pk / 3.98f);   // ramene a Output 0 dB (+12 dB = x3.98)
                            ++combos;
                            if (! ok) ++bad;
                        }
    check (bad == 0, juce::String (combos) + " combinaisons extremes (modes, Tone, Age, 110 %, 44.1-192 kHz, blocs variables) : "
                         + juce::String (bad) + " avec NaN/inf, crete max " + juce::String (juce::Decibels::gainToDecibels (worst), 1) + " dBFS");
}

void testImpulseTiming()
{
    for (double fs : { 44100.0, 48000.0, 96000.0 })
        for (float ms : { 1.0f, 37.3f, 250.0f, 1333.3f, 2000.0f })
        {
            auto s = lab (ms, 0.0f);
            const auto out = run (s, impulse (fs, ms / 1000.0 + 0.2), fs);
            const double expected = 100.0 + ms * 0.001 * fs;
            const int at = argPeak (out, 0, 101, out.getNumSamples());
            check (std::abs ((double) at - expected) <= 1.0,
                   "impulsion revient a " + juce::String (ms, 1) + " ms a " + juce::String (fs / 1000.0, 1) + " kHz : ecart "
                       + juce::String ((double) at - expected, 2) + " ech.");
        }

    // Sync : a 120 BPM, 1/4 = 500 ms
    const double fs = 48000.0;
    auto s = lab (100.0f, 0.0f);
    s.sync = true;
    s.division = 13;
    check (juce::String (Dly::divisions()[13].name) == "1/4", "division 13 = 1/4");
    const auto out = run (s, impulse (fs, 0.8), fs, 512, 120.0);
    const int at = argPeak (out, 0, 101, out.getNumSamples());
    check (std::abs (at - (100 + 24000)) <= 1, "Sync 1/4 a 120 BPM = 500 ms : ecart " + juce::String (at - 24100) + " ech.");

    // Divisions : 1/8 D = 0.75 noire, 1/4 T = 2/3 noire
    check (std::abs (Dly::divisionMs (12, 120.0) - 375.0) < 1.0e-6 && std::abs (Dly::divisionMs (11, 120.0) - 333.3333) < 1.0e-3,
           "1/8 D = 375 ms et 1/4 T = 333.3 ms a 120 BPM");
    check (Dly::nearestDivision (500.0, 120.0) == 13 && Dly::nearestDivision (380.0, 120.0) == 12, "aimantation sur la division la plus proche");
}

void testFeedbackRatio()
{
    // Salve de 1 kHz (fenetre de Hann, 10 ms), faible niveau : les filtres de bande et la
    // saturation sont transparents a cette frequence, le rapport doit suivre le feedback.
    const double fs = 48000.0;
    const float T = 200.0f;
    const int Ts = (int) (T * 0.001 * fs);
    juce::AudioBuffer<float> in (2, (int) (fs * 1.2));
    in.clear();
    const int burst = (int) (0.01 * fs);
    for (int i = 0; i < burst; ++i)
    {
        const float w = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) burst);
        const float v = 0.1f * w * std::sin (juce::MathConstants<float>::twoPi * 1000.0f * (float) i / (float) fs);
        in.setSample (0, 1000 + i, v);
        in.setSample (1, 1000 + i, v);
    }

    for (float fb : { 0.3f, 0.5f, 0.8f, 0.95f })
    {
        const auto out = run (lab (T, fb), in, fs);
        float maxErr = 0.0f;
        for (int k = 1; k <= 3; ++k)
        {
            const float a = peakIn (out, 0, 1000 + k * Ts - 100, 1000 + k * Ts + burst + 100);
            const float b = peakIn (out, 0, 1000 + (k + 1) * Ts - 100, 1000 + (k + 1) * Ts + burst + 100);
            const float ratioDb = juce::Decibels::gainToDecibels (b / a);
            maxErr = juce::jmax (maxErr, std::abs (ratioDb - juce::Decibels::gainToDecibels (fb)));
        }
        check (maxErr <= 1.0f, "rapport entre repetitions = feedback " + juce::String (juce::roundToInt (fb * 100)) + " % : ecart max "
                                   + juce::String (maxErr, 2) + " dB");
    }
}

void testPingPong()
{
    const double fs = 48000.0;
    const float T = 150.0f;
    const int Ts = (int) (T * 0.001 * fs);
    for (int start : { 0, 1 })
    {
        auto s = lab (T, 0.6f, Mode::pingPong);
        s.pingPongStart = start;
        const auto out = run (s, impulse (fs, 0.6), fs);
        const int a = start, b = 1 - start;
        const float e1a = peakIn (out, a, 100 + Ts - 20, 100 + Ts + 20), e1b = peakIn (out, b, 100 + Ts - 20, 100 + Ts + 20);
        const float e2a = peakIn (out, a, 100 + 2 * Ts - 20, 100 + 2 * Ts + 20), e2b = peakIn (out, b, 100 + 2 * Ts - 20, 100 + 2 * Ts + 20);
        const juce::String side = start == 0 ? "L" : "R";
        check (e1a > 0.3f && e1b < 1.0e-5f, "Ping-Pong (depart " + side + ") : 1re repetition d'un seul cote (" + juce::String (e1a, 3)
                                                 + " / " + juce::String (e1b, 7) + ")");
        check (e2b > 0.15f && e2a < 1.0e-5f, "Ping-Pong (depart " + side + ") : 2e repetition de l'autre cote (" + juce::String (e2b, 3)
                                                 + " / " + juce::String (e2a, 7) + ")");
    }
}

void testMidSide()
{
    const double fs = 48000.0;
    const float T = 120.0f;
    const int Ts = (int) (T * 0.001 * fs);
    // Entree a gauche seulement : contient du Mid ET du Side.
    const auto in = impulse (fs, 0.6, 100, 1.0f, true);

    for (float offset : { 0.0f, 0.3f })
    {
        auto s = lab (T, 0.5f, Mode::midSide);
        s.offset = offset;
        s.msFocus = 1.0f;
        auto out = run (s, in, fs);
        float sum = 0.0f, side = 0.0f;
        for (int i = 150; i < out.getNumSamples(); ++i)
        {
            sum = juce::jmax (sum, std::abs (out.getSample (0, i) + out.getSample (1, i)));
            side = juce::jmax (side, std::abs (out.getSample (0, i) - out.getSample (1, i)));
        }
        check (sum < 1.0e-5f && side > 0.2f, "Mid-Side, focus +100 (offset " + juce::String (juce::roundToInt (offset * 100)) + " %) : "
                                                 "les repetitions s'annulent en mono (L+R max " + juce::String (sum, 8) + ")");

        s.msFocus = -1.0f;
        out = run (s, in, fs);
        float diff = 0.0f, mid = 0.0f;
        for (int i = 150; i < out.getNumSamples(); ++i)
        {
            diff = juce::jmax (diff, std::abs (out.getSample (0, i) - out.getSample (1, i)));
            mid = juce::jmax (mid, std::abs (out.getSample (0, i)));
        }
        check (diff < 1.0e-5f && mid > 0.2f, "Mid-Side, focus -100 (offset " + juce::String (juce::roundToInt (offset * 100)) + " %) : "
                                                 "repetitions identiques sur L et R (ecart max " + juce::String (diff, 8) + ")");
    }
    juce::ignoreUnused (Ts);
}

void testSelfOscillationBounded()
{
    // Feedback 110 % pendant 60 s, Age 0 puis a fond, dans les 3 modes : le niveau reste borne.
    const double fs = 48000.0;
    const int len = (int) (fs * 60.0);
    juce::AudioBuffer<float> in (2, len);
    in.clear();
    std::mt19937 rng (5);
    std::uniform_real_distribution<float> uni (-0.5f, 0.5f);
    for (int i = 0; i < (int) fs; ++i)            // 1 s de bruit fort, puis silence
    {
        in.setSample (0, i, uni (rng));
        in.setSample (1, i, uni (rng));
    }
    for (Mode m : { Mode::stereo, Mode::pingPong, Mode::midSide })
        for (float age : { 0.0f, 1.0f })
        {
            auto s = lab (180.0f, 1.1f, m);
            s.age = age;
            s.width = 1.5f;
            s.offset = 0.21f;
            const auto out = run (s, in, fs, -1);
            float pk;
            const bool ok = allFinite (out, pk);
            const float tail = peakIn (out, 0, len - (int) fs, len);
            const float pkDb = juce::Decibels::gainToDecibels (pk);
            check (ok && pkDb <= 6.0f && tail > 0.05f,
                   "Feedback 110 % pendant 60 s (" + juce::String (modeName (m)) + ", Age " + juce::String (juce::roundToInt (age * 100))
                       + " %) : crete " + juce::String (pkDb, 1) + " dBFS, auto-oscillation entretenue ("
                       + juce::String (juce::Decibels::gainToDecibels (tail), 1) + " dBFS en fin)");
        }
}

void testMixZero()
{
    const double fs = 48000.0;
    const auto in = makeSignal (Signal::noise, fs, (int) (fs * 1.5));
    float worst = 0.0f;
    for (Mode m : { Mode::stereo, Mode::pingPong, Mode::midSide })
    {
        Dly::Settings s;
        s.mode = m;
        s.mix = 0.0f;
        s.feedback = 1.1f;
        s.age = 1.0f;
        s.duck = 0.5f;
        const auto out = run (s, in, fs, -1);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < in.getNumSamples(); ++i)
                worst = juce::jmax (worst, std::abs (out.getSample (c, i) - in.getSample (c, i)));
    }
    check (juce::exactlyEqual (worst, 0.0f), "Mix 0 % : signal sec exact dans les 3 modes (ecart max " + juce::String (worst, 9) + ")");
}

void testNoDc()
{
    const double fs = 48000.0;
    const auto in = makeSignal (Signal::sine, fs, (int) (fs * 6.0));
    for (float age : { 0.25f, 1.0f })
    {
        Dly::Settings s;
        s.mix = 1.0f;
        s.feedback = 0.9f;
        s.age = age;
        s.tone = -0.4f;
        const auto out = run (s, in, fs);
        double m[2] {};
        const int from = (int) fs;
        for (int c = 0; c < 2; ++c)
        {
            for (int i = from; i < out.getNumSamples(); ++i) m[c] += out.getSample (c, i);
            m[c] /= (double) (out.getNumSamples() - from);
        }
        const double dc = juce::jmax (std::abs (m[0]), std::abs (m[1]));
        check (dc < 1.0e-3, "pas de DC en sortie (Age " + juce::String (juce::roundToInt (age * 100)) + " %, feedback 90 %) : "
                                + juce::String (dc, 6));
    }
}

void testToneDirection()
{
    // Tone a gauche : les repetitions perdent leurs aigus ; a droite : leurs graves.
    const double fs = 48000.0;
    auto energyRatio = [&] (float tone, float freq)
    {
        juce::AudioBuffer<float> in (2, (int) (fs * 0.5));
        in.clear();
        for (int i = 0; i < (int) (0.05 * fs); ++i)
        {
            const float v = 0.1f * std::sin (juce::MathConstants<float>::twoPi * freq * (float) i / (float) fs);
            in.setSample (0, 1000 + i, v); in.setSample (1, 1000 + i, v);
        }
        auto s = lab (100.0f, 0.5f);
        s.tone = tone;
        const auto out = run (s, in, fs);
        const int Ts = (int) (0.1 * fs);
        return peakIn (out, 0, 1000 + Ts, 1000 + Ts + (int) (0.06 * fs)) / 0.1f;
    };
    const float darkHi = energyRatio (-1.0f, 6000.0f), darkLo = energyRatio (-1.0f, 150.0f);
    const float thinHi = energyRatio (1.0f, 2000.0f), thinLo = energyRatio (1.0f, 120.0f);
    check (darkHi < 0.05f && darkLo > 0.8f, "Tone -100 : aigus etouffes (" + juce::String (darkHi, 3) + "), graves gardes ("
                                                + juce::String (darkLo, 3) + ")");
    check (thinLo < 0.05f && thinHi > 0.5f, "Tone +100 : graves retires (" + juce::String (thinLo, 3) + "), medium garde ("
                                                + juce::String (thinHi, 3) + ")");
}

void testTimeChanges()
{
    // Changement de temps et de tempo en cours de lecture (Tape et Jump), changements de mode :
    // pas de NaN, et pas de saut plus grand qu'en regime normal.
    const double fs = 48000.0;
    const auto in = makeSignal (Signal::sine, fs, (int) (fs * 6.0));
    // Derivee seconde : un clic (discontinuite) la fait exploser, alors qu'un simple
    // changement de pitch (mode Tape) ou de niveau ne la change que modestement.
    auto maxStep = [] (const juce::AudioBuffer<float>& b)
    {
        float m = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = 2; i < b.getNumSamples(); ++i)
                m = juce::jmax (m, std::abs (b.getSample (c, i) - 2.0f * b.getSample (c, i - 1) + b.getSample (c, i - 2)));
        return m;
    };

    for (auto tc : { Dly::TimeChange::tape, Dly::TimeChange::jump })
    {
        Dly::Settings s;
        s.mix = 0.5f;
        s.feedback = 0.6f;
        s.age = 0.0f;
        s.timeChange = tc;
        const auto steady = run (s, in, fs);
        const float ref = maxStep (steady);

        Dly d;
        const auto moving = run (s, in, fs, 256, 120.0, &d, [&] (Dly& dd, int pos)
        {
            auto t = s;
            const int k = pos / (int) (fs * 0.5);
            t.division = 8 + (k % 6);
            t.mode = (Mode) (k % 3);
            dd.setSettings (t);
            dd.setTempo (90.0 + 10.0 * (k % 4));
        });
        float pk;
        const bool ok = allFinite (moving, pk);
        const float step = maxStep (moving);
        check (ok && step < 4.0f * ref, juce::String (tc == Dly::TimeChange::tape ? "Tape" : "Jump")
                                            + " : temps, tempo et mode changes en jouant, sans clic (derivee seconde max "
                                            + juce::String (step, 5) + " vs " + juce::String (ref, 5) + " en regime fixe)");
    }
}

void testEchoModel()
{
    Dly::Settings s;
    s.sync = false; s.timeMs = 250.0f; s.feedback = 0.5f; s.tone = 0.0f; s.age = 0.0f;
    std::vector<Dly::Echo> e;
    Dly::computeEchoes (s, 120.0, 2000.0f, e);
    bool decreasing = e.size() >= 5;
    for (size_t i = 1; i < e.size(); ++i)
        decreasing &= e[i].level < e[i - 1].level && std::abs (e[i].timeMs - 250.0f * (float) (i + 1)) < 0.01f;
    check (decreasing, "ecran : repetitions espacees du temps regle, niveaux decroissants (" + juce::String ((int) e.size()) + " barres)");

    s.feedback = 1.1f;
    Dly::computeEchoes (s, 120.0, 2000.0f, e);
    bool bounded = ! e.empty();
    for (auto& x : e) bounded &= x.level <= 1.0f;
    check (bounded, "ecran : a 110 % les barres restent bornees");

    s.tone = -1.0f;
    const float dark = Dly::loopPassGain (-1.0f, 0.0f), neutral = Dly::loopPassGain (0.0f, 0.0f), worn = Dly::loopPassGain (0.0f, 1.0f);
    check (dark < neutral && worn < neutral && neutral > 0.9f, "ecran : Tone et Age reduisent le niveau des repetitions");

    s.mode = Mode::pingPong;
    s.feedback = 0.5f;
    Dly::computeEchoes (s, 120.0, 2000.0f, e);
    bool alternate = e.size() >= 3;
    for (size_t i = 0; i < e.size(); ++i)
        alternate &= e[i].side == (i % 2 == 0 ? Dly::EchoSide::left : Dly::EchoSide::right);
    check (alternate, "ecran : en Ping-Pong les barres alternent L / R");
}

void testRandomizer()
{
    juce::AudioProcessor* none = nullptr;
    juce::ignoreUnused (none);

    for (bool sync : { true, false })
    {
        ccb::Randomizer r;
        Dly::addRandomRanges (r, sync);
        bool safe = true, fbOk = true, divOk = true, mixOk = true;
        for (const auto& range : r.getRanges())
        {
            const juce::String id = range.paramID;
            safe &= id != Dly::IDs::output && id != Dly::IDs::bypass && id != Dly::IDs::sync;
            if (id == Dly::IDs::feedback)
            {
                fbOk &= juce::approximatelyEqual (range.forAmount (0.5f).getEnd(), 75.0f)
                     && juce::approximatelyEqual (range.forAmount (0.5f).getStart(), 15.0f)
                     && range.forAmount (1.0f).getEnd() > 75.0f;
            }
            if (id == Dly::IDs::mix)
                mixOk &= juce::approximatelyEqual (range.min, 10.0f) && juce::approximatelyEqual (range.max, 40.0f);
            if (id == Dly::IDs::division)
                divOk &= sync && range.min >= 7.0f && range.max <= 16.0f;
            if (id == Dly::IDs::time)
                divOk &= ! sync;
        }
        check (safe && fbOk && divOk && mixOk,
               juce::String ("RND (") + (sync ? "Sync" : "ms") + ") : feedback 15-75 % (plus haut seulement a Amount eleve), "
               "mix 10-40 %, divisions musicales, Output / Bypass jamais tires");
    }
}

//==============================================================================
void render (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs)
{
    struct Preset { const char* file; std::function<void (Dly::Settings&)> set; };
    const Preset presets[] = {
        { "delay_01_defaut.wav",          [] (Dly::Settings&) {} },
        { "delay_02_pingpong_sombre.wav", [] (Dly::Settings& s) { s.mode = Mode::pingPong; s.tone = -0.5f; s.feedback = 0.55f; s.mix = 0.35f; } },
        { "delay_03_bande_usee.wav",      [] (Dly::Settings& s) { s.age = 0.85f; s.feedback = 0.7f; s.mix = 0.4f; s.division = 10; } },
        { "delay_04_telephone_ms.wav",    [] (Dly::Settings& s) { s.mode = Mode::midSide; s.tone = 0.8f; s.msFocus = 0.6f; s.offset = 0.2f; s.mix = 0.35f; } },
        { "delay_05_auto_oscillation.wav",[] (Dly::Settings& s) { s.feedback = 1.08f; s.age = 0.5f; s.tone = -0.3f; s.mix = 0.3f; s.duck = 0.6f; } },
    };
    for (const auto& p : presets)
    {
        Dly::Settings s;
        p.set (s);
        const auto out = run (s, dry, fs, 512, 90.0);
        writeWav (dir.getChildFile (p.file), out, fs);
        std::printf ("  %s\n", p.file);
    }
}
} // namespace

namespace ccbtest
{
void runDelayTests()
{
    std::printf ("CCB Tests - DelayProcessor\n");
    testLatency();
    testImpulseTiming();
    testFeedbackRatio();
    testPingPong();
    testMidSide();
    testMixZero();
    testNoDc();
    testToneDirection();
    testTimeChanges();
    testEchoModel();
    testRandomizer();
    testSelfOscillationBounded();
    testExtremes();
}

void renderDelay (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs)
{
    render (dir, dry, fs);
}
} // namespace ccbtest
