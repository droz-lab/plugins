#include "ReverbProcessor.h"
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
    constexpr float smoothingSeconds  = 0.05f;   // Mix, Width, Output
    constexpr float bypassSeconds     = 0.02f;
    constexpr float characterFadeSecs = 0.3f;    // fondu Modern <-> Vintage
    constexpr float focusSmoothing    = 0.06f;
    constexpr float meterReleaseSecs  = 0.3f;
    constexpr float duckAttackSecs    = 0.005f;  // enveloppe du sec
    constexpr float duckEnvRelSecs    = 0.06f;
    constexpr float duckGainAttSecs   = 0.02f;   // l'attenuation s'installe vite...
    constexpr float duckMaxDb         = 30.0f;   // attenuation maximale du wet (Duck 100 %)
    constexpr float vintageBandHz     = 9500.0f; // bande passante du caractere Vintage
    constexpr float maxSyncPredelayMs = reverb::HallEngine::maxPredelayMs;

    // Butterworth d'ordre 8 : facteurs de qualite des 4 cellules
    constexpr double butter8Q[4] = { 0.50979558, 0.60134489, 0.89997622, 2.56291545 };

    // Securite sur le wet (decay tres long + son tenu) : lineaire jusqu'a 1.0, plafond 1.6
    inline float softLimit (float x) noexcept
    {
        constexpr float knee = 1.0f, room = 0.6f;
        const float ax = std::abs (x);
        if (ax <= knee) return x;
        const float y = knee + room * std::tanh ((ax - knee) / room);
        return x < 0.0f ? -y : y;
    }

    inline float hermite (float xm1, float x0, float x1, float x2, float t) noexcept
    {
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + x0;
    }

    // --- Echelles logarithmiques pour les parametres --------------------------
    juce::NormalisableRange<float> logRange (float lo, float hi, float snap)
    {
        return { lo, hi,
                 [] (float s, float e, float t) { return s * std::pow (e / s, t); },
                 [] (float s, float e, float v) { return std::log (v / s) / std::log (e / s); },
                 [snap] (float s, float e, float v)
                 {
                     if (snap > 0.0f) v = std::round (v / snap) * snap;
                     return juce::jlimit (s, e, v);
                 } };
    }

    juce::String hzText (float v)
    {
        if (v >= 1000.0f) return juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz";
        return juce::String (juce::roundToInt (v)) + " Hz";
    }

    float parseHz (const juce::String& text)
    {
        const auto t = text.trim().toLowerCase();
        const float v = t.getFloatValue();
        if (t.endsWith ("khz") || t.endsWith ("k")) return v * 1000.0f;
        return v;
    }

    juce::String secondsText (float s)
    {
        if (s < 1.0f) return juce::String (juce::roundToInt (s * 1000.0f)) + " ms";
        return juce::String (s, s < 10.0f ? 2 : 1) + " s";
    }

    float parseSeconds (const juce::String& text)
    {
        const auto t = text.trim().toLowerCase();
        const float v = t.getFloatValue();
        if (t.endsWith ("ms")) return v * 0.001f;
        return v;
    }

    juce::String msText (float ms)
    {
        if (ms >= 1000.0f) return juce::String (ms / 1000.0f, 2) + " s";
        if (ms < 10.0f)    return juce::String (ms, 1) + " ms";
        return juce::String (juce::roundToInt (ms)) + " ms";
    }

    float parseMs (const juce::String& text)
    {
        const auto t = text.trim().toLowerCase();
        const float v = t.getFloatValue();
        if (t.endsWith ("ms")) return v;
        if (t.endsWith ("s"))  return v * 1000.0f;
        return v;
    }
}

//==============================================================================
const std::array<ReverbProcessor::Division, ReverbProcessor::numDivisions>& ReverbProcessor::divisions() noexcept
{
    static const std::array<Division, numDivisions> d {{
        { "1/64 T", 1.0 / 24.0 }, { "1/64",   1.0 / 16.0 }, { "1/32 T", 1.0 / 12.0 }, { "1/64 D", 3.0 / 32.0 },
        { "1/32",   1.0 / 8.0  }, { "1/16 T", 1.0 / 6.0  }, { "1/32 D", 3.0 / 16.0 }, { "1/16",   1.0 / 4.0 },
        { "1/8 T",  1.0 / 3.0  }, { "1/16 D", 3.0 / 8.0  }, { "1/8",    1.0 / 2.0 },  { "1/4 T",  2.0 / 3.0 },
        { "1/8 D",  3.0 / 4.0  }, { "1/4",    1.0 },        { "1/2 T",  4.0 / 3.0 },  { "1/4 D",  1.5 },
        { "1/2",    2.0 },
    }};
    return d;
}

int ReverbProcessor::defaultDivision() noexcept { return 4; }

double ReverbProcessor::divisionMs (int index, double bpm) noexcept
{
    const auto& d = divisions()[(size_t) juce::jlimit (0, numDivisions - 1, index)];
    return d.quarters * 60000.0 / juce::jlimit (20.0, 999.0, bpm);
}

double ReverbProcessor::predelayMsFor (const Settings& s, double bpm) noexcept
{
    const double ms = s.predelaySync ? divisionMs (s.predelayDiv, bpm) : (double) s.predelayMs;
    return juce::jlimit (0.0, (double) maxSyncPredelayMs, ms);
}

float ReverbProcessor::focusResponseDb (float f, float lowHz, float highHz) noexcept
{
    // Butterworth du 2e ordre (12 dB/oct) : passe-haut x passe-bas
    const float a = std::pow (f / juce::jmax (1.0f, lowHz), 4.0f);
    const float b = std::pow (f / juce::jmax (1.0f, highHz), 4.0f);
    const float mag2 = (a / (1.0f + a)) * (1.0f / (1.0f + b));
    return 10.0f * std::log10 (juce::jmax (1.0e-12f, mag2));
}

//==============================================================================
void ReverbProcessor::addParameters (APVTS::ParameterLayout& layout)
{
    using namespace juce;
    const auto pct = AudioParameterFloatAttributes().withLabel ("%")
                         .withStringFromValueFunction ([] (float v, int) { return String (v, 0); });
    const auto hz = AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([] (float v, int) { return hzText (v); })
                        .withValueFromStringFunction ([] (const String& t) { return parseHz (t); });

    StringArray divNames;
    for (const auto& d : divisions())
        divNames.add (d.name);

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::decay, 1 }, "Decay",
                    logRange (minDecay, maxDecay, 0.01f), 2.5f,
                    AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([] (float v, int) { return secondsText (v); })
                        .withValueFromStringFunction ([] (const String& t) { return parseSeconds (t); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::size, 1 }, "Size",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 60.0f, pct));
    NormalisableRange<float> preRange (0.0f, maxPredelayMs, 0.1f);
    preRange.setSkewForCentre (100.0f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::predelay, 1 }, "Pre-delay", preRange, 20.0f,
                    AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([] (float v, int) { return msText (v); })
                        .withValueFromStringFunction ([] (const String& t) { return parseMs (t); })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::predelaySync, 1 }, "Pre-delay Sync", false));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::predelayDiv, 1 }, "Pre-delay Division",
                    divNames, defaultDivision()));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::diffusion, 1 }, "Diffusion",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 75.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::damping, 1 }, "Damping",
                    logRange (1000.0f, 20000.0f, 1.0f), 6500.0f, hz));
    NormalisableRange<float> bassRange (0.5f, 2.0f, 0.01f);
    bassRange.setSkewForCentre (1.0f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::bassMult, 1 }, "Bass Mult", bassRange, 1.0f,
                    AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([] (float v, int) { return String (v, 2) + "x"; })
                        .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue(); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::erLevel, 1 }, "ER Level",
                    NormalisableRange<float> (erOffDb, 0.0f, 0.1f), -12.0f,
                    AudioParameterFloatAttributes().withLabel ("dB")
                        .withStringFromValueFunction ([] (float v, int) { return v <= erOffDb + 0.05f ? String ("-inf") : String (v, 1); })
                        .withValueFromStringFunction ([] (const String& t)
                        {
                            return t.trim().startsWithIgnoreCase ("-inf") ? erOffDb : t.getFloatValue();
                        })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::modDepth, 1 }, "Mod Depth",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 35.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::modRate, 1 }, "Mod Rate",
                    logRange (0.05f, 5.0f, 0.01f), 0.5f,
                    AudioParameterFloatAttributes().withLabel ("Hz")
                        .withStringFromValueFunction ([] (float v, int) { return String (v, 2); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::focusLow, 1 }, "Focus Low",
                    logRange (minFocusLow, maxFocusLow, 0.1f), 80.0f, hz));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::focusHigh, 1 }, "Focus High",
                    logRange (minFocusHigh, maxFocusHigh, 1.0f), 14000.0f, hz));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::width, 1 }, "Width",
                    NormalisableRange<float> (0.0f, 150.0f, 0.1f), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::freeze, 1 }, "Freeze", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::duckAmount, 1 }, "Duck Amount",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::duckRelease, 1 }, "Duck Release",
                    logRange (50.0f, 2000.0f, 1.0f), 400.0f,
                    AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([] (float v, int) { return msText (v); })
                        .withValueFromStringFunction ([] (const String& t) { return parseMs (t); })));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::character, 1 }, "Character",
                    StringArray { "Modern", "Vintage" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::mix, 1 }, "Mix",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::output, 1 }, "Output",
                    NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                    AudioParameterFloatAttributes().withLabel ("dB")
                        .withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1); })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::bypass, 1 }, "Bypass", false));
}

void ReverbProcessor::addRandomRanges (Randomizer& r, bool syncMode)
{
    // Decay 1 a 8 s ; jusqu'a 16 s seulement quand Amount est eleve.
    r.addLog (IDs::decay,     1.0f, 8.0f, 1.0f, 16.0f);
    r.add    (IDs::mix,       15.0f, 50.0f);
    r.add    (IDs::size,      35.0f, 100.0f, 15.0f, 100.0f);
    r.add    (IDs::diffusion, 45.0f, 100.0f, 20.0f, 100.0f);
    r.addLog (IDs::damping,   2500.0f, 13000.0f, 1500.0f, 20000.0f);
    r.add    (IDs::bassMult,  0.7f, 1.5f, 0.5f, 2.0f);
    r.add    (IDs::erLevel,   -30.0f, -4.0f, -60.0f, 0.0f);
    r.add    (IDs::modDepth,  10.0f, 65.0f, 0.0f, 100.0f);
    r.addLog (IDs::modRate,   0.15f, 1.8f, 0.05f, 4.0f);
    r.addLog (IDs::focusLow,  25.0f, 400.0f, 20.0f, 1200.0f);
    r.addLog (IDs::focusHigh, 3500.0f, 20000.0f, 1500.0f, 20000.0f);
    r.add    (IDs::width,     70.0f, 150.0f, 30.0f, 150.0f);
    r.add    (IDs::duckAmount, 0.0f, 50.0f, 0.0f, 90.0f);
    r.addLog (IDs::duckRelease, 150.0f, 1200.0f, 60.0f, 2000.0f);
    r.add    (IDs::character, 0.0f, 1.0f, 0.4f);    // le changement de caractere efface la queue : grands tirages seulement
    if (syncMode)
        r.add (IDs::predelayDiv, 1.0f, 12.0f);       // 1/64 a 1/8 D
    else
        r.add (IDs::predelay, 0.0f, 90.0f, 0.0f, 250.0f);
}

void ReverbProcessor::attach (APVTS& state)
{
    params.decay        = ccb::rawParam (state, IDs::decay);
    params.size         = ccb::rawParam (state, IDs::size);
    params.predelay     = ccb::rawParam (state, IDs::predelay);
    params.predelaySync = ccb::rawParam (state, IDs::predelaySync);
    params.predelayDiv  = ccb::rawParam (state, IDs::predelayDiv);
    params.diffusion    = ccb::rawParam (state, IDs::diffusion);
    params.damping      = ccb::rawParam (state, IDs::damping);
    params.bassMult     = ccb::rawParam (state, IDs::bassMult);
    params.erLevel      = ccb::rawParam (state, IDs::erLevel);
    params.modDepth     = ccb::rawParam (state, IDs::modDepth);
    params.modRate      = ccb::rawParam (state, IDs::modRate);
    params.focusLow     = ccb::rawParam (state, IDs::focusLow);
    params.focusHigh    = ccb::rawParam (state, IDs::focusHigh);
    params.width        = ccb::rawParam (state, IDs::width);
    params.freeze       = ccb::rawParam (state, IDs::freeze);
    params.duckAmount   = ccb::rawParam (state, IDs::duckAmount);
    params.duckRelease  = ccb::rawParam (state, IDs::duckRelease);
    params.character    = ccb::rawParam (state, IDs::character);
    params.mix          = ccb::rawParam (state, IDs::mix);
    params.output       = ccb::rawParam (state, IDs::output);
    params.bypass       = ccb::rawParam (state, IDs::bypass);
    isAttached = true;
}

ReverbProcessor::Settings ReverbProcessor::settingsFrom (APVTS& state)
{
    ReverbProcessor r;
    r.attach (state);
    return r.readSettings();
}

ReverbProcessor::Settings ReverbProcessor::readRawSettings() const noexcept
{
    if (! isAttached)
        return manual;

    Settings s;
    s.decay         = params.decay->load();
    s.size          = params.size->load() * 0.01f;
    s.predelayMs    = params.predelay->load();
    s.predelaySync  = params.predelaySync->load() > 0.5f;
    s.predelayDiv   = juce::jlimit (0, numDivisions - 1, juce::roundToInt (params.predelayDiv->load()));
    s.diffusion     = params.diffusion->load() * 0.01f;
    s.dampingHz     = params.damping->load();
    s.bassMult      = params.bassMult->load();
    s.erLevelDb     = params.erLevel->load();
    s.modDepth      = params.modDepth->load() * 0.01f;
    s.modRate       = params.modRate->load();
    s.focusLowHz    = params.focusLow->load();
    s.focusHighHz   = params.focusHigh->load();
    s.width         = params.width->load() * 0.01f;
    s.freeze        = params.freeze->load() > 0.5f;
    s.duckAmount    = params.duckAmount->load() * 0.01f;
    s.duckReleaseMs = params.duckRelease->load();
    s.character     = params.character->load() > 0.5f ? Character::vintage : Character::modern;
    s.mix           = params.mix->load() * 0.01f;
    s.outputDb      = params.output->load();
    s.bypass        = params.bypass->load() > 0.5f;
    return s;
}

//==============================================================================
void ReverbProcessor::setTempo (double bpm) noexcept
{
    if (std::isfinite (bpm) && bpm >= 20.0 && bpm <= 999.0)
        tempoBpm.store (bpm, std::memory_order_relaxed);
}

std::optional<double> ReverbProcessor::tempoFrom (juce::AudioPlayHead* playHead) noexcept
{
    if (playHead == nullptr)
        return std::nullopt;
    if (const auto pos = playHead->getPosition())
        if (const auto bpm = pos->getBpm())
            return *bpm;
    return std::nullopt;
}

//==============================================================================
void ReverbProcessor::VintageBridge::prepare (double hostRate, double engineRate)
{
    step = hostRate / engineRate;            // duree d'un echantillon interne, en echantillons hote
    for (auto& b : aaIn)  b.setIdentity();
    for (auto& b : aaOut) b.setIdentity();
    const double band = juce::jmin ((double) vintageBandHz, 0.42 * juce::jmin (hostRate, engineRate));
    for (int k = 0; k < 4; ++k)
    {
        aaIn[k].setLowPass (hostRate, band, butter8Q[k]);
        aaOut[k].setLowPass (hostRate, band, butter8Q[k]);
    }
    reset();
}

void ReverbProcessor::VintageBridge::reset()
{
    for (auto& b : aaIn)  b.reset();
    for (auto& b : aaOut) b.reset();
    for (int c = 0; c < 2; ++c)
        for (int k = 0; k < 4; ++k)
            inHist[c][k] = outRing[c][k] = 0.0f;
    nextT = 0.0;
    lastOutT = -1.0;
}

inline void ReverbProcessor::VintageBridge::process (reverb::HallEngine& e, float inL, float inR,
                                                     float& outL, float& outR) noexcept
{
    // 1) Anti-repliement a la frequence de l'hote
    for (auto& b : aaIn) { inL = b.process (inL, 0); inR = b.process (inR, 1); }
    for (int c = 0; c < 2; ++c)
    {
        auto* h = inHist[c];
        h[0] = h[1]; h[1] = h[2]; h[2] = h[3];
        h[3] = c == 0 ? inL : inR;
    }

    // 2) Echantillons internes : temps relatifs a l'echantillon hote courant (0).
    //    Un echantillon interne au temps T (entre -2 et -1) s'interpole entre
    //    h[1] (temps -2) et h[2] (temps -1).
    nextT -= 1.0;
    lastOutT -= 1.0;
    while (nextT <= -1.0)
    {
        const float t = (float) (nextT + 2.0);
        const float xl = hermite (inHist[0][0], inHist[0][1], inHist[0][2], inHist[0][3], t);
        const float xr = hermite (inHist[1][0], inHist[1][1], inHist[1][2], inHist[1][3], t);
        float el, er;
        e.process (xl, xr, el, er);
        for (int c = 0; c < 2; ++c)
        {
            auto* o = outRing[c];
            o[0] = o[1]; o[1] = o[2]; o[2] = o[3];
            o[3] = c == 0 ? el : er;
        }
        lastOutT = nextT;
        nextT += step;
    }

    // 3) Retour a la frequence de l'hote : sortie au temps -1 - 2 x step, toujours
    //    situee entre les echantillons internes o[1] et o[2].
    const float u = (float) ((-1.0 - 2.0 * step - lastOutT) / step + 2.0);
    float l = hermite (outRing[0][0], outRing[0][1], outRing[0][2], outRing[0][3], juce::jlimit (0.0f, 1.0f, u));
    float r = hermite (outRing[1][0], outRing[1][1], outRing[1][2], outRing[1][3], juce::jlimit (0.0f, 1.0f, u));

    // 4) Filtre anti-image
    for (auto& b : aaOut) { l = b.process (l, 0); r = b.process (r, 1); }
    outL = l;
    outR = r;
}

//==============================================================================
void ReverbProcessor::prepare (double newSampleRate, int)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    fs = (float) sampleRate;

    const double vRate = juce::jmin (vintageRate, sampleRate);
    engines[0].prepare (sampleRate, false);
    engines[1].prepare (vRate, true);
    bridge.prepare (sampleRate, vRate);

    for (auto* s : { &widthSm, &mixSm, &outputSm })
        s->reset (sampleRate, smoothingSeconds);
    bypassSm.reset (sampleRate, bypassSeconds);

    duckAtt = 1.0f - std::exp (-1.0f / (duckAttackSecs * fs));
    duckEnvRel = 1.0f - std::exp (-1.0f / (duckEnvRelSecs * fs));
    meterRelease = std::exp (-1.0f / (meterReleaseSecs * fs));
    dcR = std::exp (-juce::MathConstants<float>::twoPi * 5.0f / fs);
    reset();
}

void ReverbProcessor::reset()
{
    const Settings s = readSettings();
    applyTargets (s, true);
    for (auto& e : engines)
    {
        e.reset();
        e.snapToTargets();
    }
    bridge.reset();
    focusHp.reset();
    focusLp.reset();
    for (int c = 0; c < 2; ++c) dcX[c] = dcY[c] = 0.0f;
    duckEnv = 0.0f;
    duckGain = 1.0f;
    duckRedDb = 0.0f;
    inPeak = wetPeak = 0.0f;
    inputMeter = 0.0f; wetMeter = 0.0f; duckMeter = 1.0f;
    freezeMeter = s.freeze ? 1.0f : 0.0f;
}

void ReverbProcessor::applyTargets (const Settings& s, bool immediate) noexcept
{
    auto set = [immediate] (Smoother& sm, float v)
    {
        if (immediate) sm.setCurrentAndTargetValue (v);
        else           sm.setTargetValue (v);
    };
    set (widthSm,  juce::jlimit (0.0f, 1.5f, s.width));
    set (mixSm,    juce::jlimit (0.0f, 1.0f, s.mix));
    set (outputSm, dbToGain (juce::jlimit (-24.0f, 12.0f, s.outputDb)));
    set (bypassSm, s.bypass ? 1.0f : 0.0f);

    reverb::EngineTargets t;
    t.decaySeconds = juce::jlimit (minDecay, maxDecay, s.decay);
    t.size         = juce::jlimit (0.0f, 1.0f, s.size);
    t.predelayMs   = (float) predelayMsFor (s, getTempo());
    t.diffusion    = juce::jlimit (0.0f, 1.0f, s.diffusion);
    t.erGain       = s.erLevelDb <= erOffDb + 0.05f ? 0.0f : dbToGain (juce::jlimit (erOffDb, 0.0f, s.erLevelDb));
    t.dampingHz    = juce::jlimit (1000.0f, 20000.0f, s.dampingHz);
    t.bassMult     = juce::jlimit (0.5f, 2.0f, s.bassMult);
    t.modDepth     = juce::jlimit (0.0f, 1.0f, s.modDepth);
    t.modRate      = juce::jlimit (0.05f, 5.0f, s.modRate);
    t.freeze       = s.freeze;
    engines[0].setTargets (t);
    engines[1].setTargets (t);

    focusLowTarget  = juce::jlimit (minFocusLow, maxFocusLow, s.focusLowHz);
    focusHighTarget = juce::jlimit (minFocusHigh, maxFocusHigh, s.focusHighHz);
    duckAmountNow = juce::jlimit (0.0f, 1.0f, s.duckAmount);
    duckReleaseSecs = juce::jlimit (0.05f, 2.0f, s.duckReleaseMs * 0.001f);

    const int c = (int) s.character;
    if (immediate)
    {
        charFrom = charTo = c;
        charFade = 1.0f;
        focusLowNow = focusLowTarget;
        focusHighNow = focusHighTarget;
        updateFocus (true);
    }
    else if (c != charTo && charFade >= 1.0f)
    {
        // Changement de caractere : le moteur qui arrive repart d'une memoire propre,
        // puis fondu de 300 ms entre l'ancien et le nouveau.
        charFrom = charTo;
        charTo = c;
        charFade = 0.0f;
        auto& e = engines[charTo];
        if (! e.isClear()) e.reset();
        e.snapToTargets();
        if (charTo == 1) bridge.reset();
    }
}

void ReverbProcessor::updateFocus (bool immediate) noexcept
{
    if (! immediate)
    {
        const float k = 1.0f - std::exp (-(float) subBlock / (focusSmoothing * fs));
        focusLowNow  = std::exp (std::log (focusLowNow)  + (std::log (focusLowTarget)  - std::log (focusLowNow))  * k);
        focusHighNow = std::exp (std::log (focusHighNow) + (std::log (focusHighTarget) - std::log (focusHighNow)) * k);
    }
    focusHp.set (sampleRate, focusLowNow, 0.70710678);
    focusLp.set (sampleRate, focusHighNow, 0.70710678);
}

inline void ReverbProcessor::runEngine (int index, float inL, float inR, float& outL, float& outR) noexcept
{
    if (index == 0)
        engines[0].process (inL, inR, outL, outR);
    else
        bridge.process (engines[1], inL, inR, outL, outR);
}

//==============================================================================
void ReverbProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples == 0 || numChannels == 0)
        return;

    float* chL = buffer.getWritePointer (0);
    float* chR = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    applyTargets (readSettings(), false);
    const float charInc = 1.0f / (characterFadeSecs * fs);

    for (int start = 0; start < numSamples; start += subBlock)
    {
        const int n = juce::jmin (subBlock, numSamples - start);
        updateFocus (false);

        // Ducking : attenuation calculee par sous-bloc, interpolee par echantillon.
        // ... et se retire en "Duck Release" (95 % du chemin en ce temps).
        float reduction = 0.0f;
        if (duckAmountNow > 0.0f)
        {
            const float envDb = 20.0f * std::log10 (duckEnv + 1.0e-9f);
            const float x = juce::jlimit (0.0f, 1.0f, (envDb + 50.0f) / 32.0f);
            reduction = duckMaxDb * duckAmountNow * x;
        }
        const float tau = reduction > duckRedDb ? duckGainAttSecs : duckReleaseSecs / 3.0f;
        duckRedDb += (reduction - duckRedDb) * (1.0f - std::exp (-(float) n / (tau * fs)));
        const float duckTarget = dbToGain (-duckRedDb);
        const float duckStep = (duckTarget - duckGain) / (float) n;

        for (int i = start; i < start + n; ++i)
        {
            const float inL = chL[i];
            const float inR = chR != nullptr ? chR[i] : inL;

            // --- Focus : seule cette bande du spectre alimente la reverb ------
            float fL = focusLp.lowPass (focusHp.highPass (inL, 0), 0);
            float fR = focusLp.lowPass (focusHp.highPass (inR, 1), 1);

            // --- Moteur(s) ----------------------------------------------------
            float wL, wR;
            runEngine (charTo, fL, fR, wL, wR);
            if (charFade < 1.0f)
            {
                float oL, oR;
                runEngine (charFrom, fL, fR, oL, oR);
                // Fondu a puissance constante
                const float a = std::sin (charFade * juce::MathConstants<float>::halfPi);
                const float b = std::cos (charFade * juce::MathConstants<float>::halfPi);
                wL = b * oL + a * wL;
                wR = b * oR + a * wR;
                charFade = juce::jmin (1.0f, charFade + charInc);
            }

            // --- Anti-DC, largeur ---------------------------------------------
            const float dL = wL - dcX[0] + dcR * dcY[0]; dcX[0] = wL; dcY[0] = dL;
            const float dR = wR - dcX[1] + dcR * dcY[1]; dcX[1] = wR; dcY[1] = dR;
            const float w = widthSm.getNextValue();
            const float mid = 0.5f * (dL + dR), side = 0.5f * (dL - dR) * w;
            duckGain += duckStep;
            const float eL = softLimit ((mid + side) * duckGain);
            const float eR = softLimit ((mid - side) * duckGain);

            // --- Sortie ----------------------------------------------------------
            const float mix = mixSm.getNextValue();
            const float outGain = outputSm.getNextValue();
            const float bp = bypassSm.getNextValue();
            const float dryG = juce::jmin (1.0f, 2.0f * (1.0f - mix));
            const float wetG = juce::jmin (1.0f, 2.0f * mix);

            const float oL = (inL * dryG + eL * wetG) * outGain;
            const float oR = (inR * dryG + eR * wetG) * outGain;
            chL[i] = bp <= 0.0f ? oL : oL + (inL - oL) * bp;
            if (chR != nullptr)
                chR[i] = bp <= 0.0f ? oR : oR + (inR - oR) * bp;

            // --- Enveloppe du sec (ducking) et mesures -------------------------
            const float e = juce::jmax (std::abs (inL), std::abs (inR));
            duckEnv += (e > duckEnv ? duckAtt : duckEnvRel) * (e - duckEnv);
            inPeak = juce::jmax (e, inPeak * meterRelease);
            wetPeak = juce::jmax (juce::jmax (std::abs (eL), std::abs (eR)), wetPeak * meterRelease);
        }
        duckGain = duckTarget;
    }

    inputMeter.store (inPeak, std::memory_order_relaxed);
    wetMeter.store (std::isfinite (wetPeak) ? wetPeak : 0.0f, std::memory_order_relaxed);
    freezeMeter.store (engines[charTo].getFreezeAmount(), std::memory_order_relaxed);
    duckMeter.store (duckGain, std::memory_order_relaxed);
}

//==============================================================================
ReverbProcessor::Settings ReverbProcessor::readSettings() const noexcept
{
    auto s = readRawSettings();
    const float k = intensity.load (std::memory_order_relaxed);
    if (k < 0.9999f)
        applyIntensity (s, k);
    return s;
}

void ReverbProcessor::applyIntensity (Settings& s, float k) noexcept
{
    k = juce::jlimit (0.0f, 1.0f, k);
    s.mix *= k;
    if (k < 0.001f)
        s.bypass = true;
}

} // namespace ccb
