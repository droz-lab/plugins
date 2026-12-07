#include "NoiseProcessor.h"
#include "util/ParamSource.h"

namespace ccb
{

using APVTS = juce::AudioProcessorValueTreeState;
using namespace noise;

//==============================================================================
// Constantes du modele (reglees a l'oreille, a ajuster ici)
//==============================================================================
namespace
{
    constexpr float smoothingSeconds   = 0.04f;   // lissage des potards
    constexpr float filterSmoothing    = 0.06f;   // lissage des frequences HP / LP
    constexpr float bypassSeconds      = 0.02f;
    constexpr float typeFadeSeconds    = 0.03f;   // crossfade lors d'un changement de type
    constexpr float transportFadeOut   = 0.35f;   // le bruit s'eteint en douceur a l'arret
    constexpr float transportFadeIn    = 0.05f;
    // Porte de silence : entree sous -80 dBFS pendant 0,3 s -> le bruit s'eteint en 0,6 s ;
    // il revient en 0,05 s des que le son reprend. Pendant le jeu, rien ne change.
    constexpr float silenceThreshold   = 1.0e-4f;
    constexpr float silenceHoldSeconds = 0.3f;
    constexpr float silenceFadeOut     = 0.6f;
    constexpr float silenceFadeIn      = 0.002f;  // rouverte avant l'attaque du suiveur d'enveloppe
    constexpr float envToToneOctaves   = 4.0f;    // amplitude max de l'Env -> Tone
    constexpr float dcBlockHz          = 6.0f;
    constexpr float meterSeconds       = 0.05f;
    constexpr float peakReleaseSeconds = 0.012f;  // detecteur de crete rapide (colle au signal)
    constexpr float peakHoldSeconds    = 0.02f;   // maintien de crete : pas d'ondulation sur les basses

    juce::String dbText (float v, float minDb)
    {
        return v <= minDb + 0.05f ? juce::String ("-inf") : juce::String (v, 1);
    }

    juce::String hzText (float v)
    {
        return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + "k" : juce::String (juce::roundToInt (v));
    }

    juce::NormalisableRange<float> freqRange (float lo, float hi, float centre)
    {
        juce::NormalisableRange<float> r (lo, hi, 0.1f);
        r.setSkewForCentre (centre);
        return r;
    }

    juce::NormalisableRange<float> msRange (float lo, float hi, float centre, float step)
    {
        juce::NormalisableRange<float> r (lo, hi, step);
        r.setSkewForCentre (centre);
        return r;
    }

    /** Texte -> valeur pour les niveaux : "-inf" (ou "inf", "off") = minimum. */
    float parseDb (const juce::String& text, float minDb)
    {
        const auto t = text.trim().toLowerCase();
        if (t.contains ("inf") || t == "off")
            return minDb;
        return t.getFloatValue();
    }

    inline float levelToGain (float db) noexcept { return db <= NoiseProcessor::levelMinDb + 0.05f ? 0.0f : dbToGain (db); }
}

//==============================================================================
void NoiseProcessor::addParameters (APVTS::ParameterLayout& layout)
{
    using namespace juce;
    const auto pct = AudioParameterFloatAttributes().withLabel ("%");
    const auto bipct = AudioParameterFloatAttributes().withLabel ("%")
                           .withStringFromValueFunction ([] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 0); });
    const auto levelDb = AudioParameterFloatAttributes().withLabel ("dB")
                             .withStringFromValueFunction ([] (float v, int) { return dbText (v, levelMinDb); })
                             .withValueFromStringFunction ([] (const String& t) { return parseDb (t, levelMinDb); });
    const auto hz = AudioParameterFloatAttributes().withLabel ("Hz")
                        .withStringFromValueFunction ([] (float v, int) { return hzText (v); });
    const auto ms = AudioParameterFloatAttributes().withLabel ("ms")
                        .withStringFromValueFunction ([] (float v, int) { return v < 10.0f ? String (v, 1) : String (roundToInt (v)); });
    const auto db = AudioParameterFloatAttributes().withLabel ("dB")
                        .withStringFromValueFunction ([] (float v, int) { return String (v, 1); });

    StringArray types;
    for (int t = 0; t < numTypes; ++t)
        types.add (noiseTypeNames()[t]);

    for (int s = 0; s < numSlots; ++s)
    {
        const auto& id = slotIDs (s);
        const String n = s == 0 ? "A " : "B ";
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id.on, 1 }, n + "On", s == 0));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id.type, 1 }, n + "Type", types,
                                                            s == 0 ? (int) NoiseType::vinyl : (int) NoiseType::tapeHiss));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.level, 1 }, n + "Level",
                                                           NormalisableRange<float> (levelMinDb, 0.0f, 0.1f), -30.0f, levelDb));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.texture, 1 }, n + "Texture",
                                                           NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, pct));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.age, 1 }, n + "Age",
                                                           NormalisableRange<float> (0.0f, 100.0f, 0.1f), 30.0f, pct));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.hp, 1 }, n + "HP",
                                                           freqRange (20.0f, 2000.0f, 200.0f), 20.0f, hz));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.lp, 1 }, n + "LP",
                                                           freqRange (1000.0f, 20000.0f, 5000.0f), 20000.0f, hz));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id.width, 1 }, n + "Width",
                                                           NormalisableRange<float> (0.0f, 100.0f, 0.1f), 80.0f, pct));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id.envFollow, 1 }, n + "Env Follow", true));
    }

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::humFreq, 1 }, "Hum Freq",
                                                        StringArray { "50 Hz", "60 Hz" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { IDs::detectSource, 1 }, "Detect Source",
                                                        StringArray { "Sum", "Max" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::detectHpf, 1 }, "Detect HPF",
                                                       freqRange (20.0f, 1000.0f, 150.0f), 80.0f, hz));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::attack, 1 }, "Attack",
                                                       msRange (0.1f, 200.0f, 15.0f, 0.01f), 2.0f, ms));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::release, 1 }, "Release",
                                                       msRange (10.0f, 3000.0f, 300.0f, 0.1f), 80.0f, ms));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::sensitivity, 1 }, "Sensitivity",
                                                       NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f, db));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::threshold, 1 }, "Threshold",
                                                       NormalisableRange<float> (thresholdMinDb, thresholdMaxDb, 0.1f), -48.0f, db));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::envAmount, 1 }, "Env Amount",
                                                       NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 50.0f, bipct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::floor, 1 }, "Floor",
                                                       NormalisableRange<float> (floorMinDb, 0.0f, 0.1f), floorMinDb,
                                                       AudioParameterFloatAttributes().withLabel ("dB")
                                                           .withStringFromValueFunction ([] (float v, int) { return dbText (v, floorMinDb); })
                                                           .withValueFromStringFunction ([] (const String& t) { return parseDb (t, floorMinDb); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::envToTone, 1 }, "Env > Tone",
                                                       NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f, bipct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::mix, 1 }, "Mix",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::dry, 1 }, "Dry",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::noiseOnly, 1 }, "Noise Only", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::stopWithTransport, 1 }, "Stop With Transport", true));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::output, 1 }, "Output",
                                                       NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, db));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::bypass, 1 }, "Bypass", false));
}

void NoiseProcessor::addRandomRanges (Randomizer& r)
{
    for (int s = 0; s < numSlots; ++s)
    {
        const auto& id = slotIDs (s);
        r.add (id.type,    0.0f, (float) (numTypes - 1));
        // Niveaux discrets (-45 a -18 dB) ; la plage s'elargit seulement si Amount est eleve.
        r.add (id.level,  -45.0f, -18.0f, -60.0f, -8.0f);
        r.add (id.texture, 10.0f, 90.0f);
        r.add (id.age,      0.0f, 80.0f);
        r.add (id.hp,      20.0f, 400.0f);
        r.add (id.lp,    4000.0f, 20000.0f);
        r.add (id.width,   30.0f, 100.0f);
    }
    r.add (IDs::detectHpf,   40.0f, 300.0f);
    r.add (IDs::attack,       1.0f, 60.0f);
    r.add (IDs::release,     80.0f, 1200.0f);
    r.add (IDs::threshold,  -60.0f, -30.0f);
    r.add (IDs::envAmount, -100.0f, 100.0f);
    r.add (IDs::floor,      -60.0f, -20.0f);
    r.add (IDs::envToTone,  -60.0f, 60.0f);
    r.add (IDs::mix,         70.0f, 100.0f);
}

void NoiseProcessor::attach (APVTS& state)
{
    for (int s = 0; s < numSlots; ++s)
    {
        const auto& id = slotIDs (s);
        auto& p = params.slot[s];
        p.on        = ccb::rawParam (state, id.on);
        p.type      = ccb::rawParam (state, id.type);
        p.level     = ccb::rawParam (state, id.level);
        p.texture   = ccb::rawParam (state, id.texture);
        p.age       = ccb::rawParam (state, id.age);
        p.hp        = ccb::rawParam (state, id.hp);
        p.lp        = ccb::rawParam (state, id.lp);
        p.width     = ccb::rawParam (state, id.width);
        p.envFollow = ccb::rawParam (state, id.envFollow);
    }
    params.humFreq           = ccb::rawParam (state, IDs::humFreq);
    params.detectSource      = ccb::rawParam (state, IDs::detectSource);
    params.detectHpf         = ccb::rawParam (state, IDs::detectHpf);
    params.attack            = ccb::rawParam (state, IDs::attack);
    params.release           = ccb::rawParam (state, IDs::release);
    params.sensitivity       = ccb::rawParam (state, IDs::sensitivity);
    params.threshold         = ccb::rawParam (state, IDs::threshold);
    params.envAmount         = ccb::rawParam (state, IDs::envAmount);
    params.floor             = ccb::rawParam (state, IDs::floor);
    params.envToTone         = ccb::rawParam (state, IDs::envToTone);
    params.mix               = ccb::rawParam (state, IDs::mix);
    params.dry               = ccb::rawParam (state, IDs::dry);
    params.noiseOnly         = ccb::rawParam (state, IDs::noiseOnly);
    params.stopWithTransport = ccb::rawParam (state, IDs::stopWithTransport);
    params.output            = ccb::rawParam (state, IDs::output);
    params.bypass            = ccb::rawParam (state, IDs::bypass);
    isAttached = true;
}

NoiseProcessor::Settings NoiseProcessor::readRawSettings() const noexcept
{
    if (! isAttached)
        return manual;

    Settings s;
    for (int i = 0; i < numSlots; ++i)
    {
        const auto& p = params.slot[i];
        auto& o = s.slot[i];
        o.on        = p.on->load() > 0.5f;
        o.type      = static_cast<NoiseType> (juce::jlimit (0, numTypes - 1, (int) p.type->load()));
        o.levelDb   = p.level->load();
        o.texture   = p.texture->load() * 0.01f;
        o.age       = p.age->load() * 0.01f;
        o.hpHz      = p.hp->load();
        o.lpHz      = p.lp->load();
        o.width     = p.width->load() * 0.01f;
        o.envFollow = p.envFollow->load() > 0.5f;
    }
    s.humHz             = params.humFreq->load() > 0.5f ? 60.0f : 50.0f;
    s.detect            = params.detectSource->load() > 0.5f ? DetectSource::max : DetectSource::sum;
    s.detectHpfHz       = params.detectHpf->load();
    s.attackMs          = params.attack->load();
    s.releaseMs         = params.release->load();
    s.sensitivityDb     = params.sensitivity->load();
    s.thresholdDb       = params.threshold->load();
    s.envAmount         = params.envAmount->load() * 0.01f;
    s.floorDb           = params.floor->load();
    s.envToTone         = params.envToTone->load() * 0.01f;
    s.mix               = params.mix->load() * 0.01f;
    s.dry               = params.dry->load() * 0.01f;
    s.noiseOnly         = params.noiseOnly->load() > 0.5f;
    s.stopWithTransport = params.stopWithTransport->load() > 0.5f;
    s.outputDb          = params.output->load();
    s.bypass            = params.bypass->load() > 0.5f;
    return s;
}

NoiseProcessor::Transport NoiseProcessor::transportFrom (juce::AudioPlayHead* playHead) noexcept
{
    if (playHead == nullptr)
        return Transport::unknown;
    const auto pos = playHead->getPosition();
    if (! pos.hasValue())
        return Transport::unknown;
    return pos->getIsPlaying() ? Transport::playing : Transport::stopped;
}

//==============================================================================
NoiseProcessor::NoiseProcessor()
{
    for (auto& slot : slots)
    {
        slot.gens[(size_t) NoiseType::vinyl]    = std::make_unique<VinylGenerator>();
        slot.gens[(size_t) NoiseType::tapeHiss] = std::make_unique<TapeHissGenerator>();
        slot.gens[(size_t) NoiseType::cassette] = std::make_unique<CassetteGenerator>();
        slot.gens[(size_t) NoiseType::hum]      = std::make_unique<HumGenerator>();
        slot.gens[(size_t) NoiseType::radio]    = std::make_unique<RadioGenerator>();
        slot.gens[(size_t) NoiseType::digital]  = std::make_unique<DigitalGenerator>();
        slot.gens[(size_t) NoiseType::white]    = std::make_unique<ColouredGenerator> (ColouredGenerator::Colour::white);
        slot.gens[(size_t) NoiseType::pink]     = std::make_unique<ColouredGenerator> (ColouredGenerator::Colour::pink);
        slot.gens[(size_t) NoiseType::brown]    = std::make_unique<ColouredGenerator> (ColouredGenerator::Colour::brown);
    }
}

NoiseProcessor::~NoiseProcessor() = default;

void NoiseProcessor::prepare (double newSampleRate, int /*maximumBlockSize*/)
{
    // Traitement par sous-blocs de taille fixe : aucun tampon a allouer,
    // et le rendu ne depend pas de la taille des blocs de l'hote.
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    fs = (float) sampleRate;

    for (auto& slot : slots)
    {
        for (auto& g : slot.gens)
            g->prepare (sampleRate);
        for (auto* sm : { &slot.onSm, &slot.levelSm, &slot.textureSm, &slot.ageSm, &slot.widthSm })
            sm->reset (sampleRate, smoothingSeconds);
        slot.hpSm.reset (sampleRate, filterSmoothing);
        slot.lpSm.reset (sampleRate, filterSmoothing);
    }
    for (auto* sm : { &sensitivitySm, &thresholdSm, &envAmountSm, &floorSm, &envToToneSm,
                      &mixSm, &drySm, &noiseOnlySm, &outputSm })
        sm->reset (sampleRate, smoothingSeconds);
    bypassSm.reset (sampleRate, bypassSeconds);

    for (auto& f : dcBlock) f.set (dcBlockHz, 0.7071f, fs);
    peakRelease = std::exp (-1.0f / (peakReleaseSeconds * fs));
    peakHoldSamples = juce::jmax (1, (int) std::round (peakHoldSeconds * fs));

    reset();
}

void NoiseProcessor::reset()
{
    current = readSettings();

    for (int s = 0; s < numSlots; ++s)
    {
        auto& slot = slots[s];
        for (size_t t = 0; t < slot.gens.size(); ++t)
            slot.gens[t]->reset (0xC0FFEEu + 7919u * (uint32_t) t + 104729u * (uint32_t) s);
        slot.activeType = (int) current.slot[s].type;
        slot.prevType = -1;
        slot.xfade = 1.0f;
        for (auto& f : slot.hp) f.reset();
        for (auto& f : slot.lp) f.reset();
        slot.activity = 0.0f;
    }
    for (auto& f : detectHp) f.reset();
    for (auto& f : dcBlock) f.reset();
    cachedDetectHpf = -1.0f;
    peak = envSmooth = 0.0f;
    peakHoldCount = 0;
    lastEnvNorm = 0.0f;
    noiseMeter = 0.0f;
    transportGain = (current.stopWithTransport && transport == Transport::stopped) ? 0.0f : 1.0f;
    silenceGain = 1.0f;
    silentSamples = 0;

    setTargets (current, true);
    lastEnvGain = envelopeGainFor (0.0f);
}

void NoiseProcessor::setTargets (const Settings& s, bool immediate) noexcept
{
    auto set = [immediate] (Smoother& sm, float v)
    {
        if (immediate) sm.setCurrentAndTargetValue (v);
        else           sm.setTargetValue (v);
    };

    for (int i = 0; i < numSlots; ++i)
    {
        auto& slot = slots[i];
        const auto& o = s.slot[i];
        set (slot.onSm,      o.on ? 1.0f : 0.0f);
        set (slot.levelSm,   levelToGain (juce::jlimit (levelMinDb, 6.0f, o.levelDb)));
        set (slot.textureSm, clamp01 (o.texture));
        set (slot.ageSm,     clamp01 (o.age));
        set (slot.hpSm,      std::log2 (juce::jlimit (20.0f, 2000.0f, o.hpHz)));
        set (slot.lpSm,      std::log2 (juce::jlimit (1000.0f, 20000.0f, o.lpHz)));
        set (slot.widthSm,   clamp01 (o.width));
        slot.envFollow = o.envFollow;
    }

    set (sensitivitySm, juce::jlimit (-24.0f, 36.0f, s.sensitivityDb));
    set (thresholdSm,   juce::jlimit (thresholdMinDb, thresholdMaxDb, s.thresholdDb));
    set (envAmountSm,   juce::jlimit (-1.0f, 1.0f, s.envAmount));
    set (floorSm,       levelToGain (juce::jlimit (floorMinDb, 0.0f, s.floorDb)));
    set (envToToneSm,   juce::jlimit (-1.0f, 1.0f, s.envToTone));
    set (mixSm,         clamp01 (s.mix));
    set (drySm,         clamp01 (s.dry));
    set (noiseOnlySm,   s.noiseOnly ? 1.0f : 0.0f);
    set (outputSm,      dbToGain (juce::jlimit (-60.0f, 24.0f, s.outputDb)));
    set (bypassSm,      s.bypass ? 1.0f : 0.0f);

    attackSeconds  = juce::jlimit (0.05f, 1000.0f, s.attackMs) * 0.001f;
    releaseSeconds = juce::jlimit (5.0f, 10000.0f, s.releaseMs) * 0.001f;

    if (! juce::exactlyEqual (s.detectHpfHz, cachedDetectHpf))
    {
        cachedDetectHpf = s.detectHpfHz;
        for (auto& f : detectHp) f.set (juce::jlimit (10.0f, 2000.0f, s.detectHpfHz), 0.7071f, fs);
    }
}

/** Gain d'enveloppe : Env Amount melange un bruit constant (1) et un bruit module
    qui suit (env) ou fuit (1 - env) le signal, sans jamais descendre sous Floor. */
float NoiseProcessor::envelopeGainFor (float e) const noexcept
{
    const float amount = envAmountSm.getCurrentValue();
    const float floorG = floorSm.getCurrentValue();
    const float a = std::abs (amount);
    // Le bruit suit le signal dB pour dB : quand le synthe descend de 12 dB, le
    // bruit aussi (au lieu d'une pente lineaire qui le laissait trainer puis
    // tomber d'un coup). Sous le seuil : coupe.
    const float level = e > 0.0f ? dbToGain (envRangeDb * (e - 1.0f)) : 0.0f;
    const float follow = amount >= 0.0f ? level : 1.0f - level;
    const float modulated = floorG + (1.0f - floorG) * follow;
    return (1.0f - a) + a * modulated;
}

//==============================================================================
void NoiseProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
{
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
        float* outR = R != nullptr ? R + start : monoR;
        const float* inR = R != nullptr ? R + start : L + start;
        processChunk (L + start, inR, L + start, outR, n);
    }
}

void NoiseProcessor::processChunk (const float* inL, const float* inR, float* outL, float* outR, int n) noexcept
{
    // Bypass complet et stable : on ne touche a rien (sortie = entree exacte).
    if (bypassSm.getCurrentValue() >= 1.0f && ! bypassSm.isSmoothing())
    {
        // On laisse tout de meme avancer les lissages pour rester coherent.
        for (auto* sm : { &sensitivitySm, &thresholdSm, &envAmountSm, &floorSm, &envToToneSm,
                          &mixSm, &drySm, &noiseOnlySm, &outputSm })
            sm->skip (n);
        envNorm.store (0.0f, std::memory_order_relaxed);
        noiseDb.store (-100.0f, std::memory_order_relaxed);
        return;
    }

    // 1. Suiveur d'enveloppe, echantillon par echantillon (aucune moyenne par bloc) :
    //    a) detecteur de crete rapide (montee instantanee, maintien 20 ms puis
    //       descente ~12 ms), apres le passe-haut de detection ;
    //    b) niveau en dB -> position au-dessus du seuil (0..1) ;
    //    c) Attack (montee exponentielle) / Release appliques a cette position.
    //       Release = temps que met le bruit a s'eteindre completement depuis
    //       le haut de la plage, a vitesse constante en dB (comme une vraie
    //       note qui s'eteint) : aucune traine qui moyenne le signal ;
    //    d) gain du bruit pour chaque echantillon.
    const float sens = dbToGain (sensitivitySm.getNextValue());
    sensitivitySm.skip (n - 1);
    const float thr = thresholdSm.getNextValue();
    thresholdSm.skip (n - 1);
    envAmountSm.skip (n);
    floorSm.skip (n);
    const float toneAmt = envToToneSm.getNextValue();
    envToToneSm.skip (n - 1);

    const bool useMax = current.detect == DetectSource::max;
    const float attCoef = 1.0f - std::exp (-1.0f / (attackSeconds * fs));
    const float relStep = 1.0f / (releaseSeconds * fs);
    const float invRange = 1.0f / envRangeDb;
    float blockPeak = 0.0f, rawPeak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        rawPeak = std::max (rawPeak, std::max (std::abs (inL[i]), std::abs (inR[i])));
        float d;
        if (useMax)
            d = std::max (std::abs (detectHp[0].hp (inL[i])), std::abs (detectHp[1].hp (inR[i])));
        else
            d = std::abs (detectHp[0].hp (0.5f * (inL[i] + inR[i])));
        d *= sens;
        if (d >= peak)               { peak = d; peakHoldCount = peakHoldSamples; }
        else if (peakHoldCount > 0)  --peakHoldCount;
        else                         peak *= peakRelease;
        blockPeak = std::max (blockPeak, peak);

        const float target = clamp01 ((gainToDb (peak) - thr) * invRange);
        if (target > envSmooth) envSmooth += attCoef * (target - envSmooth);
        else                    envSmooth = std::max (target, envSmooth - relStep);
        envGain[i] = envelopeGainFor (envSmooth);
    }
    detectHp[0].sanitize(); detectHp[1].sanitize();
    if (! std::isfinite (peak) || peak < 1.0e-9f) peak = 0.0f;
    if (! std::isfinite (blockPeak)) blockPeak = 0.0f;
    if (! std::isfinite (envSmooth) || envSmooth < 1.0e-6f) envSmooth = 0.0f;

    const float envDb = gainToDb (blockPeak);
    const float e = envSmooth;
    const float gainEnd = envGain[n - 1];
    lastEnvGain = gainEnd;
    lastEnvNorm = e;

    // Env -> Tone : l'enveloppe ouvre (positif) ou ferme (negatif) le passe-bas.
    const float octaves = toneAmt >= 0.0f ? -envToToneOctaves * toneAmt * (1.0f - e)
                                          : -envToToneOctaves * (-toneAmt) * e;
    const float lpMul = std::exp2 (octaves);

    // 2. Transport : fondu vers 0 quand l'hote est a l'arret (si demande)
    const bool mute = current.stopWithTransport && transport == Transport::stopped;
    const float tTarget = mute ? 0.0f : 1.0f;

    // 3. Slots de bruit
    std::fill (busL, busL + n, 0.0f);
    std::fill (busR, busR + n, 0.0f);
    const bool silentByTransport = mute && transportGain <= 0.0f;
    for (int s = 0; s < numSlots; ++s)
    {
        auto& slot = slots[s];
        const bool off = slot.onSm.getCurrentValue() <= 0.0f && ! slot.onSm.isSmoothing();
        const bool mutedLevel = slot.levelSm.getCurrentValue() <= 0.0f && ! slot.levelSm.isSmoothing();
        if (off || mutedLevel || silentByTransport)
        {
            // Rien a calculer : on economise le CPU (les lissages avancent quand meme).
            for (auto* sm : { &slot.onSm, &slot.levelSm, &slot.textureSm, &slot.ageSm,
                              &slot.hpSm, &slot.lpSm, &slot.widthSm })
                sm->skip (n);
            const int wanted = (int) current.slot[s].type;
            if (wanted != slot.activeType) { slot.activeType = wanted; slot.prevType = -1; slot.xfade = 1.0f; }
            slot.activity *= 0.9f;
            slotActivity[(size_t) s].store (slot.activity, std::memory_order_relaxed);
            continue;
        }
        renderSlot (slot, s, n, lpMul);
    }

    // 4. Somme : anti-DC, fondu transport, porte de silence, mesure
    const float tUp = 1.0f / (transportFadeIn * fs), tDown = 1.0f / (transportFadeOut * fs);
    if (rawPeak > silenceThreshold) silentSamples = 0;
    else                            silentSamples = std::min (silentSamples + n, (int) (silenceHoldSeconds * fs) + 1);
    const float sTarget = silenceGateOn && silentSamples > (int) (silenceHoldSeconds * fs) ? 0.0f : 1.0f;
    const float sUp = 1.0f / (silenceFadeIn * fs), sDown = 1.0f / (silenceFadeOut * fs);
    const float meterCoef = timeCoef (meterSeconds, fs);
    for (int i = 0; i < n; ++i)
    {
        if (transportGain < tTarget)      transportGain = std::min (tTarget, transportGain + tUp);
        else if (transportGain > tTarget) transportGain = std::max (tTarget, transportGain - tDown);
        if (silenceGain < sTarget)      silenceGain = std::min (sTarget, silenceGain + sUp);
        else if (silenceGain > sTarget) silenceGain = std::max (sTarget, silenceGain - sDown);
        // Courbe douce (carree) : le fondu sonne naturel.
        const float tg = transportGain * transportGain * silenceGain * silenceGain;
        busL[i] = dcBlock[0].hp (busL[i]) * tg;
        busR[i] = dcBlock[1].hp (busR[i]) * tg;
        const float p = 0.5f * (busL[i] * busL[i] + busR[i] * busR[i]);
        noiseMeter += meterCoef * (p - noiseMeter);
    }
    dcBlock[0].sanitize(); dcBlock[1].sanitize();
    if (! std::isfinite (noiseMeter)) noiseMeter = 0.0f;

    // 5. Sortie : le dry garde son niveau, le bruit s'ajoute par-dessus.
    bool corrupted = false;
    for (int i = 0; i < n; ++i)
    {
        const float mix = mixSm.getNextValue();
        const float dryG = drySm.getNextValue() * (1.0f - noiseOnlySm.getNextValue());
        const float outG = outputSm.getNextValue();
        const float bp = bypassSm.getNextValue();
        const float xl = inL[i], xr = inR[i];

        float yl = (xl * dryG + busL[i] * mix) * outG;
        float yr = (xr * dryG + busR[i] * mix) * outG;
        if (bp > 0.0f)
        {
            yl = yl * (1.0f - bp) + xl * bp;
            yr = yr * (1.0f - bp) + xr * bp;
        }
        if (! std::isfinite (yl) || ! std::isfinite (yr))
        {
            yl = yr = 0.0f;
            corrupted = true;
        }
        outL[i] = yl;
        outR[i] = yr;
    }

    // Mesures pour l'interface
    inputEnvDb.store (envDb, std::memory_order_relaxed);
    envNorm.store (e, std::memory_order_relaxed);
    envGainMeter.store (gainEnd, std::memory_order_relaxed);
    noiseDb.store (10.0f * std::log10 (std::max (noiseMeter, 1.0e-12f)), std::memory_order_relaxed);
    transportMuted.store (mute, std::memory_order_relaxed);

    // Filet de securite : on repart d'etats propres plutot que de rester bloque.
    if (corrupted)
    {
        for (auto& slot : slots)
        {
            for (auto& f : slot.hp) f.reset();
            for (auto& f : slot.lp) f.reset();
        }
        for (auto& f : dcBlock) f.reset();
        peak = envSmooth = 0.0f;
    peakHoldCount = 0;
        noiseMeter = 0.0f;
    }
}

void NoiseProcessor::renderGenerator (Slot& slot, int type, float* l, float* r, int n,
                                      const GenParams& gp, float width) noexcept
{
    auto& gen = *slot.gens[(size_t) type];
    gen.render (l, r, n, gp);

    // Largeur : M/S. A 0 % les deux canaux sont identiques. Pour un bruit
    // decorrele, le niveau percu reste constant quelle que soit la largeur.
    const float comp = gen.isMostlyMono() ? 1.0f : std::sqrt (2.0f / (1.0f + width * width));
    for (int i = 0; i < n; ++i)
    {
        const float m = 0.5f * (l[i] + r[i]) * comp;
        const float s = 0.5f * (l[i] - r[i]) * width * comp;
        l[i] = m + s;
        r[i] = m - s;
    }
}

void NoiseProcessor::renderSlot (Slot& slot, int index, int n, float lpMul) noexcept
{
    // Changement de type : crossfade court a puissance constante.
    const int wanted = (int) current.slot[index].type;
    if (wanted != slot.activeType)
    {
        slot.prevType = slot.activeType;
        slot.activeType = wanted;
        slot.xfade = 0.0f;
        slot.gens[(size_t) wanted]->reset (0xC0FFEEu + 7919u * (uint32_t) wanted + 104729u * (uint32_t) index);
    }

    // Valeurs du sous-bloc (les generateurs les lisent une fois par sous-bloc)
    GenParams gp;
    gp.texture = slot.textureSm.getNextValue(); slot.textureSm.skip (n - 1);
    gp.age     = slot.ageSm.getNextValue();     slot.ageSm.skip (n - 1);
    gp.humHz   = current.humHz;
    const float width = slot.widthSm.getNextValue(); slot.widthSm.skip (n - 1);
    const float hpHz = std::exp2 (slot.hpSm.getNextValue()); slot.hpSm.skip (n - 1);
    float lpHz = std::exp2 (slot.lpSm.getNextValue()); slot.lpSm.skip (n - 1);
    if (slot.envFollow) lpHz *= lpMul;
    lpHz = juce::jlimit (150.0f, 0.45f * fs, juce::jmin (lpHz, 20000.0f));
    for (int c = 0; c < 2; ++c)
    {
        slot.hp[c].set (hpHz, 0.7071f, fs);
        slot.lp[c].set (lpHz, 0.7071f, fs);
    }

    renderGenerator (slot, slot.activeType, tmpL, tmpR, n, gp, width);
    if (slot.prevType >= 0 && slot.xfade < 1.0f)
    {
        renderGenerator (slot, slot.prevType, genL, genR, n, gp, width);
        const float step = 1.0f / (typeFadeSeconds * fs);
        for (int i = 0; i < n; ++i)
        {
            slot.xfade = std::min (1.0f, slot.xfade + step);
            const float gIn = std::sin (0.5f * kPi * slot.xfade), gOut = std::cos (0.5f * kPi * slot.xfade);
            tmpL[i] = tmpL[i] * gIn + genL[i] * gOut;
            tmpR[i] = tmpR[i] * gIn + genR[i] * gOut;
        }
        if (slot.xfade >= 1.0f) slot.prevType = -1;
    }

    // Tone, niveau, enveloppe
    const bool follow = slot.envFollow;
    float act = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float eg = follow ? envGain[i] : 1.0f;
        const float g = slot.levelSm.getNextValue() * slot.onSm.getNextValue() * eg;
        const float yl = slot.lp[0].lp (slot.hp[0].hp (tmpL[i])) * g;
        const float yr = slot.lp[1].lp (slot.hp[1].hp (tmpR[i])) * g;
        busL[i] += yl;
        busR[i] += yr;
        act = std::max (act, std::abs (yl) + std::abs (yr));
    }
    for (int c = 0; c < 2; ++c) { slot.hp[c].sanitize(); slot.lp[c].sanitize(); }

    const float actNorm = clamp01 (act * 8.0f);
    slot.activity = std::max (actNorm, slot.activity * 0.95f);
    slotActivity[(size_t) index].store (slot.activity, std::memory_order_relaxed);
}

//==============================================================================
NoiseProcessor::Settings NoiseProcessor::readSettings() const noexcept
{
    auto s = readRawSettings();
    const float k = intensity.load (std::memory_order_relaxed);
    if (k < 0.9999f)
        applyIntensity (s, k);
    return s;
}

void NoiseProcessor::applyIntensity (Settings& s, float k) noexcept
{
    k = juce::jlimit (0.0f, 1.0f, k);
    s.mix *= k;
    if (k < 0.001f)
        s.bypass = true;
}

} // namespace ccb
