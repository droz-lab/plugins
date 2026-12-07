#include "GranularEngine.h"
#include <cmath>

namespace ccb::granular
{

namespace
{
    constexpr int tableSize = 1024;

    /** Tables des 5 fenetres de grain (forme symetrique, avant deformation). */
    struct WindowTables
    {
        std::array<std::array<float, tableSize + 2>, numWindows> t {};

        WindowTables()
        {
            const float g0 = std::exp (-0.5f * std::pow (0.5f / 0.16f, 2.0f));
            for (int i = 0; i <= tableSize + 1; ++i)
            {
                const float x = juce::jmin (1.0f, (float) i / (float) tableSize);
                t[0][(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * x);
                t[1][(size_t) i] = juce::jmax (0.0f, (std::exp (-0.5f * std::pow ((x - 0.5f) / 0.16f, 2.0f)) - g0) / (1.0f - g0));
                t[2][(size_t) i] = 1.0f - std::abs (2.0f * x - 1.0f);
                t[3][(size_t) i] = juce::jlimit (0.0f, 1.0f, juce::jmin (x, 1.0f - x) * 5.0f);
                // Percu : attaque tres courte, decroissance exponentielle, fondu final
                t[4][(size_t) i] = juce::jmin (1.0f, x * 60.0f) * std::exp (-x * 4.5f) * juce::jmin (1.0f, (1.0f - x) * 20.0f);
            }
        }
    };

    const WindowTables& windowTables()
    {
        static const WindowTables w;
        return w;
    }

    inline float readHermite (const float* d, int frames, double pos) noexcept
    {
        const int i = (int) std::floor (pos);
        const float f = (float) (pos - i);
        float xm1, x0, x1, x2;
        if (i >= 1 && i + 2 < frames)
        {
            xm1 = d[i - 1]; x0 = d[i]; x1 = d[i + 1]; x2 = d[i + 2];
        }
        else
        {
            auto at = [d, frames] (int k) { return (k >= 0 && k < frames) ? d[k] : 0.0f; };
            xm1 = at (i - 1); x0 = at (i); x1 = at (i + 1); x2 = at (i + 2);
        }
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }

    inline double wrap01 (double x) noexcept { return x - std::floor (x); }

    inline float load (const std::atomic<float>* p, float fallback) noexcept
    {
        return p != nullptr ? p->load (std::memory_order_relaxed) : fallback;
    }
}

//==============================================================================
float GranularEngine::windowValue (int window, float t, float shape) noexcept
{
    window = juce::jlimit (0, numWindows - 1, window);
    t = juce::jlimit (0.0f, 1.0f, t);
    // Forme : deplace le sommet de la fenetre (0 = attaque seche, 1 = attaque lente)
    const float peak = 0.04f + 0.92f * juce::jlimit (0.0f, 1.0f, shape);
    const float u = t < peak ? 0.5f * t / peak : 0.5f + 0.5f * (t - peak) / (1.0f - peak);
    const float x = u * (float) tableSize;
    const int i = (int) x;
    const float f = x - (float) i;
    const auto& tab = windowTables().t[(size_t) window];
    return tab[(size_t) i] + f * (tab[(size_t) i + 1] - tab[(size_t) i]);
}

//==============================================================================
void GranularEngine::Env::configure (const Envelope& e, double fs) noexcept
{
    auto inc = [fs] (float ms, float minMs) { return 1.0f / (float) (juce::jmax (minMs, ms) * 0.001 * fs); };
    incA = inc (e.attackMs, 1.0f);
    incH = e.holdMs <= 0.0f ? 1.0f : inc (e.holdMs, 0.1f);
    incD = inc (e.decayMs, 1.0f);
    incR = inc (e.releaseMs, 2.0f);
    sus = juce::jlimit (0.0f, 1.0f, e.sustain);
    cA = e.curveA; cD = e.curveD; cR = e.curveR;
}

float GranularEngine::Env::next() noexcept
{
    switch (stage)
    {
        case Stage::idle:
            level = 0.0f;
            break;
        case Stage::attack:
            t += incA;
            if (t >= 1.0f) { level = 1.0f; stage = Stage::hold; t = 0.0f; }
            else level = start + (1.0f - start) * envCurve (t, cA);
            break;
        case Stage::hold:
            level = 1.0f;
            t += incH;
            if (t >= 1.0f) { stage = Stage::decay; t = 0.0f; }
            break;
        case Stage::decay:
            t += incD;
            if (t >= 1.0f) { level = sus; stage = Stage::sustain; t = 0.0f; }
            else level = 1.0f - (1.0f - sus) * envCurve (t, cD);
            break;
        case Stage::sustain:
            level += 0.002f * (sus - level);   // suit le reglage de sustain sans saut
            break;
        case Stage::release:
            t += incR;
            if (t >= 1.0f) { level = 0.0f; stage = Stage::idle; }
            else level = start * (1.0f - envCurve (t, cR));
            break;
    }
    return level;
}

//==============================================================================
GranularEngine::GranularEngine()
    : voices ((size_t) maxVoices)
{
    for (auto& p : playhead) p.store (0.25f);
    for (auto& o : scanOffsetShared) o.store (0.0);
    for (auto& h : playheadHeld) h.store (false);
    windowTables();
}

void GranularEngine::attach (juce::AudioProcessorValueTreeState& state)
{
    auto raw = [&state] (const juce::String& id)
    {
        auto* p = state.getRawParameterValue (id);
        jassert (p != nullptr);
        return p;
    };
    params.playMode = raw (ids::playMode);  params.voices = raw (ids::voices);  params.glide = raw (ids::glide);
    params.envA = raw (ids::envAttack);  params.envH = raw (ids::envHold);  params.envD = raw (ids::envDecay);
    params.envS = raw (ids::envSustain); params.envR = raw (ids::envRelease);
    params.curveA = raw (ids::envCurveA); params.curveD = raw (ids::envCurveD); params.curveR = raw (ids::envCurveR);
    params.scaleRoot = raw (ids::scaleRoot); params.scaleType = raw (ids::scaleType); params.scaleMask = raw (ids::scaleMask);
    for (int i = 0; i < numLanes; ++i)
    {
        auto& l = params.lanes[(size_t) i];
        auto r = [&] (const char* s) { return raw (ids::lane (i, s)); };
        l.tuneSt = r (ids::tuneSt); l.tuneCt = r (ids::tuneCt); l.key = r (ids::key); l.volume = r (ids::volume);
        l.pan = r (ids::pan); l.mute = r (ids::mute); l.solo = r (ids::solo); l.position = r (ids::position);
        l.scan = r (ids::scan); l.spray = r (ids::spray); l.size = r (ids::size); l.density = r (ids::density);
        l.cloud = r (ids::cloud); l.window = r (ids::window); l.shape = r (ids::shape); l.pitch = r (ids::pitch);
        l.random = r (ids::random); l.quant = r (ids::quant); l.octave = r (ids::octave); l.reverse = r (ids::reverse);
        l.spread = r (ids::spread); l.freeze = r (ids::freeze);
        l.sync = r (ids::sync); l.sizeDiv = r (ids::sizeDiv); l.densDiv = r (ids::densDiv);
        l.zoneStart = r (ids::zoneStart); l.zoneEnd = r (ids::zoneEnd);
        l.colorDose = r (ids::colorDose); l.colorInt = r (ids::colorInt);
        l.colors = { r (ids::colorTape), r (ids::colorCrush), r (ids::colorDrive), r (ids::colorFilter) };
        l.warp = r (ids::warp); l.bpm = r (ids::bpm);
        l.lowCut = r (ids::lowCut); l.highCut = r (ids::highCut);
        l.tonal = r (ids::tonal); l.trim = r (ids::trim);
    }
    isAttached = true;
}

GranularEngine::Settings GranularEngine::readSettings() const noexcept
{
    if (! isAttached)
        return manual;

    Settings s;
    s.mode = (PlayMode) juce::jlimit (0, 2, (int) load (params.playMode, 0));
    s.voices = juce::jlimit (1, maxVoices, (int) load (params.voices, 8));
    s.glideMs = load (params.glide, 0);
    s.env.attackMs = load (params.envA, 20);  s.env.holdMs = load (params.envH, 0);
    s.env.decayMs = load (params.envD, 450);  s.env.sustain = load (params.envS, 70) * 0.01f;
    s.env.releaseMs = load (params.envR, 1200);
    s.env.curveA = load (params.curveA, 0);   s.env.curveD = load (params.curveD, 0);  s.env.curveR = load (params.curveR, 0);
    s.scaleRoot = (int) load (params.scaleRoot, 0);
    s.scaleMask = effectiveScaleMask ((int) load (params.scaleType, 0), (int) load (params.scaleMask, 0xfff));
    for (int i = 0; i < numLanes; ++i)
    {
        const auto& p = params.lanes[(size_t) i];
        auto& l = s.lanes[(size_t) i];
        l.tuneSt = (int) load (p.tuneSt, 0);  l.tuneCt = (int) load (p.tuneCt, 0);
        l.key = load (p.key, 1) > 0.5f;       l.volumeDb = load (p.volume, -3);
        l.pan = load (p.pan, 0);              l.mute = load (p.mute, 0) > 0.5f;   l.solo = load (p.solo, 0) > 0.5f;
        l.position = load (p.position, 25) * 0.01f;  l.scan = load (p.scan, 0);  l.spray = load (p.spray, 10) * 0.01f;
        l.sizeMs = load (p.size, 120);        l.density = load (p.density, 15);  l.cloud = load (p.cloud, 1) > 0.5f;
        l.window = (int) load (p.window, 0);  l.shape = load (p.shape, 50) * 0.01f;  l.pitch = (int) load (p.pitch, 0);
        l.randomCt = load (p.random, 0);      l.quant = load (p.quant, 0) > 0.5f;   l.octave = load (p.octave, 0);
        l.reverse = load (p.reverse, 0) * 0.01f;  l.spread = load (p.spread, 40) * 0.01f;  l.freeze = load (p.freeze, 0) > 0.5f;
        l.sync = load (p.sync, 0) > 0.5f;
        l.sizeDiv = juce::jlimit (0, (int) divisions().size() - 1, (int) load (p.sizeDiv, 3));
        l.densDiv = juce::jlimit (0, (int) divisions().size() - 1, (int) load (p.densDiv, 3));
        l.zoneStart = load (p.zoneStart, 0) * 0.01f;  l.zoneEnd = load (p.zoneEnd, 100) * 0.01f;
        l.colorDose = load (p.colorDose, 0) * 0.01f;  l.colorInt = load (p.colorInt, 50) * 0.01f;
        for (size_t c = 0; c < 4; ++c) l.colors[c] = load (p.colors[c], 0) > 0.5f;
        l.warp = load (p.warp, 0) > 0.5f;  l.bpm = load (p.bpm, 120);
        l.lowCut = load (p.lowCut, 20.0f);  l.highCut = load (p.highCut, 20000.0f);
        l.tonal = load (p.tonal, 0.0f) * 0.01f;  l.trimDb = load (p.trim, 0.0f);
    }
    return s;
}

void GranularEngine::prepare (double fs, int maximumBlockSize)
{
    sampleRate = fs;
    maxBlock = juce::jmax (1, maximumBlockSize);
    for (int i = 0; i < numLanes; ++i)
    {
        laneRamp[(size_t) i].assign ((size_t) maxBlock, 0.0f);
        laneGain[(size_t) i].reset (fs, 0.02);
    }
    voiceL.assign ((size_t) maxBlock, 0.0f);
    voiceR.assign ((size_t) maxBlock, 0.0f);
    for (int l = 0; l < numLanes; ++l)
        for (auto* v : { &laneVoiceL[(size_t) l], &laneVoiceR[(size_t) l], &laneOutL[(size_t) l], &laneOutR[(size_t) l] })
            v->assign ((size_t) maxBlock, 0.0f);
    for (auto& f : laneFilters) { f.reset(); f.ready = false; }
    reset();
}

void GranularEngine::reset()
{
    for (auto& v : voices)
    {
        v.env.kill();
        for (auto& c : v.clouds) c.clear();
        v.note = -1;
        v.sustained = false;
    }
    fixed.env.kill();
    for (auto& c : fixed.clouds) c.clear();
    for (auto& f : laneFilters) { f.reset(); f.ready = false; }
    fixedHeld = 0;
    stackSize = 0;
    keyDown.fill (false);
    sustainPedal = false;
    scanOffset.fill (0.0);
    for (int i = 0; i < numLanes; ++i)
        laneGain[(size_t) i].setCurrentAndTargetValue (0.0f);
    activeVoices = 0;
}

float GranularEngine::nextRandom() noexcept
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return (float) (rng >> 8) * (1.0f / 16777216.0f);
}

int GranularEngine::popGrainEvents (GrainEvent* dest, int maxEvents) noexcept
{
    const auto scope = eventFifo.read (juce::jmin (maxEvents, eventFifo.getNumReady()));
    int n = 0;
    for (int i = 0; i < scope.blockSize1; ++i) dest[n++] = events[(size_t) (scope.startIndex1 + i)];
    for (int i = 0; i < scope.blockSize2; ++i) dest[n++] = events[(size_t) (scope.startIndex2 + i)];
    return n;
}

//==============================================================================
// Notes

bool GranularEngine::anythingSounding() const noexcept
{
    if (fixed.env.isActive())
        return true;
    for (int i = 0; i < cur.voices; ++i)
        if (voices[(size_t) i].env.isActive())
            return true;
    return false;
}

void GranularEngine::startVoice (Voice& v, int note, float velocity) noexcept
{
    v.note = note;
    v.velocity = velocity;
    v.targetNote = (float) note;
    v.sustained = false;
    v.age = ++voiceCounter;
    v.env.noteOn();
}

void GranularEngine::noteOn (int note, float velocity) noexcept
{
    // Nouvelle phrase (rien ne sonne) : le Scan repart de la Position
    if (! anythingSounding())
        for (int i = 0; i < numLanes; ++i)
            if (! cur.lanes[(size_t) i].freeze)
                scanOffset[(size_t) i] = 0.0;

    keyDown[(size_t) note] = true;

    // Nuage partage des lanes a hauteur fixe
    if (fixedHeld++ == 0)
    {
        fixed.velocity = velocity;
        fixed.env.noteOn();
    }

    if (cur.mode == PlayMode::poly)
    {
        Voice* target = nullptr;
        for (int i = 0; i < cur.voices && target == nullptr; ++i)   // meme note deja jouee : on la reprend
            if (voices[(size_t) i].note == note && voices[(size_t) i].env.isActive())
                target = &voices[(size_t) i];
        for (int i = 0; i < cur.voices && target == nullptr; ++i)
            if (! voices[(size_t) i].env.isActive())
                target = &voices[(size_t) i];
        if (target == nullptr)   // vol de voix : la plus ancienne en release, sinon la plus ancienne
        {
            for (int pass = 0; pass < 2 && target == nullptr; ++pass)
            {
                juce::uint32 oldest = 0xffffffffu;
                for (int i = 0; i < cur.voices; ++i)
                {
                    auto& v = voices[(size_t) i];
                    if ((pass == 1 || v.env.isReleasing()) && v.age < oldest) { oldest = v.age; target = &v; }
                }
            }
        }
        startVoice (*target, note, velocity);
        target->currentNote = (float) note;
        return;
    }

    // Mono / Legato : une voix, pile des notes tenues
    for (int i = 0; i < stackSize; ++i)
        if (noteStack[(size_t) i] == note)
        {
            std::copy (noteStack.begin() + i + 1, noteStack.begin() + stackSize, noteStack.begin() + i);
            --stackSize;
            break;
        }
    if (stackSize < (int) noteStack.size())
        noteStack[(size_t) stackSize++] = (juce::uint8) note;

    auto& v = voices[0];
    const bool wasActive = v.env.isActive() && ! v.env.isReleasing();
    v.note = note;
    v.targetNote = (float) note;
    v.velocity = velocity;
    v.sustained = false;
    if (cur.glideMs <= 0.0f || ! v.env.isActive())
        v.currentNote = (float) note;
    if (cur.mode == PlayMode::mono || ! wasActive)
        v.env.noteOn();
}

void GranularEngine::noteOff (int note) noexcept
{
    keyDown[(size_t) note] = false;
    if (fixedHeld > 0 && --fixedHeld == 0 && ! sustainPedal)
        fixed.env.noteOff();

    if (cur.mode == PlayMode::poly)
    {
        for (int i = 0; i < maxVoices; ++i)
        {
            auto& v = voices[(size_t) i];
            if (v.note == note && v.env.isActive() && ! v.env.isReleasing())
            {
                if (sustainPedal) v.sustained = true;
                else v.env.noteOff();
            }
        }
        return;
    }

    for (int i = 0; i < stackSize; ++i)
        if (noteStack[(size_t) i] == note)
        {
            std::copy (noteStack.begin() + i + 1, noteStack.begin() + stackSize, noteStack.begin() + i);
            --stackSize;
            break;
        }

    auto& v = voices[0];
    if (stackSize > 0)
    {
        const int back = noteStack[(size_t) stackSize - 1];
        v.note = back;
        v.targetNote = (float) back;
        if (cur.glideMs <= 0.0f)
            v.currentNote = (float) back;
    }
    else if (sustainPedal)
        v.sustained = true;
    else
        v.env.noteOff();
}

void GranularEngine::releaseSustained() noexcept
{
    for (auto& v : voices)
        if (v.sustained)
        {
            v.sustained = false;
            if (! keyDown[(size_t) juce::jlimit (0, 127, v.note)])
                v.env.noteOff();
        }
    if (fixedHeld == 0)
        fixed.env.noteOff();
}

void GranularEngine::handleMidi (const juce::MidiMessage& m) noexcept
{
    if (m.isNoteOn())
        noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())
        noteOff (m.getNoteNumber());
    else if (m.isSustainPedalOn())
        sustainPedal = true;
    else if (m.isSustainPedalOff())
    {
        sustainPedal = false;
        releaseSustained();
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        for (auto& v : voices) { v.sustained = false; v.env.noteOff(); }
        fixed.env.noteOff();
        fixedHeld = 0;
        stackSize = 0;
        keyDown.fill (false);
        if (m.isAllSoundOff())
            reset();
    }
}

//==============================================================================
// Grains

void GranularEngine::spawnGrain (Cloud& c, int lane, const SampleData& s, float noteValue, float velGain, int offset) noexcept
{
    const auto& L = cur.lanes[(size_t) lane];

    if (activeGrains >= maxActiveGrains)
        return;   // plafond global atteint : on saute ce grain
    Grain* g = nullptr;
    for (auto& candidate : c.grains)
        if (! candidate.active) { g = &candidate; break; }
    if (g == nullptr)
        return;   // nuage plein : on saute ce grain
    ++activeGrains;

    // Hauteur : note jouee (ou 60) + Pitch + alea (quantifie ou non) + octave + accord du sample
    float musical = noteValue + (float) L.pitch + (nextRandom() * 2.0f - 1.0f) * L.randomCt * 0.01f;
    if (L.quant)
        musical = quantizeToScale (musical, cur.scaleRoot, cur.scaleMask);
    int oct = 0;
    const float octP = octaveProbability (L.octave);
    if (octP > 0.0f && nextRandom() < octP)
        oct = L.octave < 0.0f ? -1 : 1;
    const float semis = (musical - 60.0f) + 12.0f * (float) oct + (float) L.tuneSt + (float) L.tuneCt * 0.01f;

    const bool rev = nextRandom() < L.reverse;
    const double ratio = std::exp2 ((double) semis / 12.0) * s.sampleRate / sampleRate;

    const int frames = s.numFrames();
    const double z0 = juce::jmin (L.zoneStart, L.zoneEnd), z1 = juce::jmax (L.zoneStart, L.zoneEnd);
    const double startNorm = wrapIntoZone ((double) headNow[(size_t) lane] + (nextRandom() - 0.5f) * L.spray * (z1 - z0), z0, z1);

    const float sizeSec = (float) blockSizeSec[(size_t) lane];
    g->len = juce::jmax (8, (int) (sizeSec * (float) sampleRate));
    g->invLen = 1.0f / (float) g->len;
    g->pos = startNorm * (frames - 1);
    g->inc = rev ? -ratio : ratio;
    g->age = 0;
    g->startOffset = offset;
    g->window = L.window;
    g->shape = L.shape;
    setupColour (*g, L);

    // Niveau : les grains qui se recouvrent s'additionnent, on compense
    const float rate = (float) (sampleRate / juce::jmax (1.0, blockInterval[(size_t) lane]));
    const float overlap = juce::jmax (1.0f, rate * sizeSec);
    const float amp = velGain * trimGain[(size_t) lane] / std::sqrt (overlap);

    float pan = juce::jlimit (-1.0f, 1.0f, L.pan + L.spread * (nextRandom() * 2.0f - 1.0f));
    if (s.audio.getNumChannels() > 1)
    {
        g->gainL = amp * juce::jmin (1.0f, 1.0f - pan);
        g->gainR = amp * juce::jmin (1.0f, 1.0f + pan);
    }
    else
    {
        const float a = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        g->gainL = amp * std::cos (a) * juce::MathConstants<float>::sqrt2;
        g->gainR = amp * std::sin (a) * juce::MathConstants<float>::sqrt2;
    }
    g->active = true;

    // Affichage (abandonne si l'interface ne lit pas)
    const auto scope = eventFifo.write (eventFifo.getFreeSpace() > 0 ? 1 : 0);
    if (scope.blockSize1 > 0)
    {
        auto& e = events[(size_t) scope.startIndex1];
        e.position = (float) startNorm;
        e.duration = sizeSec;
        e.speed = (float) (g->inc * sampleRate / juce::jmax (1, frames));
        e.amp = juce::jmin (1.0f, velGain * 1.2f);
        e.pan = pan;
        e.lane = (juce::int8) lane;
        e.octave = (juce::int8) oct;
        e.colour = (juce::int8) g->colour;
    }
}

void GranularEngine::setupColour (Grain& g, const Lane& L) noexcept
{
    g.colour = -1;
    int enabled[4], count = 0;
    for (int c = 0; c < 4; ++c)
        if (L.colors[(size_t) c]) enabled[count++] = c;
    if (count == 0 || L.colorDose <= 0.0f || nextRandom() >= L.colorDose)
        return;

    g.colour = enabled[juce::jmin (count - 1, (int) (nextRandom() * (float) count))];
    const float ci = g.ci = juce::jlimit (0.0f, 1.0f, L.colorInt);
    const float fs = (float) sampleRate, twoPi = juce::MathConstants<float>::twoPi;
    g.lp[0] = g.lp[1] = g.held[0] = g.held[1] = 0.0f;
    g.ic1[0] = g.ic1[1] = g.ic2[0] = g.ic2[1] = 0.0f;
    g.holdCount = 0;
    switch ((GrainColour) g.colour)
    {
        case GrainColour::tape:     // pleurage, saturation douce, aigus emousses
            g.wowPhase = nextRandom() * twoPi;
            g.wowInc = twoPi * (0.6f + 1.6f * nextRandom()) / fs;
            g.wowDepth = 0.003f + 0.012f * ci;
            g.driveGain = 1.0f + 2.0f * ci;
            g.lpA = 1.0f - std::exp (-twoPi * (12000.0f - 9000.0f * ci) / fs);
            break;
        case GrainColour::crush:    // bits et frequence d'echantillonnage reduits
            g.holdN = 1 + (int) (ci * ci * 14.0f * (0.5f + nextRandom()));
            g.quantStep = 2.0f / std::exp2 (12.0f - 8.0f * ci);
            break;
        case GrainColour::drive:
            g.driveGain = 1.0f + 10.0f * ci;
            g.driveNorm = 0.5f / std::tanh (0.5f * g.driveGain);
            break;
        case GrainColour::filter:   // passe-bas resonant a une frequence tiree au sort
        {
            const float fc = juce::jmin (0.45f * fs, 300.0f * std::exp2 (4.3f * nextRandom()));
            const float gg = std::tan (juce::MathConstants<float>::pi * fc / fs);
            g.svfK = 1.0f / (0.8f + 7.0f * ci);
            g.svfA1 = 1.0f / (1.0f + gg * (gg + g.svfK));
            g.svfA2 = gg * g.svfA1;
            g.svfA3 = gg * g.svfA2;
            break;
        }
        case GrainColour::none: default: break;
    }
}

void GranularEngine::processColour (Grain& g, float& l, float& r) noexcept
{
    auto one = [&g] (float x, int ch) -> float
    {
        switch ((GrainColour) g.colour)
        {
            case GrainColour::tape:
            {
                const float y = std::tanh (x * g.driveGain) / g.driveGain;
                g.lp[ch] += g.lpA * (y - g.lp[ch]);
                return g.lp[ch];
            }
            case GrainColour::crush:
                if (ch == 0 && ++g.holdCount >= g.holdN) g.holdCount = 0;
                if (g.holdCount == 0)
                    g.held[ch] = std::round (x / g.quantStep) * g.quantStep;
                return g.held[ch];
            case GrainColour::drive:
                return std::tanh (x * g.driveGain) * g.driveNorm;
            case GrainColour::filter:
            {
                const float v3 = x - g.ic2[ch];
                const float v1 = g.svfA1 * g.ic1[ch] + g.svfA2 * v3;
                const float v2 = g.ic2[ch] + g.svfA2 * g.ic1[ch] + g.svfA3 * v3;
                g.ic1[ch] = 2.0f * v1 - g.ic1[ch];
                g.ic2[ch] = 2.0f * v2 - g.ic2[ch];
                return v2;
            }
            case GrainColour::none: default: return x;
        }
    };
    l = one (l, 0);
    r = one (r, 1);
}

void GranularEngine::renderCloud (Cloud& c, int lane, float noteValue, float velGain, bool spawn, int start, int n) noexcept
{
    const SampleData* s = blockSample[(size_t) lane];
    if (s == nullptr || s->numFrames() < 4)
    {
        c.clear();
        return;
    }
    const auto& L = cur.lanes[(size_t) lane];

    // 1. Naissances dans ce segment
    if (spawn)
    {
        const double mean = juce::jmax (1.0, blockInterval[(size_t) lane]);
        double cd = c.countdown;
        if (L.sync && ! L.cloud && hostPlaying)
        {
            // Synchrone + Sync, transport en marche : grains poses sur la grille de l'hote
            const double div = divisions()[(size_t) L.densDiv].beats;
            const double ppq = hostPpq + (double) (blockStartSample + start) / sampleRate * hostBpm / 60.0;
            const double next = std::ceil (ppq / div - 1.0e-9) * div;
            cd = (next - ppq) * 60.0 / hostBpm * sampleRate;
        }
        while (cd < (double) n)
        {
            spawnGrain (c, lane, *s, noteValue, velGain, juce::jmax (0, (int) cd));
            // Nuage : intervalles aleatoires (Poisson) ; Synchrone : reguliers
            const double step = L.cloud ? -std::log (juce::jmax (1.0e-4f, nextRandom())) * mean : mean;
            cd += juce::jmax (1.0, step);
        }
        c.countdown = cd - (double) n;
    }
    else
        c.countdown = 0.0;

    // 2. Rendu des grains actifs
    const int frames = s->numFrames();
    const float* srcL = s->audio.getReadPointer (0);
    const float* srcR = s->audio.getNumChannels() > 1 ? s->audio.getReadPointer (1) : srcL;
    const auto* layers = blockLayers[(size_t) lane];
    const bool stereo = s->audio.getNumChannels() > 1;
    const float* tonL = layers != nullptr ? layers->tonal.getReadPointer (0) : nullptr;
    const float* tonR = layers != nullptr && stereo ? layers->tonal.getReadPointer (1) : tonL;
    const float* traL = layers != nullptr ? layers->transient.getReadPointer (0) : nullptr;
    const float* traR = layers != nullptr && stereo ? layers->transient.getReadPointer (1) : traL;
    const float gT = gainTonal[(size_t) lane], gP = gainTransient[(size_t) lane];
    const float* ramp = laneRamp[(size_t) lane].data() + start;
    float* outL = laneVoiceL[(size_t) lane].data() + start;
    float* outR = laneVoiceR[(size_t) lane].data() + start;

    for (auto& g : c.grains)
    {
        if (! g.active)
            continue;
        int i = g.startOffset;
        g.startOffset = 0;
        for (; i < n && g.age < g.len; ++i, ++g.age)
        {
            const float w = windowValue (g.window, (float) g.age * g.invLen, g.shape) * ramp[i];
            float l, r;
            if (layers == nullptr)
            {
                l = readHermite (srcL, frames, g.pos);
                r = stereo ? readHermite (srcR, frames, g.pos) : l;
            }
            else
            {
                l = gT * readHermite (tonL, frames, g.pos) + gP * readHermite (traL, frames, g.pos);
                r = stereo ? gT * readHermite (tonR, frames, g.pos) + gP * readHermite (traR, frames, g.pos) : l;
            }
            double inc = g.inc;
            if (g.colour >= 0)
            {
                processColour (g, l, r);
                if (g.colour == (int) GrainColour::tape)
                {
                    inc *= 1.0 + (double) (g.wowDepth * std::sin (g.wowPhase));
                    g.wowPhase += g.wowInc;
                }
            }
            outL[i] += l * w * g.gainL;
            outR[i] += r * w * g.gainR;
            g.pos += inc;
        }
        if (g.age >= g.len)
        {
            g.active = false;
            --activeGrains;
        }
    }
}

void GranularEngine::filterLane (int lane, int start, int n) noexcept
{
    auto& f = laneFilters[(size_t) lane];
    const auto& L = cur.lanes[(size_t) lane];
    const float nyq = (float) sampleRate * 0.45f;
    const float targetLow = std::log2 (juce::jlimit (10.0f, nyq, L.lowCut));
    const float targetHigh = std::log2 (juce::jlimit (20.0f, nyq, L.highCut));
    if (! f.ready) { f.logLow = targetLow; f.logHigh = targetHigh; f.ready = true; }

    float* d[2] = { laneOutL[(size_t) lane].data() + start, laneOutR[(size_t) lane].data() + start };
    constexpr int sub = 32;
    constexpr float k[2] = { 1.8478f, 0.7654f };   // Butterworth 4e ordre : deux sections (1/Q)
    const float smooth = 1.0f - std::exp (-(float) sub / (0.02f * (float) sampleRate));
    for (int s0 = 0; s0 < n; s0 += sub)
    {
        const int m = juce::jmin (sub, n - s0);
        f.logLow += smooth * (targetLow - f.logLow);
        f.logHigh += smooth * (targetHigh - f.logHigh);
        const float gl = std::tan (juce::MathConstants<float>::pi * std::exp2 (f.logLow) / (float) sampleRate);
        const float gh = std::tan (juce::MathConstants<float>::pi * std::exp2 (f.logHigh) / (float) sampleRate);
        for (int sec = 0; sec < 2; ++sec)
        {
            const float a1h = 1.0f / (1.0f + gl * (gl + k[sec])), a2h = gl * a1h, a3h = gl * a2h;
            const float a1l = 1.0f / (1.0f + gh * (gh + k[sec])), a2l = gh * a1l, a3l = gh * a2l;
            for (int ch = 0; ch < 2; ++ch)
            {
                float* x = d[ch] + s0;
                float* h = f.hp[sec][ch];
                float* lo = f.lp[sec][ch];
                for (int i = 0; i < m; ++i)
                {
                    // passe-haut
                    float v3 = x[i] - h[1];
                    float v1 = a1h * h[0] + a2h * v3;
                    float v2 = h[1] + a2h * h[0] + a3h * v3;
                    h[0] = 2.0f * v1 - h[0];
                    h[1] = 2.0f * v2 - h[1];
                    const float hpOut = x[i] - k[sec] * v1 - v2;
                    // passe-bas
                    v3 = hpOut - lo[1];
                    v1 = a1l * lo[0] + a2l * v3;
                    v2 = lo[1] + a2l * lo[0] + a3l * v3;
                    lo[0] = 2.0f * v1 - lo[0];
                    lo[1] = 2.0f * v2 - lo[1];
                    x[i] = v2;
                }
            }
        }
    }
}

void GranularEngine::renderSegment (float* outL, float* outR, int start, int n) noexcept
{
    juce::ignoreUnused (outL, outR);   // les lanes passent par leurs bus (laneOut), sommes apres filtrage
    if (n <= 0)
        return;

    const float glideCoef = cur.glideMs > 0.0f
        ? std::exp (-(float) n / (float) (cur.glideMs * 0.001 * sampleRate)) : 0.0f;

    auto renderVoiceLike = [&] (Env& env, std::array<Cloud, numLanes>& clouds, float noteValue, float velocity, bool keyLanes)
    {
        const float velGain = 0.25f + 0.75f * velocity;
        for (int l = 0; l < numLanes; ++l)
        {
            std::fill (laneVoiceL[(size_t) l].begin() + start, laneVoiceL[(size_t) l].begin() + start + n, 0.0f);
            std::fill (laneVoiceR[(size_t) l].begin() + start, laneVoiceR[(size_t) l].begin() + start + n, 0.0f);
            const bool mine = cur.lanes[(size_t) l].key == keyLanes;
            renderCloud (clouds[(size_t) l], l, keyLanes ? noteValue : 60.0f, velGain, mine && env.isActive(), start, n);
        }
        // Enveloppe de la voix, puis chaque lane dans son bus (filtre de lane ensuite)
        for (int i = 0; i < n; ++i)
            voiceL[(size_t) (start + i)] = env.next();
        for (int l = 0; l < numLanes; ++l)
        {
            const float* vl = laneVoiceL[(size_t) l].data() + start;
            const float* vr = laneVoiceR[(size_t) l].data() + start;
            float* ol = laneOutL[(size_t) l].data() + start;
            float* orr = laneOutR[(size_t) l].data() + start;
            const float* e = voiceL.data() + start;
            for (int i = 0; i < n; ++i)
            {
                ol[i] += vl[i] * e[i];
                orr[i] += vr[i] * e[i];
            }
        }
    };

    for (int vi = 0; vi < maxVoices; ++vi)
    {
        auto& v = voices[(size_t) vi];
        if (vi >= cur.voices && v.env.isActive() && ! v.env.isReleasing())
            v.env.noteOff();   // moins de voix qu'avant : on relache celles en trop
        if (! v.env.isActive())
        {
            for (auto& c : v.clouds) c.clear();
            continue;
        }
        v.currentNote = v.targetNote + (v.currentNote - v.targetNote) * glideCoef;
        renderVoiceLike (v.env, v.clouds, v.currentNote, v.velocity, true);
    }

    if (fixed.env.isActive())
        renderVoiceLike (fixed.env, fixed.clouds, 60.0f, fixed.velocity, false);
    else
        for (auto& c : fixed.clouds) c.clear();
}

//==============================================================================
void GranularEngine::process (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi) noexcept
{
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    if (buffer.getNumChannels() < 2 || numSamples == 0)
        return;

    cur = readSettings();

    // Grains actifs (plafond global)
    activeGrains = 0;
    auto countCloud = [this] (const Cloud& c) { for (auto& g : c.grains) activeGrains += g.active ? 1 : 0; };
    for (auto& v : voices) for (auto& c : v.clouds) countCloud (c);
    for (auto& c : fixed.clouds) countCloud (c);
    for (auto& v : voices) v.env.configure (cur.env, sampleRate);
    fixed.env.configure (cur.env, sampleRate);
    tailSeconds = cur.env.releaseMs * 0.001 + 2.0;

    for (int l = 0; l < numLanes; ++l)
    {
        const auto& L = cur.lanes[(size_t) l];
        const SampleData* warped = L.warp ? bank.getWarped (l) : nullptr;
        blockSample[(size_t) l] = warped != nullptr ? warped : bank.get (l);

        // Couches tonal / transitoires : seulement si elles correspondent au sample joue
        const auto* layers = bank.getLayers (l);
        const auto* s = blockSample[(size_t) l];
        const bool useLayers = layers != nullptr && s != nullptr && layers->source == s
                            && layers->tonal.getNumSamples() == s->numFrames()
                            && layers->tonal.getNumChannels() == s->audio.getNumChannels()
                            && std::abs (L.tonal) > 0.001f;
        blockLayers[(size_t) l] = useLayers ? layers : nullptr;
        // tonal + transitoires = original : on retire progressivement l'une des deux couches
        gainTonal[(size_t) l] = L.tonal >= 0.0f ? 1.0f : 1.0f + L.tonal;
        gainTransient[(size_t) l] = L.tonal <= 0.0f ? 1.0f : 1.0f - L.tonal;
        trimGain[(size_t) l] = juce::Decibels::decibelsToGain (L.trimDb);
        const double beat = 60.0 / hostBpm;
        blockSizeSec[(size_t) l] = L.sync ? divisions()[(size_t) L.sizeDiv].beats * beat : L.sizeMs * 0.001;
        blockInterval[(size_t) l] = L.sync ? divisions()[(size_t) L.densDiv].beats * beat * sampleRate
                                           : sampleRate / juce::jmax (0.5f, L.density);
    }

    // Tetes de lecture : Position + defilement du Scan (seulement quand ca sonne)
    const bool sounding = anythingSounding() || ! midi.isEmpty();
    const double blockSec = numSamples / sampleRate;
    for (int l = 0; l < numLanes; ++l)
    {
        const auto& L = cur.lanes[(size_t) l];
        const auto* s = blockSample[(size_t) l];
        if (s != nullptr && sounding && ! L.freeze && ! playheadHeld[(size_t) l].load()
            && s->lengthSeconds() > 0.0)
        {
            // Sync : multiple du tempo (x1 = le sample defile a la vitesse du tempo de l'hote)
            const double tempo = s->warpTempo > 0.0 ? s->warpTempo : (double) L.bpm;
            const double speed = L.sync ? syncScanMultiple (L.scan) * hostBpm / juce::jmax (1.0, tempo)
                                        : (double) scanSpeed (L.scan);
            scanOffset[(size_t) l] = wrap01 (scanOffset[(size_t) l] + speed * blockSec / s->lengthSeconds());
        }
        const double z0 = juce::jmin (L.zoneStart, L.zoneEnd), z1 = juce::jmax (L.zoneStart, L.zoneEnd);
        headNow[(size_t) l] = (float) wrapIntoZone ((double) L.position + scanOffset[(size_t) l], z0, z1);
        playhead[(size_t) l].store (headNow[(size_t) l], std::memory_order_relaxed);
        scanOffsetShared[(size_t) l].store (scanOffset[(size_t) l], std::memory_order_relaxed);
    }

    // Gain de chaque lane (volume, mute, solo), cible du lissage
    bool anySolo = false;
    for (auto& L : cur.lanes) anySolo |= L.solo;
    for (int l = 0; l < numLanes; ++l)
    {
        const auto& L = cur.lanes[(size_t) l];
        const bool audible = ! L.mute && (! anySolo || L.solo);
        laneGain[(size_t) l].setTargetValue (audible ? juce::Decibels::decibelsToGain (L.volumeDb, -59.9f) : 0.0f);
    }

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (1);

    // Morceaux d'au plus maxBlock echantillons, coupes aux evenements MIDI
    auto it = midi.cbegin();
    for (int chunk = 0; chunk < numSamples;)
    {
        const int len = juce::jmin (maxBlock, numSamples - chunk);
        blockStartSample = chunk;
        for (int l = 0; l < numLanes; ++l)
        {
            auto& r = laneRamp[(size_t) l];
            for (int i = 0; i < len; ++i)
                r[(size_t) i] = laneGain[(size_t) l].getNextValue();
        }
        for (int l = 0; l < numLanes; ++l)
        {
            std::fill (laneOutL[(size_t) l].begin(), laneOutL[(size_t) l].begin() + len, 0.0f);
            std::fill (laneOutR[(size_t) l].begin(), laneOutR[(size_t) l].begin() + len, 0.0f);
        }
        int pos = 0;
        while (it != midi.cend() && (*it).samplePosition < chunk + len)
        {
            const int ev = juce::jlimit (0, len, (*it).samplePosition - chunk);
            renderSegment (outL + chunk, outR + chunk, pos, ev - pos);
            pos = ev;
            handleMidi ((*it).getMessage());
            ++it;
        }
        renderSegment (outL + chunk, outR + chunk, pos, len - pos);
        // Filtre de chaque lane, puis somme
        for (int l = 0; l < numLanes; ++l)
        {
            filterLane (l, 0, len);
            juce::FloatVectorOperations::add (outL + chunk, laneOutL[(size_t) l].data(), len);
            juce::FloatVectorOperations::add (outR + chunk, laneOutR[(size_t) l].data(), len);
        }
        chunk += len;
    }
    for (; it != midi.cend(); ++it)   // evenements hors du bloc (hote fantaisiste)
        handleMidi ((*it).getMessage());

    int active = 0;
    for (int i = 0; i < maxVoices; ++i)
        active += voices[(size_t) i].env.isActive() ? 1 : 0;
    activeVoices.store (active, std::memory_order_relaxed);
}

} // namespace ccb::granular
