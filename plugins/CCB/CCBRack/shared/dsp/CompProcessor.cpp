#include "CompProcessor.h"
#include "util/ParamSource.h"

namespace ccb
{

using APVTS = juce::AudioProcessorValueTreeState;

namespace
{
    constexpr float smoothingSeconds = 0.03f;   // lissage des potards : 30 ms
    constexpr float bypassSeconds    = 0.02f;
    constexpr float modeFadeSeconds  = 0.03f;   // fondu entre modeles : 30 ms

    juce::String fromUtf8 (const char* s) { return juce::String::fromUTF8 (s); }

    juce::String formatMs (float ms)
    {
        if (ms < 1.0f)    return juce::String (juce::roundToInt (ms * 1000.0f)) + fromUtf8 (" µs");
        if (ms < 10.0f)   return juce::String (ms, 2) + " ms";
        if (ms < 100.0f)  return juce::String (ms, 1) + " ms";
        if (ms < 1000.0f) return juce::String (juce::roundToInt (ms)) + " ms";
        return juce::String (ms / 1000.0f, 2) + " s";
    }

    /** Lit "12 ms", "0.5 s", "300 us"... et renvoie des millisecondes. */
    float parseMs (const juce::String& t)
    {
        const auto s = t.trim().toLowerCase();
        float v = s.retainCharacters ("0123456789.-").getFloatValue();
        if (s.contains ("us") || s.contains (fromUtf8 ("µs"))) v *= 0.001f;
        else if (s.endsWith ("s") && ! s.endsWith ("ms")) v *= 1000.0f;
        return v;
    }

    /** Position (0..1) dont la conversion donne ms : recherche par dichotomie
        (les courbes sont toutes croissantes). */
    float invert (float (*fn) (comp::Mode, float) noexcept, comp::Mode m, float ms) noexcept
    {
        float lo = 0.0f, hi = 1.0f;
        for (int k = 0; k < 40; ++k)
        {
            const float mid = 0.5f * (lo + hi);
            (fn (m, mid) < ms ? lo : hi) = mid;
        }
        return 0.5f * (lo + hi);
    }

    comp::Mode modeOf (const juce::AudioParameterChoice* p)
    {
        return (comp::Mode) juce::jlimit (0, 2, p != nullptr ? p->getIndex() : 1);
    }
}

//==============================================================================
float CompProcessor::attackMs  (Mode m, float p) noexcept { return comp::attackMsFor (m, p); }
float CompProcessor::releaseMs (Mode m, float p) noexcept { return comp::releaseMsFor (m, p); }
float CompProcessor::attackPositionForMs  (Mode m, float ms) noexcept { return invert (&comp::attackMsFor, m, ms); }
float CompProcessor::releasePositionForMs (Mode m, float ms) noexcept { return invert (&comp::releaseMsFor, m, ms); }

//==============================================================================
void CompProcessor::addParameters (APVTS::ParameterLayout& layout)
{
    using namespace juce;
    const auto pct = AudioParameterFloatAttributes().withLabel ("%");
    const auto db  = AudioParameterFloatAttributes().withLabel ("dB");

    auto mode = std::make_unique<AudioParameterChoice> (ParameterID { IDs::mode, 1 }, "Mode",
                                                        StringArray { "Opto", "VCA", "FET" }, 1);
    auto allButtons = std::make_unique<AudioParameterBool> (ParameterID { IDs::allButtons, 1 }, "All Buttons", false);

    // Les textes d'Attack, Release et Ratio dependent du modele choisi : ils lisent le
    // parametre Mode (meme proprietaire, meme duree de vie).
    auto* modeP = mode.get();
    auto* abmP  = allButtons.get();

    auto ratioText = [modeP, abmP] (float v, int)
    {
        switch (modeOf (modeP))
        {
            case comp::Mode::fet:  return abmP->get() ? String ("ALL") : String (juce::roundToInt (comp::fetRatioStep (v))) + ":1";
            case comp::Mode::opto: return fromUtf8 ("≈") + String (comp::optoRatio (v), 1) + ":1";
            case comp::Mode::vca:
            default:               return String (v, v < 10.0f ? 1 : 0) + ":1";
        }
    };
    auto attackText  = [modeP] (float v, int)
    {
        const auto m = modeOf (modeP);
        return (m == comp::Mode::opto ? fromUtf8 ("≈ ") : String()) + formatMs (comp::attackMsFor (m, v));
    };
    auto releaseText = [modeP] (float v, int)
    {
        const auto m = modeOf (modeP);
        return (m == comp::Mode::opto ? fromUtf8 ("≈ ") : String()) + formatMs (comp::releaseMsFor (m, v));
    };
    auto attackParse  = [modeP] (const String& t) { return invert (&comp::attackMsFor,  modeOf (modeP), parseMs (t)); };
    auto releaseParse = [modeP] (const String& t) { return invert (&comp::releaseMsFor, modeOf (modeP), parseMs (t)); };

    NormalisableRange<float> ratioRange (1.0f, 20.0f, 0.01f);
    ratioRange.setSkewForCentre (4.0f);
    NormalisableRange<float> hpfRange (20.0f, 500.0f, 0.1f);
    hpfRange.setSkewForCentre (90.0f);

    layout.add (std::move (mode));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::threshold, 1 }, "Threshold",
                                                       NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -18.0f, db));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::ratio, 1 }, "Ratio", ratioRange, 4.0f,
                                                       AudioParameterFloatAttributes()
                                                           .withStringFromValueFunction (ratioText)
                                                           .withValueFromStringFunction ([] (const String& t) { return t.upToFirstOccurrenceOf (":", false, false)
                                                                                                                          .retainCharacters ("0123456789.").getFloatValue(); })));
    layout.add (std::move (allButtons));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::attack, 1 }, "Attack",
                                                       NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.6f,
                                                       AudioParameterFloatAttributes()
                                                           .withStringFromValueFunction (attackText)
                                                           .withValueFromStringFunction (attackParse)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::release, 1 }, "Release",
                                                       NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.45f,
                                                       AudioParameterFloatAttributes()
                                                           .withStringFromValueFunction (releaseText)
                                                           .withValueFromStringFunction (releaseParse)));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::autoRelease, 1 }, "Auto Release", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::knee, 1 }, "Knee",
                                                       NormalisableRange<float> (0.0f, 24.0f, 0.1f), 6.0f, db));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::detect, 1 }, "Detect",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
                                                       AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
                                                       {
                                                           if (v < 0.5f)  return String ("Peak");
                                                           if (v > 99.5f) return String ("RMS");
                                                           return String (juce::roundToInt (v)) + "% RMS";
                                                       })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::scHpf, 1 }, "SC HPF", hpfRange, 20.0f,
                                                       AudioParameterFloatAttributes().withLabel ("Hz")
                                                           .withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v)); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::stereoLink, 1 }, "Stereo Link",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::color, 1 }, "Color",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 40.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::makeup, 1 }, "Makeup",
                                                       NormalisableRange<float> (0.0f, 24.0f, 0.1f), 0.0f, db));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::autoMakeup, 1 }, "Auto Makeup", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::mix, 1 }, "Mix",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, pct));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { IDs::output, 1 }, "Output",
                                                       NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, db));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { IDs::bypass, 1 }, "Bypass", false));
}

void CompProcessor::addRandomRanges (Randomizer& r)
{
    r.add (IDs::mode,       0.0f,   2.0f);
    r.add (IDs::threshold, -30.0f, -6.0f);
    r.add (IDs::ratio,      1.5f,   6.0f);
    r.add (IDs::attack,     0.25f,  0.8f);
    r.add (IDs::release,    0.2f,   0.75f);
    r.add (IDs::knee,       0.0f,  12.0f);
    r.add (IDs::detect,     0.0f, 100.0f);
    r.add (IDs::autoRelease, 0.0f,  1.0f);
    r.add (IDs::scHpf,     20.0f, 200.0f);
    r.add (IDs::color,     10.0f,  75.0f);
    r.add (IDs::mix,       50.0f, 100.0f);
    // All Buttons : seulement quand Amount est eleve (>= 70 %)
    r.add (IDs::allButtons, 0.0f,   1.0f, 0.7f);
}

void CompProcessor::attach (APVTS& state)
{
    params.mode        = ccb::rawParam (state, IDs::mode);
    params.threshold   = ccb::rawParam (state, IDs::threshold);
    params.ratio       = ccb::rawParam (state, IDs::ratio);
    params.allButtons  = ccb::rawParam (state, IDs::allButtons);
    params.attack      = ccb::rawParam (state, IDs::attack);
    params.release     = ccb::rawParam (state, IDs::release);
    params.autoRelease = ccb::rawParam (state, IDs::autoRelease);
    params.knee        = ccb::rawParam (state, IDs::knee);
    params.detect      = ccb::rawParam (state, IDs::detect);
    params.scHpf       = ccb::rawParam (state, IDs::scHpf);
    params.stereoLink  = ccb::rawParam (state, IDs::stereoLink);
    params.color       = ccb::rawParam (state, IDs::color);
    params.makeup      = ccb::rawParam (state, IDs::makeup);
    params.autoMakeup  = ccb::rawParam (state, IDs::autoMakeup);
    params.mix         = ccb::rawParam (state, IDs::mix);
    params.output      = ccb::rawParam (state, IDs::output);
    params.bypass      = ccb::rawParam (state, IDs::bypass);
    isAttached = true;
}

CompProcessor::Settings CompProcessor::readRawSettings() const noexcept
{
    if (! isAttached)
        return manual;

    Settings s;
    s.mode        = (Mode) juce::jlimit (0, 2, (int) params.mode->load());
    s.thresholdDb = params.threshold->load();
    s.ratio       = params.ratio->load();
    s.allButtons  = params.allButtons->load() > 0.5f;
    s.attack      = params.attack->load();
    s.release     = params.release->load();
    s.autoRelease = params.autoRelease->load() > 0.5f;
    s.kneeDb      = params.knee->load();
    s.detect      = params.detect->load() * 0.01f;
    s.scHpfHz     = params.scHpf->load();
    s.stereoLink  = params.stereoLink->load() * 0.01f;
    s.color       = params.color->load() * 0.01f;
    s.makeupDb    = params.makeup->load();
    s.autoMakeup  = params.autoMakeup->load() > 0.5f;
    s.mix         = params.mix->load() * 0.01f;
    s.outputDb    = params.output->load();
    s.bypass      = params.bypass->load() > 0.5f;
    return s;
}

//==============================================================================
CompProcessor::CompProcessor() = default;
CompProcessor::~CompProcessor() = default;

comp::Engine& CompProcessor::engine (Mode m) noexcept
{
    switch (m)
    {
        case Mode::opto: return opto;
        case Mode::fet:  return fet;
        case Mode::vca:
        default:         return vca;
    }
}

void CompProcessor::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate;
    maxBlockSize = juce::jmax (1, maximumBlockSize);

    for (auto* e : { (comp::Engine*) &opto, (comp::Engine*) &vca, (comp::Engine*) &fet })
        e->prepare (sampleRate, maxBlockSize);

    dryDelay = vca.getLatencySamples();   // identique pour les trois moteurs
    latency.store (dryDelay, std::memory_order_relaxed);
    int len = 1;
    while (len < dryDelay + 2) len <<= 1;
    for (auto& b : dryRing) b.assign ((size_t) len, 0.0f);
    dryMask = len - 1;

    const auto n = (size_t) maxBlockSize;
    for (auto* v : { &pThr, &pRatio, &pFetRatio, &pAbm, &pAtt, &pRel, &pAutoRel, &pKnee, &pDetect,
                     &pHpf, &pLink, &pColor, &pMakeup, &pAutoMk, &grA, &grB })
        v->assign (n, 0.0f);
    wetA.setSize (2, maxBlockSize);
    wetB.setSize (2, maxBlockSize);
    dryOut.setSize (2, maxBlockSize);

    block.thresholdDb = pThr.data();   block.ratio = pRatio.data();   block.fetRatio = pFetRatio.data();
    block.allButtons = pAbm.data();    block.attack = pAtt.data();    block.release = pRel.data();
    block.autoRelease = pAutoRel.data(); block.kneeDb = pKnee.data(); block.detect = pDetect.data();
    block.scHpfHz = pHpf.data();       block.link = pLink.data();     block.color = pColor.data();
    block.makeupDb = pMakeup.data();   block.autoMakeup = pAutoMk.data();

    for (auto* s : { &thresholdSm, &ratioSm, &fetRatioSm, &abmSm, &attackSm, &releaseSm, &autoRelSm, &kneeSm,
                     &detectSm, &scHpfSm, &linkSm, &colorSm, &makeupSm, &autoMakeupSm, &mixSm, &outputSm })
        s->reset (sampleRate, smoothingSeconds);
    bypassSm.reset (sampleRate, bypassSeconds);
    fadeStep = (float) (1.0 / (modeFadeSeconds * sampleRate));

    reset();
}

void CompProcessor::reset()
{
    const auto s = readSettings();
    for (auto* e : { (comp::Engine*) &opto, (comp::Engine*) &vca, (comp::Engine*) &fet })
        e->reset();
    for (auto& b : dryRing) std::fill (b.begin(), b.end(), 0.0f);
    dryWrite = 0;

    activeMode = fadingMode = s.mode;
    activeModeAtomic.store ((int) s.mode, std::memory_order_relaxed);
    fading = false;
    fadePos = 1.0f;
    grDb.store (0.0f);
    inDb.store (-100.0f);
    outDb.store (-100.0f);
    setTargets (s, true);
}

void CompProcessor::setTargets (const Settings& s, bool immediate) noexcept
{
    auto set = [immediate] (Smoother& sm, float v)
    {
        if (immediate) sm.setCurrentAndTargetValue (v);
        else           sm.setTargetValue (v);
    };

    set (thresholdSm,  juce::jlimit (-80.0f, 0.0f, s.thresholdDb));
    set (ratioSm,      juce::jlimit (1.0f, 20.0f, s.ratio));
    set (fetRatioSm,   comp::fetRatioStep (s.ratio));
    set (abmSm,        s.allButtons ? 1.0f : 0.0f);
    set (attackSm,     juce::jlimit (0.0f, 1.0f, s.attack));
    set (releaseSm,    juce::jlimit (0.0f, 1.0f, s.release));
    set (autoRelSm,    s.autoRelease ? 1.0f : 0.0f);
    set (kneeSm,       juce::jlimit (0.0f, 24.0f, s.kneeDb));
    set (detectSm,     juce::jlimit (0.0f, 1.0f, s.detect));
    set (scHpfSm,      juce::jlimit (20.0f, 500.0f, s.scHpfHz));
    set (linkSm,       juce::jlimit (0.0f, 1.0f, s.stereoLink));
    set (colorSm,      juce::jlimit (0.0f, 1.0f, s.color));
    set (makeupSm,     juce::jlimit (0.0f, 24.0f, s.makeupDb));
    set (autoMakeupSm, s.autoMakeup ? 1.0f : 0.0f);
    set (mixSm,        juce::jlimit (0.0f, 1.0f, s.mix));
    set (outputSm,     comp::dbToGain (juce::jlimit (-60.0f, 24.0f, s.outputDb)));
    set (bypassSm,     s.bypass ? 1.0f : 0.0f);
}

void CompProcessor::startModeChange (Mode newMode) noexcept
{
    // Retour vers le modele qui etait en train de partir : on inverse le fondu.
    if (fading && newMode == fadingMode)
    {
        std::swap (activeMode, fadingMode);
        fadePos = 1.0f - juce::jmax (0.0f, fadePos);
        return;
    }

    // Le nouveau moteur demarre avec la reduction de gain qu'on entend maintenant.
    float g[2];
    for (int c = 0; c < 2; ++c)
    {
        g[c] = engine (activeMode).currentGr (c);
        if (fading)
        {
            const float w = juce::jmax (0.0f, fadePos);
            g[c] = w * g[c] + (1.0f - w) * engine (fadingMode).currentGr (c);
        }
    }

    fadingMode = activeMode;
    activeMode = newMode;
    auto& e = engine (newMode);
    e.reset();
    e.seed (g);
    fading = true;
    // Le moteur entrant tourne d'abord sans etre entendu, le temps que ses filtres
    // (suréchantillonnage, EQ) se remplissent : sinon leur demarrage a froid claquerait.
    fadePos = -(float) (2 * dryDelay + 32) * fadeStep;
}

//==============================================================================
void CompProcessor::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numCh = juce::jmin (2, buffer.getNumChannels());
    const int total = buffer.getNumSamples();
    if (numCh == 0 || total == 0 || pThr.empty())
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

void CompProcessor::processChunk (float* const* ch, int numCh, int n) noexcept
{
    const auto s = readSettings();
    if (s.mode != activeMode)
        startModeChange (s.mode);
    setTargets (s, false);

    // 1. Parametres lisses, une valeur par echantillon
    for (int i = 0; i < n; ++i)
    {
        const auto k = (size_t) i;
        pThr[k] = thresholdSm.getNextValue();   pRatio[k] = ratioSm.getNextValue();
        pFetRatio[k] = fetRatioSm.getNextValue(); pAbm[k] = abmSm.getNextValue();
        pAtt[k] = attackSm.getNextValue();      pRel[k] = releaseSm.getNextValue();
        pAutoRel[k] = autoRelSm.getNextValue(); pKnee[k] = kneeSm.getNextValue();
        pDetect[k] = detectSm.getNextValue();   pHpf[k] = scHpfSm.getNextValue();
        pLink[k] = linkSm.getNextValue();       pColor[k] = colorSm.getNextValue();
        pMakeup[k] = makeupSm.getNextValue();   pAutoMk[k] = autoMakeupSm.getNextValue();
    }

    // 2. Copie du signal d'entree, retardee de la latence ; niveau d'entree
    float inSq[2] {};
    for (int i = 0; i < n; ++i)
    {
        const int r = (dryWrite - dryDelay) & dryMask;
        for (int c = 0; c < numCh; ++c)
        {
            const float x = ch[c][i];
            inSq[c] += x * x;
            dryRing[c][(size_t) dryWrite] = x;
            dryOut.getWritePointer (c)[i] = dryRing[c][(size_t) r];
        }
        dryWrite = (dryWrite + 1) & dryMask;
    }

    // 3. Moteur(s)
    float* a[2] = { wetA.getWritePointer (0), wetA.getWritePointer (1) };
    float* b[2] = { wetB.getWritePointer (0), wetB.getWritePointer (1) };
    engine (activeMode).process (ch, a, numCh, n, block, grA.data());
    if (fading)
        engine (fadingMode).process (ch, b, numCh, n, block, grB.data());

    // 4. Fondu entre moteurs, mix, sortie, bypass
    float outSq[2] {}, grSum = 0.0f;
    bool corrupted = false;
    for (int i = 0; i < n; ++i)
    {
        float w = 1.0f;
        if (fading)
        {
            fadePos = juce::jmin (1.0f, fadePos + fadeStep);
            w = juce::jmax (0.0f, fadePos);
        }
        const float mix = mixSm.getNextValue();
        const float outGain = outputSm.getNextValue();
        const float bp = bypassSm.getNextValue();
        grSum += w * grA[(size_t) i] + (1.0f - w) * (fading ? grB[(size_t) i] : 0.0f);

        for (int c = 0; c < numCh; ++c)
        {
            float wet = a[c][i];
            if (fading) wet = w * wet + (1.0f - w) * b[c][i];
            const float dry = dryOut.getReadPointer (c)[i];
            float out = (wet * mix + dry * (1.0f - mix)) * outGain;
            out = out * (1.0f - bp) + dry * bp;
            if (! std::isfinite (out))
            {
                out = 0.0f;
                corrupted = true;
            }
            outSq[c] += out * out;
            ch[c][i] = out;
        }
    }
    if (fading && fadePos >= 1.0f)
        fading = false;

    // 5. Mesures
    const float inv = 1.0f / (float) n;
    float inMax = 0.0f, outMax = 0.0f;
    for (int c = 0; c < numCh; ++c)
    {
        inMax  = juce::jmax (inMax,  inSq[c] * inv);
        outMax = juce::jmax (outMax, outSq[c] * inv);
    }
    grDb.store (std::isfinite (grSum) ? grSum * inv : 0.0f, std::memory_order_relaxed);
    inDb.store  (juce::jmax (-100.0f, 10.0f * std::log10 (inMax  + 1.0e-12f)), std::memory_order_relaxed);
    outDb.store (juce::jmax (-100.0f, 10.0f * std::log10 (outMax + 1.0e-12f)), std::memory_order_relaxed);
    activeModeAtomic.store ((int) activeMode, std::memory_order_relaxed);

    // Filet de securite : une valeur non finie -> on repart d'etats propres (sans allocation).
    if (corrupted)
        for (auto* e : { (comp::Engine*) &opto, (comp::Engine*) &vca, (comp::Engine*) &fet })
            e->reset();
}

//==============================================================================
CompProcessor::Settings CompProcessor::readSettings() const noexcept
{
    auto s = readRawSettings();
    const float k = intensity.load (std::memory_order_relaxed);
    if (k < 0.9999f)
        applyIntensity (s, k);
    return s;
}

void CompProcessor::applyIntensity (Settings& s, float k) noexcept
{
    k = juce::jlimit (0.0f, 1.0f, k);
    s.thresholdDb *= k;
    s.ratio = 1.0f + (s.ratio - 1.0f) * k;
    s.makeupDb *= k; s.color *= k;
    if (k < 0.001f)
        s.bypass = true;
}

} // namespace ccb
