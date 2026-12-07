#include "NoiseGenerators.h"

namespace ccb::noise
{

// Gains de normalisation : chaque type sort a environ -12 dBFS RMS avec
// Texture 50 % / Age 30 % (mesure par le test "niveaux nominaux").
namespace norm
{
    constexpr float vinyl    = 3.3f;
    constexpr float tapeHiss = 0.43f;
    constexpr float cassette = 0.74f;
    constexpr float hum      = 1.12f;
    constexpr float radio    = 1.85f;
    constexpr float digital  = 2.4f;
    constexpr float white    = 1.1f;
    constexpr float pink     = 0.58f;
    constexpr float brown    = 3.3f;
}

//==============================================================================
// VINYL
//==============================================================================
void VinylGenerator::prepare (double sampleRate)
{
    NoiseGenerator::prepare (sampleRate);
    cachedTone = -1.0f;
}

void VinylGenerator::reset (uint32_t seed) noexcept
{
    rng.seed (seed ^ 0xA5A5A5A5u);
    hissRng[0].seed (seed * 3u + 1u);
    hissRng[1].seed (seed * 7u + 5u);
    rumbleRng.seed (seed * 11u + 9u);
    surfaceWander.reset (seed + 77u);
    crackle.reset();
    pops.reset();
    for (int c = 0; c < 2; ++c)
        for (auto* f : { &crackleHp[c], &crackleLp[c], &popLp[c], &popHp[c], &hissBp[c] })
            f->reset();
    rumbleLp.reset();
    rumbleHp.reset();
    rotation = 0.0;
    cachedTone = -1.0f;
}

void VinylGenerator::updateFilters (const GenParams& p) noexcept
{
    // Plus le disque est use, plus il est sombre.
    const float key = p.age;
    if (std::abs (key - cachedTone) < 1.0e-4f)
        return;
    cachedTone = key;
    for (int c = 0; c < 2; ++c)
    {
        crackleHp[c].set (900.0f, 0.6f, fs);
        crackleLp[c].set (lerp (12000.0f, 4200.0f, p.age), 0.7f, fs);
        popHp[c].set (70.0f, 0.7f, fs);
        popLp[c].set (lerp (2600.0f, 900.0f, p.age), 0.9f, fs);
        hissBp[c].set (lerp (5200.0f, 2800.0f, p.age), 0.5f, fs);
    }
    rumbleLp.set (32.0f, 0.8f, fs);
    rumbleHp.set (12.0f, 0.7f, fs);
}

void VinylGenerator::render (float* l, float* r, int n, const GenParams& p) noexcept
{
    updateFilters (p);

    const float tex = clamp01 (p.texture), age = clamp01 (p.age);
    // Densite en evenements PAR SECONDE (independante de fs).
    const float crackleRate = lerp (2.0f, 140.0f, tex * tex) * (1.0f + 2.5f * age);
    const float popRate     = lerp (0.03f, 0.9f, age * age) * (0.4f + 0.6f * tex);
    const float hissLevel   = lerp (0.10f, 0.22f, age);
    const float rumbleLevel = lerp (0.6f, 1.6f, age) * densityScale;
    const float crackleTauMin = 0.00003f, crackleTauMax = lerp (0.00018f, 0.0004f, age);
    const double rotStep = (100.0 / 3.0 / 60.0) / fs;   // 33 1/3 tours par minute

    const float pCrackle = eventProbability (crackleRate, fs);
    const float pPop     = eventProbability (popRate, fs);

    for (int i = 0; i < n; ++i)
    {
        rotation += rotStep;
        if (rotation >= 1.0) rotation -= 1.0;
        // A chaque tour, une zone plus abimee : densite et souffle varient avec la rotation.
        const float rot = std::sin (kTwoPi * (float) rotation);
        const float wander = surfaceWander.next (0.4f, fs);
        const float density = std::max (0.0f, 1.0f + 0.45f * rot + 0.3f * wander);

        if (rng.uni() < pCrackle * density)
        {
            const float u = rng.uni();
            const float amp = (0.06f + 0.94f * u * u * u) * (rng.uni() < 0.5f ? -1.0f : 1.0f);
            const float pan = rng.uni();                         // chaque clic a sa place dans l'image
            const float tau = lerp (crackleTauMin, crackleTauMax, rng.uni());
            crackle.trigger (amp * std::sqrt (1.0f - pan), amp * std::sqrt (pan), tau, fs);
        }
        if (rng.uni() < pPop)
        {
            const float amp = (0.5f + 0.5f * rng.uni()) * (rng.uni() < 0.5f ? -1.0f : 1.0f);
            const float pan = 0.35f + 0.3f * rng.uni();          // pops plutot au centre
            pops.trigger (amp * (1.0f - pan) * 1.4f, amp * pan * 1.4f, lerp (0.0008f, 0.003f, rng.uni()), fs);
        }

        float cl, cr, pl, pr;
        crackle.tick (cl, cr);
        pops.tick (pl, pr);

        const float rumble = rumbleHp.hp (rumbleLp.lp (rumbleRng.bipolar() * rumbleLevel));
        const float hissMod = hissLevel * (1.0f + 0.2f * rot) * densityScale;

        float outs[2];
        const float cIn[2] = { cl, cr }, pIn[2] = { pl, pr };
        for (int c = 0; c < 2; ++c)
        {
            const float crack = crackleLp[c].lp (crackleHp[c].hp (cIn[c] * 3.0f));
            const float pop   = popLp[c].lp (popHp[c].hp (pIn[c]));
            const float hiss  = hissBp[c].bp (hissRng[c].bipolar()) * hissMod;
            outs[c] = crack + pop + hiss + rumble;
        }
        l[i] = outs[0] * norm::vinyl;
        r[i] = outs[1] * norm::vinyl;
    }

    for (int c = 0; c < 2; ++c)
        for (auto* f : { &crackleHp[c], &crackleLp[c], &popLp[c], &popHp[c], &hissBp[c] })
            f->sanitize();
    rumbleLp.sanitize();
    rumbleHp.sanitize();
}

//==============================================================================
// TAPE HISS
//==============================================================================
void TapeHissGenerator::reset (uint32_t seed) noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        rng[c].seed (seed * ((uint32_t) c + 3u) + 17u);
        mod[c].reset (seed + 101u * ((uint32_t) c + 1u));
        hp[c].reset(); peak[c].reset(); lp[c].reset();
    }
    cachedTexture = -1.0f;
}

void TapeHissGenerator::render (float* l, float* r, int n, const GenParams& p) noexcept
{
    const float tex = clamp01 (p.texture), age = clamp01 (p.age);
    const float key = tex + 7.0f * age;
    if (std::abs (key - cachedTexture) > 1.0e-4f)
    {
        cachedTexture = key;
        // Texture = brillance : la bosse du souffle monte de 3 a 8 kHz.
        for (int c = 0; c < 2; ++c)
        {
            hp[c].set (280.0f, 0.6f, fs);
            peak[c].set (lerp (3000.0f, 8000.0f, tex), 0.8f, fs);
            lp[c].set (lerp (10000.0f, 18000.0f, tex) * (1.0f - 0.3f * age), 0.6f, fs);
        }
    }

    const float depth = 0.06f + 0.22f * age;     // legere modulation d'amplitude
    const float modRate = 3.0f + 4.0f * age;
    const float g = densityScale * norm::tapeHiss;

    float* outs[2] = { l, r };
    for (int c = 0; c < 2; ++c)
    {
        float* o = outs[c];
        for (int i = 0; i < n; ++i)
        {
            const float x = hp[c].hp (rng[c].bipolar());
            const auto s = peak[c].tick (x);
            const float shaped = x * 0.45f + s.bp * peak[c].k * 1.6f;
            const float m = 1.0f + depth * mod[c].next (modRate, fs);
            o[i] = lp[c].lp (shaped) * m * g;
        }
        hp[c].sanitize(); peak[c].sanitize(); lp[c].sanitize();
    }
}

//==============================================================================
// CASSETTE
//==============================================================================
void CassetteGenerator::reset (uint32_t seed) noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        rng[c].seed (seed * ((uint32_t) c + 5u) + 23u);
        flutter[c].reset (seed + 211u * ((uint32_t) c + 1u));
        hp[c].reset(); body[c].reset(); lp[c].reset();
    }
    mechRng.seed (seed * 13u + 3u);
    slow.reset (seed + 999u);
    mechBp.reset(); mechLp.reset();
    capstan = roller = 0.0;
    cachedTone = -1.0f;
}

void CassetteGenerator::render (float* l, float* r, int n, const GenParams& p) noexcept
{
    const float tex = clamp01 (p.texture), age = clamp01 (p.age);
    const float key = tex + 7.0f * age;
    if (std::abs (key - cachedTone) > 1.0e-4f)
    {
        cachedTone = key;
        for (int c = 0; c < 2; ++c)
        {
            hp[c].set (160.0f, 0.6f, fs);
            body[c].set (lerp (1800.0f, 3200.0f, tex), 0.7f, fs);
            lp[c].set (lerp (4500.0f, 9000.0f, tex) * (1.0f - 0.35f * age), 0.55f, fs);
        }
        mechBp.set (lerp (70.0f, 110.0f, age), 1.6f, fs);
        mechLp.set (400.0f, 0.7f, fs);
    }

    const float slowDepth = 0.10f + 0.30f * age;
    const float mechLevel = lerp (0.25f, 0.9f, age) * densityScale;
    const double capStep = 6.2 / fs, rollStep = 1.65 / fs;   // rotations (Hz)
    const float g = densityScale * norm::cassette;

    for (int i = 0; i < n; ++i)
    {
        capstan += capStep;  if (capstan >= 1.0) capstan -= 1.0;
        roller  += rollStep; if (roller  >= 1.0) roller  -= 1.0;

        const float slowMod = 1.0f + slowDepth * slow.next (0.6f, fs);
        // Bruit mecanique : grondement grave, pulse par le cabestan et le galet.
        const float cap = 0.5f + 0.5f * std::sin (kTwoPi * (float) capstan);
        const float rol = 0.5f + 0.5f * std::sin (kTwoPi * (float) roller);
        const float pulse = 0.35f + 0.65f * cap * cap * cap * cap * (0.6f + 0.4f * rol);
        const float mech = mechLp.lp (mechBp.bp (mechRng.bipolar()) * mechBp.k) * mechLevel * pulse;

        float outs[2];
        for (int c = 0; c < 2; ++c)
        {
            const float x = hp[c].hp (rng[c].bipolar());
            const auto b = body[c].tick (x);
            const float shaped = x * 0.5f + b.bp * body[c].k * 1.2f;
            const float fl = 1.0f + 0.04f * flutter[c].next (9.0f, fs);
            outs[c] = lp[c].lp (shaped) * slowMod * fl * g + mech * norm::cassette;
        }
        l[i] = outs[0];
        r[i] = outs[1];
    }
    for (int c = 0; c < 2; ++c) { hp[c].sanitize(); body[c].sanitize(); lp[c].sanitize(); }
    mechBp.sanitize(); mechLp.sanitize();
}

//==============================================================================
// HUM
//==============================================================================
void HumGenerator::reset (uint32_t seed) noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        rng[c].seed (seed * ((uint32_t) c + 9u) + 31u);
        buzzHp[c].reset(); buzzLp[c].reset();
    }
    drift.reset (seed + 5u);
    wander.reset (seed + 6u);
    phase = 0.0;
}

void HumGenerator::render (float* l, float* r, int n, const GenParams& p) noexcept
{
    const float tex = clamp01 (p.texture), age = clamp01 (p.age);
    const float f0 = p.humHz > 55.0f ? 60.0f : 50.0f;

    // Poids des harmoniques : Texture = de ronflement sourd (fondamentale)
    // vers buzz (harmoniques paires du redresseur) ; Age = plus d'harmoniques.
    const int numH = std::min (maxHarmonics, 3 + (int) std::round (age * 21.0f));
    float sumSq = 0.0f;
    for (int k = 1; k <= maxHarmonics; ++k)
    {
        float w = 0.0f;
        if (k <= numH && (float) k * f0 < 0.45f * fs)
        {
            const float hum  = (k <= 3) ? 1.0f / (float) (k * k) : 0.0f;
            const float buzz = ((k % 2 == 0) ? 1.0f : 0.35f) / std::pow ((float) k, 0.85f);
            w = (1.0f - 0.8f * tex) * hum + (0.15f + 0.85f * tex) * buzz * (k == 1 ? 0.0f : 1.0f);
        }
        weights[k] = w;
        sumSq += w * w;
    }
    // Niveau constant quel que soit le melange (RMS d'une somme de sinus = sqrt(sum w^2 / 2)).
    const float scale = 0.25f / std::sqrt (std::max (1.0e-6f, sumSq * 0.5f)) * 0.9f;
    const float buzzNoise = (0.04f + 0.25f * age) * densityScale;

    for (int c = 0; c < 2; ++c)
    {
        buzzHp[c].set (1800.0f, 0.7f, fs);
        buzzLp[c].set (lerp (6000.0f, 9000.0f, age), 0.7f, fs);
    }

    for (int i = 0; i < n; ++i)
    {
        // Le secteur derive tres legerement (+-0.1 %) : jamais parfaitement stable.
        const float f = f0 * (1.0f + 0.001f * drift.next (0.3f, fs));
        phase += (double) f / fs;
        if (phase >= 1.0) phase -= 1.0;

        const float th = kTwoPi * (float) phase;
        const float s1 = std::sin (th), c1 = std::cos (th);
        float sPrev = 0.0f, sCur = s1, acc = 0.0f;
        for (int k = 1; k <= numH; ++k)
        {
            acc += weights[k] * sCur;
            const float sNext = 2.0f * c1 * sCur - sPrev;
            sPrev = sCur; sCur = sNext;
        }
        const float amp = 1.0f + (0.03f + 0.1f * age) * wander.next (0.8f, fs);
        const float humOut = acc * scale * amp;

        // Buzz sale : salves de bruit aux crêtes de la tension redressee (2 x secteur).
        const float s2 = std::abs (std::sin (2.0f * th));
        const float gate = s2 * s2 * s2 * s2 * s2 * s2 * s2 * s2;

        l[i] = (humOut + buzzLp[0].lp (buzzHp[0].hp (rng[0].bipolar())) * gate * buzzNoise) * norm::hum;
        r[i] = (humOut + buzzLp[1].lp (buzzHp[1].hp (rng[1].bipolar())) * gate * buzzNoise) * norm::hum;
    }
    for (int c = 0; c < 2; ++c) { buzzHp[c].sanitize(); buzzLp[c].sanitize(); }
}

//==============================================================================
// RADIO
//==============================================================================
void RadioGenerator::reset (uint32_t seed) noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        rng[c].seed (seed * ((uint32_t) c + 15u) + 41u);
        band1[c].reset(); band2[c].reset(); crackleBp[c].reset();
    }
    eventRng.seed (seed * 19u + 7u);
    fading.reset (seed + 1u);
    burstiness.reset (seed + 2u);
    whistleDrift.reset (seed + 3u);
    centreDrift.reset (seed + 4u);
    crackles.reset();
    whistlePhase = 0.0;
    filterCountdown = 0;
}

void RadioGenerator::render (float* l, float* r, int n, const GenParams& p) noexcept
{
    const float tex = clamp01 (p.texture), age = clamp01 (p.age);
    const float centreBase = lerp (700.0f, 2800.0f, tex);
    const float q = lerp (1.6f, 5.0f, tex);
    const float fadeDepth = 0.25f + 0.55f * age;
    const float crackleRate = lerp (3.0f, 45.0f, age) * (0.6f + 0.6f * tex);
    const float whistleLevel = 0.12f * age * age;
    const float g = densityScale * norm::radio;

    for (int c = 0; c < 2; ++c)
        crackleBp[c].set (2200.0f, 0.5f, fs);

    for (int i = 0; i < n; ++i)
    {
        const float cd = centreDrift.next (0.15f, fs);
        if (--filterCountdown <= 0)
        {
            // Mise a jour des filtres toutes les ~0.7 ms (cout negligeable).
            filterCountdown = std::max (1, (int) (fs * 0.0007f));
            const float centre = centreBase * (1.0f + 0.25f * cd);
            for (int c = 0; c < 2; ++c)
            {
                band1[c].set (centre, q, fs);
                band2[c].set (centre * 1.07f, q, fs);
            }
        }

        // Evanouissement (fading) lent, propre aux ondes courtes.
        const float fade = 1.0f - fadeDepth * (0.5f + 0.5f * fading.next (0.35f, fs));
        // Les crepitements arrivent par salves.
        const float burst = 0.5f + 0.5f * burstiness.next (0.5f, fs);
        if (eventRng.uni() < eventProbability (crackleRate * burst * burst * 2.0f, fs))
        {
            const float amp = (0.2f + 0.8f * eventRng.uni()) * (eventRng.uni() < 0.5f ? -1.0f : 1.0f);
            const float pan = 0.3f + 0.4f * eventRng.uni();
            crackles.trigger (amp * (1.0f - pan) * 2.0f, amp * pan * 2.0f, lerp (0.0002f, 0.002f, eventRng.uni()), fs);
        }
        float kl, kr;
        crackles.tick (kl, kr);

        whistlePhase += (double) (lerp (1400.0f, 3600.0f, 0.5f + 0.5f * whistleDrift.next (0.07f, fs))) / fs;
        if (whistlePhase >= 1.0) whistlePhase -= 1.0;
        const float whistle = whistleLevel * std::sin (kTwoPi * (float) whistlePhase);

        const float kIn[2] = { kl, kr };
        float outs[2];
        for (int c = 0; c < 2; ++c)
        {
            const float x = rng[c].bipolar();
            const float b = band2[c].bp (band1[c].bp (x) * band1[c].k) * band2[c].k * 2.2f;
            const float k = crackleBp[c].bp (kIn[c] * eventRng.bipolar() * densityScale) * 3.0f;
            outs[c] = b * fade * g + (k + whistle) * norm::radio;
        }
        l[i] = outs[0];
        r[i] = outs[1];
    }
    for (int c = 0; c < 2; ++c) { band1[c].sanitize(); band2[c].sanitize(); crackleBp[c].sanitize(); }
}

//==============================================================================
// DIGITAL
//==============================================================================
void DigitalGenerator::reset (uint32_t seed) noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        rng[c].seed (seed * ((uint32_t) c + 21u) + 51u);
        shape[c].reset();
        held[c] = glitchValue[c] = 0.0f;
    }
    eventRng.seed (seed * 29u + 13u);
    holdPhase = glitchHoldPhase = glitchRemaining = 0.0f;
    cachedTexture = -1.0f;
}

void DigitalGenerator::render (float* l, float* r, int n, const GenParams& p) noexcept
{
    const float tex = clamp01 (p.texture), age = clamp01 (p.age);
    // Texture = finesse : peu de bits et cadence basse (gros grain) -> plus de bits, cadence haute.
    const float holdRate = lerp (2500.0f, 16000.0f, tex);
    const float bits = lerp (3.0f, 9.0f, tex) - 2.0f * age;
    const float step = 2.0f / std::pow (2.0f, std::max (2.0f, bits));
    const float glitchRate = lerp (0.03f, 1.6f, age * age);

    if (std::abs (tex - cachedTexture) > 1.0e-4f)
    {
        cachedTexture = tex;
        for (int c = 0; c < 2; ++c)
            shape[c].set (holdRate * 0.5f, 0.7f, fs);
    }

    const float holdInc = holdRate / fs;
    const float g = norm::digital;

    for (int i = 0; i < n; ++i)
    {
        float src[2];
        for (int c = 0; c < 2; ++c)
            src[c] = shape[c].lp (rng[c].gauss() * 0.22f * densityScale);

        holdPhase += holdInc;
        if (holdPhase >= 1.0f)
        {
            holdPhase -= std::floor (holdPhase);
            for (int c = 0; c < 2; ++c)
                held[c] = std::round (src[c] / step) * step;   // quantification grossiere
        }

        // Glitch rare : quelques millisecondes de valeurs folles bloquees.
        if (glitchRemaining <= 0.0f && eventRng.uni() < eventProbability (glitchRate, fs))
            glitchRemaining = lerp (0.002f, 0.025f, eventRng.uni()) * fs;
        float gl[2] = { 0.0f, 0.0f };
        if (glitchRemaining > 0.0f)
        {
            glitchRemaining -= 1.0f;
            glitchHoldPhase += lerp (800.0f, 4000.0f, tex) / fs;
            if (glitchHoldPhase >= 1.0f)
            {
                glitchHoldPhase -= std::floor (glitchHoldPhase);
                const float v = eventRng.bipolar();
                glitchValue[0] = std::round (v * 4.0f) * 0.15f;
                glitchValue[1] = std::round ((v * 0.6f + 0.4f * eventRng.bipolar()) * 4.0f) * 0.15f;
            }
            gl[0] = glitchValue[0]; gl[1] = glitchValue[1];
        }

        l[i] = (held[0] + gl[0]) * g;
        r[i] = (held[1] + gl[1]) * g;
    }
    for (auto& s : shape) s.sanitize();
}

//==============================================================================
// WHITE / PINK / BROWN
//==============================================================================
void ColouredGenerator::prepare (double sampleRate)
{
    NoiseGenerator::prepare (sampleRate);
    // Rose : filtre de Paul Kellet ("economy"), poles recalcules en Hz pour que
    // la pente soit la meme quelle que soit la frequence d'echantillonnage.
    const float hz[3] = { 16.5f, 265.0f, 3946.0f };
    for (int k = 0; k < 3; ++k)
        pinkPole[k] = std::exp (-kTwoPi * hz[k] / fs);
    cachedTexture = -1.0f;
}

void ColouredGenerator::reset (uint32_t seed) noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        rng[c].seed (seed * ((uint32_t) c + 33u) + 61u);
        for (auto& s : pinkState[c]) s = 0.0f;
        brownLp[c].reset(); tilt[c].reset(); dcHp[c].reset();
    }
    wobble.reset (seed + 8u);
    cachedTexture = -1.0f;
}

void ColouredGenerator::render (float* l, float* r, int n, const GenParams& p) noexcept
{
    const float tex = clamp01 (p.texture), age = clamp01 (p.age);
    if (std::abs (tex - cachedTexture) > 1.0e-4f)
    {
        cachedTexture = tex;
        for (int c = 0; c < 2; ++c)
        {
            tilt[c].setHz (1000.0f, fs);
            brownLp[c].setHz (25.0f, fs);
            dcHp[c].set (colour == Colour::brown ? 18.0f : 10.0f, 0.7f, fs);
        }
    }
    // Texture = brillance (tilt autour de 1 kHz, neutre a 50 %).
    const float bright = std::pow (2.0f, (tex - 0.5f) * 3.0f);
    const float dark = 1.0f / std::sqrt (bright);

    // Gains du rose : g / (1 - p) garde la meme valeur qu'a 44.1 kHz.
    static constexpr float g44[3] = { 0.0990460f, 0.2965164f, 1.0526913f };
    static constexpr float p44[3] = { 0.99765f, 0.96300f, 0.57000f };
    float pg[3];
    for (int k = 0; k < 3; ++k)
        pg[k] = g44[k] * (1.0f - pinkPole[k]) / (1.0f - p44[k]);

    const float level = colour == Colour::white ? norm::white : colour == Colour::pink ? norm::pink : norm::brown;

    float* outs[2] = { l, r };
    for (int i = 0; i < n; ++i)
    {
        const float wob = 1.0f + 0.45f * age * wobble.next (1.2f, fs);
        for (int c = 0; c < 2; ++c)
        {
            const float w = rng[c].bipolar() * densityScale;
            float x;
            switch (colour)
            {
                case Colour::pink:
                {
                    auto& s = pinkState[c];
                    for (int k = 0; k < 3; ++k) s[k] = pinkPole[k] * s[k] + w * pg[k];
                    x = (s[0] + s[1] + s[2] + w * 0.1848f) * 0.3f;
                    break;
                }
                case Colour::brown:
                    x = brownLp[c].lp (w) * 4.0f;
                    break;
                case Colour::white:
                default:
                    x = w * 0.43f;
                    break;
            }
            x = dcHp[c].hp (x);
            const float lo = tilt[c].lp (x);
            outs[c][i] = (lo * dark + (x - lo) * bright) * wob * level;
        }
    }
    for (auto& f : dcHp) f.sanitize();
}

} // namespace ccb::noise
