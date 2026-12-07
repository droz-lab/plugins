#include "DelayProcessor.h"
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
    constexpr float smoothingSeconds = 0.05f;   // lissage des potards
    constexpr float toneSmoothing    = 0.08f;   // lissage Tone / Age (filtres)
    constexpr float bypassSeconds    = 0.02f;
    constexpr float modeFadeSeconds  = 0.05f;   // fondu lors d'un changement de mode
    constexpr float jumpFadeSeconds  = 0.06f;   // fondu "Jump" vers un nouveau temps
    constexpr float tapeGlideSeconds = 0.12f;   // constante de temps du glissement "Tape"
    constexpr float tapeMaxRate      = 0.6f;    // vitesse de lecture entre 0.4x et 1.6x
    constexpr float meterRelease     = 0.25f;

    // Bande "neutre" (legere limitation vintage, meme au centre de Tone)
    constexpr float neutralLpHz = 11000.0f, neutralHpHz = 35.0f;
    constexpr float darkLpHz    = 380.0f;                 // Tone a fond a gauche
    constexpr float thinHpHz    = 1300.0f, thinLpHz = 3600.0f;   // Tone a fond a droite : telephone
    constexpr float ageLpMaxHz  = 20000.0f, ageLpMinHz = 3800.0f;

    // Limiteur doux de la boucle : lineaire jusqu'a 0.7, plafond 1.2 (+1.6 dBFS)
    constexpr float loopKnee = 0.7f, loopRoom = 0.5f;
    // Securite sur la sortie humide : lineaire jusqu'a 1.0, plafond 1.6
    constexpr float wetKnee = 1.0f, wetRoom = 0.6f;

    inline float softLimit (float x, float knee, float room) noexcept
    {
        const float ax = std::abs (x);
        if (ax <= knee)
            return x;
        const float y = knee + room * std::tanh ((ax - knee) / room);
        return x < 0.0f ? -y : y;
    }

    void toneCutoffs (float tone, float& hpHz, float& lpHz) noexcept
    {
        tone = juce::jlimit (-1.0f, 1.0f, tone);
        if (tone < 0.0f)
        {
            hpHz = neutralHpHz;
            lpHz = neutralLpHz * std::pow (darkLpHz / neutralLpHz, -tone);
        }
        else
        {
            hpHz = neutralHpHz * std::pow (thinHpHz / neutralHpHz, tone);
            lpHz = neutralLpHz * std::pow (thinLpHz / neutralLpHz, tone);
        }
    }

    float ageCutoff (float age) noexcept
    {
        return ageLpMaxHz * std::pow (ageLpMinHz / ageLpMaxHz, juce::jlimit (0.0f, 1.0f, age));
    }

    /** Part "filtree" du LP d'usure : 0 a Age 0 (transparent), 1 des Age 12 %. */
    float ageLpBlend (float age) noexcept { return juce::jlimit (0.0f, 1.0f, age * 8.0f); }

    float saturationCeiling (float age) noexcept
    {
        const float k = 1.0f - juce::jlimit (0.0f, 1.0f, age);
        return 0.7f + 3.3f * k * k;
    }

    juce::String timeText (float ms)
    {
        if (ms >= 1000.0f) return juce::String (ms / 1000.0f, 2) + " s";
        if (ms < 10.0f)    return juce::String (ms, 1) + " ms";
        return juce::String (juce::roundToInt (ms)) + " ms";
    }

    float parseTime (const juce::String& text)
    {
        const auto t = text.trim().toLowerCase();
        const float v = t.getFloatValue();
        if (t.endsWith ("ms")) return v;
        if (t.endsWith ("s"))  return v * 1000.0f;
        return v;
    }
}

//==============================================================================
const std::array<DelayProcessor::Division, DelayProcessor::numDivisions>& DelayProcessor::divisions() noexcept
{
    // Triees par duree croissante. T = triolet (x 2/3), D = pointe (x 1.5).
    static const std::array<Division, numDivisions> d {{
        { "1/64 T",  1.0 / 24.0 }, { "1/64",  1.0 / 16.0 }, { "1/32 T", 1.0 / 12.0 }, { "1/64 D", 3.0 / 32.0 },
        { "1/32",    1.0 / 8.0  }, { "1/16 T", 1.0 / 6.0 }, { "1/32 D", 3.0 / 16.0 }, { "1/16",   1.0 / 4.0 },
        { "1/8 T",   1.0 / 3.0  }, { "1/16 D", 3.0 / 8.0 }, { "1/8",    1.0 / 2.0 },  { "1/4 T",  2.0 / 3.0 },
        { "1/8 D",   3.0 / 4.0  }, { "1/4",    1.0 },       { "1/2 T",  4.0 / 3.0 },  { "1/4 D",  1.5 },
        { "1/2",     2.0 },        { "1 bar T", 8.0 / 3.0 }, { "1/2 D", 3.0 },        { "1 bar",  4.0 },
        { "2 bars T", 16.0 / 3.0 }, { "1 bar D", 6.0 },     { "2 bars", 8.0 },        { "2 bars D", 12.0 },
    }};
    return d;
}

int DelayProcessor::defaultDivision() noexcept { return 12; }

double DelayProcessor::divisionMs (int index, double bpm) noexcept
{
    const auto& d = divisions()[(size_t) juce::jlimit (0, numDivisions - 1, index)];
    return d.quarters * 60000.0 / juce::jlimit (20.0, 999.0, bpm);
}

int DelayProcessor::nearestDivision (double ms, double bpm) noexcept
{
    int best = 0;
    double bestDist = 1.0e9;
    const double lm = std::log (juce::jmax (0.01, ms));
    for (int i = 0; i < numDivisions; ++i)
    {
        const double dist = std::abs (std::log (divisionMs (i, bpm)) - lm);
        if (dist < bestDist) { bestDist = dist; best = i; }
    }
    return best;
}

double DelayProcessor::baseTimeMs (const Settings& s, double bpm) noexcept
{
    const double ms = s.sync ? divisionMs (s.division, bpm) : (double) s.timeMs;
    return juce::jlimit ((double) minTimeMs, maxDelaySeconds * 1000.0, ms);
}

//==============================================================================
DelayProcessor::DelayProcessor()
{
    rng.seed (0xD1A7u);
    hissRng.seed (0x5EEDu);
}

void DelayProcessor::addParameters (APVTS::ParameterLayout& layout)
{
    using namespace juce;
    const auto pct = AudioParameterFloatAttributes().withLabel ("%")
                         .withStringFromValueFunction ([] (float v, int) { return String (v, 0); });
    const auto bipct = AudioParameterFloatAttributes().withLabel ("%")
                           .withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 0); });
    const auto bipolar = AudioParameterFloatAttributes()
                             .withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 0); });

    NormalisableRange<float> timeRange (minTimeMs, maxFreeTimeMs, 0.01f);
    timeRange.setSkewForCentre (300.0f);

    StringArray divNames;
    for (const auto& d : divisions())
        divNames.add (d.name);

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::time, 1 }, "Time", timeRange, 375.0f,
                    AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([] (float v, int) { return timeText (v); })
                        .withValueFromStringFunction ([] (const String& t) { return parseTime (t); })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::sync, 1 }, "Sync", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::division, 1 }, "Division", divNames, defaultDivision()));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::feedback, 1 }, "Feedback",
                    NormalisableRange<float> (0.0f, maxFeedback * 100.0f, 0.1f), 35.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::tone, 1 }, "Tone",
                    NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f, bipolar));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::age, 1 }, "Age",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::width, 1 }, "Width",
                    NormalisableRange<float> (0.0f, 150.0f, 0.1f), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::msFocus, 1 }, "M/S Focus",
                    NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f, bipolar));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::mode, 1 }, "Mode",
                    StringArray { "Stereo", "Ping-Pong", "Mid-Side" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::mix, 1 }, "Mix",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::offset, 1 }, "Offset",
                    NormalisableRange<float> (-50.0f, 50.0f, 0.1f), 0.0f, bipct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::duck, 1 }, "Ducking",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::timeChange, 1 }, "Time Change",
                    StringArray { "Tape", "Jump" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::pingPongStart, 1 }, "Ping-Pong Start",
                    StringArray { "L", "R" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::output, 1 }, "Output",
                    NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                    AudioParameterFloatAttributes().withLabel ("dB")
                        .withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1); })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::bypass, 1 }, "Bypass", false));
}

void DelayProcessor::addRandomRanges (Randomizer& r, bool syncMode)
{
    // Feedback 15 a 75 % ; au-dela (jusqu'a 100 %) seulement si Amount est eleve.
    r.add (IDs::feedback, 15.0f, 75.0f, 15.0f, 100.0f);
    r.add (IDs::mix,      10.0f, 40.0f);
    r.add (IDs::tone,    -60.0f, 60.0f);
    r.add (IDs::age,       0.0f, 70.0f, 0.0f, 100.0f);
    r.add (IDs::width,    60.0f, 150.0f);
    r.add (IDs::msFocus, -70.0f, 70.0f);
    r.add (IDs::mode,      0.0f, 2.0f);
    r.add (IDs::offset,  -20.0f, 20.0f, -50.0f, 50.0f);
    // Duck : jamais tire au sort (il efface l'echo pendant le jeu, sans que ca se voie)
    r.add (IDs::pingPongStart, 0.0f, 1.0f);
    if (syncMode)
        r.add (IDs::division, 7.0f, 16.0f);   // 1/16 a 1/2 : divisions musicales uniquement
    else
        r.add (IDs::time, 80.0f, 900.0f);
}

void DelayProcessor::attach (APVTS& state)
{
    params.time          = ccb::rawParam (state, IDs::time);
    params.sync          = ccb::rawParam (state, IDs::sync);
    params.division      = ccb::rawParam (state, IDs::division);
    params.feedback      = ccb::rawParam (state, IDs::feedback);
    params.tone          = ccb::rawParam (state, IDs::tone);
    params.age           = ccb::rawParam (state, IDs::age);
    params.width         = ccb::rawParam (state, IDs::width);
    params.msFocus       = ccb::rawParam (state, IDs::msFocus);
    params.mode          = ccb::rawParam (state, IDs::mode);
    params.mix           = ccb::rawParam (state, IDs::mix);
    params.offset        = ccb::rawParam (state, IDs::offset);
    params.duck          = ccb::rawParam (state, IDs::duck);
    params.timeChange    = ccb::rawParam (state, IDs::timeChange);
    params.pingPongStart = ccb::rawParam (state, IDs::pingPongStart);
    params.output        = ccb::rawParam (state, IDs::output);
    params.bypass        = ccb::rawParam (state, IDs::bypass);
    isAttached = true;
}

DelayProcessor::Settings DelayProcessor::settingsFrom (APVTS& state)
{
    DelayProcessor d;
    d.attach (state);
    return d.readSettings();
}

DelayProcessor::Settings DelayProcessor::readRawSettings() const noexcept
{
    if (! isAttached)
        return manual;

    Settings s;
    s.timeMs        = params.time->load();
    s.sync          = params.sync->load() > 0.5f;
    s.division      = juce::jlimit (0, numDivisions - 1, juce::roundToInt (params.division->load()));
    s.feedback      = params.feedback->load() * 0.01f;
    s.tone          = params.tone->load() * 0.01f;
    s.age           = params.age->load() * 0.01f;
    s.width         = params.width->load() * 0.01f;
    s.msFocus       = params.msFocus->load() * 0.01f;
    s.mode          = (Mode) juce::jlimit (0, 2, juce::roundToInt (params.mode->load()));
    s.mix           = params.mix->load() * 0.01f;
    s.offset        = params.offset->load() * 0.01f;
    s.duck          = params.duck->load() * 0.01f;
    s.timeChange    = params.timeChange->load() > 0.5f ? TimeChange::jump : TimeChange::tape;
    s.pingPongStart = params.pingPongStart->load() > 0.5f ? 1 : 0;
    s.outputDb      = params.output->load();
    s.bypass        = params.bypass->load() > 0.5f;
    return s;
}

//==============================================================================
void DelayProcessor::setTempo (double bpm) noexcept
{
    if (std::isfinite (bpm) && bpm >= 20.0 && bpm <= 999.0)
        tempoBpm.store (bpm, std::memory_order_relaxed);
}

std::optional<double> DelayProcessor::tempoFrom (juce::AudioPlayHead* playHead) noexcept
{
    if (playHead == nullptr)
        return std::nullopt;
    if (const auto pos = playHead->getPosition())
        if (const auto bpm = pos->getBpm())
            return *bpm;
    return std::nullopt;
}

//==============================================================================
void DelayProcessor::prepare (double newSampleRate, int)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    fs = (float) sampleRate;

    // 4 s + marge pour la modulation (wow) et l'interpolation.
    const int needed = (int) std::ceil (sampleRate * (maxDelaySeconds + 0.05)) + 16;
    const int size = detail::nextPow2 (needed);
    lineL.assign ((size_t) size, 0.0f);
    lineR.assign ((size_t) size, 0.0f);
    lineMask = size - 1;
    minDelaySamples = 4.0;
    maxDelaySamples = (double) maxDelaySeconds * sampleRate;

    const double sm = smoothingSeconds;
    for (auto* s : { &feedbackSm, &widthSm, &focusSm, &mixSm, &outputSm, &duckSm, &panSm })
        s->reset (sampleRate, sm);
    toneSm.reset (sampleRate, toneSmoothing);
    ageSm.reset (sampleRate, toneSmoothing);
    bypassSm.reset (sampleRate, bypassSeconds);

    duckAtt = 1.0f - std::exp (-1.0f / (0.004f * fs));
    duckRel = 1.0f - std::exp (-1.0f / (0.15f * fs));   // l'echo revient vite entre les notes
    meterRelease = std::exp (-1.0f / (::ccb::meterRelease * fs));

    hissHp.set (sampleRate, 900.0, 0.6);
    hissRelease = std::exp (-1.0f / (0.3f * fs));
    reset();
}

void DelayProcessor::reset()
{
    std::fill (lineL.begin(), lineL.end(), 0.0f);
    std::fill (lineR.begin(), lineR.end(), 0.0f);
    writePos = 0;
    for (auto& c : chains) c.reset();
    hissHp.reset();
    hissEnv = 0.0f;
    wowPhase = flutterPhase = flutterPhase2 = 0.0;
    wowDrift = wowDriftTarget = 0.0f;
    duckEnv = 0.0f; duckGain = 1.0f;
    inPeak = echoPeak = 0.0f;
    inputMeter = 0.0f; echoMeter = 0.0f;

    updateBlockTargets (readSettings(), true);
}

void DelayProcessor::updateBlockTargets (const Settings& s, bool immediate) noexcept
{
    auto set = [immediate] (Smoother& sm, float v)
    {
        if (immediate) sm.setCurrentAndTargetValue (v);
        else           sm.setTargetValue (v);
    };

    set (feedbackSm, juce::jlimit (0.0f, maxFeedback, s.feedback));
    set (toneSm,     juce::jlimit (-1.0f, 1.0f, s.tone));
    set (ageSm,      juce::jlimit (0.0f, 1.0f, s.age));
    set (widthSm,    juce::jlimit (0.0f, 1.5f, s.width));
    set (focusSm,    juce::jlimit (-1.0f, 1.0f, s.msFocus));
    set (mixSm,      juce::jlimit (0.0f, 1.0f, s.mix));
    set (outputSm,   dbToGain (juce::jlimit (-24.0f, 12.0f, s.outputDb)));
    set (bypassSm,   s.bypass ? 1.0f : 0.0f);
    set (duckSm,     juce::jlimit (0.0f, 1.0f, s.duck));
    set (panSm,      s.pingPongStart == 1 ? 1.0f : 0.0f);

    timeChange = s.timeChange;

    const int m = (int) s.mode;
    if (immediate)
    {
        modeFrom = modeTo = m;
        modeFade = 1.0f;

        const double base = baseTimeMs (s, getTempo()) * 0.001 * sampleRate;
        const double off  = base * (1.0 + juce::jlimit (-0.5f, 0.5f, s.offset));
        head1 = {}; head2 = {};
        head1.current = juce::jlimit (minDelaySamples, maxDelaySamples, base);
        head2.current = juce::jlimit (minDelaySamples, maxDelaySamples, off);
        updateFilters();
    }
    else if (m != modeTo && modeFade >= 1.0f)
    {
        // Changement de mode : fondu entre l'ancien et le nouveau routage.
        modeFrom = modeTo;
        modeTo = m;
        modeFade = 0.0f;
        chains[modeTo].reset();
    }
}

void DelayProcessor::updateFilters() noexcept
{
    const float tone = toneSm.getCurrentValue();
    const float age  = ageSm.getCurrentValue();

    float hpHz, lpHz;
    toneCutoffs (tone, hpHz, lpHz);
    detail::Svf hp, lp;
    hp.set (sampleRate, hpHz, 0.6);
    lp.set (sampleRate, lpHz, 0.707);
    for (auto& c : chains)
    {
        c.hp.g = hp.g; c.hp.k = hp.k; c.hp.a1 = hp.a1; c.hp.a2 = hp.a2; c.hp.a3 = hp.a3;
        c.lp.g = lp.g; c.lp.k = lp.k; c.lp.a1 = lp.a1; c.lp.a2 = lp.a2; c.lp.a3 = lp.a3;
    }

    const float fc = juce::jmin (ageCutoff (age), 0.45f * fs);
    ageLpCoef = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * fc / fs);
    // Les filtres de boucle retardent un peu le signal (surtout quand Tone assombrit) :
    // on lit d'autant plus tot, pour que les repetitions tombent pile sur le temps regle.
    const double w0 = juce::MathConstants<double>::twoPi * juce::jmin ((double) lpHz, 0.45 * sampleRate) / sampleRate;
    loopGroupDelay = 1.414 / (2.0 * std::tan (0.5 * w0)) + (double) ageLpBlend (age) * (1.0 - ageLpCoef) / ageLpCoef;
    satCeiling = saturationCeiling (age);
    satEven = 0.05f * age;
    hissGain = 0.0005f * age * age;
    const float wear = age * std::sqrt (age);       // a^1.5 : discret au debut
    wowDepth = wear * 0.0011f * fs;                 // jusqu'a 1.1 ms
    flutterDepth = wear * 0.00006f * fs;            // jusqu'a 60 us
}

//==============================================================================
inline float DelayProcessor::readLine (const float* line, double d) const noexcept
{
    // Interpolation d'Hermite 4 points (3e ordre) a la position (ecriture - d).
    const double pos = (double) writePos - d;
    const double fl = std::floor (pos);
    const float t = (float) (pos - fl);
    const int i = (int) fl;
    const float xm1 = line[(i - 1) & lineMask];
    const float x0  = line[i & lineMask];
    const float x1  = line[(i + 1) & lineMask];
    const float x2  = line[(i + 2) & lineMask];
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * t + c2) * t + c1) * t + x0;
}

inline float DelayProcessor::readHead (const float* line, const Head& h, float mod) const noexcept
{
    auto clampD = [this] (double d) { return juce::jlimit (minDelaySamples, maxDelaySamples + 32.0, d - loopGroupDelay); };
    const float a = readLine (line, clampD (h.current + mod));
    if (! h.fading)
        return a;
    const float b = readLine (line, clampD (h.next + mod));
    return a + (b - a) * h.fade;
}

void DelayProcessor::advanceHead (Head& h, double target, float glideK, float maxRate, bool jump) noexcept
{
    if (h.fading)
    {
        h.fade += 1.0f / (jumpFadeSeconds * fs);
        if (h.fade >= 1.0f)
        {
            h.current = h.next;
            h.fading = false;
            h.fade = 0.0f;
        }
        return;
    }

    const double diff = target - h.current;
    if (jump && std::abs (diff) > juce::jmax (1.0, 0.003 * h.current))
    {
        h.next = target;
        h.fading = true;
        h.fade = 0.0f;
        return;
    }

    if (std::abs (diff) < 1.0e-6)
    {
        h.current = target;
        return;
    }
    // Glissement : la bande accelere / ralentit (variation de pitch), vitesse bornee.
    h.current += juce::jlimit ((double) -maxRate, (double) maxRate, diff * (double) glideK);
}

inline float DelayProcessor::loopProcess (Chain& c, int ch, float x) noexcept
{
    // Tete d'enregistrement : saturation douce type bande (+ un peu d'harmonique paire)
    x = satCeiling * std::tanh (x / satCeiling) + satEven * x * x;
    // Tone (bande vintage, assombrit ou amincit a chaque passage)
    x = c.hp.highPass (x, ch);
    x = c.lp.lowPass (x, ch);
    // Usure : perte d'aigus supplementaire
    c.ageLp[ch] += ageLpCoef * (x - c.ageLp[ch]);
    const float blend = ageLpBlend (ageSm.getCurrentValue());
    return x + (c.ageLp[ch] - x) * blend;
}

void DelayProcessor::processMode (int mode, float a1, float b1, float a2, float b2, float inL, float inR,
                                  float& wL, float& wR, float& outL, float& outR) noexcept
{
    auto& c = chains[mode];
    const float fb = feedbackSm.getCurrentValue();

    if (mode == (int) Mode::midSide)
    {
        const float m = 0.5f * (a1 + b1);           // Mid, au temps de base
        const float s = 0.5f * (a2 - b2);           // Side, au temps decale
        const float wm = loopProcess (c, 0, 0.5f * (inL + inR) + fb * m);
        const float ws = loopProcess (c, 1, 0.5f * (inL - inR) + fb * s);
        wL = wm + ws;
        wR = wm - ws;
        const float focus = focusSm.getCurrentValue();
        const float gM = focus <= 0.0f ? 1.0f : 1.0f - focus;
        const float gS = focus >= 0.0f ? 1.0f : 1.0f + focus;
        outL = gM * m + gS * s;
        outR = gM * m - gS * s;
        return;
    }

    const float rL = a1, rR = b2;
    if (mode == (int) Mode::pingPong)
    {
        // Entree sommee en mono, envoyee du cote de depart ; la boucle croise L <-> R.
        const float mono = 0.5f * (inL + inR);
        const float pan = panSm.getCurrentValue();
        wL = loopProcess (c, 0, mono * (1.0f - pan) + fb * rR);
        wR = loopProcess (c, 1, mono * pan + fb * rL);
    }
    else
    {
        wL = loopProcess (c, 0, inL + fb * rL);
        wR = loopProcess (c, 1, inR + fb * rR);
    }

    const float w = widthSm.getCurrentValue();
    const float mid = 0.5f * (rL + rR), side = 0.5f * (rL - rR) * w;
    outL = mid + side;
    outR = mid - side;
}

//==============================================================================
void DelayProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples == 0 || numChannels == 0 || lineL.empty())
        return;

    float* chL = buffer.getWritePointer (0);
    float* chR = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;

    const Settings s = readSettings();
    updateBlockTargets (s, false);

    const double bpm = getTempo();
    const double baseMs = baseTimeMs (s, bpm);
    const double target1 = juce::jlimit (minDelaySamples, maxDelaySamples, baseMs * 0.001 * sampleRate);
    const double target2 = juce::jlimit (minDelaySamples, maxDelaySamples,
                                         target1 * (1.0 + juce::jlimit (-0.5f, 0.5f, s.offset)));
    const bool jump = timeChange == TimeChange::jump;
    const float glideK = jump ? 1.0f / (0.02f * fs) : 1.0f / (tapeGlideSeconds * fs);
    const float maxRate = jump ? 0.05f : tapeMaxRate;
    const float modeInc = 1.0f / (modeFadeSeconds * fs);
    const double twoPi = juce::MathConstants<double>::twoPi;

    float* const L = lineL.data();
    float* const R = lineR.data();

    for (int start = 0; start < numSamples; start += subBlock)
    {
        const int n = juce::jmin (subBlock, numSamples - start);

        // --- Par sous-bloc : filtres, wow, ducking -------------------------
        toneSm.skip (n);
        ageSm.skip (n);
        updateFilters();

        if (rng.next() > 0.96f)                       // derive lente et aleatoire du wow
            wowDriftTarget = rng.next();
        wowRate = juce::jlimit (0.45f, 1.1f, wowRate + 0.004f * rng.next());

        float duckTarget = 1.0f;
        {
            const float duck = duckSm.getCurrentValue();
            if (duck > 0.0f)
            {
                // Ducking doux : courbe progressive (un peu de Duck = a peine 1 dB), il ne
                // s'engage qu'au-dessus de -30 dB et plafonne a -18 dB a 100 %.
                const float envDb = 20.0f * std::log10 (duckEnv + 1.0e-9f);
                const float x = juce::jlimit (0.0f, 1.0f, (envDb + 30.0f) / 24.0f);
                duckTarget = dbToGain (-18.0f * duck * std::sqrt (duck) * x);
            }
        }
        const float duckStep = (duckTarget - duckGain) / (float) n;

        for (int i = start; i < start + n; ++i)
        {
            const float inL = chL[i];
            const float inR = chR != nullptr ? chR[i] : inL;

            feedbackSm.getNextValue(); widthSm.getNextValue(); focusSm.getNextValue(); panSm.getNextValue();
            duckSm.getNextValue();
            const float mix = mixSm.getNextValue();
            const float outGain = outputSm.getNextValue();
            const float bp = bypassSm.getNextValue();

            // --- Temps de retard (glissement / fondu) + wow & flutter ---------
            advanceHead (head1, target1, glideK, maxRate, jump);
            advanceHead (head2, target2, glideK, maxRate, jump);

            wowPhase += twoPi * wowRate / sampleRate;
            flutterPhase += twoPi * 6.8 / sampleRate;
            flutterPhase2 += twoPi * 11.3 / sampleRate;
            if (wowPhase > twoPi) wowPhase -= twoPi;
            if (flutterPhase > twoPi) flutterPhase -= twoPi;
            if (flutterPhase2 > twoPi) flutterPhase2 -= twoPi;
            wowDrift += 0.00005f * (wowDriftTarget - wowDrift);
            float mod = 0.0f;
            if (wowDepth > 0.0f)
                mod = wowDepth * (0.65f * (float) std::sin (wowPhase) + 0.35f * wowDrift)
                    + flutterDepth * ((float) std::sin (flutterPhase) + 0.4f * (float) std::sin (flutterPhase2));

            const float a1 = readHead (L, head1, mod), b1 = readHead (R, head1, mod);
            const float a2 = readHead (L, head2, mod), b2 = readHead (R, head2, mod);

            // --- Routage selon le mode (fondu lors d'un changement) -----------
            float wL, wR, eL, eR;
            processMode (modeTo, a1, b1, a2, b2, inL, inR, wL, wR, eL, eR);
            if (modeFade < 1.0f)
            {
                float wL0, wR0, eL0, eR0;
                processMode (modeFrom, a1, b1, a2, b2, inL, inR, wL0, wR0, eL0, eR0);
                const float f = modeFade;
                wL = wL0 + (wL - wL0) * f;  wR = wR0 + (wR - wR0) * f;
                eL = eL0 + (eL - eL0) * f;  eR = eR0 + (eR - eR0) * f;
                modeFade = juce::jmin (1.0f, modeFade + modeInc);
            }

            // --- Souffle, limiteur de boucle, ecriture ----------------------
            // Souffle dose par le son qui circule (entree + echos) : plein au-dessus de -60 dBFS,
            // proportionnel en dessous. Gain de boucle du souffle sur lui-meme < 1 : il s'eteint.
            {
                const float lvl = std::max ({ std::abs (inL), std::abs (inR), std::abs (a1), std::abs (b1), std::abs (a2), std::abs (b2) });
                hissEnv = lvl > hissEnv ? lvl : hissEnv * hissRelease;
                if (hissEnv < 1.0e-9f) hissEnv = 0.0f;
            }
            if (hissGain > 0.0f && hissEnv > 0.0f)
            {
                const float g = hissGain * juce::jmin (1.0f, hissEnv * 1000.0f);
                wL += g * hissHp.highPass (hissRng.next(), 0);
                wR += g * hissHp.highPass (hissRng.next(), 1);
            }
            L[writePos] = softLimit (wL, loopKnee, loopRoom);
            R[writePos] = softLimit (wR, loopKnee, loopRoom);
            writePos = (writePos + 1) & lineMask;

            // --- Sortie ------------------------------------------------------
            duckGain += duckStep;
            const float dryG = juce::jmin (1.0f, 2.0f * (1.0f - mix));
            const float wetG = juce::jmin (1.0f, 2.0f * mix) * duckGain;
            eL = softLimit (eL, wetKnee, wetRoom);
            eR = softLimit (eR, wetKnee, wetRoom);

            const float oL = (inL * dryG + eL * wetG) * outGain;
            const float oR = (inR * dryG + eR * wetG) * outGain;

            chL[i] = bp <= 0.0f ? oL : oL + (inL - oL) * bp;
            if (chR != nullptr)
                chR[i] = bp <= 0.0f ? oR : oR + (inR - oR) * bp;

            // --- Ducking (enveloppe de l'entree) et mesures -----------------
            const float e = juce::jmax (std::abs (inL), std::abs (inR));
            duckEnv += (e > duckEnv ? duckAtt : duckRel) * (e - duckEnv);
            inPeak = juce::jmax (e, inPeak * meterRelease);
            echoPeak = juce::jmax (juce::jmax (std::abs (eL), std::abs (eR)) * wetG, echoPeak * meterRelease);
        }
        duckGain = duckTarget;
    }

    inputMeter.store (inPeak, std::memory_order_relaxed);
    echoMeter.store (echoPeak, std::memory_order_relaxed);
    const double shownD = head1.fading && head1.fade > 0.5f ? head1.next : head1.current;
    currentDelayMs.store ((float) (shownD * 1000.0 / sampleRate), std::memory_order_relaxed);
}

//==============================================================================
float DelayProcessor::loopPassGain (float tone, float age) noexcept
{
    float hpHz, lpHz;
    toneCutoffs (tone, hpHz, lpHz);
    const float ageHz = ageCutoff (age);
    const float blend = ageLpBlend (age);

    // Spectre "type synthe" : moyenne ponderee de |H|^2 sur quelques frequences.
    constexpr float freqs[]   = { 110.0f, 250.0f, 600.0f, 1200.0f, 2500.0f, 5000.0f, 9000.0f };
    constexpr float weights[] = { 1.0f,   1.0f,   1.0f,   1.0f,    0.8f,    0.5f,    0.3f };
    float num = 0.0f, den = 0.0f;
    for (size_t i = 0; i < std::size (freqs); ++i)
    {
        const float f = freqs[i];
        const float hp = 1.0f / (1.0f + std::pow (hpHz / f, 4.0f));
        const float lp = 1.0f / (1.0f + std::pow (f / lpHz, 4.0f));
        const float ag = std::sqrt (1.0f / (1.0f + (f / ageHz) * (f / ageHz)));
        const float a = 1.0f + (ag - 1.0f) * blend;
        num += weights[i] * hp * lp * a * a;
        den += weights[i];
    }
    // La saturation d'usure retire encore un peu de niveau aux repetitions fortes.
    return std::sqrt (num / den) * (1.0f - 0.06f * juce::jlimit (0.0f, 1.0f, age));
}

int DelayProcessor::computeEchoes (const Settings& s, double bpm, float maxTimeMs, std::vector<Echo>& out)
{
    out.clear();
    const float t1 = (float) baseTimeMs (s, bpm);
    const float t2 = juce::jlimit (minTimeMs, maxDelaySeconds * 1000.0f, t1 * (1.0f + juce::jlimit (-0.5f, 0.5f, s.offset)));
    const float h = loopPassGain (s.tone, s.age);
    const float fb = juce::jlimit (0.0f, maxFeedback, s.feedback);
    constexpr int maxEchoes = 96;
    constexpr float minLevel = 0.004f;

    auto levelOf = [h, fb] (int n)
    {
        // n-ieme repetition : n passages dans la boucle, (n - 1) fois le feedback.
        float l = h;
        for (int k = 1; k < n; ++k)
        {
            l *= fb * h;
            if (l > 1.0f) return 1.0f;   // auto-oscillation : bornee par le limiteur
        }
        return juce::jmin (l, 1.0f);
    };

    auto series = [&] (float period, EchoSide side, float gain)
    {
        if (gain < 0.001f) return;
        for (int n = 1; (int) out.size() < maxEchoes; ++n)
        {
            const float t = period * (float) n;
            const float l = levelOf (n) * gain;
            if (t > maxTimeMs || l < minLevel || (n > 1 && fb <= 0.0f)) break;
            out.push_back ({ t, l, side, n });
        }
    };

    switch (s.mode)
    {
        case Mode::stereo:
            if (std::abs (t2 - t1) < 0.5f)
                series (t1, EchoSide::both, 1.0f);
            else
            {
                series (t1, EchoSide::left, 1.0f);
                series (t2, EchoSide::right, 1.0f);
            }
            break;

        case Mode::pingPong:
        {
            bool left = s.pingPongStart == 0;
            float t = left ? t1 : t2;
            for (int n = 1; (int) out.size() < maxEchoes; ++n)
            {
                const float l = levelOf (n);
                if (t > maxTimeMs || l < minLevel || (n > 1 && fb <= 0.0f)) break;
                out.push_back ({ t, l, left ? EchoSide::left : EchoSide::right, n });
                left = ! left;
                t += left ? t1 : t2;
            }
            break;
        }

        case Mode::midSide:
        {
            const float focus = juce::jlimit (-1.0f, 1.0f, s.msFocus);
            series (t1, EchoSide::mid,  focus <= 0.0f ? 1.0f : 1.0f - focus);
            series (t2, EchoSide::side, focus >= 0.0f ? 1.0f : 1.0f + focus);
            break;
        }
    }
    return (int) out.size();
}

//==============================================================================
DelayProcessor::Settings DelayProcessor::readSettings() const noexcept
{
    auto s = readRawSettings();
    const float k = intensity.load (std::memory_order_relaxed);
    if (k < 0.9999f)
        applyIntensity (s, k);
    return s;
}

void DelayProcessor::applyIntensity (Settings& s, float k) noexcept
{
    k = juce::jlimit (0.0f, 1.0f, k);
    s.mix *= k;
    if (k < 0.001f)
        s.bypass = true;
}

} // namespace ccb
