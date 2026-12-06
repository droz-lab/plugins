#include "CrushProcessor.h"
#include "util/ParamSource.h"

namespace ccb
{

using APVTS = juce::AudioProcessorValueTreeState;

//==============================================================================
// Constantes du modele (reglees a l'oreille, a ajuster ici)
//==============================================================================
namespace
{
    constexpr float smoothingSeconds  = 0.04f;    // lissage des potards
    constexpr float padSmoothing      = 0.05f;    // lissage Bits / Rate (pad, automation)
    constexpr float modeFadeSeconds   = 0.03f;    // crossfade lors d'un changement de mode
    constexpr float bypassSeconds     = 0.02f;
    constexpr float aaCutoffRatio     = 0.45f;    // passe-bas a 0,45 x rate (juste sous la nouvelle Nyquist)
    constexpr float aliasOctaves      = 3.0f;     // Alias ouvre les filtres jusqu'a 3 octaves au-dessus
    constexpr float samplerDriveDb    = 4.0f;     // entree plus chaude en mode Sampler
    constexpr float samplerQBoost     = 0.6f;     // resonance de la reconstruction Sampler
    constexpr float samplerCutoff     = 0.85f;    // reconstruction Sampler un peu plus sombre
    constexpr float samplerPostMin    = 0.45f;    // le Sampler garde un peu de sa reconstruction, meme a Alias 100 %
    constexpr float wanderBitsRadius  = 5.0f;     // en bits, a Wander 100 %
    constexpr float wanderRateOctaves = 1.5f;     // en octaves, a Wander 100 %
    constexpr float wanderPeriodBits  = 2.6f;     // secondes entre deux cibles de derive
    constexpr float wanderPeriodRate  = 3.4f;
    constexpr float jitterPeriod      = 0.45f;    // variation max de la periode d'horloge (fraction)
    constexpr float jitterClockDrift  = 0.025f;   // derive lente de l'horloge
    constexpr float jitterBitsDrift   = 0.06f;    // instabilite du pas de quantification
    constexpr float jitterOffsetLsb   = 0.35f;    // instabilite du seuil (en pas de quantification)
    constexpr float spreadOctaves     = 0.12f;    // ecart de rate L / R a Spread 100 %
    constexpr float levelSeconds      = 0.25f;    // compensation de niveau : constante de mesure
    constexpr float levelMaxGain      = 4.0f;     // +/- 12 dB au plus
    constexpr float levelSilence      = 1.0e-8f;  // -80 dB : en dessous, on garde le gain
    constexpr float gateFloorDb       = -80.0f;   // Gate 0 %  -> seuil -80 dB (quasi inactif)
    constexpr float gateRangeDb       = 50.0f;    // Gate 100 % -> seuil -30 dB
    constexpr float gateAttackSec     = 0.001f;
    constexpr float gateReleaseSec    = 0.06f;
    constexpr float gateHoldSec       = 0.05f;    // decroissance de l'enveloppe de detection
    constexpr float muLaw             = 255.0f;
    constexpr float dcBlockHz         = 3.0f;

    // Q des deux etages d'un Butterworth 4 poles
    constexpr float q1 = 0.5412f, q2 = 1.3066f;

    inline float dbToGain (float db) noexcept { return std::exp (db * 0.11512925f); }
    inline float smooth01 (float t) noexcept { t = juce::jlimit (0.0f, 1.0f, t); return t * t * (3.0f - 2.0f * t); }

    /** Nombre de niveaux N = 2^bits (continu). Quantification "mid-rise" : niveaux
        (k + 0,5) / (N/2), symetriques, exactement N niveaux pour des bits entiers ;
        1 bit = signe (onde carree). Le silence numerique reste exactement nul. */
    inline float halfLevels (float bits) noexcept
    {
        return 0.5f * std::exp2 (juce::jlimit (CrushProcessor::minBits, CrushProcessor::maxBits, bits));
    }

    constexpr float silenceFloor = 1.0e-7f;   // -140 dB : en dessous, zero exact

    inline float quantizeM (float x, float H, float kmax, float dither, float offset) noexcept
    {
        if (std::abs (x) < silenceFloor)
            return 0.0f;
        float k = std::floor (x * H + dither + offset);
        k = juce::jlimit (-kmax - 1.0f, kmax, k);
        return (k + 0.5f) / H;
    }

    /** Plus grand indice k tel que (k + 0,5) / H <= 1. */
    inline float kmaxFor (float H) noexcept { return juce::jmax (0.0f, std::floor (H - 0.5f)); }

    inline float muCompress (float x) noexcept
    {
        const float a = juce::jmin (1.0f, std::abs (x));
        const float c = std::log1p (muLaw * a) * (1.0f / 5.5451774f);   // ln(256)
        return x < 0.0f ? -c : c;
    }

    inline float muExpand (float c) noexcept
    {
        const float a = (std::exp (std::abs (c) * 5.5451774f) - 1.0f) * (1.0f / muLaw);
        return c < 0.0f ? -a : a;
    }

    juce::String rateText (float hz)
    {
        if (hz >= 1000.0f)
            return juce::String (hz / 1000.0f, hz >= 100000.0f ? 0 : 1) + " kHz";
        return juce::String (juce::roundToInt (hz)) + " Hz";
    }

    float parseRate (const juce::String& text)
    {
        auto t = text.trim().toLowerCase().removeCharacters (" ");
        const bool k = t.containsChar ('k');
        float v = t.retainCharacters ("0123456789.,-").replaceCharacter (',', '.').getFloatValue();
        if (k || (v > 0.0f && v < 193.0f && ! t.contains ("hz")))
            v *= 1000.0f;   // "11.2k", "11.2 kHz" ou simplement "11.2"
        return v;
    }

    float parseNumber (const juce::String& text)
    {
        return text.retainCharacters ("0123456789.,-").replaceCharacter (',', '.').getFloatValue();
    }
}

//==============================================================================
float CrushProcessor::quantizeLinear (float x, float bits, float dither, float offset) noexcept
{
    const float H = halfLevels (bits);
    return quantizeM (x, H, kmaxFor (H), dither, offset);
}

float CrushProcessor::quantizeMuLaw (float x, float bits, float dither, float offset) noexcept
{
    const float H = halfLevels (bits);
    return muExpand (quantizeM (muCompress (x), H, kmaxFor (H), dither, offset));
}

float CrushProcessor::softClip (float x) noexcept
{
    constexpr float knee = 0.7f, room = 1.0f - knee;
    const float a = std::abs (x);
    if (a <= knee)
        return x;
    const float y = knee + room * std::tanh ((a - knee) / room);
    return x < 0.0f ? -y : y;
}

float CrushProcessor::Drift::advance (float dt, float period) noexcept
{
    t += dt / juce::jmax (0.01f, period);
    while (t >= 1.0f)
    {
        t -= 1.0f;
        from = to;
        to = rng.bi();
    }
    value = from + (to - from) * smooth01 (t);
    return value;
}

//==============================================================================
CrushProcessor::CrushProcessor()
    : scopeIn ((size_t) scopeCapacity, 0.0f), scopeOut ((size_t) scopeCapacity, 0.0f)
{
    current = manual;
}

void CrushProcessor::addParameters (APVTS::ParameterLayout& layout)
{
    using namespace juce;
    const auto pct = AudioParameterFloatAttributes().withLabel ("%")
                         .withStringFromValueFunction ([] (float v, int) { return String (v, 0) + " %"; })
                         .withValueFromStringFunction ([] (const String& t) { return parseNumber (t); });
    const auto db = AudioParameterFloatAttributes().withLabel ("dB")
                        .withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; })
                        .withValueFromStringFunction ([] (const String& t) { return parseNumber (t); });

    // Rate : echelle logarithmique exacte (chaque octave occupe la meme course).
    NormalisableRange<float> rateRange (minRateHz, maxRateHz,
        [] (float lo, float hi, float t) { return lo * std::pow (hi / lo, t); },
        [] (float lo, float hi, float v) { return std::log (v / lo) / std::log (hi / lo); },
        [] (float lo, float hi, float v) { return jlimit (lo, hi, v); });

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::bits, 1 }, "Bits",
        NormalisableRange<float> (minBits, maxBits, 0.01f), 12.0f,
        AudioParameterFloatAttributes().withLabel ("bit")
            .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " bit"; })
            .withValueFromStringFunction ([] (const String& t) { return parseNumber (t); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::rate, 1 }, "Rate", rateRange, 22000.0f,
        AudioParameterFloatAttributes().withLabel ("Hz")
            .withStringFromValueFunction ([] (float v, int) { return rateText (v); })
            .withValueFromStringFunction ([] (const String& t) { return parseRate (t); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::drive, 1 }, "Drive",
        NormalisableRange<float> (0.0f, maxDriveDb, 0.01f), 0.0f, db));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::alias, 1 }, "Alias",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::jitter, 1 }, "Jitter",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::wander, 1 }, "Wander",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::mode, 1 }, "Mode",
        StringArray { "Linear", String::fromUTF8 ("\xc2\xb5-law"), "Sampler" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::mix, 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::spread, 1 }, "Spread",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::dither, 1 }, "Dither", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::gate, 1 }, "Gate",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::output, 1 }, "Output",
        NormalisableRange<float> (minOutputDb, maxOutputDb, 0.01f), 0.0f, db));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::bypass, 1 }, "Bypass", false));
}

void CrushProcessor::addRandomRanges (Randomizer& r)
{
    // Plage normale, puis plage elargie atteinte quand Amount est eleve.
    r.add (IDs::bits,      6.0f,    14.0f,   2.0f,    14.0f);
    r.add (IDs::rate,   4000.0f, 22000.0f, 500.0f, 22000.0f);
    r.setLogarithmic (IDs::rate);
    r.add (IDs::drive,     0.0f,     9.0f,   0.0f,    18.0f);
    r.add (IDs::alias,    15.0f,    85.0f,   0.0f,   100.0f);
    r.add (IDs::jitter,    0.0f,    30.0f,   0.0f,    70.0f);
    r.add (IDs::wander,    0.0f,    35.0f,   0.0f,    70.0f);
    r.add (IDs::mode,      0.0f,     2.0f);   // change avec un fondu, sans clic
    r.add (IDs::mix,      70.0f,   100.0f,  50.0f,   100.0f);
    r.add (IDs::spread,    0.0f,    50.0f,   0.0f,   100.0f);
    r.add (IDs::dither,    0.0f,     1.0f);
    // Jamais : output, bypass, gate.
}

void CrushProcessor::attach (APVTS& state)
{
    params.bits   = ccb::rawParam (state, IDs::bits);
    params.rate   = ccb::rawParam (state, IDs::rate);
    params.drive  = ccb::rawParam (state, IDs::drive);
    params.alias  = ccb::rawParam (state, IDs::alias);
    params.jitter = ccb::rawParam (state, IDs::jitter);
    params.wander = ccb::rawParam (state, IDs::wander);
    params.mode   = ccb::rawParam (state, IDs::mode);
    params.mix    = ccb::rawParam (state, IDs::mix);
    params.spread = ccb::rawParam (state, IDs::spread);
    params.dither = ccb::rawParam (state, IDs::dither);
    params.gate   = ccb::rawParam (state, IDs::gate);
    params.output = ccb::rawParam (state, IDs::output);
    params.bypass = ccb::rawParam (state, IDs::bypass);
    isAttached = params.bits != nullptr && params.rate != nullptr && params.drive != nullptr && params.alias != nullptr
              && params.jitter != nullptr && params.wander != nullptr && params.mode != nullptr && params.mix != nullptr
              && params.spread != nullptr && params.dither != nullptr && params.gate != nullptr
              && params.output != nullptr && params.bypass != nullptr;
    jassert (isAttached);
}

CrushProcessor::Settings CrushProcessor::readRawSettings() const noexcept
{
    if (! isAttached)
        return manual;

    Settings s;
    s.bits     = params.bits->load();
    s.rateHz   = params.rate->load();
    s.driveDb  = params.drive->load();
    s.alias    = params.alias->load() * 0.01f;
    s.jitter   = params.jitter->load() * 0.01f;
    s.wander   = params.wander->load() * 0.01f;
    s.mode     = static_cast<Mode> (juce::jlimit (0, 2, (int) params.mode->load()));
    s.mix      = params.mix->load() * 0.01f;
    s.spread   = params.spread->load() * 0.01f;
    s.dither   = params.dither->load() > 0.5f;
    s.gate     = params.gate->load() * 0.01f;
    s.outputDb = params.output->load();
    s.bypass   = params.bypass->load() > 0.5f;
    return s;
}

void CrushProcessor::setTargets (const Settings& s, bool immediate) noexcept
{
    auto set = [immediate] (Smoother& sm, float v)
    {
        if (immediate) sm.setCurrentAndTargetValue (v);
        else           sm.setTargetValue (v);
    };
    set (bitsSm,    juce::jlimit (minBits, maxBits, s.bits));
    set (logRateSm, std::log (juce::jlimit (minRateHz, maxRateHz, s.rateHz)));
    set (driveSm,   juce::jlimit (0.0f, maxDriveDb, s.driveDb));
    set (aliasSm,   juce::jlimit (0.0f, 1.0f, s.alias));
    set (jitterSm,  juce::jlimit (0.0f, 1.0f, s.jitter));
    set (wanderSm,  juce::jlimit (0.0f, 1.0f, s.wander));
    set (mixSm,     juce::jlimit (0.0f, 1.0f, s.mix));
    set (spreadSm,  juce::jlimit (0.0f, 1.0f, s.spread));
    set (ditherSm,  s.dither ? 1.0f : 0.0f);
    set (gateSm,    juce::jlimit (0.0f, 1.0f, s.gate));
    set (outputSm,  dbToGain (juce::jlimit (minOutputDb, maxOutputDb, s.outputDb)));
    set (bypassSm,  s.bypass ? 1.0f : 0.0f);
    set (muSm,      s.mode == Mode::muLaw ? 1.0f : 0.0f);
    set (samplerSm, s.mode == Mode::sampler ? 1.0f : 0.0f);
}

//==============================================================================
void CrushProcessor::prepare (double newSampleRate, int)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    fs = (float) sampleRate;
    hostRate.store (fs, std::memory_order_relaxed);

    for (auto* sm : { &driveSm, &aliasSm, &jitterSm, &wanderSm, &mixSm, &spreadSm, &ditherSm, &gateSm, &outputSm })
        sm->reset (sampleRate, smoothingSeconds);
    bitsSm.reset (sampleRate, padSmoothing);
    logRateSm.reset (sampleRate, padSmoothing);
    bypassSm.reset (sampleRate, bypassSeconds);
    muSm.reset (sampleRate, modeFadeSeconds);
    samplerSm.reset (sampleRate, modeFadeSeconds);

    reset();
}

void CrushProcessor::reset()
{
    current = readSettings();
    setTargets (current, true);

    for (int c = 0; c < 2; ++c)
    {
        auto& k = ch[c];
        for (auto& f : k.aa)  f.reset();
        for (auto& f : k.rec) f.reset();
        k.phase = c == 0 ? 1.0 : 1.0 - 0.5 * (double) juce::jlimit (0.0f, 1.0f, current.spread);
        k.threshold = 1.0;
        k.held = 0.0f;
        k.rng.seed (0x51ED270Bu + 0x2545F491u * (uint32_t) c);
        k.commonRng.seed (0xC0FFEE11u);
        k.gateEnv = 0.0f;
        k.gateGain = 1.0f;
        k.dc = k.dc1 = 0.0f;
    }
    wanderBits.reset (0x1234567u);
    wanderRate.reset (0x7654321u);
    clockDrift.reset (0xBADC0DEu);
    quantDrift.reset (0xFACADEu);

    msDry = msWet = 0.0f;
    autoGain = 1.0f;
    lastEffBits = current.bits;
    lastEffRate = juce::jlimit (minRateHz, fs, current.rateHz);
    effBits.store (lastEffBits, std::memory_order_relaxed);
    effRate.store (lastEffRate, std::memory_order_relaxed);
}

//==============================================================================
void CrushProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = buffer.getNumChannels();
    const int total = buffer.getNumSamples();
    if (numCh == 0 || total == 0)
        return;

    current = readSettings();
    setTargets (current, false);

    float* L = buffer.getWritePointer (0);
    float* R = numCh > 1 ? buffer.getWritePointer (1) : nullptr;
    float monoR[subBlock];

    for (int start = 0; start < total; start += subBlock)
    {
        const int n = juce::jmin (subBlock, total - start);
        float* r = R != nullptr ? R + start : monoR;
        if (R == nullptr)
            std::copy (L + start, L + start + n, monoR);
        processChunk (L + start, r, n);
    }
}

void CrushProcessor::processChunk (float* L, float* R, int n) noexcept
{
    float* io[2] = { L, R };
    std::copy (L, L + n, dryL);
    std::copy (R, R + n, dryR);
    const float* dry[2] = { dryL, dryR };

    // --- Reglages lents : une valeur par sous-bloc (32 echantillons) -----------
    const float driveStart = dbToGain (driveSm.getCurrentValue() + samplerDriveDb * samplerSm.getCurrentValue());
    const float mixStart = mixSm.getCurrentValue(), outStart = outputSm.getCurrentValue(), bypStart = bypassSm.getCurrentValue();
    const float smpStart = samplerSm.getCurrentValue();

    const float bits   = bitsSm.skip (n);
    const float rate   = std::exp (logRateSm.skip (n));
    const float alias  = aliasSm.skip (n);
    const float jitter = jitterSm.skip (n);
    const float wander = wanderSm.skip (n);
    const float spread = spreadSm.skip (n);
    const float dith   = ditherSm.skip (n);
    const float gate   = gateSm.skip (n);
    const float mu     = muSm.skip (n);
    const float smp    = samplerSm.skip (n);
    const float mixEnd = mixSm.skip (n), outEnd = outputSm.skip (n), bypEnd = bypassSm.skip (n);
    const float driveEnd = dbToGain (driveSm.skip (n) + samplerDriveDb * smp);
    const float invN = 1.0f / (float) n;
    const float dt = (float) n / fs;

    // --- Wander : le point Bits / Rate derive lentement autour du reglage ------
    const float wb = wanderBits.advance (dt, wanderPeriodBits);
    const float wr = wanderRate.advance (dt, wanderPeriodRate);
    const float effB = juce::jlimit (minBits, maxBits, bits + wander * wanderBitsRadius * wb);
    const float effR = juce::jlimit (minRateHz, fs, rate * std::exp2 (wander * wanderRateOctaves * wr));
    lastEffBits = effB;
    lastEffRate = effR;
    effBits.store (effB, std::memory_order_relaxed);
    effRate.store (effR, std::memory_order_relaxed);

    // --- Jitter : derive lente de l'horloge et du pas de quantification ---------
    const float cd = clockDrift.advance (dt, 0.35f);
    const float qd = quantDrift.advance (dt, 0.22f);
    const float M = halfLevels (effB * (1.0f + jitter * jitterBitsDrift * qd));
    const float kmax = kmaxFor (M);

    // --- Filtres (par canal : Spread decale le rate L / R) ---------------------
    const float nyq = 0.46f * fs;
    const float aliasCube = alias * alias * alias;
    struct Coefs { double inc; float gAA, gRec, wAA, wRec, k2Rec; } cf[2];
    for (int c = 0; c < 2; ++c)
    {
        const float side = c == 0 ? -1.0f : 1.0f;
        const float rc = juce::jlimit (minRateHz, fs, effR * std::exp2 (side * spread * spreadOctaves)
                                                          * (1.0f + jitter * jitterClockDrift * cd));
        // Proche de la frequence de l'hote, plus rien a filtrer : les filtres s'effacent.
        const float rateFade = juce::jlimit (0.0f, 1.0f, (fs - rc) / (0.1f * fs));
        const float fc = juce::jmin (nyq, aaCutoffRatio * rc * std::exp2 (aliasOctaves * alias));
        const float fcRec = juce::jmin (nyq, fc * (1.0f - (1.0f - samplerCutoff) * smp));
        auto& k = cf[c];
        k.inc   = juce::jmin (1.0, (double) rc / (double) fs);
        k.gAA   = std::tan (juce::MathConstants<float>::pi * fc / fs);
        k.gRec  = std::tan (juce::MathConstants<float>::pi * fcRec / fs);
        k.wAA   = (1.0f - aliasCube) * rateFade;
        k.wRec  = juce::jmax (k.wAA, samplerPostMin * smp * rateFade);
        k.k2Rec = 1.0f / (q2 + samplerQBoost * smp);
    }
    const float k1 = 1.0f / q1, k2 = 1.0f / q2;

    // --- Gate : seuil et constantes --------------------------------------------
    const float gateAmt = juce::jlimit (0.0f, 1.0f, gate * 50.0f);
    const float gateThr = dbToGain (gateFloorDb + gateRangeDb * gate);
    const float gateAtt = 1.0f - std::exp (-1.0f / (gateAttackSec * fs));
    const float gateRel = 1.0f - std::exp (-1.0f / (gateReleaseSec * fs));
    const float envRel  = std::exp (-1.0f / (gateHoldSec * fs));
    const float dcCoef  = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * dcBlockHz / fs);

    float wet[2][subBlock];
    float sumDry = 0.0f, sumWet = 0.0f;

    for (int c = 0; c < 2; ++c)
    {
        auto& k = ch[c];
        const auto& f = cf[c];
        const float* in = dry[c];
        float* w = wet[c];

        for (int i = 0; i < n; ++i)
        {
            const float t = (float) i * invN;
            // Drive : gain + soft-clip (Sampler : saturation plus ronde et plus chaude)
            float x = in[i] * (driveStart + (driveEnd - driveStart) * t);
            const float s = smpStart + (smp - smpStart) * t;
            const float lin = softClip (x);
            x = s > 0.0f ? lin + s * (std::tanh (x) - lin) : lin;

            // Anti-repliement (dose par Alias)
            const float aa = k.aa[1].lowPass (k.aa[0].lowPass (x, f.gAA, k1), f.gAA, k2);
            const float xa = x + f.wAA * (aa - x);

            // Echantillonneur-bloqueur : horloge fractionnaire continue (+ Jitter)
            k.phase += f.inc;
            if (k.phase >= k.threshold)
            {
                k.phase -= k.threshold;
                // Hasard commun (meme graine pour L et R : sans Spread, les deux horloges
                // restent identiques) melange a un hasard propre au canal selon Spread.
                auto draw = [&k, spread] { const float cm = k.commonRng.bi(); return cm + spread * (k.rng.bi() - cm); };
                k.threshold = 1.0 + (double) (jitter * jitterPeriod * draw());
                const float d = dith > 0.0f ? dith * 0.5f * (draw() - draw()) : 0.0f;   // TPDF, +/- 1 pas
                const float o = jitter > 0.0f ? jitter * jitterOffsetLsb * draw() : 0.0f;
                const float ql = quantizeM (xa, M, kmax, d, o);
                k.held = mu > 0.0f ? ql + mu * (muExpand (quantizeM (muCompress (xa), M, kmax, d, o)) - ql) : ql;
            }
            // Reconstruction (dosee par Alias, resonante en mode Sampler)
            const float y = k.held;
            const float rec = k.rec[1].lowPass (k.rec[0].lowPass (y, f.gRec, k1), f.gRec, f.k2Rec);
            float wv = y + f.wRec * (rec - y);

            // Anti-DC : retire seulement la composante continue AJOUTEE par le crush
            // (celle de l'ecart sortie - entree) ; le signal propre n'est pas touche.
            if (current.levelCompensation)
            {
                k.dc1 += dcCoef * ((wv - x) - k.dc1);
                k.dc  += dcCoef * (k.dc1 - k.dc);   // 2 poles : correction tres lisse
                wv -= k.dc;
            }
            w[i] = wv;
        }
    }

    // --- Gate (detection sur l'entree, lie en stereo) --------------------------
    for (int i = 0; i < n; ++i)
    {
        const float e = juce::jmax (std::abs (dryL[i]), std::abs (dryR[i]));
        auto& g = ch[0];
        g.gateEnv = e > g.gateEnv ? e : g.gateEnv * envRel;
        const float target = juce::jlimit (0.0f, 1.0f, (g.gateEnv / gateThr - 0.5f) * 2.0f);
        g.gateGain += (target > g.gateGain ? gateAtt : gateRel) * (target - g.gateGain);

        sumDry += 0.5f * (dryL[i] * dryL[i] + dryR[i] * dryR[i]);
        sumWet += 0.5f * (wet[0][i] * wet[0][i] + wet[1][i] * wet[1][i]);

        const float gg = 1.0f + gateAmt * (g.gateGain - 1.0f);
        wet[0][i] *= gg;
        wet[1][i] *= gg;
    }

    // --- Compensation automatique de niveau ------------------------------------
    float gainStart = autoGain, gainEnd = autoGain;
    if (current.levelCompensation)
    {
        const float a = 1.0f - std::exp (-dt / levelSeconds);
        msDry += a * (sumDry * invN - msDry);
        msWet += a * (sumWet * invN - msWet);
        if (msDry > levelSilence)
        {
            const float target = juce::jlimit (1.0f / levelMaxGain, levelMaxGain,
                                               std::sqrt ((msDry + 1.0e-12f) / (msWet + 1.0e-12f)));
            gainEnd = autoGain + a * (target - autoGain);
        }
        autoGain = gainEnd;
    }
    else
    {
        gainStart = gainEnd = autoGain = 1.0f;
    }

    // --- Mix, Output, Bypass ----------------------------------------------------
    for (int c = 0; c < 2; ++c)
    {
        float* o = io[c];
        const float* d = dry[c];
        const float* w = wet[c];
        for (int i = 0; i < n; ++i)
        {
            const float t = (float) i * invN;
            const float g = gainStart + (gainEnd - gainStart) * t;
            const float m = mixStart + (mixEnd - mixStart) * t;
            const float out = outStart + (outEnd - outStart) * t;
            const float b = bypStart + (bypEnd - bypStart) * t;
            float y = (d[i] + m * (w[i] * g - d[i])) * out;
            y = y + b * (d[i] - y);
            o[i] = std::isfinite (y) ? y : 0.0f;
        }
    }

    pushScope (dryL, dryR, io[0], io[1], n);
}

//==============================================================================
void CrushProcessor::pushScope (const float* inL, const float* inR, const float* outL, const float* outR, int n) noexcept
{
    if (scopeFifo.getFreeSpace() < n)
        return;   // l'interface ne lit pas (fermee) : on n'ecrit plus, sans bloquer
    int s1, n1, s2, n2;
    scopeFifo.prepareToWrite (n, s1, n1, s2, n2);
    for (int i = 0; i < n1; ++i)
    {
        scopeIn [(size_t) (s1 + i)] = 0.5f * (inL[i] + inR[i]);
        scopeOut[(size_t) (s1 + i)] = 0.5f * (outL[i] + outR[i]);
    }
    for (int i = 0; i < n2; ++i)
    {
        scopeIn [(size_t) (s2 + i)] = 0.5f * (inL[n1 + i] + inR[n1 + i]);
        scopeOut[(size_t) (s2 + i)] = 0.5f * (outL[n1 + i] + outR[n1 + i]);
    }
    scopeFifo.finishedWrite (n1 + n2);
}

int CrushProcessor::readScope (float* in, float* out, int maxSamples) noexcept
{
    const int n = juce::jmin (maxSamples, scopeFifo.getNumReady());
    if (n <= 0)
        return 0;
    int s1, n1, s2, n2;
    scopeFifo.prepareToRead (n, s1, n1, s2, n2);
    std::copy (scopeIn.begin()  + s1, scopeIn.begin()  + s1 + n1, in);
    std::copy (scopeOut.begin() + s1, scopeOut.begin() + s1 + n1, out);
    std::copy (scopeIn.begin()  + s2, scopeIn.begin()  + s2 + n2, in + n1);
    std::copy (scopeOut.begin() + s2, scopeOut.begin() + s2 + n2, out + n1);
    scopeFifo.finishedRead (n1 + n2);
    return n1 + n2;
}

//==============================================================================
CrushProcessor::Settings CrushProcessor::readSettings() const noexcept
{
    auto s = readRawSettings();
    const float k = intensity.load (std::memory_order_relaxed);
    if (k < 0.9999f)
        applyIntensity (s, k);
    return s;
}

void CrushProcessor::applyIntensity (Settings& s, float k) noexcept
{
    k = juce::jlimit (0.0f, 1.0f, k);
    s.bits = 24.0f - (24.0f - s.bits) * k;
    s.rateHz = s.rateHz * std::pow (192000.0f / juce::jmax (200.0f, s.rateHz), 1.0f - k);
    s.driveDb *= k; s.jitter *= k; s.wander *= k; s.gate *= k;
    if (k < 0.001f)
        s.bypass = true;
}

} // namespace ccb
