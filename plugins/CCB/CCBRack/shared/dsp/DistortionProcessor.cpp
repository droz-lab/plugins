#include "DistortionProcessor.h"
#include "util/ParamSource.h"

namespace ccb
{

using APVTS = juce::AudioProcessorValueTreeState;
using detail::dbToGain;

//==============================================================================
// Constantes du modele (reglees a l'oreille, a ajuster ici)
//==============================================================================
namespace
{
    constexpr float smoothingSeconds = 0.03f;    // lissage des potards : 30 ms
    constexpr float bypassSeconds    = 0.02f;
    constexpr float modeFadeSeconds  = 0.015f;   // fondu entre deux modes : 15 ms
    constexpr float driveMaxDb       = 36.0f;    // drive 100 % : +36 dB
    constexpr float biasMaxOffset    = 0.6f;     // decalage DC max avant la courbe
    constexpr float autoGainRefAmp   = 0.25f;    // sinus de reference : -12 dBFS crete
    constexpr int   autoGainPoints   = 192;      // points de la periode de reference
    constexpr float tiltMaxDb        = 6.0f;
    constexpr double tiltPivotHz     = 1000.0;
    constexpr double dcBlockHz       = 10.0;
    constexpr double tightQ          = 0.707;    // Butterworth, 12 dB/oct
    constexpr double lowpassQ        = 0.6;      // un peu sous Butterworth : coude doux
    constexpr float dsRateMax        = 32000.0f; // Downsample juste allume
    constexpr float dsRateMin        = 4000.0f;  // Downsample a fond
    constexpr double controlRateHz   = 3000.0;   // recalcul des filtres et de l'auto gain
    constexpr float foldRange        = 8.0f;     // excursion max du wavefolder
    constexpr float lowpassFadeHz    = 2000.0f;  // en haut de course, le passe-bas s'efface

    inline float lerp (float a, float b, float t) noexcept { return a + (b - a) * t; }

    // Ecretages doux de durete croissante : x / (1 + |x|^n)^(1/n), pente 1 en 0, plafond 1.
    inline float clip4 (float x) noexcept { const float x2 = x * x; return x / std::sqrt (std::sqrt (1.0f + x2 * x2)); }
    inline float clip8 (float x) noexcept { const float x2 = x * x, x4 = x2 * x2;
                                            return x / std::sqrt (std::sqrt (std::sqrt (1.0f + x4 * x4))); }

    // Ecretage cubique : pente 1 en 0, atteint 1 en x = 1.5 avec une pente nulle.
    inline float cubicClip (float x) noexcept
    {
        if (x >=  1.5f) return  1.0f;
        if (x <= -1.5f) return -1.0f;
        return x - (4.0f / 27.0f) * x * x * x;
    }

    // Repliement triangulaire : identite sur [-1, 1], puis le signal se replie.
    inline float triFold (float x) noexcept
    {
        float t = std::fmod (x + 1.0f, 4.0f);
        if (t < 0.0f) t += 4.0f;
        return 1.0f - std::abs (t - 2.0f);
    }
}

//==============================================================================
// Parametres
//==============================================================================
float DistortionProcessor::downsampleToRate (float amount) noexcept
{
    const float a = juce::jlimit (0.0f, 1.0f, amount);
    return dsRateMax * std::pow (dsRateMin / dsRateMax, a);
}

void DistortionProcessor::addParameters (APVTS::ParameterLayout& layout)
{
    using namespace juce;
    const auto pct = AudioParameterFloatAttributes()
                         .withStringFromValueFunction ([] (float v, int) { return String (v, 0) + " %"; });

    auto hz = [] (float v, int)
    {
        return v >= 1000.0f ? String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz"
                            : String (v, 0) + " Hz";
    };

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::drive, 1 }, "Drive",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f, pct));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::mode, 1 }, "Mode",
                                                        modeNames(), (int) Mode::tube));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::character, 1 }, "Character",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::bias, 1 }, "Bias",
                                                       NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f,
                                                       AudioParameterFloatAttributes().withStringFromValueFunction (
                                                           [] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 0); })));

    NormalisableRange<float> tightRange (20.0f, 500.0f, 0.1f);
    tightRange.setSkewForCentre (100.0f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::tight, 1 }, "Tight",
                                                       tightRange, 20.0f,
                                                       AudioParameterFloatAttributes()
                                                           .withStringFromValueFunction (hz)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::downsample, 1 }, "Downsample",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
                                                       AudioParameterFloatAttributes().withStringFromValueFunction (
                                                           [hz] (float v, int n)
                                                           {
                                                               return v < 0.05f ? String ("Off")
                                                                                : hz (downsampleToRate (v * 0.01f), n);
                                                           })));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::tone, 1 }, "Tone",
                                                       NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f,
                                                       AudioParameterFloatAttributes().withStringFromValueFunction (
                                                           [] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 0); })));

    NormalisableRange<float> lpRange (2000.0f, 20000.0f, 1.0f);
    lpRange.setSkewForCentre (6300.0f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::lowpass, 1 }, "Lowpass",
                                                       lpRange, 20000.0f,
                                                       AudioParameterFloatAttributes()
                                                           .withStringFromValueFunction (hz)));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::autoGain, 1 }, "Auto Gain", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::oversampling, 1 }, "Oversampling",
                                                        oversamplingNames(), (int) Oversampling::x4));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::mix, 1 }, "Mix",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::output, 1 }, "Output",
                                                       NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                                                       AudioParameterFloatAttributes()
                                                           .withStringFromValueFunction (
                                                               [] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::bypass, 1 }, "Bypass", false));
}

void DistortionProcessor::addRandomRanges (Randomizer& r)
{
    // Drive : 10 a 70 %, toute la course (jusqu'a 100 %) seulement a Amount = 100 %.
    r.add (IDs::drive,       10.0f,    70.0f, true);
    r.add (IDs::mode,         0.0f,     4.0f);   // change avec un fondu, sans clic
    r.add (IDs::character,   10.0f,    90.0f);
    r.add (IDs::bias,       -40.0f,    40.0f);
    r.add (IDs::tight,       20.0f,   180.0f);
    r.add (IDs::downsample,   0.0f,    35.0f);
    r.add (IDs::tone,       -50.0f,    50.0f);
    r.add (IDs::lowpass,   6000.0f, 20000.0f);
    r.add (IDs::mix,         60.0f,   100.0f);
}

void DistortionProcessor::attach (APVTS& state)
{
    params.drive        = ccb::rawParam (state, IDs::drive);
    params.mode         = ccb::rawParam (state, IDs::mode);
    params.character    = ccb::rawParam (state, IDs::character);
    params.bias         = ccb::rawParam (state, IDs::bias);
    params.tight        = ccb::rawParam (state, IDs::tight);
    params.downsample   = ccb::rawParam (state, IDs::downsample);
    params.tone         = ccb::rawParam (state, IDs::tone);
    params.lowpass      = ccb::rawParam (state, IDs::lowpass);
    params.autoGain     = ccb::rawParam (state, IDs::autoGain);
    params.oversampling = ccb::rawParam (state, IDs::oversampling);
    params.mix          = ccb::rawParam (state, IDs::mix);
    params.output       = ccb::rawParam (state, IDs::output);
    params.bypass       = ccb::rawParam (state, IDs::bypass);
    isAttached = true;
}

DistortionProcessor::Settings DistortionProcessor::readRawSettings() const noexcept
{
    if (! isAttached)
        return manual;

    Settings s;
    s.drive        = params.drive->load() * 0.01f;
    s.mode         = static_cast<Mode> (juce::jlimit (0, numModes - 1, (int) params.mode->load()));
    s.character    = params.character->load() * 0.01f;
    s.bias         = params.bias->load() * 0.01f;
    s.tightHz      = params.tight->load();
    s.downsample   = params.downsample->load() * 0.01f;
    s.tone         = params.tone->load() * 0.01f;
    s.lowpassHz    = params.lowpass->load();
    s.autoGain     = params.autoGain->load() > 0.5f;
    s.oversampling = static_cast<Oversampling> (juce::jlimit (0, 3, (int) params.oversampling->load()));
    s.mix          = params.mix->load() * 0.01f;
    s.outputDb     = params.output->load();
    s.bypass       = params.bypass->load() > 0.5f;
    return s;
}

//==============================================================================
// Courbes de transfert
//==============================================================================
float DistortionProcessor::driveToGain (float drive) noexcept
{
    return dbToGain (driveMaxDb * juce::jlimit (0.0f, 1.0f, drive));
}

float DistortionProcessor::biasToOffset (float bias) noexcept
{
    return biasMaxOffset * juce::jlimit (-1.0f, 1.0f, bias);
}

float DistortionProcessor::shape (Mode m, float c, float x) noexcept
{
    x = juce::jlimit (-1000.0f, 1000.0f, x); // garde-fou : aucune puissance ne deborde

    switch (m)
    {
        case Mode::soft:
            // tanh (rond) -> ecretage cubique (plus ferme)
            return lerp (std::tanh (x), cubicClip (x), c);

        case Mode::tube:
        {
            // Asymetrique : le haut s'ecrase tot (courbure exponentielle des le
            // premier dB), le bas reste souple bien plus loin. Courbures
            // differentes des deux cotes du zero : harmoniques paires dominantes
            // de la chaleur au crunch. Character durcit le coude du haut et
            // rapproche la limite du bas.
            if (x >= 0.0f)
                return 1.0f - std::exp (-(x + 0.6f * c * x * x * x));
            const float lim = 4.0f - 1.5f * c;
            return lim * std::tanh (x / lim);
        }

        case Mode::diode:
        {
            // Paire de diodes desequilibree : seuils differents en haut et en bas,
            // coude plus franc que Soft. Character durcit le coude.
            constexpr float tp = 1.0f, tn = 0.65f;
            const float t = x >= 0.0f ? tp : tn;
            const float u = x / t;
            return t * lerp (clip4 (u), clip8 (u), c);
        }

        case Mode::fuzz:
        {
            // Gros gain interne puis ecretage quasi carre, legerement asymetrique.
            const float v = x * (1.5f + 2.5f * c);
            constexpr float neg = 0.85f;
            const float soft = v >= 0.0f ? clip8 (v) : neg * clip8 (v / neg);
            const float hard = juce::jlimit (-neg, 1.0f, v);
            return lerp (soft, hard, c);
        }

        case Mode::fold:
        default:
        {
            // Repliement : sinus (doux, chantant) -> triangle (metallique).
            // L'excursion est bornee en douceur : au plus deux replis de chaque
            // cote, au-dela ce n'est plus que du bruit.
            const float u = foldRange * std::tanh (x / foldRange);
            return lerp (std::sin (u), triFold (u), c);
        }
    }
}

float DistortionProcessor::transfer (Mode m, float c, float driveGain, float offset, float x) noexcept
{
    return shape (m, c, driveGain * x + offset) - shape (m, c, offset);
}

float DistortionProcessor::autoGainFor (Mode m, float c, float driveGain, float offset) noexcept
{
    // Passe un sinus de reference dans la courbe, retire la composante continue
    // (le passe-haut anti-DC le fera aussi) et mesure le RMS restant.
    double sum = 0.0, sum2 = 0.0;
    const float rest = shape (m, c, offset);
    for (int k = 0; k < autoGainPoints; ++k)
    {
        const float x = autoGainRefAmp * std::sin (juce::MathConstants<float>::twoPi * ((float) k + 0.5f) / (float) autoGainPoints);
        const double y = shape (m, c, driveGain * x + offset) - rest;
        sum += y; sum2 += y * y;
    }
    const double mean = sum / autoGainPoints;
    const double rms = std::sqrt (juce::jmax (0.0, sum2 / autoGainPoints - mean * mean));
    if (rms < 1.0e-9)
        return 1.0f;
    const double target = autoGainRefAmp / std::sqrt (2.0);
    return (float) juce::jlimit (1.0 / 64.0, 16.0, target / rms);
}

float DistortionProcessor::CompCache::get (Mode m, float c, float g, float off) noexcept
{
    if (mode != (int) m || ! juce::exactlyEqual (character, c) || ! juce::exactlyEqual (gain, g)
        || ! juce::exactlyEqual (offset, off))
    {
        mode = (int) m; character = c; gain = g; offset = off;
        value = autoGainFor (m, c, g, off);
    }
    return value;
}

//==============================================================================
DistortionProcessor::DistortionProcessor() = default;
DistortionProcessor::~DistortionProcessor() = default;

int DistortionProcessor::latencyFor (Oversampling os) const noexcept
{
    const OS* o = os == Oversampling::x2 ? os2.get()
                : os == Oversampling::x4 ? os4.get()
                : os == Oversampling::x8 ? os8.get() : nullptr;
    return o != nullptr ? (int) std::lround (o->getLatencyInSamples()) : 0;
}

DistortionProcessor::OS* DistortionProcessor::activeOversampler() const noexcept
{
    switch (activeOS)
    {
        case Oversampling::x2: return os2.get();
        case Oversampling::x4: return os4.get();
        case Oversampling::x8: return os8.get();
        case Oversampling::x1:
        default:               return nullptr;
    }
}

void DistortionProcessor::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate;
    maxBlockSize = juce::jmax (1, maximumBlockSize);

    // Filtres FIR a phase lineaire : le signal sature reste en phase avec le
    // dry retarde, donc le Mix ne creuse pas de filtre en peigne.
    os2 = std::make_unique<OS> (2, 1, OS::filterHalfBandFIREquiripple, true, true);
    os4 = std::make_unique<OS> (2, 2, OS::filterHalfBandFIREquiripple, true, true);
    os8 = std::make_unique<OS> (2, 3, OS::filterHalfBandFIREquiripple, true, true);
    for (auto* o : { os2.get(), os4.get(), os8.get() })
        o->initProcessing ((size_t) maxBlockSize);

    const int maxLat = juce::jmax (latencyFor (Oversampling::x2), latencyFor (Oversampling::x4),
                                   latencyFor (Oversampling::x8));
    const int dryLen = detail::nextPow2 (maxLat + 2);
    for (auto& b : dryRing) b.assign ((size_t) dryLen, 0.0f);
    dryMask = dryLen - 1;

    dryOut.setSize (2, maxBlockSize);
    for (auto* v : { &offArr, &charArr, &fadeArr, &compCurArr, &compOldArr, &restCurArr, &restOldArr, &lpArr })
        v->assign ((size_t) maxBlockSize, 0.0f);

    for (auto* s : { &driveSm, &charSm, &biasSm, &tightSm, &dsSm, &toneSm, &lowpassSm,
                     &mixSm, &outputSm, &autoGainSm })
        s->reset (sampleRate, smoothingSeconds);
    bypassSm.reset (sampleRate, bypassSeconds);

    dcBlock.set (sampleRate, dcBlockHz, 0.707);
    tiltCoef = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * tiltPivotHz / sampleRate));
    controlInterval = juce::jmax (16, (int) std::lround (sampleRate / controlRateHz));
    modeFadeStep = 1.0f / juce::jmax (1.0f, modeFadeSeconds * (float) sampleRate);

    reset();
}

void DistortionProcessor::reset()
{
    const auto s = readSettings();

    clearStates();
    dryWrite = 0;
    shPhase = 1.0;
    controlCounter = 0;

    curMode = oldMode = s.mode;
    modeFade = 1.0f;
    cacheCur = {};
    cacheOld = {};

    applyOversampling (s.oversampling);
    setTargets (s, true);
    updateControl (true);
}

void DistortionProcessor::applyOversampling (Oversampling os) noexcept
{
    activeOS = os;
    if (auto* o = activeOversampler())
        o->reset();
    dryDelay = latencyFor (os);
    latency.store (dryDelay, std::memory_order_relaxed);
}

void DistortionProcessor::setTargets (const Settings& s, bool immediate) noexcept
{
    auto set = [immediate] (Smoother& sm, float v)
    {
        if (immediate) sm.setCurrentAndTargetValue (v);
        else           sm.setTargetValue (v);
    };

    set (driveSm,    juce::jlimit (0.0f, 1.0f, s.drive));
    set (charSm,     juce::jlimit (0.0f, 1.0f, s.character));
    set (biasSm,     juce::jlimit (-1.0f, 1.0f, s.bias));
    set (tightSm,    juce::jlimit (20.0f, 500.0f, s.tightHz));
    set (dsSm,       juce::jlimit (0.0f, 1.0f, s.downsample));
    set (toneSm,     juce::jlimit (-1.0f, 1.0f, s.tone));
    set (lowpassSm,  juce::jlimit (2000.0f, 20000.0f, s.lowpassHz));
    set (mixSm,      juce::jlimit (0.0f, 1.0f, s.mix));
    set (outputSm,   dbToGain (juce::jlimit (-60.0f, 24.0f, s.outputDb)));
    set (bypassSm,   s.bypass ? 1.0f : 0.0f);
    set (autoGainSm, s.autoGain ? 1.0f : 0.0f);
}

/** Rythme de controle : coefficients des filtres reglables et cibles de
    l'auto gain. Les compensations suivent une rampe lineaire jusqu'au tick suivant. */
void DistortionProcessor::updateControl (bool immediate) noexcept
{
    tightHP.set (sampleRate, tightSm.getCurrentValue(), tightQ);
    lowpassF.set (sampleRate, lowpassSm.getCurrentValue(), lowpassQ);

    const float g   = driveToGain (driveSm.getCurrentValue());
    const float c   = charSm.getCurrentValue();
    const float off = biasToOffset (biasSm.getCurrentValue());

    compCur = compCurTarget;
    compOld = compOldTarget;
    compCurTarget = cacheCur.get (curMode, c, g, off);
    compOldTarget = modeFade < 1.0f ? cacheOld.get (oldMode, c, g, off) : compCurTarget;

    if (immediate)
    {
        compCur = compCurTarget;
        compOld = compOldTarget;
    }
    compCurStep = (compCurTarget - compCur) / (float) controlInterval;
    compOldStep = (compOldTarget - compOld) / (float) controlInterval;
}

//==============================================================================
void DistortionProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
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

void DistortionProcessor::processChunk (float* const* ch, int numCh, int n) noexcept
{
    const auto s = readSettings();
    if (s.oversampling != activeOS)
        applyOversampling (s.oversampling);
    setTargets (s, false);

    // Changement de mode : on garde l'ancienne courbe le temps d'un fondu.
    // Si un fondu est deja en cours, le nouveau mode attend qu'il finisse.
    if (s.mode != curMode && modeFade >= 1.0f)
    {
        oldMode = curMode;
        curMode = s.mode;
        modeFade = 0.0f;
        cacheOld = cacheCur;
        compOld = compCur;
        compOldTarget = compCurTarget;
        compOldStep = compCurStep;
        // la nouvelle courbe part directement avec sa propre compensation
        compCur = compCurTarget = cacheCur.get (curMode, charSm.getCurrentValue(),
                                                driveToGain (driveSm.getCurrentValue()),
                                                biasToOffset (biasSm.getCurrentValue()));
        compCurStep = 0.0f;
    }
    const bool fading = modeFade < 1.0f;

    // 1. Copie du signal d'entree, retardee de la latence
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

    // 2. Valeurs par echantillon (rendu independant de la taille de bloc),
    //    Tight puis Drive
    float peak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        if (controlCounter <= 0)
        {
            controlCounter = controlInterval;
            updateControl (false);
        }
        --controlCounter;

        const auto ui = (size_t) i;
        const float g = driveToGain (driveSm.getNextValue());
        const float c = charSm.getNextValue();
        const float off = biasToOffset (biasSm.getNextValue());
        const float ag = autoGainSm.getNextValue();
        tightSm.getNextValue();
        lpArr[ui] = lowpassSm.getNextValue();

        compCur += compCurStep;
        compOld += compOldStep;

        charArr[ui]    = c;
        offArr[ui]     = off;
        compCurArr[ui] = lerp (1.0f, compCur, ag);
        restCurArr[ui] = shape (curMode, c, off);
        if (fading)
        {
            modeFade = juce::jmin (1.0f, modeFade + modeFadeStep);
            fadeArr[ui]    = modeFade;
            compOldArr[ui] = lerp (1.0f, compOld, ag);
            restOldArr[ui] = shape (oldMode, c, off);
        }

        for (int k = 0; k < numCh; ++k)
        {
            const float x = tightHP.highPass (ch[k][i], k);
            peak = juce::jmax (peak, std::abs (x));
            ch[k][i] = x * g;
        }
    }

    // 3. Bias + saturation, eventuellement suréchantillonnee
    auto saturate = [this, fading] (float* data, int len, int shift) noexcept
    {
        const Mode m = curMode, mo = oldMode;
        for (int j = 0; j < len; ++j)
        {
            const auto k = (size_t) (j >> shift);
            const float v = data[j] + offArr[k];
            const float c = charArr[k];
            float y = (shape (m, c, v) - restCurArr[k]) * compCurArr[k];
            if (fading)
            {
                const float yo = (shape (mo, c, v) - restOldArr[k]) * compOldArr[k];
                y = yo + (y - yo) * fadeArr[k];
            }
            data[j] = y;
        }
    };

    if (auto* os = activeOversampler())
    {
        juce::dsp::AudioBlock<float> block (ch, (size_t) numCh, (size_t) n);
        auto up = os->processSamplesUp (block);
        const int shift = activeOS == Oversampling::x2 ? 1 : activeOS == Oversampling::x4 ? 2 : 3;
        for (int c = 0; c < numCh; ++c)
            saturate (up.getChannelPointer ((size_t) c), (int) up.getNumSamples(), shift);
        os->processSamplesDown (block);
    }
    else
    {
        for (int c = 0; c < numCh; ++c)
            saturate (ch[c], n, 0);
    }

    // 4. Anti-DC, Downsample, Tone, Lowpass, Mix, Output, Bypass
    const double invFs = 1.0 / sampleRate;
    bool corrupted = false;

    for (int i = 0; i < n; ++i)
    {
        const float ds = dsSm.getNextValue();
        const float dsBlend = juce::jmin (1.0f, 3.0f * ds);
        shPhase += (double) downsampleToRate (ds) * invFs;
        const bool grab = shPhase >= 1.0;
        if (grab) shPhase -= std::floor (shPhase);

        const float tone = toneSm.getNextValue();
        const float gh = dbToGain (tiltMaxDb * tone), gl = 1.0f / gh;
        const float mix = mixSm.getNextValue();
        const float outGain = outputSm.getNextValue();
        const float bp = bypassSm.getNextValue();
        // a 20 kHz le passe-bas disparait completement (aucune coloration en butee)
        const float lpAmt = juce::jlimit (0.0f, 1.0f, (20000.0f - lpArr[(size_t) i]) / lowpassFadeHz);

        for (int c = 0; c < numCh; ++c)
        {
            float y = dcBlock.highPass (ch[c][i], c);

            // Echantillonneur-bloqueur : salit le haut du spectre (a 0, identite exacte)
            if (grab) shHeld[c] = y;
            y = lerp (y, shHeld[c], dsBlend);

            // Tone : tilt autour de 1 kHz (a 0, identite exacte), puis passe-bas doux
            tiltLp[c] += tiltCoef * (y - tiltLp[c]);
            y = tiltLp[c] * gl + (y - tiltLp[c]) * gh;
            y = lerp (y, lowpassF.lowPass (y, c), lpAmt);

            if (! std::isfinite (y))
            {
                y = 0.0f;
                corrupted = true;
            }

            const float dry = dryOut.getReadPointer (c)[i];
            float out = (y * mix + dry * (1.0f - mix)) * outGain;
            out = out * (1.0f - bp) + dry * bp;
            ch[c][i] = std::isfinite (out) ? out : 0.0f;
        }
    }

    // Niveau pour l'affichage : on garde le max jusqu'a ce que l'interface le lise
    float prev = inputLevel.load (std::memory_order_relaxed);
    while (peak > prev && ! inputLevel.compare_exchange_weak (prev, peak, std::memory_order_relaxed)) {}

    // Filet de securite : si une valeur non finie est apparue, on repart
    // d'etats propres plutot que de rester bloque (aucune allocation ici).
    if (corrupted)
        clearStates();
}

void DistortionProcessor::clearStates() noexcept
{
    tightHP.reset();
    lowpassF.reset();
    dcBlock.reset();
    for (auto* o : { os2.get(), os4.get(), os8.get() })
        if (o != nullptr) o->reset();
    for (auto& b : dryRing) std::fill (b.begin(), b.end(), 0.0f);
    tiltLp[0] = tiltLp[1] = shHeld[0] = shHeld[1] = 0.0f;
}

//==============================================================================
DistortionProcessor::Settings DistortionProcessor::readSettings() const noexcept
{
    auto s = readRawSettings();
    const float k = intensity.load (std::memory_order_relaxed);
    if (k < 0.9999f)
        applyIntensity (s, k);
    if (zeroLatency.load (std::memory_order_relaxed))
        s.oversampling = Oversampling::x1;
    return s;
}

void DistortionProcessor::applyIntensity (Settings& s, float k) noexcept
{
    k = juce::jlimit (0.0f, 1.0f, k);
    s.drive *= k; s.bias *= k; s.downsample *= k; s.tone *= k;
    s.tightHz = 20.0f * std::pow (juce::jmax (20.0f, s.tightHz) / 20.0f, k);
    s.lowpassHz = 20000.0f * std::pow (juce::jmax (100.0f, s.lowpassHz) / 20000.0f, k);
    if (k < 0.001f)
        s.bypass = true;
}

} // namespace ccb
