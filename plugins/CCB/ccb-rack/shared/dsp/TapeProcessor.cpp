#include "TapeProcessor.h"
#include "util/ParamSource.h"

namespace ccb
{

using APVTS = juce::AudioProcessorValueTreeState;

static juce::NormalisableRange<float> percentRange() { return { 0.0f, 100.0f, 0.1f }; }

void TapeProcessor::addParameters (APVTS::ParameterLayout& layout)
{
    using namespace juce;
    const auto pct = AudioParameterFloatAttributes().withLabel ("%");

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::drive, 1 }, "Drive",
                                                       percentRange(), 35.0f, pct));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::speed, 1 }, "Speed",
                                                        StringArray { "7.5 ips", "15 ips", "30 ips" }, 1));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::tone, 1 }, "Tone",
                                                       NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::wow, 1 }, "Wow",
                                                       percentRange(), 20.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::flutter, 1 }, "Flutter",
                                                       percentRange(), 15.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::wowRate, 1 }, "Wow Rate",
                                                       NormalisableRange<float> (0.3f, 2.0f, 0.01f), 0.8f,
                                                       AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::stereoDrift, 1 }, "Stereo Drift",
                                                       percentRange(), 30.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::hiss, 1 }, "Hiss",
                                                       percentRange(), 0.0f, pct));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::autoGain, 1 }, "Auto Gain", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::oversampling, 1 }, "Oversampling",
                                                        StringArray { "1x", "2x", "4x" }, 1));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::mix, 1 }, "Mix",
                                                       percentRange(), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::output, 1 }, "Output",
                                                       NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                                                       AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::bypass, 1 }, "Bypass", false));
}

void TapeProcessor::addRandomRanges (Randomizer& r)
{
    r.add (IDs::drive,       10.0f, 80.0f);
    r.add (IDs::speed,        0.0f,  2.0f);
    r.add (IDs::tone,       -50.0f, 50.0f);
    r.add (IDs::wow,          0.0f, 60.0f);
    r.add (IDs::flutter,      0.0f, 50.0f);
    r.add (IDs::wowRate,      0.3f,  1.5f);
    r.add (IDs::stereoDrift,  0.0f, 70.0f);
    r.add (IDs::hiss,         0.0f, 35.0f);
    r.add (IDs::mix,         60.0f, 100.0f);
}

void TapeProcessor::attach (APVTS& state)
{
    params.drive        = ccb::rawParam (state, IDs::drive);
    params.speed        = ccb::rawParam (state, IDs::speed);
    params.tone         = ccb::rawParam (state, IDs::tone);
    params.wow          = ccb::rawParam (state, IDs::wow);
    params.flutter      = ccb::rawParam (state, IDs::flutter);
    params.wowRate      = ccb::rawParam (state, IDs::wowRate);
    params.stereoDrift  = ccb::rawParam (state, IDs::stereoDrift);
    params.hiss         = ccb::rawParam (state, IDs::hiss);
    params.autoGain     = ccb::rawParam (state, IDs::autoGain);
    params.oversampling = ccb::rawParam (state, IDs::oversampling);
    params.mix          = ccb::rawParam (state, IDs::mix);
    params.output       = ccb::rawParam (state, IDs::output);
    params.bypass       = ccb::rawParam (state, IDs::bypass);
    isAttached = true;
}

TapeProcessor::Settings TapeProcessor::readRawSettings() const noexcept
{
    if (! isAttached)
        return manual;

    Settings s;
    s.drive        = params.drive->load() * 0.01f;
    s.speed        = static_cast<Speed> (juce::jlimit (0, 2, (int) params.speed->load()));
    s.tone         = params.tone->load() * 0.01f;
    s.wow          = params.wow->load() * 0.01f;
    s.flutter      = params.flutter->load() * 0.01f;
    s.wowRate      = params.wowRate->load();
    s.stereoDrift  = params.stereoDrift->load() * 0.01f;
    s.hiss         = params.hiss->load() * 0.01f;
    s.autoGain     = params.autoGain->load() > 0.5f;
    s.oversampling = static_cast<Oversampling> (juce::jlimit (0, 2, (int) params.oversampling->load()));
    s.mix          = params.mix->load() * 0.01f;
    s.outputDb     = params.output->load();
    s.bypass       = params.bypass->load() > 0.5f;
    return s;
}

//==============================================================================
// Constantes du modele (reglees a l'oreille, a ajuster ici)
//==============================================================================
namespace
{
    constexpr float smoothingSeconds  = 0.03f;   // lissage des potards : 30 ms
    constexpr float bypassSeconds     = 0.02f;
    constexpr float driveMinDb        = -12.0f;  // drive 0 % : quasi lineaire
    constexpr float driveMaxDb        = 24.0f;   // drive 100 % : bande saturee
    constexpr float biasMax           = 0.25f;   // asymetrie -> harmoniques paires
    constexpr float hystMax           = 0.15f;   // memoire de l'echantillon precedent
    constexpr float autoGainRef       = 0.08f;   // niveau de reference (~ -22 dBFS) : garde le volume percu
    constexpr double emphasisFreq     = 2500.0;
    constexpr double emphasisDb       = 6.0;
    constexpr float wowMaxSeconds     = 0.0015f; // excursion max du wow
    constexpr float flutterMaxSeconds = 0.00006f;
    constexpr double flutterHz1       = 7.3, flutterHz2 = 11.9;
    constexpr float tiltMaxDb         = 6.0f;
    constexpr double tiltPivotHz      = 1000.0;
    constexpr float hissMinDb         = -72.0f, hissMaxDb = -36.0f;

    struct SpeedModel { double bumpHz, bumpDb, hfHz, hissHz; float wowScale; };
    SpeedModel speedModel (TapeProcessor::Speed s)
    {
        switch (s)
        {
            case TapeProcessor::Speed::ips7_5: return { 60.0,  2.5,  9000.0,  7000.0, 1.3f };
            case TapeProcessor::Speed::ips30:  return { 110.0, 1.5, 22000.0, 14000.0, 0.75f };
            case TapeProcessor::Speed::ips15:
            default:                           return { 80.0,  2.0, 16000.0, 10000.0, 1.0f };
        }
    }

    using detail::dbToGain;
    using detail::nextPow2;

    inline float hermite (float xm1, float x0, float x1, float x2, float t) noexcept
    {
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + x0;
    }
}

//==============================================================================
TapeProcessor::TapeProcessor() = default;
TapeProcessor::~TapeProcessor() = default;

int TapeProcessor::latencyFor (Oversampling os) const noexcept
{
    if (os == Oversampling::x2 && os2 != nullptr) return (int) std::lround (os2->getLatencyInSamples());
    if (os == Oversampling::x4 && os4 != nullptr) return (int) std::lround (os4->getLatencyInSamples());
    return 0;
}

void TapeProcessor::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate;
    maxBlockSize = juce::jmax (1, maximumBlockSize);

    using OS = juce::dsp::Oversampling<float>;
    os2 = std::make_unique<OS> (2, 1, OS::filterHalfBandFIREquiripple, true, true);
    os4 = std::make_unique<OS> (2, 2, OS::filterHalfBandFIREquiripple, true, true);
    os2->initProcessing ((size_t) maxBlockSize);
    os4->initProcessing ((size_t) maxBlockSize);

    // Ligne a retard du wow/flutter : excursion max x2, x vitesse lente, + marge
    const int wfLen = nextPow2 ((int) std::ceil (sampleRate * 2.0 * 1.3 * (wowMaxSeconds + flutterMaxSeconds)) + 8);
    for (auto& b : wfBuf) b.assign ((size_t) wfLen, 0.0f);
    wfMask = wfLen - 1;

    const int dryLen = nextPow2 (juce::jmax (latencyFor (Oversampling::x2), latencyFor (Oversampling::x4)) + 2);
    for (auto& b : dryRing) b.assign ((size_t) dryLen, 0.0f);
    dryMask = dryLen - 1;

    dryOut.setSize (2, maxBlockSize);
    bArr.assign ((size_t) maxBlockSize, 0.0f);
    tbArr.assign ((size_t) maxBlockSize, 0.0f);
    hArr.assign ((size_t) maxBlockSize, 0.0f);
    compArr.assign ((size_t) maxBlockSize, 1.0f);

    for (auto* s : { &driveSm, &toneSm, &wowSm, &flutterSm, &wowRateSm, &driftSm,
                     &hissSm, &mixSm, &outputSm, &autoGainSm })
        s->reset (sampleRate, smoothingSeconds);
    bypassSm.reset (sampleRate, bypassSeconds);

    // Filtres fixes
    preEmph.setHighShelf (sampleRate, emphasisFreq,  emphasisDb);
    deEmph .setHighShelf (sampleRate, emphasisFreq, -emphasisDb);
    dcBlock.setHighPass  (sampleRate, 10.0, 0.707);
    hissHP .setHighPass  (sampleRate, 250.0, 0.707);
    tiltCoef = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * tiltPivotHz / sampleRate));

    driftPeriod = juce::jmax (1, (int) (sampleRate / 3.0));     // nouvelle cible ~3 fois/s
    driftCoef = (float) (1.0 - std::exp (-1.0 / (0.25 * sampleRate)));

    reset();
}

void TapeProcessor::reset()
{
    const auto s = readSettings();

    clearStates();
    wfWrite = dryWrite = 0;

    wowPhase = flPhase1 = flPhase2 = 0.0;
    driftNoise.seed (0x12345678u);
    hissNoise[0].seed (0xCAFEBABEu);
    hissNoise[1].seed (0x0BADF00Du);
    driftCounter = 0;
    for (int c = 0; c < 2; ++c) driftTarget[c] = driftA[c] = driftB[c] = 0.0f;

    cachedDrive = -1.0f;
    applySpeed (s.speed);
    applyOversampling (s.oversampling);
    setTargets (s, true);
}

void TapeProcessor::applySpeed (Speed sp) noexcept
{
    activeSpeed = sp;
    const auto m = speedModel (sp);
    headBump.setPeak (sampleRate, m.bumpHz, 1.0, m.bumpDb);
    headDip .setPeak (sampleRate, m.bumpHz * 2.2, 1.2, -0.8);
    hfLoss  .setLowPass (sampleRate, m.hfHz, 0.6);
    hissLP  .setLowPass (sampleRate, m.hissHz, 0.707);
    speedWowScale = m.wowScale;
}

void TapeProcessor::applyOversampling (Oversampling os) noexcept
{
    activeOS = os;
    if (os == Oversampling::x2 && os2 != nullptr) os2->reset();
    if (os == Oversampling::x4 && os4 != nullptr) os4->reset();
    hyst[0] = hyst[1] = 0.0f;
    dryDelay = latencyFor (os);
    latency.store (dryDelay, std::memory_order_relaxed);
}

void TapeProcessor::setTargets (const Settings& s, bool immediate) noexcept
{
    auto set = [immediate] (Smoother& sm, float v)
    {
        if (immediate) sm.setCurrentAndTargetValue (v);
        else           sm.setTargetValue (v);
    };

    set (driveSm,    juce::jlimit (0.0f, 1.0f, s.drive));
    set (toneSm,     juce::jlimit (-1.0f, 1.0f, s.tone));
    set (wowSm,      juce::jlimit (0.0f, 1.0f, s.wow));
    set (flutterSm,  juce::jlimit (0.0f, 1.0f, s.flutter));
    set (wowRateSm,  juce::jlimit (0.05f, 10.0f, s.wowRate));
    set (driftSm,    juce::jlimit (0.0f, 1.0f, s.stereoDrift));
    set (hissSm,     s.hiss > 0.0f ? dbToGain (hissMinDb + (hissMaxDb - hissMinDb) * juce::jmin (1.0f, s.hiss)) : 0.0f);
    set (mixSm,      juce::jlimit (0.0f, 1.0f, s.mix));
    set (outputSm,   dbToGain (juce::jlimit (-60.0f, 24.0f, s.outputDb)));
    set (bypassSm,   s.bypass ? 1.0f : 0.0f);
    set (autoGainSm, s.autoGain ? 1.0f : 0.0f);
}

void TapeProcessor::updateDriveCache (float d) noexcept
{
    cachedDrive = d;
    cG  = dbToGain (driveMinDb + (driveMaxDb - driveMinDb) * d);
    cB  = biasMax * d;
    cTb = std::tanh (cB);
    cH  = hystMax * d * d;

    const float slope = 1.0f - cTb * cTb;              // pente de tanh au point de repos
    const float loop  = 1.0f / (1.0f - cH * slope);     // gain ajoute par l'hysteresis
    const float smallSignal = cG * slope * loop;        // gain pour un signal faible

    // Sans auto gain : seul le cas "drive faible" est compense (sinon le signal
    // baisserait). Au-dessus, monter le drive monte le volume, comme une vraie bande.
    cCompRaw = smallSignal < 1.0f ? 1.0f / smallSignal : 1.0f;

    // Auto gain : un signal a -12 dBFS ressort au meme niveau quel que soit le drive.
    const float eff = 0.5f * (std::tanh (cG * autoGainRef + cB) - std::tanh (-cG * autoGainRef + cB)) * loop;
    cCompAG = eff > 1.0e-6f ? autoGainRef / eff : 1.0f;
}

//==============================================================================
void TapeProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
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

void TapeProcessor::processChunk (float* const* ch, int numCh, int n) noexcept
{
    const auto s = readSettings();
    if (s.oversampling != activeOS) applyOversampling (s.oversampling);
    if (s.speed != activeSpeed)     applySpeed (s.speed);
    setTargets (s, false);

    const float fs = (float) sampleRate;

    // 1. Garde une copie du signal d'entree, retardee de la latence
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

    // 2. Drive + pre-emphase (valeurs par echantillon : rendu independant de la taille de bloc)
    for (int i = 0; i < n; ++i)
    {
        const float d = driveSm.getNextValue();
        if (! juce::exactlyEqual (d, cachedDrive)) updateDriveCache (d);
        const float ag = autoGainSm.getNextValue();
        bArr[(size_t) i]    = cB;
        tbArr[(size_t) i]   = cTb;
        hArr[(size_t) i]    = cH;
        compArr[(size_t) i] = cCompRaw + (cCompAG - cCompRaw) * ag;

        for (int c = 0; c < numCh; ++c)
            ch[c][i] = preEmph.process (ch[c][i] * cG, c);
    }

    // 3. Saturation asymetrique avec hysteresis, eventuellement suréchantillonnee
    auto saturate = [this] (float* data, int len, int shift, int c) noexcept
    {
        float st = hyst[c];
        for (int j = 0; j < len; ++j)
        {
            const int k = j >> shift;
            const float tb = tbArr[(size_t) k];
            st = std::tanh (data[j] + bArr[(size_t) k] + hArr[(size_t) k] * (st - tb));
            data[j] = st - tb;
        }
        hyst[c] = std::isfinite (st) ? st : 0.0f;
    };

    juce::dsp::Oversampling<float>* os = activeOS == Oversampling::x2 ? os2.get()
                                       : activeOS == Oversampling::x4 ? os4.get() : nullptr;
    if (os == nullptr)
    {
        for (int c = 0; c < numCh; ++c)
            saturate (ch[c], n, 0, c);
    }
    else
    {
        juce::dsp::AudioBlock<float> block (ch, (size_t) numCh, (size_t) n);
        auto up = os->processSamplesUp (block);
        const int shift = activeOS == Oversampling::x2 ? 1 : 2;
        for (int c = 0; c < numCh; ++c)
            saturate (up.getChannelPointer ((size_t) c), (int) up.getNumSamples(), shift, c);
        os->processSamplesDown (block);
    }

    // 4. Tout le reste, echantillon par echantillon
    const float wowSecondsToSamples = wowMaxSeconds * fs * speedWowScale;
    const float flutSecondsToSamples = flutterMaxSeconds * fs * speedWowScale;
    const float twoPi = juce::MathConstants<float>::twoPi;
    float lastWow = 0.0f;
    bool corrupted = false;

    for (int i = 0; i < n; ++i)
    {
        // Modulation commune aux deux canaux
        const float rate = wowRateSm.getNextValue();
        wowPhase += rate / sampleRate;            wowPhase -= std::floor (wowPhase);
        flPhase1 += flutterHz1 / sampleRate;      flPhase1 -= std::floor (flPhase1);
        flPhase2 += flutterHz2 / sampleRate;      flPhase2 -= std::floor (flPhase2);

        if (--driftCounter <= 0)
        {
            driftCounter = driftPeriod;
            driftTarget[0] = driftNoise.next();
            driftTarget[1] = driftNoise.next();
        }
        for (int c = 0; c < 2; ++c)
        {
            driftA[c] += driftCoef * (driftTarget[c] - driftA[c]);
            driftB[c] += driftCoef * (driftA[c] - driftB[c]);
        }

        const float aw = wowSm.getNextValue() * wowSecondsToSamples;
        const float af = flutterSm.getNextValue() * flutSecondsToSamples;
        const float sd = driftSm.getNextValue();
        const float hissGain = hissSm.getNextValue();
        const float tone = toneSm.getNextValue();
        const float gh = dbToGain (tiltMaxDb * tone), gl = 1.0f / gh;
        const float mix = mixSm.getNextValue();
        const float outGain = outputSm.getNextValue();
        const float bp = bypassSm.getNextValue();
        const float comp = compArr[(size_t) i];

        for (int c = 0; c < numCh; ++c)
        {
            float y = ch[c][i];

            // De-emphase, compensation de gain, anti-DC, couleur de la vitesse
            y = deEmph.process (y, c) * comp;
            y = dcBlock.process (y, c);
            y = headBump.process (y, c);
            y = headDip.process (y, c);
            y = hfLoss.process (y, c);

            // Wow & flutter : retard module, toujours >= 0, donc sans latence.
            // A profondeur nulle, le retard est nul et le signal passe intact.
            const float drift0 = juce::jlimit (-1.0f, 1.0f, driftB[0] * 1.6f);
            const float drift1 = juce::jlimit (-1.0f, 1.0f, driftB[1] * 1.6f);
            const float drift = c == 0 ? drift0 : drift0 + (drift1 - drift0) * sd;
            const float wOff = c == 0 ? 0.0f : 0.25f * sd;
            const float fOff = c == 0 ? 0.0f : 0.5f * sd;
            const float mw = 0.65f * std::sin (twoPi * (float) (wowPhase) + twoPi * wOff) + 0.35f * drift;
            const float mf = 0.7f * std::sin (twoPi * ((float) flPhase1 + fOff))
                           + 0.3f * std::sin (twoPi * ((float) flPhase2 + fOff));
            const float delay = aw * (1.0f + mw) + af * (1.0f + mf);
            if (c == 0) lastWow = mw;

            auto& buf = wfBuf[c];
            buf[(size_t) wfWrite] = y;
            const int k = (int) delay;
            const float t = delay - (float) k;
            const float x0  = buf[(size_t) ((wfWrite - k) & wfMask)];
            const float xm1 = k > 0 ? buf[(size_t) ((wfWrite - k + 1) & wfMask)] : x0;
            const float x1  = buf[(size_t) ((wfWrite - k - 1) & wfMask)];
            const float x2  = buf[(size_t) ((wfWrite - k - 2) & wfMask)];
            y = t > 0.0f ? hermite (xm1, x0, x1, x2, t) : x0;

            // Souffle de bande, filtre, independant par canal
            if (hissGain > 0.0f)
                y += hissGain * hissLP.process (hissHP.process (hissNoise[c].next(), c), c);

            // Tone : tilt autour de 1 kHz (a 0, identite exacte)
            tiltLp[c] += tiltCoef * (y - tiltLp[c]);
            y = tiltLp[c] * gl + (y - tiltLp[c]) * gh;

            // Mix, output, bypass
            const float dry = dryOut.getReadPointer (c)[i];
            float out = (y * mix + dry * (1.0f - mix)) * outGain;
            out = out * (1.0f - bp) + dry * bp;

            if (! std::isfinite (out))
            {
                out = 0.0f;
                corrupted = true;
            }
            ch[c][i] = out;
        }
        wfWrite = (wfWrite + 1) & wfMask;
    }

    wowDisplay.store (lastWow, std::memory_order_relaxed);

    // Filet de securite : si une valeur non finie est apparue, on repart
    // d'etats propres plutot que de rester bloque (aucune allocation ici).
    if (corrupted)
        clearStates();
}

void TapeProcessor::clearStates() noexcept
{
    for (auto* f : { &preEmph, &deEmph, &dcBlock, &headBump, &headDip, &hfLoss, &hissHP, &hissLP })
        f->reset();
    if (os2 != nullptr) os2->reset();
    if (os4 != nullptr) os4->reset();
    for (auto& b : wfBuf) std::fill (b.begin(), b.end(), 0.0f);
    for (auto& b : dryRing) std::fill (b.begin(), b.end(), 0.0f);
    hyst[0] = hyst[1] = tiltLp[0] = tiltLp[1] = 0.0f;
}

//==============================================================================
TapeProcessor::Settings TapeProcessor::readSettings() const noexcept
{
    auto s = readRawSettings();
    const float k = intensity.load (std::memory_order_relaxed);
    if (k < 0.9999f)
        applyIntensity (s, k);
    if (zeroLatency.load (std::memory_order_relaxed))
        s.oversampling = Oversampling::x1;
    return s;
}

void TapeProcessor::applyIntensity (Settings& s, float k) noexcept
{
    k = juce::jlimit (0.0f, 1.0f, k);
    s.drive *= k; s.wow *= k; s.flutter *= k; s.stereoDrift *= k; s.hiss *= k; s.tone *= k;
    if (k < 0.001f)
        s.bypass = true;
}

} // namespace ccb
