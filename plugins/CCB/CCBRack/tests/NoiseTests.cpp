// Tests DSP de CCB Noise (appeles par main() dans TapeTests.cpp).

#include "dsp/NoiseProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cmath>
#include <cstdio>
#include <functional>
#include <random>

using Noise = ccb::NoiseProcessor;
using NType = Noise::NoiseType;

namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::printf ("  [%s] %s\n", ok ? "OK " : "ECHEC", what.toRawUTF8());
    if (! ok) ++failures;
}

const char* typeName (int t) { return ccb::noise::noiseTypeNames()[t]; }

/** Reglages de base : slot A seul, niveau plein, bruit constant, transport en lecture. */
Noise::Settings base (NType type)
{
    Noise::Settings s;
    s.slot[0].on = true;
    s.slot[0].type = type;
    s.slot[0].levelDb = 0.0f;
    s.slot[0].texture = 0.5f;
    s.slot[0].age = 0.3f;
    s.slot[0].width = 1.0f;
    s.slot[1].on = false;
    s.envAmount = 0.0f;
    s.envToTone = 0.0f;
    s.floorDb = Noise::floorMinDb;
    s.mix = 1.0f;
    s.dry = 1.0f;
    return s;
}

/** Signal de test : fort (sinus 220 Hz, crete 0.5) puis silence, etc. */
enum class Sig { sine, silence, impulses, loudThenSilence };

juce::AudioBuffer<float> makeSignal (Sig sig, double fs, int len)
{
    juce::AudioBuffer<float> b (2, len);
    b.clear();
    for (int i = 0; i < len; ++i)
    {
        float v = 0.0f;
        switch (sig)
        {
            case Sig::sine:     v = 0.5f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * (float) i / (float) fs); break;
            case Sig::impulses: v = (i % (int) (fs * 0.25) == 0) ? 1.0f : 0.0f; break;
            case Sig::loudThenSilence:
                v = i < len / 2 ? 0.5f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * (float) i / (float) fs) : 0.0f;
                break;
            case Sig::silence: break;
        }
        b.setSample (0, i, v);
        b.setSample (1, i, v);
    }
    return b;
}

/** Traite tout le tampon en blocs de taille fixe (blockSize > 0) ou aleatoire (0). */
juce::AudioBuffer<float> run (const Noise::Settings& s, const juce::AudioBuffer<float>& in, double fs,
                              int blockSize = 512, Noise::Transport t = Noise::Transport::playing,
                              std::function<void (Noise&, int pos)> perBlock = {})
{
    Noise n;
    n.setSettings (s);
    n.setTransport (t);
    n.prepare (fs, 2048);

    auto out = in;
    std::mt19937 rng (7);
    std::uniform_int_distribution<int> sizes (1, 2048);
    int pos = 0;
    while (pos < out.getNumSamples())
    {
        const int len = juce::jmin (blockSize > 0 ? blockSize : sizes (rng), out.getNumSamples() - pos);
        if (perBlock) perBlock (n, pos);
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, len);
        n.process (view);
        pos += len;
    }
    return out;
}

double rms (const juce::AudioBuffer<float>& b, int start, int len, int ch = -1)
{
    double acc = 0.0; int count = 0;
    for (int c = 0; c < 2; ++c)
    {
        if (ch >= 0 && c != ch) continue;
        for (int i = start; i < start + len; ++i) { const double v = b.getSample (c, i); acc += v * v; ++count; }
    }
    return std::sqrt (acc / juce::jmax (1, count));
}

double toDb (double v) { return 20.0 * std::log10 (juce::jmax (v, 1.0e-12)); }

/** Bruit seul = sortie - entree (le dry reste a son niveau d'origine). */
juce::AudioBuffer<float> noiseOf (const juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>& in)
{
    auto n = out;
    for (int c = 0; c < 2; ++c)
        n.addFrom (c, 0, in, c, 0, in.getNumSamples(), -1.0f);
    return n;
}

//==============================================================================
void testNominalLevels()
{
    std::printf ("\nNiveaux nominaux (Level 0 dB, Texture 50 %%, Age 30 %%) et independance a la frequence d'echantillonnage\n");
    for (int t = 0; t < Noise::numTypes; ++t)
    {
        double db[2] {};
        int k = 0;
        for (double fs : { 44100.0, 192000.0 })
        {
            auto s = base ((NType) t);
            s.slot[0].lpHz = 16000.0f;   // on compare la bande audible
            const auto in = makeSignal (Sig::silence, fs, (int) (fs * 6.0));
            const auto out = run (s, in, fs);
            db[k++] = toDb (rms (out, (int) fs, (int) (fs * 5.0)));
        }
        std::printf ("  %-10s 44.1 kHz : %6.1f dBFS   192 kHz : %6.1f dBFS\n", typeName (t), db[0], db[1]);
        check (std::abs (db[0] - db[1]) < 1.5, juce::String (typeName (t)) + " : meme niveau a 44.1 et 192 kHz (ecart "
                                                  + juce::String (db[1] - db[0], 2) + " dB)");
        check (db[0] > -22.0 && db[0] < -6.0, juce::String (typeName (t)) + " : niveau nominal entre -22 et -6 dBFS");
    }
}

void testExtremes()
{
    std::printf ("\nAucune sortie NaN / inf : chaque type, reglages extremes, sinus / silence / impulsions, blocs aleatoires\n");
    int combos = 0, bad = 0;
    float worstPeak = 0.0f;
    for (double fs : { 44100.0, 192000.0 })
        for (int t = 0; t < Noise::numTypes; ++t)
            for (int variant = 0; variant < 4; ++variant)
                for (auto sig : { Sig::sine, Sig::silence, Sig::impulses })
                {
                    auto s = base ((NType) t);
                    const bool hi = variant & 1, alt = variant & 2;
                    for (auto& sl : s.slot)
                    {
                        sl.on = true;
                        sl.levelDb = 0.0f;
                        sl.texture = hi ? 1.0f : 0.0f;
                        sl.age = alt ? 1.0f : 0.0f;
                        sl.hpHz = hi ? 2000.0f : 20.0f;
                        sl.lpHz = hi ? 1000.0f : 20000.0f;
                        sl.width = alt ? 0.0f : 1.0f;
                        sl.envFollow = ! alt;
                    }
                    s.slot[1].type = (NType) ((t + 3) % Noise::numTypes);
                    s.humHz = alt ? 60.0f : 50.0f;
                    s.detect = hi ? Noise::DetectSource::max : Noise::DetectSource::sum;
                    s.detectHpfHz = hi ? 1000.0f : 20.0f;
                    s.attackMs = hi ? 0.1f : 200.0f;
                    s.releaseMs = hi ? 10.0f : 3000.0f;
                    s.sensitivityDb = hi ? 24.0f : -12.0f;
                    s.thresholdDb = alt ? 0.0f : -72.0f;
                    s.envAmount = alt ? -1.0f : 1.0f;
                    s.floorDb = hi ? 0.0f : -60.0f;
                    s.envToTone = alt ? 1.0f : -1.0f;
                    s.outputDb = 12.0f;
                    s.noiseOnly = hi;
                    const auto in = makeSignal (sig, fs, (int) (fs * 0.8));
                    const auto out = run (s, in, fs, 0);
                    float peak = 0.0f;
                    bool finite = true;
                    for (int c = 0; c < 2; ++c)
                        for (int i = 0; i < out.getNumSamples(); ++i)
                        {
                            const float v = out.getSample (c, i);
                            finite &= std::isfinite (v);
                            peak = juce::jmax (peak, std::abs (v));
                        }
                    ++combos;
                    if (! finite || peak > 40.0f) ++bad;
                    worstPeak = juce::jmax (worstPeak, peak);
                }
    check (bad == 0, juce::String (combos) + " combinaisons, " + juce::String (bad) + " en echec, crete max "
                         + juce::String (20.0 * std::log10 (juce::jmax (1.0e-9f, worstPeak)), 1) + " dBFS");
}

void testMixZero()
{
    std::printf ("\nMix 0 %% : la sortie est exactement le signal d'entree\n");
    for (int t = 0; t < Noise::numTypes; ++t)
    {
        auto s = base ((NType) t);
        s.mix = 0.0f;
        s.envAmount = 0.7f;
        const auto in = makeSignal (Sig::sine, 48000.0, 48000);
        const auto out = run (s, in, 48000.0, 0);
        float maxDiff = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < in.getNumSamples(); ++i)
                maxDiff = juce::jmax (maxDiff, std::abs (out.getSample (c, i) - in.getSample (c, i)));
        check (juce::exactlyEqual (maxDiff, 0.0f), juce::String (typeName (t)) + " : ecart max " + juce::String (maxDiff, 9));
    }
}

/** RMS du bruit pendant la partie forte et pendant le silence (fin de chaque moitie). */
std::pair<double, double> loudVsSilence (NType type, float envAmount, double fs = 48000.0)
{
    auto s = base (type);
    s.envAmount = envAmount;
    s.floorDb = Noise::floorMinDb;
    const int len = (int) (fs * 4.0);
    const auto in = makeSignal (Sig::loudThenSilence, fs, len);
    const auto nz = noiseOf (run (s, in, fs), in);
    const int win = (int) (fs * 1.0);
    return { toDb (rms (nz, len / 2 - win, win)), toDb (rms (nz, len - win, win)) };
}

void testEnvelope()
{
    std::printf ("\nEnv Amount +100 %% : bruit fort quand le synthe joue, muet dans le silence (Floor au minimum)\n");
    for (int t = 0; t < Noise::numTypes; ++t)
    {
        const auto [loud, quiet] = loudVsSilence ((NType) t, 1.0f);
        check (loud - quiet >= 20.0, juce::String (typeName (t)) + " : " + juce::String (loud, 1) + " dB pendant le signal, "
                                         + juce::String (quiet, 1) + " dB dans le silence");
    }

    std::printf ("\nEnv Amount -100 %% : l'inverse (le bruit remplit les silences)\n");
    for (int t = 0; t < Noise::numTypes; ++t)
    {
        const auto [loud, quiet] = loudVsSilence ((NType) t, -1.0f);
        check (quiet - loud >= 20.0, juce::String (typeName (t)) + " : " + juce::String (loud, 1) + " dB pendant le signal, "
                                         + juce::String (quiet, 1) + " dB dans le silence");
    }

    std::printf ("\nEnv Amount 0 %% : bruit constant\n");
    // Types stationnaires (Cassette a une modulation lente volontaire, les types a
    // evenements varient d'une fenetre a l'autre : ils sont couverts juste apres).
    for (auto t : { NType::tapeHiss, NType::hum, NType::white, NType::pink, NType::brown })
    {
        const auto [loud, quiet] = loudVsSilence (t, 0.0f);
        check (std::abs (loud - quiet) < 1.0, juce::String (typeName ((int) t)) + " : ecart " + juce::String (loud - quiet, 2) + " dB");
    }
    // Pour les types a evenements aleatoires (crackle, glitches...), on compare le meme
    // instant avec et sans signal : le bruit doit etre strictement identique.
    {
        bool same = true;
        for (int t = 0; t < Noise::numTypes; ++t)
        {
            auto s = base ((NType) t);
            const double fs = 48000.0;
            const auto loudIn = makeSignal (Sig::sine, fs, (int) fs * 2);
            const auto silentIn = makeSignal (Sig::silence, fs, (int) fs * 2);
            const auto a = noiseOf (run (s, loudIn, fs), loudIn);
            const auto b = noiseOf (run (s, silentIn, fs), silentIn);
            const double d = std::abs (toDb (rms (a, 0, a.getNumSamples())) - toDb (rms (b, 0, b.getNumSamples())));
            same &= d < 0.01;
        }
        check (same, "Tous les types : le bruit ne depend pas du signal quand Env Amount = 0 %");
    }

    std::printf ("\nFloor : le bruit ne descend jamais sous le plancher\n");
    {
        auto s = base (NType::pink);
        s.envAmount = 1.0f;
        s.floorDb = -12.0f;
        const double fs = 48000.0;
        const int len = (int) (fs * 4.0);
        const auto in = makeSignal (Sig::loudThenSilence, fs, len);
        const auto nz = noiseOf (run (s, in, fs), in);
        const double loud = toDb (rms (nz, len / 2 - (int) fs, (int) fs)), quiet = toDb (rms (nz, len - (int) fs, (int) fs));
        check (std::abs ((loud - quiet) - 12.0) < 1.5, "Floor -12 dB : ecart signal / silence = " + juce::String (loud - quiet, 2) + " dB");
    }

    std::printf ("\nEnv > Tone : l'enveloppe ouvre le passe-bas\n");
    {
        auto s = base (NType::white);
        s.envAmount = 0.0f;
        s.envToTone = 1.0f;
        const double fs = 48000.0;
        const int len = (int) (fs * 4.0);
        const auto in = makeSignal (Sig::loudThenSilence, fs, len);
        const auto nz = noiseOf (run (s, in, fs), in);
        const double loud = toDb (rms (nz, len / 2 - (int) fs, (int) fs)), quiet = toDb (rms (nz, len - (int) fs, (int) fs));
        check (loud - quiet > 6.0, "bruit blanc plus brillant (donc plus fort) pendant le signal : +" + juce::String (loud - quiet, 1) + " dB");
    }
}

/** Suiveur d'enveloppe precis : le bruit colle au signal (niveau dB pour dB, attaque rapide). */
void testTracking()
{
    std::printf ("\nSuiveur d'enveloppe : le bruit colle au signal\n");
    const double fs = 48000.0;
    auto s = base (NType::white);
    s.envAmount = 1.0f;
    s.thresholdDb = -48.0f;
    s.attackMs = 2.0f;
    s.releaseMs = 80.0f;

    // Sinus a -20 dB pendant 1 s, puis a -32 dB pendant 1 s : le bruit doit baisser de 12 dB aussi.
    const int len = (int) (fs * 2.0);
    juce::AudioBuffer<float> in (2, len);
    for (int i = 0; i < len; ++i)
    {
        const float a = i < len / 2 ? 0.1f : 0.025f;
        const float v = a * std::sin (juce::MathConstants<float>::twoPi * 220.0f * (float) i / (float) fs);
        in.setSample (0, i, v);
        in.setSample (1, i, v);
    }
    const auto nz = noiseOf (run (s, in, fs), in);
    const int win = (int) (fs * 0.4);
    const double hi = toDb (rms (nz, len / 2 - win, win)), lo = toDb (rms (nz, len - win, win));
    check (std::abs ((hi - lo) - 12.0) < 1.5, "signal -12 dB -> bruit " + juce::String (lo - hi, 1) + " dB (suivi dB pour dB)");

    // Attaque : 5 a 10 ms apres le debut d'une note, le bruit est deja a son niveau.
    const int len2 = (int) (fs * 1.0), onset = len2 / 2;
    juce::AudioBuffer<float> in2 (2, len2);
    in2.clear();
    for (int i = onset; i < len2; ++i)
    {
        const float v = 0.3f * std::sin (juce::MathConstants<float>::twoPi * 220.0f * (float) (i - onset) / (float) fs);
        in2.setSample (0, i, v);
        in2.setSample (1, i, v);
    }
    const auto nz2 = noiseOf (run (s, in2, fs), in2);
    const double early = toDb (rms (nz2, onset + (int) (fs * 0.005), (int) (fs * 0.005)));
    const double steady = toDb (rms (nz2, len2 - (int) (fs * 0.2), (int) (fs * 0.2)));
    check (steady - early < 3.0, "attaque : " + juce::String (early - steady, 1) + " dB 5 ms apres la note");

    // Fin de note : 150 ms apres, le bruit est tombe d'au moins 30 dB (Release 80 ms).
    {
        const auto in3 = makeSignal (Sig::loudThenSilence, fs, (int) (fs * 2.0));
        const auto nz3 = noiseOf (run (s, in3, fs), in3);
        const int stop = (int) fs;
        const double before = toDb (rms (nz3, stop - (int) (fs * 0.1), (int) (fs * 0.1)));
        const double after  = toDb (rms (nz3, stop + (int) (fs * 0.15), (int) (fs * 0.02)));
        check (before - after > 30.0, "fin de note : -" + juce::String (before - after, 1) + " dB 150 ms apres");
    }
}

void testWidth()
{
    std::printf ("\nWidth 0 %% : bruit identique a gauche et a droite\n");
    bool allSame = true;
    for (int t = 0; t < Noise::numTypes; ++t)
    {
        auto s = base ((NType) t);
        s.slot[0].width = 0.0f;
        s.slot[1].on = true;
        s.slot[1].width = 0.0f;
        s.slot[1].levelDb = -6.0f;
        s.slot[1].type = (NType) ((t + 1) % Noise::numTypes);
        const auto in = makeSignal (Sig::sine, 48000.0, 48000);
        // Changement de type en cours de route : le crossfade doit rester mono aussi
        const auto out = run (s, in, 48000.0, 0);
        float maxDiff = 0.0f;
        for (int i = 0; i < out.getNumSamples(); ++i)
            maxDiff = juce::jmax (maxDiff, std::abs (out.getSample (0, i) - out.getSample (1, i)));
        allSame &= juce::exactlyEqual (maxDiff, 0.0f);
        if (! juce::exactlyEqual (maxDiff, 0.0f))
            std::printf ("    %s : ecart L/R %g\n", typeName (t), (double) maxDiff);
    }
    check (allSame, "tous les types (avec un second slot actif) : L == R exactement");

    // A 100 %, les canaux sont decorreles (sauf Hum, mono par nature)
    {
        auto s = base (NType::pink);
        const auto in = makeSignal (Sig::silence, 48000.0, 48000);
        const auto out = run (s, in, 48000.0);
        double lr = 0.0, ll = 0.0, rr = 0.0;
        for (int i = 4800; i < out.getNumSamples(); ++i)
        {
            const double l = out.getSample (0, i), r = out.getSample (1, i);
            lr += l * r; ll += l * l; rr += r * r;
        }
        const double corr = lr / std::sqrt (ll * rr);
        check (std::abs (corr) < 0.2, "Width 100 % : correlation L/R " + juce::String (corr, 3));
    }
}

void testTransport()
{
    std::printf ("\nStop with transport : bruit coupe en fondu quand l'hote est a l'arret\n");
    const double fs = 48000.0;
    for (int t = 0; t < Noise::numTypes; ++t)
    {
        auto s = base ((NType) t);
        s.stopWithTransport = true;
        const auto in = makeSignal (Sig::silence, fs, (int) (fs * 2.0));
        // En lecture pendant 1 s, puis a l'arret
        const auto out = run (s, in, fs, 256, Noise::Transport::playing, [fs] (Noise& n, int pos)
        {
            n.setTransport (pos < (int) fs ? Noise::Transport::playing : Noise::Transport::stopped);
        });
        const double playing = toDb (rms (out, (int) (fs * 0.5), (int) (fs * 0.5)));
        float tailPeak = 0.0f;
        for (int c = 0; c < 2; ++c)
            for (int i = (int) (fs * 1.5); i < out.getNumSamples(); ++i)
                tailPeak = juce::jmax (tailPeak, std::abs (out.getSample (c, i)));
        check (playing > -40.0 && juce::exactlyEqual (tailPeak, 0.0f), juce::String (typeName (t)) + " : " + juce::String (playing, 1)
                                                        + " dB en lecture, silence absolu 0.5 s apres l'arret");
    }
    {
        auto s = base (NType::tapeHiss);
        s.stopWithTransport = false;
        const auto in = makeSignal (Sig::silence, fs, (int) fs);
        const auto out = run (s, in, fs, 512, Noise::Transport::stopped);
        check (toDb (rms (out, (int) (fs * 0.5), (int) (fs * 0.5))) > -40.0, "option desactivee : le bruit continue a l'arret");
    }
    {
        auto s = base (NType::tapeHiss);
        const auto in = makeSignal (Sig::silence, fs, (int) fs);
        const auto out = run (s, in, fs, 512, Noise::Transport::unknown);
        check (toDb (rms (out, (int) (fs * 0.5), (int) (fs * 0.5))) > -40.0, "hote sans transport (inconnu) : le bruit joue");
    }
}

void testDc()
{
    std::printf ("\nPas de DC en sortie\n");
    const double fs = 48000.0;
    for (int t = 0; t < Noise::numTypes; ++t)
    {
        auto s = base ((NType) t);
        s.slot[0].age = 1.0f;
        const auto in = makeSignal (Sig::silence, fs, (int) (fs * 5.0));
        const auto out = run (s, in, fs);
        double worst = 0.0;
        for (int c = 0; c < 2; ++c)
        {
            double sum = 0.0;
            for (int i = (int) fs; i < out.getNumSamples(); ++i) sum += out.getSample (c, i);
            worst = juce::jmax (worst, std::abs (sum / (out.getNumSamples() - fs)));
        }
        check (worst < 2.0e-3, juce::String (typeName (t)) + " : DC " + juce::String (toDb (worst), 1) + " dBFS");
    }
}

void testTypeChangeIsSmooth()
{
    std::printf ("\nChangement de type : crossfade sans clic\n");
    const double fs = 48000.0;
    auto s = base (NType::pink);
    s.slot[0].hpHz = 200.0f;
    s.slot[0].lpHz = 4000.0f;
    const auto in = makeSignal (Sig::silence, fs, (int) fs * 2);
    Noise n;
    n.setSettings (s);
    n.setTransport (Noise::Transport::playing);
    n.prepare (fs, 512);
    auto out = in;
    for (int pos = 0; pos < out.getNumSamples(); pos += 512)
    {
        if (pos >= (int) fs) { s.slot[0].type = NType::tapeHiss; n.setSettings (s); }
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, juce::jmin (512, out.getNumSamples() - pos));
        n.process (view);
    }
    auto maxJump = [&out] (int from, int to)
    {
        float m = 0.0f;
        for (int i = from + 1; i < to; ++i)
            m = juce::jmax (m, std::abs (out.getSample (0, i) - out.getSample (0, i - 1)));
        return m;
    };
    // Le saut d'un echantillon a l'autre pendant le crossfade ne doit pas depasser
    // ce que chacun des deux bruits fait deja tout seul.
    const float worstJump = maxJump ((int) fs - 2000, (int) fs + 2000);
    const float reference = juce::jmax (maxJump ((int) (fs * 0.2), (int) (fs * 0.8)), maxJump ((int) (fs * 1.2), (int) (fs * 1.8)));
    check (worstJump <= reference * 1.1f, "saut max pendant le crossfade " + juce::String (worstJump, 3)
                                             + " (bruits seuls : " + juce::String (reference, 3) + ")");
}

void testRandomizer()
{
    std::printf ("\nRandomisation (CCB Noise)\n");
    ccb::Randomizer r;
    Noise::addRandomRanges (r);
    bool safe = true, levelsDiscreet = true, levelsWide = false;
    for (const auto& range : r.getRanges())
    {
        safe &= range.paramID != Noise::IDs::output && range.paramID != Noise::IDs::dry
             && range.paramID != Noise::IDs::bypass && range.paramID != Noise::IDs::noiseOnly
             && range.paramID != Noise::IDs::stopWithTransport;
        if (range.paramID == Noise::IDs::a.level || range.paramID == Noise::IDs::b.level)
        {
            const auto lo = range.forAmount (0.5f);
            levelsDiscreet &= lo.getStart() >= -45.0f && lo.getEnd() <= -18.0f;
            const auto hi = range.forAmount (1.0f);
            levelsWide = hi.getStart() < -45.0f && hi.getEnd() > -18.0f;
        }
    }
    check (safe, "Output, Dry, Bypass, Noise Only et Stop with transport ne sont jamais tires au sort");
    check (levelsDiscreet, "Niveaux de bruit entre -45 et -18 dB pour un Amount moyen");
    check (levelsWide, "Plage de niveau elargie quand Amount est eleve");
}

void testParameters()
{
    std::printf ("\nParametres (IDs, defauts, texte)\n");
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    Noise::addParameters (layout);
    // Un processeur minimal pour heberger les parametres
    struct Host : juce::AudioProcessor
    {
        explicit Host (juce::AudioProcessorValueTreeState::ParameterLayout l) : state (*this, nullptr, "T", std::move (l)) {}
        const juce::String getName() const override { return "T"; }
        void prepareToPlay (double, int) override {}
        void releaseResources() override {}
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
        using AudioProcessor::processBlock;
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
    } host (std::move (layout));

    bool allPrefixed = true;
    for (auto* p : host.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            allPrefixed &= rp->getParameterID().startsWith ("noise_");
    check (allPrefixed && host.getParameters().size() == 34, "34 parametres, tous prefixes noise_");

    auto value = [&host] (const char* id) { return host.state.getRawParameterValue (id)->load(); };
    check (juce::exactlyEqual (value (Noise::IDs::a.type), (float) NType::vinyl) && juce::exactlyEqual (value (Noise::IDs::a.level), -30.0f)
               && value (Noise::IDs::a.on) > 0.5f && value (Noise::IDs::b.on) < 0.5f
               && juce::exactlyEqual (value (Noise::IDs::envAmount), 50.0f) && juce::exactlyEqual (value (Noise::IDs::mix), 100.0f)
               && juce::exactlyEqual (value (Noise::IDs::dry), 100.0f) && value (Noise::IDs::stopWithTransport) > 0.5f,
           "defauts : A Vinyl -30 dB, B coupe, Env Amount +50 %, Mix 100 %, Dry 100 %, Stop with transport");

    auto* level = host.state.getParameter (Noise::IDs::a.level);
    check (level->getText (0.0f, 32) == "-inf" && juce::exactlyEqual (level->convertFrom0to1 (level->getValueForText ("-inf")), Noise::levelMinDb)
               && std::abs (level->convertFrom0to1 (level->getValueForText ("-24.0")) + 24.0f) < 0.06f,
           "Level : \"-inf\" s'affiche et se relit correctement");
}

//==============================================================================
// Rendus d'ecoute
juce::AudioBuffer<float> makeSynth (double fs, double seconds)
{
    // Notes de nappe espacees de silences : on entend le bruit respirer.
    const int len = (int) (fs * seconds);
    juce::AudioBuffer<float> b (2, len);
    b.clear();
    const double notes[] = { 57, 60, 64, 52 };
    for (int i = 0; i < len; ++i)
    {
        const double t = i / fs;
        const int bar = (int) (t / 2.0);
        const double tb = std::fmod (t, 2.0);
        const double env = tb < 1.0 ? std::min (1.0, tb / 0.03) * std::exp (-tb * 1.2) : 0.0;
        const double f = 440.0 * std::pow (2.0, (notes[bar % 4] - 69.0) / 12.0);
        double v = 0.0;
        for (int h = 1; h < 30 && h * f < 0.45 * fs; ++h)
            v += std::sin (juce::MathConstants<double>::twoPi * f * h * t) / h;
        b.setSample (0, i, (float) (0.18 * env * v));
        b.setSample (1, i, (float) (0.18 * env * v));
    }
    return b;
}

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

int runNoiseTests()
{
    failures = 0;
    std::printf ("\nCCB Tests - NoiseProcessor\n");
    testNominalLevels();
    testMixZero();
    testEnvelope();
    testTracking();
    testWidth();
    testTransport();
    testDc();
    testTypeChangeIsSmooth();
    testRandomizer();
    testParameters();
    testExtremes();
    return failures;
}

int renderNoise (const juce::File& dir)
{
    dir.createDirectory();
    const double fs = 48000.0;
    const auto dry = makeSynth (fs, 16.0);
    writeWav (dir.getChildFile ("noise_00_sec.wav"), dry, fs);

    // Chaque type seul, bien audible (bruit seul, constant)
    for (int t = 0; t < Noise::numTypes; ++t)
    {
        auto s = base ((NType) t);
        s.slot[0].levelDb = -12.0f;
        s.noiseOnly = true;
        const auto in = makeSignal (Sig::silence, fs, (int) (fs * 6.0));
        auto name = juce::String ("noise_type_") + juce::String (t + 1).paddedLeft ('0', 2) + "_"
                  + juce::String (typeName (t)).replaceCharacter (' ', '_').toLowerCase() + ".wav";
        writeWav (dir.getChildFile (name), run (s, in, fs), fs);
        std::printf ("  %s\n", name.toRawUTF8());
    }

    struct Preset { const char* file; std::function<void (Noise::Settings&)> set; };
    const Preset presets[] = {
        { "noise_10_defaut.wav",          [] (Noise::Settings&) {} },
        { "noise_11_vinyl_suit.wav",      [] (Noise::Settings& s) { s.slot[0].levelDb = -22.0f; s.envAmount = 1.0f; s.envToTone = 0.5f; } },
        { "noise_12_vinyl_inverse.wav",   [] (Noise::Settings& s) { s.slot[0].levelDb = -20.0f; s.slot[0].age = 0.7f; s.envAmount = -1.0f; } },
        { "noise_13_cassette_et_hum.wav", [] (Noise::Settings& s) { s.slot[0].type = NType::cassette; s.slot[0].levelDb = -26.0f;
                                                                    s.slot[1].on = true; s.slot[1].type = NType::hum; s.slot[1].levelDb = -36.0f;
                                                                    s.slot[1].envFollow = false; s.envAmount = 0.6f; } },
        { "noise_14_radio_silences.wav",  [] (Noise::Settings& s) { s.slot[0].type = NType::radio; s.slot[0].levelDb = -24.0f;
                                                                    s.slot[0].age = 0.6f; s.envAmount = -0.8f; } },
    };
    for (const auto& p : presets)
    {
        Noise::Settings s;
        p.set (s);
        writeWav (dir.getChildFile (p.file), run (s, dry, fs), fs);
        std::printf ("  %s\n", p.file);
    }
    return 0;
}

/** Mesure du cout CPU : 2 slots du meme type, 10 s d'audio a 48 kHz, blocs de 256. */
int benchNoise()
{
    std::printf ("CPU de CCB Noise (2 slots actifs, Env > Tone actif, 48 kHz, blocs de 256)\n");
    for (int t = 0; t < Noise::numTypes; ++t)
    {
        auto s = base ((NType) t);
        s.slot[1].on = true;
        s.slot[1].type = (NType) t;
        s.envAmount = 0.5f;
        s.envToTone = 0.5f;
        Noise n;
        n.setSettings (s);
        n.setTransport (Noise::Transport::playing);
        n.prepare (48000.0, 256);
        auto in = makeSignal (Sig::sine, 48000.0, 256);
        juce::AudioBuffer<float> b (2, 256);
        const int blocks = 48000 * 10 / 256;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int k = 0; k < blocks; ++k)
        {
            b.makeCopyOf (in, true);
            n.process (b);
        }
        const double sec = (juce::Time::getMillisecondCounterHiRes() - t0) * 0.001;
        std::printf ("  %-10s %.2f %% d'un coeur\n", typeName (t), 100.0 * sec / 10.0);
    }
    return 0;
}
