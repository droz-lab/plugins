#include "FilterProcessor.h"
#include "util/ParamSource.h"
#include <complex>

namespace ccb
{

using APVTS = juce::AudioProcessorValueTreeState;

//==============================================================================
// Constantes du modele (reglees a l'oreille, a ajuster ici)
//==============================================================================
namespace
{
    constexpr float  smoothingSeconds = 0.03f;   // potards : 30 ms
    constexpr float  freqSmoothing    = 0.02f;   // frequences (domaine log) : 20 ms
    constexpr float  slopeSmoothing   = 0.05f;   // pente : 50 ms
    constexpr float  modeSeconds      = 0.02f;   // fondu entre modes : 20 ms
    constexpr float  onOffSeconds     = 0.02f;
    constexpr float  driveMaxDb       = 24.0f;
    constexpr double peakMaxDb        = 36.0;    // pic de resonance a 100 % (mode Clean)
    constexpr double kLimit           = 3.95;    // le ladder oscille a k = 4
    constexpr float  driftMaxOctaves  = 0.07f;   // ~ +/- 5 % a 100 %
    constexpr float  spreadMaxOctaves = 0.5f;    // L et R s'ecartent chacun d'une demi-octave
    constexpr double minHz            = 5.0;
    constexpr double maxFraction      = 0.45;    // coupure max = 0.45 x frequence de traitement
    constexpr double gMax             = 200.0;   // pole "absent" (au-dela de Nyquist)
    constexpr double gMin             = 1.0e-6;
    constexpr double bigPole          = 1.0e6;
    constexpr double autoGainRef      = 0.25;    // ~ -12 dBFS : niveau garde par l'auto gain
    constexpr double dcHz             = 5.0;
    constexpr double limitThreshold   = 2.0;     // limiteur de securite : +6 dBFS ...
    constexpr double limitCeiling     = 4.0;     // ... plafond +12 dBFS

    // Saturations : Ladder rond et symetrique, Diode plus dure et asymetrique.
    constexpr double ladLoopK = 0.55, ladStageK = 0.3;
    constexpr double dioLoopK = 0.95, dioStageK = 0.5, dioBias = 0.3, dioStageBias = 0.2;

    inline double fastTanh (double x) noexcept
    {
        if (x > 3.0)  return 1.0;
        if (x < -3.0) return -1.0;
        const double x2 = x * x;
        return x * (27.0 + x2) / (27.0 + 9.0 * x2);
    }

    inline double softSym (double x, double kappa) noexcept { return fastTanh (kappa * x) / kappa; }

    inline double softAsym (double x, double kappa, double bias) noexcept
    {
        const double tb = fastTanh (kappa * bias);
        return (fastTanh (kappa * (x + bias)) - tb) / (kappa * (1.0 - tb * tb));
    }

    inline float dbToGain (float db) noexcept { return std::exp (db * 0.11512925f); }
    int nextPow2 (int v) { int p = 1; while (p < v) p <<= 1; return p; }

    juce::NormalisableRange<float> logRange (float lo, float hi)
    {
        return { lo, hi,
                 [] (float s, float e, float v) { return s * std::pow (e / s, v); },
                 [] (float s, float e, float x) { return std::log (x / s) / std::log (e / s); },
                 [] (float s, float e, float x) { return juce::jlimit (s, e, x); } };
    }

    juce::String hzText (float v, int)
    {
        return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz"
                            : juce::String (v, v >= 100.0f ? 0 : 1) + " Hz";
    }

    float hzFromText (const juce::String& t)
    {
        const float v = t.retainCharacters ("0123456789.,").replaceCharacter (',', '.').getFloatValue();
        return t.containsIgnoreCase ("k") ? v * 1000.0f : v;
    }
}

//==============================================================================
// Calculs partages (DSP + affichage)
//==============================================================================
namespace filtermath
{
    namespace
    {
        /** Q de la j-ieme paire de poles d'un Butterworth d'ordre n (j = 0 : Q le plus fort). */
        double butterQ (int n, int j) noexcept
        {
            const double theta = juce::MathConstants<double>::pi * (2.0 * j + 1.0) / (2.0 * n);
            return 1.0 / (2.0 * std::sin (theta));
        }
    }

    void computePrototype (double slopeDb, Prototype& out) noexcept
    {
        const double N = juce::jlimit (1.0, 12.0, slopeDb / 6.0);
        int n = (int) std::floor (N);
        double f = N - n;
        if (n >= 12) { n = 11; f = 1.0; }

        for (auto& s : out.slots) s = {};
        out.order = N;

        // Le pole qui arrive : de l'infini (f = 0) jusqu'a sa place (f = 1).
        // Chemin en f^-1.5 : la pente percue monte de facon reguliere.
        const double p = f <= 0.0 ? bigPole : juce::jmin (bigPole, std::pow (f, -1.5));
        const double w = 1.0 / p;          // 0 = pole loin, 1 = pole arrive

        const int m = n / 2;
        for (int j = 0; j < m; ++j)
        {
            const double qa = butterQ (n, j), qb = butterQ (n + 1, j);
            out.slots[(size_t) j] = { 1.0, std::exp (std::log (qa) * (1.0 - w) + std::log (qb) * w), true, 1.0 };
        }

        if ((n % 2) == 0)
        {
            // Ordre pair -> impair : un pole reel arrive (l'autre pole de la section reste a l'infini)
            const double p1 = p, p2 = bigPole;
            const double w0 = std::sqrt (p1 * p2);
            out.slots[(size_t) m] = { w0, w0 / (p1 + p2), f > 0.0, w };
        }
        else
        {
            // Ordre impair -> pair : un second pole reel arrive, rejoint le premier
            // (pole double, Q = 0.5) puis la paire s'ouvre vers son Q Butterworth.
            const double p2 = p;
            double w0 = std::sqrt (p2);
            double q = w0 / (1.0 + p2);
            const double w4 = w * w * w * w;
            q *= 1.0 + (2.0 * butterQ (n + 1, m) - 1.0) * w4;
            w0 = std::pow (w0, 1.0 - w4);
            out.slots[(size_t) m] = { w0, q, true, 1.0 };
        }
    }

    namespace
    {
        using cd = std::complex<double>;

        /** Facteur de resonance de la boucle ladder : T = (1 + k G) / (1 + k G^4).
            Vaut 1 en DC et a l'infini, ne descend jamais sous 1 : la resonance
            ajoute un pic sans creuser la bande passante. */
        cd ladderT (bool highPass, double x, double k) noexcept
        {
            const cd s (0.0, x);
            const cd G = highPass ? s / (1.0 + s) : 1.0 / (1.0 + s);
            const cd G2 = G * G;
            return (1.0 + k * G) / (1.0 + k * G2 * G2);
        }

        struct ResTable
        {
            static constexpr int size = 257;
            std::array<ResonanceMap, size> v {};

            static void peakOf (double k, double& peakDb, double& xPeak) noexcept
            {
                double best = 0.0, bx = 1.0;
                for (int i = 0; i <= 400; ++i)
                {
                    const double x = std::pow (10.0, -1.0 + 1.3 * i / 400.0);
                    const double m = std::abs (ladderT (false, x, k));
                    if (m > best) { best = m; bx = x; }
                }
                // affinage autour du maximum
                double step = bx * 0.01;
                for (int it = 0; it < 40; ++it)
                {
                    const double a = std::abs (ladderT (false, bx - step, k)), b = std::abs (ladderT (false, bx + step, k));
                    if (a > best && a >= b)      { best = a; bx -= step; }
                    else if (b > best)           { best = b; bx += step; }
                    else                         step *= 0.5;
                }
                peakDb = 20.0 * std::log10 (best);
                xPeak = bx;
            }

            ResTable()
            {
                for (int i = 0; i < size; ++i)
                {
                    const double r = (double) i / (size - 1);
                    const double target = peakMaxDb * r;
                    if (i == 0) { v[0] = { 0.0, 1.0 }; continue; }
                    double lo = 0.0, hi = kLimit, pk = 0.0, xp = 1.0;
                    for (int it = 0; it < 48; ++it)
                    {
                        const double mid = 0.5 * (lo + hi);
                        peakOf (mid, pk, xp);
                        (pk < target ? lo : hi) = mid;
                    }
                    const double k = 0.5 * (lo + hi);
                    peakOf (k, pk, xp);
                    v[(size_t) i] = { k, 1.0 / xp };
                }
                // accord a k ~ 0 : on reprend celui du premier point (pic encore indefini)
                v[0].tune = v[1].tune;
            }
        };

        const ResTable& resTable() noexcept
        {
            static const ResTable t;
            return t;
        }
    }

    ResonanceMap resonance (double r) noexcept
    {
        const auto& t = resTable();
        const double pos = juce::jlimit (0.0, 1.0, r) * (ResTable::size - 1);
        const int i = juce::jmin ((int) pos, ResTable::size - 2);
        const double fr = pos - i;
        const auto& a = t.v[(size_t) i];
        const auto& b = t.v[(size_t) i + 1];
        return { a.k + (b.k - a.k) * fr, a.tune + (b.tune - a.tune) * fr };
    }

    double magnitude (bool highPass, double f, double fc, double slopeDb, double res01,
                      double resComp01, double fs) noexcept
    {
        auto ratio = [fs] (double freq, double cut)
        {
            if (fs <= 0.0) return freq / cut;
            const double lim = 0.4999 * fs;
            return std::tan (juce::MathConstants<double>::pi * juce::jmin (freq, lim) / fs)
                 / std::tan (juce::MathConstants<double>::pi * juce::jmin (cut, maxFraction * fs) / fs);
        };

        Prototype proto;
        computePrototype (slopeDb, proto);
        const auto rm = resonance (res01);

        double x = ratio (f, fc);
        if (highPass) x = 1.0 / juce::jmax (1.0e-12, x);
        double mag = 1.0;
        for (const auto& s : proto.slots)
        {
            if (! s.present) continue;
            const cd d (s.w0 * s.w0 - x * x, x * s.w0 / s.q);
            mag *= s.w0 * s.w0 / std::abs (d);
        }

        const double fl = highPass ? fc / rm.tune : fc * rm.tune;
        mag *= std::abs (ladderT (highPass, ratio (f, fl), rm.k));
        return mag * passbandGain (rm.k, resComp01);
    }
} // namespace filtermath

//==============================================================================
// Parametres
//==============================================================================
void FilterProcessor::addParameters (APVTS::ParameterLayout& layout)
{
    using namespace juce;
    const auto pct = AudioParameterFloatAttributes().withLabel ("%");
    const auto hz = AudioParameterFloatAttributes().withStringFromValueFunction (hzText)
                                                   .withValueFromStringFunction (hzFromText);
    const auto slope = AudioParameterFloatAttributes().withLabel ("dB/oct");
    const NormalisableRange<float> slopeRange (6.0f, 72.0f, 0.1f);
    const NormalisableRange<float> percent (0.0f, 100.0f, 0.1f);

    layout.add (std::make_unique<AudioParameterBool>  (ParameterID { IDs::hpOn, 1 }, "HP On", true));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::hpFreq, 1 }, "HP Freq",
                                                       logRange (hpMinHz, hpMaxHz), 20.0f, hz));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::hpRes, 1 }, "HP Res", percent, 0.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::hpSlope, 1 }, "HP Slope", slopeRange, 12.0f, slope));

    layout.add (std::make_unique<AudioParameterBool>  (ParameterID { IDs::lpOn, 1 }, "LP On", true));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::lpFreq, 1 }, "LP Freq",
                                                       logRange (lpMinHz, lpMaxHz), 20000.0f, hz));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::lpRes, 1 }, "LP Res", percent, 0.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::lpSlope, 1 }, "LP Slope", slopeRange, 12.0f, slope));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::mode, 1 }, "Mode",
                                                        StringArray { "Ladder", "Diode", "Clean" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::drive, 1 }, "Drive", percent, 0.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::resComp, 1 }, "Res Comp", percent, 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::drift, 1 }, "Drift", percent, 0.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::spread, 1 }, "Stereo Spread",
                                                       NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<AudioParameterBool>  (ParameterID { IDs::autoGain, 1 }, "Auto Gain", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::oversampling, 1 }, "Oversampling",
                                                        StringArray { "1x", "2x", "4x" }, 1));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::mix, 1 }, "Mix", percent, 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::output, 1 }, "Output",
                                                       NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                                                       AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<AudioParameterBool>  (ParameterID { IDs::bypass, 1 }, "Bypass", false));
}

void FilterProcessor::addRandomRanges (Randomizer& r)
{
    // Frequences tirees en echelle log ; plage complete seulement a Amount 100 %.
    r.add (IDs::hpFreq, 20.0f, 1000.0f, true);
    r.add (IDs::lpFreq, 800.0f, 20000.0f, true);
    r.setLogarithmic (IDs::hpFreq);
    r.setLogarithmic (IDs::lpFreq);
    r.add (IDs::hpRes,     0.0f, 45.0f);
    r.add (IDs::lpRes,     0.0f, 55.0f);
    r.add (IDs::hpSlope,   6.0f, 36.0f);
    r.add (IDs::lpSlope,   6.0f, 48.0f);
    r.add (IDs::mode,      0.0f, 2.0f);
    r.add (IDs::drive,     0.0f, 65.0f);
    r.add (IDs::resComp,  40.0f, 100.0f);
    r.add (IDs::drift,     0.0f, 40.0f);
    r.add (IDs::spread,  -50.0f, 50.0f);
    r.add (IDs::mix,      70.0f, 100.0f);
}

void FilterProcessor::attach (APVTS& state)
{
    auto get = [&state] (const char* id) { return ccb::rawParam (state, id); };
    params.hpOn = get (IDs::hpOn);   params.hpFreq = get (IDs::hpFreq);
    params.hpRes = get (IDs::hpRes); params.hpSlope = get (IDs::hpSlope);
    params.lpOn = get (IDs::lpOn);   params.lpFreq = get (IDs::lpFreq);
    params.lpRes = get (IDs::lpRes); params.lpSlope = get (IDs::lpSlope);
    params.mode = get (IDs::mode);   params.drive = get (IDs::drive);
    params.resComp = get (IDs::resComp); params.drift = get (IDs::drift);
    params.spread = get (IDs::spread);   params.autoGain = get (IDs::autoGain);
    params.oversampling = get (IDs::oversampling); params.mix = get (IDs::mix);
    params.output = get (IDs::output);   params.bypass = get (IDs::bypass);
    isAttached = true;
}

FilterProcessor::Settings FilterProcessor::readRawSettings() const noexcept
{
    if (! isAttached)
        return manual;

    Settings s;
    s.hpOn = params.hpOn->load() > 0.5f;   s.hpFreq = params.hpFreq->load();
    s.hpRes = params.hpRes->load() * 0.01f; s.hpSlope = params.hpSlope->load();
    s.lpOn = params.lpOn->load() > 0.5f;   s.lpFreq = params.lpFreq->load();
    s.lpRes = params.lpRes->load() * 0.01f; s.lpSlope = params.lpSlope->load();
    s.mode = static_cast<Mode> (juce::jlimit (0, 2, (int) params.mode->load()));
    s.drive = params.drive->load() * 0.01f;
    s.resComp = params.resComp->load() * 0.01f;
    s.drift = params.drift->load() * 0.01f;
    s.spread = params.spread->load() * 0.01f;
    s.autoGain = params.autoGain->load() > 0.5f;
    s.oversampling = static_cast<Oversampling> (juce::jlimit (0, 2, (int) params.oversampling->load()));
    s.mix = params.mix->load() * 0.01f;
    s.outputDb = params.output->load();
    s.bypass = params.bypass->load() > 0.5f;
    return s;
}

//==============================================================================
FilterProcessor::FilterProcessor()
{
    hp.highPass = true;
    lp.highPass = false;
}

FilterProcessor::~FilterProcessor() = default;

int FilterProcessor::latencyFor (Oversampling os) const noexcept
{
    // Latence entiere = latence fractionnaire de JUCE, arrondie au-dessus, + 1 echantillon
    // (le retard d'alignement reste ainsi au centre de l'interpolateur de Lagrange).
    auto* o = os == Oversampling::x2 ? os2.get() : (os == Oversampling::x4 ? os4.get() : nullptr);
    if (o == nullptr) return 0;
    return (int) std::ceil (o->getLatencyInSamples() - 1.0e-9) + 1;
}

void FilterProcessor::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate;
    hostRate.store (newSampleRate, std::memory_order_relaxed);
    maxBlockSize = juce::jmax (1, maximumBlockSize);

    (void) filtermath::resonance (0.0);   // construit la table hors du fil audio

    using OS = juce::dsp::Oversampling<float>;
    os2 = std::make_unique<OS> (2, 1, OS::filterHalfBandFIREquiripple, true, false);
    os4 = std::make_unique<OS> (2, 2, OS::filterHalfBandFIREquiripple, true, false);
    os2->initProcessing ((size_t) sub);
    os4->initProcessing ((size_t) sub);

    const int dryLen = nextPow2 (juce::jmax (latencyFor (Oversampling::x2), latencyFor (Oversampling::x4)) + 2);
    for (auto& b : dryRing) b.assign ((size_t) dryLen, 0.0f);
    dryMask = dryLen - 1;
    dryOut.setSize (2, maxBlockSize);

    analyzerBuf.assign ((size_t) analyzerFifo.getTotalSize(), 0.0f);

    for (auto* s : { &driveSm, &resCompSm, &driftSm, &spreadSm, &mixSm, &outputSm, &autoGainSm })
        s->reset (sampleRate, smoothingSeconds);
    bypassSm.reset (sampleRate, onOffSeconds);
    for (auto* s : { &wLadder, &wDiode, &wClean })
        s->reset (sampleRate, modeSeconds);
    for (auto* u : { &hp, &lp })
    {
        u->logFreq.reset (sampleRate, freqSmoothing);
        u->res.reset (sampleRate, smoothingSeconds);
        u->slope.reset (sampleRate, slopeSmoothing);
        u->on.reset (sampleRate, onOffSeconds);
    }

    dcCoef = 1.0 - std::exp (-juce::MathConstants<double>::twoPi * dcHz / sampleRate);
    driftPeriod = juce::jmax (1, (int) (sampleRate * 0.35));
    driftCoef = (float) (1.0 - std::exp (-1.0 / (0.3 * sampleRate)));

    reset();
}

void FilterProcessor::reset()
{
    const auto s = readSettings();
    clearStates();
    dryWrite = 0;
    driftRng = 0x2545F491u;
    driftCounter = 0;
    for (int i = 0; i < 4; ++i)
    {
        driftTarget[i] = driftA[i] = driftB[i] = 0.0f;
        driftDisplay[(size_t) i].store (0.0f);
    }
    analyzerFifo.reset();
    for (auto* u : { &hp, &lp })
    {
        u->protoSlope = -1.0;
        u->running = false;
    }
    applyOversampling (s.oversampling);
    setTargets (s, true);
}

void FilterProcessor::applyOversampling (Oversampling os) noexcept
{
    activeOS = os;
    osFactor = os == Oversampling::x1 ? 1 : (os == Oversampling::x2 ? 2 : 4);
    if (os == Oversampling::x2 && os2 != nullptr) os2->reset();
    if (os == Oversampling::x4 && os4 != nullptr) os4->reset();
    processingRate.store (sampleRate * osFactor, std::memory_order_relaxed);
    dryDelay = latencyFor (os);
    latency.store (dryDelay, std::memory_order_relaxed);

    // Retard fractionnaire d'alignement (Lagrange 3e ordre, 4 points)
    auto* o = os == Oversampling::x2 ? os2.get() : (os == Oversampling::x4 ? os4.get() : nullptr);
    fracDelayOS = o != nullptr ? (dryDelay - o->getLatencyInSamples()) * osFactor : 0.0;
    fracInt = (int) std::floor (fracDelayOS) - 1;
    const double mu = fracDelayOS - fracInt;     // dans [1, 2)
    lagr[0] = -(mu - 1.0) * (mu - 2.0) * (mu - 3.0) / 6.0;
    lagr[1] =  mu * (mu - 2.0) * (mu - 3.0) / 2.0;
    lagr[2] = -mu * (mu - 1.0) * (mu - 3.0) / 2.0;
    lagr[3] =  mu * (mu - 1.0) * (mu - 2.0) / 6.0;
    for (auto& b : alignBuf) std::fill (std::begin (b), std::end (b), 0.0f);
    alignPos = 0;
    // Les etats des filtres dependent de la frequence de traitement : on repart proprement.
    for (auto* u : { &hp, &lp }) u->running = false;
}

void FilterProcessor::setTargets (const Settings& s, bool immediate) noexcept
{
    auto set = [immediate] (Smoother& sm, float v)
    {
        if (immediate) sm.setCurrentAndTargetValue (v);
        else           sm.setTargetValue (v);
    };

    set (hp.logFreq, std::log2 (juce::jlimit (hpMinHz, hpMaxHz, s.hpFreq)));
    set (hp.res,     juce::jlimit (0.0f, 1.0f, s.hpRes));
    set (hp.slope,   juce::jlimit (6.0f, 72.0f, s.hpSlope));
    set (hp.on,      s.hpOn ? 1.0f : 0.0f);
    set (lp.logFreq, std::log2 (juce::jlimit (lpMinHz, lpMaxHz, s.lpFreq)));
    set (lp.res,     juce::jlimit (0.0f, 1.0f, s.lpRes));
    set (lp.slope,   juce::jlimit (6.0f, 72.0f, s.lpSlope));
    set (lp.on,      s.lpOn ? 1.0f : 0.0f);

    set (wLadder, s.mode == Mode::ladder ? 1.0f : 0.0f);
    set (wDiode,  s.mode == Mode::diode  ? 1.0f : 0.0f);
    set (wClean,  s.mode == Mode::clean  ? 1.0f : 0.0f);

    set (driveSm,    juce::jlimit (0.0f, 1.0f, s.drive));
    set (resCompSm,  juce::jlimit (0.0f, 1.0f, s.resComp));
    set (driftSm,    juce::jlimit (0.0f, 1.0f, s.drift));
    set (spreadSm,   juce::jlimit (-1.0f, 1.0f, s.spread));
    set (mixSm,      juce::jlimit (0.0f, 1.0f, s.mix));
    set (outputSm,   dbToGain (juce::jlimit (-60.0f, 24.0f, s.outputDb)));
    set (bypassSm,   s.bypass ? 1.0f : 0.0f);
    set (autoGainSm, s.autoGain ? 1.0f : 0.0f);
}

//==============================================================================
double FilterProcessor::satLoop (double x) const noexcept
{
    double y = curWC * x;
    if (curWL > 0.0) y += curWL * softSym (x, ladLoopK);
    if (curWD > 0.0) y += curWD * softAsym (x, dioLoopK, dioBias);
    return y;
}

double FilterProcessor::satStage (double x) const noexcept
{
    double y = curWC * x;
    if (curWL > 0.0) y += curWL * softSym (x, ladStageK);
    if (curWD > 0.0) y += curWD * softAsym (x, dioStageK, dioStageBias);
    return y;
}

void FilterProcessor::computeCoefs (Unit& u, int i, float driftL, float driftR, float spreadOct) noexcept
{
    const float lf = u.logFreq.getNextValue();
    const float r  = u.res.getNextValue();
    const float sl = u.slope.getNextValue();
    const float on = u.on.getNextValue();
    const double rc = resCompSm.getCurrentValue();

    auto& c0 = u.c[0][i];
    auto& c1 = u.c[1][i];
    c0.on = c1.on = on;
    if (! u.running)
        return;

    if (! juce::exactlyEqual ((double) sl, u.protoSlope))
    {
        filtermath::computePrototype (sl, u.proto);
        u.protoSlope = sl;
    }

    const auto rm = filtermath::resonance (r);
    const double pb = filtermath::passbandGain (rm.k, rc);
    const double fsP = sampleRate * osFactor;
    const double fMax = maxFraction * fsP;
    const double pi = juce::MathConstants<double>::pi;

    for (int c = 0; c < 2; ++c)
    {
        auto& k = u.c[c][i];
        const double oct = (double) lf + (c == 0 ? driftL - spreadOct : driftR + spreadOct);
        const double fc = juce::jlimit (minHz, fMax, std::exp2 (oct));
        const double wc = std::tan (pi * fc / fsP);

        // Boucle ladder (accordee pour que le pic tombe sur la coupure)
        const double fl = juce::jlimit (2.0, fMax, u.highPass ? fc / rm.tune : fc * rm.tune);
        const double gl = std::tan (pi * fl / fsP);
        k.ladG = gl / (1.0 + gl);
        k.ladA = u.highPass ? 1.0 - k.ladG : k.ladG;
        k.k = rm.k;
        k.pb = pb;

        // Sections du 2e ordre (forme SVF TPT, coefficients d'A. Simper)
        for (int j = 0; j < filtermath::maxSlots; ++j)
        {
            const auto& s = u.proto.slots[(size_t) j];
            k.live[j] = s.present;
            k.satW[j] = s.weight;
            if (! s.present) continue;

            double g, kk;
            if (s.q < 0.5)
            {
                // Deux poles reels : on borne seulement le plus eloigne
                const double disc = std::sqrt (juce::jmax (0.0, 0.25 / (s.q * s.q) - 1.0));
                const double pSmall = s.w0 / (0.5 / s.q + disc);
                const double pBig = s.w0 * s.w0 / pSmall;
                double g1, g2;
                if (u.highPass) { g1 = juce::jlimit (gMin, gMax, wc / pSmall); g2 = juce::jlimit (gMin, gMax, wc / pBig); }
                else            { g1 = juce::jlimit (gMin, gMax, wc * pSmall); g2 = juce::jlimit (gMin, gMax, wc * pBig); }
                g = std::sqrt (g1 * g2);
                kk = (g1 + g2) / g;
            }
            else
            {
                g = juce::jlimit (gMin, gMax, u.highPass ? wc / s.w0 : wc * s.w0);
                kk = 1.0 / s.q;
            }
            const double a1 = 1.0 / (1.0 + g * (g + kk));
            k.a1[j] = a1;
            k.a2[j] = g * a1;
            k.a3[j] = g * g * a1;
            k.kk[j] = kk;
        }
    }
}

void FilterProcessor::warmStart (Unit& u, int c, double x) noexcept
{
    // Etats d'equilibre pour l'entree actuelle : pas de transitoire a l'allumage.
    const auto& k = u.c[c][0];
    const double uLoop = u.highPass ? 0.0 : x / (1.0 + k.k);
    for (auto& s : u.lad[c]) s = uLoop;
    for (int j = 0; j < filtermath::maxSlots; ++j)
    {
        u.ic1[c][j] = 0.0;
        u.ic2[c][j] = u.highPass ? 0.0 : x * k.pb;
        u.wasLive[c][j] = k.live[j];
    }
}

double FilterProcessor::runUnit (Unit& u, int c, const SampleCoefs& k, double x) noexcept
{
    // --- Boucle ladder 4 poles : resolution ZDF de la reaction, puis saturations ---
    double* s = u.lad[c];
    const double G = k.ladG, a = k.ladA, oneMinusG = 1.0 - G;
    const double sign = u.highPass ? -1.0 : 1.0;
    const double b0 = sign * oneMinusG * s[0], b1 = sign * oneMinusG * s[1],
                 b2 = sign * oneMinusG * s[2], b3 = sign * oneMinusG * s[3];
    const double a2 = a * a, a3 = a2 * a, a4 = a2 * a2;
    const double y4lin = (a4 * x + a3 * b0 + a2 * b1 + a * b2 + b3) / (1.0 + k.k * a4);
    const double uIn = satLoop (x - k.k * y4lin);

    double in = uIn, y1 = 0.0;
    for (int i = 0; i < 4; ++i)
    {
        const double v = G * (in - s[i]);
        const double lpOut = v + s[i];
        s[i] = lpOut + v;
        const double y = u.highPass ? in - lpOut : lpOut;
        if (i == 0) y1 = y;
        in = satStage (y);
    }

    // Resonance : T = u + k * y1  (= (1 + kG) / (1 + kG^4) en lineaire)
    double y = (uIn + k.k * y1) * k.pb;

    // --- Sections de pente ---
    double* ic1 = u.ic1[c];
    double* ic2 = u.ic2[c];
    bool* was = u.wasLive[c];
    for (int j = 0; j < filtermath::maxSlots; ++j)
    {
        if (! k.live[j])
        {
            // Section absente : identite, etats gardes a l'equilibre pour une entree en douceur
            ic1[j] = 0.0;
            ic2[j] = u.highPass ? 0.0 : y;
            was[j] = false;
            continue;
        }
        was[j] = true;
        const double v0 = y + k.satW[j] * (satStage (y) - y);
        const double v3 = v0 - ic2[j];
        const double v1 = k.a1[j] * ic1[j] + k.a2[j] * v3;
        const double v2 = ic2[j] + k.a2[j] * ic1[j] + k.a3[j] * v3;
        ic1[j] = 2.0 * v1 - ic1[j];
        ic2[j] = 2.0 * v2 - ic2[j];
        y = u.highPass ? v0 - k.kk[j] * v1 - v2 : v2;
    }
    return y;
}

//==============================================================================
void FilterProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    const int total = buffer.getNumSamples();
    if (numCh == 0 || total == 0 || os2 == nullptr)
        return;

    float* ptrs[2] {};
    for (int start = 0; start < total; start += maxBlockSize)
    {
        const int n = juce::jmin (maxBlockSize, total - start);
        for (int c = 0; c < numCh; ++c)
            ptrs[c] = buffer.getWritePointer (c, start);
        processChunk (ptrs, numCh, n);
    }
}

void FilterProcessor::processChunk (float* const* ch, int numCh, int n) noexcept
{
    const auto st = readSettings();
    if (st.oversampling != activeOS) applyOversampling (st.oversampling);
    setTargets (st, false);

    // 1. Copie de l'entree, retardee de la latence (mix et bypass en phase)
    for (int i = 0; i < n; ++i)
    {
        const int r = (dryWrite - dryDelay) & dryMask;
        for (int c = 0; c < numCh; ++c)
        {
            dryRing[c][(size_t) dryWrite] = ch[c][i];
            dryOut.getWritePointer (c)[i] = dryRing[c][(size_t) r];
        }
        dryWrite = (dryWrite + 1) & dryMask;
    }

    juce::dsp::Oversampling<float>* os = activeOS == Oversampling::x2 ? os2.get()
                                       : activeOS == Oversampling::x4 ? os4.get() : nullptr;
    const int shift = activeOS == Oversampling::x2 ? 1 : (activeOS == Oversampling::x4 ? 2 : 0);
    bool corrupted = false;

    for (int off = 0; off < n; off += sub)
    {
        const int m = juce::jmin (sub, n - off);

        // Un filtre tourne tant qu'il est allume ou en train de s'eteindre
        bool warm[2] {};
        Unit* units[2] { &hp, &lp };
        for (int f = 0; f < 2; ++f)
        {
            auto& u = *units[f];
            const bool want = u.on.isSmoothing() || u.on.getTargetValue() > 0.0f;
            warm[f] = want && ! u.running;
            u.running = want;
        }

        // 2. Valeurs par echantillon (rendu independant de la taille de bloc)
        for (int i = 0; i < m; ++i)
        {
            const double d = driveSm.getNextValue();
            const double wl = wLadder.getNextValue(), wd = wDiode.getNextValue(), wc = wClean.getNextValue();
            const double sum = juce::jmax (1.0e-9, wl + wd + wc);
            wlArr[i] = wl / sum; wdArr[i] = wd / sum; wcArr[i] = wc / sum;
            resCompSm.getNextValue();
            const float ag = autoGainSm.getNextValue();
            const float drift = driftSm.getNextValue();
            const float spreadOct = spreadSm.getNextValue() * spreadMaxOctaves;

            const double g = (double) dbToGain (driveMaxDb * (float) d);
            inGain[i] = g;
            // Auto gain : un signal a ~ -12 dBFS ressort au meme niveau quel que soit le drive
            const double v = g * autoGainRef;
            const double eff = wcArr[i] * v + wlArr[i] * softSym (v, ladLoopK)
                             + wdArr[i] * 0.5 * (softAsym (v, dioLoopK, dioBias) - softAsym (-v, dioLoopK, dioBias));
            const double compAG = autoGainRef / juce::jmax (1.0e-9, eff);
            outComp[i] = compAG * ag + 1.0 * (1.0 - ag);

            // Derive : marches aleatoires lentes, lissees deux fois
            if (--driftCounter <= 0)
            {
                driftCounter = driftPeriod;
                for (auto& t : driftTarget)
                {
                    driftRng ^= driftRng << 13; driftRng ^= driftRng >> 17; driftRng ^= driftRng << 5;
                    t = (float) (driftRng * (2.0 / 4294967296.0)) - 1.0f;
                }
            }
            float dOct[4];
            for (int q = 0; q < 4; ++q)
            {
                driftA[q] += driftCoef * (driftTarget[q] - driftA[q]);
                driftB[q] += driftCoef * (driftA[q] - driftB[q]);
                dOct[q] = juce::jlimit (-1.0f, 1.0f, driftB[q] * 1.8f) * drift * driftMaxOctaves;
            }

            computeCoefs (hp, i, dOct[0], dOct[1], spreadOct);
            computeCoefs (lp, i, dOct[2], dOct[3], spreadOct);
            if (i == m - 1)
                for (int q = 0; q < 4; ++q)
                    driftDisplay[(size_t) q].store (dOct[q], std::memory_order_relaxed);

            for (int c = 0; c < numCh; ++c)
                ch[c][off + i] *= (float) g;
        }

        // 3. Filtres, a la frequence suréchantillonnee
        float* subPtrs[2] { ch[0] + off, numCh > 1 ? ch[1] + off : nullptr };
        juce::dsp::AudioBlock<float> block (subPtrs, (size_t) numCh, (size_t) m);
        auto work = os != nullptr ? os->processSamplesUp (block) : block;
        const int len = (int) work.getNumSamples();

        for (int c = 0; c < numCh; ++c)
        {
            float* data = work.getChannelPointer ((size_t) c);
            for (int f = 0; f < 2; ++f)
                if (warm[f])
                    warmStart (*units[f], c, data[0]);

            for (int j = 0; j < len; ++j)
            {
                const int i = j >> shift;
                curWL = wlArr[i]; curWD = wdArr[i]; curWC = wcArr[i];
                double x = data[j];
                for (int f = 0; f < 2; ++f)
                {
                    auto& u = *units[f];
                    if (! u.running) continue;
                    const auto& k = u.c[c][i];
                    const double y = runUnit (u, c, k, x);
                    x += k.on * (y - x);
                }
                data[j] = (float) x;
            }
        }

        if (os != nullptr)
        {
            // Alignement fractionnaire, puis retour a la frequence de l'hote
            int pos = alignPos;
            for (int c = 0; c < numCh; ++c)
            {
                float* data = work.getChannelPointer ((size_t) c);
                float* rb = alignBuf[c];
                pos = alignPos;
                for (int j = 0; j < len; ++j)
                {
                    rb[pos] = data[j];
                    const int base = pos - fracInt;
                    data[j] = (float) (lagr[0] * rb[base & 31] + lagr[1] * rb[(base - 1) & 31]
                                     + lagr[2] * rb[(base - 2) & 31] + lagr[3] * rb[(base - 3) & 31]);
                    pos = (pos + 1) & 31;
                }
            }
            alignPos = pos;
            os->processSamplesDown (block);
        }

        // 4. Sortie : compensation, anti-DC, limiteur, mix, output, bypass
        for (int i = 0; i < m; ++i)
        {
            const float mix = mixSm.getNextValue();
            const float outGain = outputSm.getNextValue();
            const float bp = bypassSm.getNextValue();
            for (int c = 0; c < numCh; ++c)
            {
                double y = (double) ch[c][off + i] * outComp[i];

                // Anti-DC 5 Hz dans les modes satures (Clean reste strictement lineaire)
                dcState[c] += dcCoef * (y - dcState[c]);
                y -= (1.0 - wcArr[i]) * dcState[c];

                const double ay = std::abs (y);
                if (ay > limitThreshold)
                    y = std::copysign (limitThreshold + (limitCeiling - limitThreshold)
                                                      * fastTanh ((ay - limitThreshold) / (limitCeiling - limitThreshold)), y);

                const float dry = dryOut.getReadPointer (c)[off + i];
                float out = ((float) y * mix + dry * (1.0f - mix)) * outGain;
                out = out * (1.0f - bp) + dry * bp;
                if (! std::isfinite (out))
                {
                    out = 0.0f;
                    corrupted = true;
                }
                ch[c][off + i] = out;
            }
        }
    }

    // 5. Analyseur : copie mono vers l'interface, sans verrou (on jette si plein)
    {
        const int toWrite = juce::jmin (n, analyzerFifo.getFreeSpace());
        if (toWrite > 0)
        {
            int s1, n1, s2, n2;
            analyzerFifo.prepareToWrite (toWrite, s1, n1, s2, n2);
            auto mono = [&] (int i) { return numCh > 1 ? 0.5f * (ch[0][i] + ch[1][i]) : ch[0][i]; };
            for (int i = 0; i < n1; ++i) analyzerBuf[(size_t) (s1 + i)] = mono (i);
            for (int i = 0; i < n2; ++i) analyzerBuf[(size_t) (s2 + i)] = mono (n1 + i);
            analyzerFifo.finishedWrite (n1 + n2);
        }
    }

    // Filet de securite : une valeur non finie -> on repart d'etats propres
    if (corrupted)
        clearStates();
}

int FilterProcessor::readAnalyzer (float* dest, int maxSamples) noexcept
{
    if (analyzerBuf.empty())
        return 0;
    const int num = juce::jmin (maxSamples, analyzerFifo.getNumReady());
    int s1, n1, s2, n2;
    analyzerFifo.prepareToRead (num, s1, n1, s2, n2);
    for (int i = 0; i < n1; ++i) dest[i] = analyzerBuf[(size_t) (s1 + i)];
    for (int i = 0; i < n2; ++i) dest[n1 + i] = analyzerBuf[(size_t) (s2 + i)];
    analyzerFifo.finishedRead (n1 + n2);
    return n1 + n2;
}

void FilterProcessor::clearStates() noexcept
{
    for (auto* u : { &hp, &lp })
    {
        for (auto& c : u->lad) for (auto& v : c) v = 0.0;
        for (auto& c : u->ic1) for (auto& v : c) v = 0.0;
        for (auto& c : u->ic2) for (auto& v : c) v = 0.0;
        u->running = false;
    }
    if (os2 != nullptr) os2->reset();
    if (os4 != nullptr) os4->reset();
    for (auto& b : dryRing) std::fill (b.begin(), b.end(), 0.0f);
    for (auto& b : alignBuf) std::fill (std::begin (b), std::end (b), 0.0f);
    dcState[0] = dcState[1] = 0.0;
}

//==============================================================================
FilterProcessor::Settings FilterProcessor::readSettings() const noexcept
{
    auto s = readRawSettings();
    const float k = intensity.load (std::memory_order_relaxed);
    if (k < 0.9999f)
        applyIntensity (s, k);
    if (zeroLatency.load (std::memory_order_relaxed))
        s.oversampling = Oversampling::x1;
    return s;
}

void FilterProcessor::applyIntensity (Settings& s, float k) noexcept
{
    k = juce::jlimit (0.0f, 1.0f, k);
    s.hpFreq = 10.0f * std::pow (juce::jmax (10.0f, s.hpFreq) / 10.0f, k);
    s.lpFreq = 22000.0f * std::pow (juce::jmax (20.0f, s.lpFreq) / 22000.0f, k);
    s.hpRes *= k; s.lpRes *= k;
    s.hpSlope = 6.0f + (s.hpSlope - 6.0f) * k;
    s.lpSlope = 6.0f + (s.lpSlope - 6.0f) * k;
    s.drive *= k; s.drift *= k;
    if (k < 0.001f)
        s.bypass = true;
}

} // namespace ccb
