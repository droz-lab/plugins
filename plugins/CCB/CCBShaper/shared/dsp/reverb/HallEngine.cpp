#include "HallEngine.h"

namespace ccb
{
namespace reverb
{

namespace
{
    // Longueurs des 16 lignes a Size = 100 % (ms) : de 33 a 113 ms, espacement
    // quasi logarithmique avec un leger desordre (pas de rapports simples).
    constexpr float baseLineMs[HallEngine::numLines] = {
        33.1f, 35.7f, 38.9f, 41.3f, 44.9f, 48.2f, 52.3f, 56.1f,
        60.7f, 65.3f, 70.9f, 76.2f, 82.7f, 89.3f, 96.8f, 104.9f };
    // Repartition des vitesses de modulation (jamais deux lignes ensemble)
    constexpr float lfoSpread[HallEngine::numLines] = {
        0.00f, 0.53f, 0.27f, 0.80f, 0.13f, 0.67f, 0.40f, 0.93f,
        0.07f, 0.60f, 0.33f, 0.87f, 0.20f, 0.73f, 0.47f, 1.00f };

    constexpr float maxLineMs = 104.9f;
    constexpr float maxErMs = 92.0f;
    constexpr float modernModMs = 0.8f, vintageModMs = 1.9f;   // excursion a Mod Depth 100 %
    constexpr float lowShelfHz = 220.0f;                        // separation du plateau grave
    constexpr float modernHfRatio = 0.3f, vintageHfRatio = 0.22f;  // RT60 aigu / RT60 au-dessus de Damping
    constexpr float freezeFadeSeconds = 0.35f;
    constexpr float minRt = 0.2f, maxRt = 20.0f;
    constexpr float ln1000 = 6.907755f;

    constexpr float apMs[2][4] = { { 2.3f, 3.4f, 5.6f, 7.9f }, { 2.6f, 3.1f, 6.1f, 7.4f } };

    /** Size -> facteur d'echelle des longueurs (petite salle .. grand hall). */
    inline float sizeScale (float size) noexcept { return 0.22f + 0.78f * juce::jlimit (0.0f, 1.0f, size); }

    bool isPrime (int n) noexcept
    {
        if (n < 2) return false;
        if (n % 2 == 0) return n == 2;
        for (int d = 3; d * d <= n; d += 2)
            if (n % d == 0) return false;
        return true;
    }

    inline float onePoleK (float seconds, float rate) noexcept
    {
        return 1.0f - std::exp (-(float) HallEngine::subBlock / (seconds * rate));
    }
}

float HallEngine::lineLengthMs (int line, float size) noexcept
{
    return baseLineMs[juce::jlimit (0, numLines - 1, line)] * sizeScale (size);
}

//==============================================================================
void HallEngine::prepare (double newRate, bool isVintage)
{
    rate = newRate > 0.0 ? newRate : 48000.0;
    fr = (float) rate;
    vintage = isVintage;

    lineSize = detail::nextPow2 ((int) std::ceil ((maxLineMs + vintageModMs + 2.0f) * 0.001 * rate) + 8);
    lineMask = lineSize - 1;
    lines.assign ((size_t) lineSize * numLines, 0.0f);

    preSize = detail::nextPow2 ((int) std::ceil ((maxPredelayMs + maxErMs + 5.0f) * 0.001 * rate) + 8);
    preMask = preSize - 1;
    pre[0].assign ((size_t) preSize, 0.0f);
    pre[1].assign ((size_t) preSize, 0.0f);

    for (int ch = 0; ch < 2; ++ch)
        for (int k = 0; k < numDiffusers; ++k)
        {
            apLen[ch][k] = juce::jmax (1, juce::roundToInt (apMs[ch][k] * 0.001 * rate));
            apBuf[ch][k].assign ((size_t) apLen[ch][k], 0.0f);
        }

    reset();
}

void HallEngine::reset()
{
    std::fill (lines.begin(), lines.end(), 0.0f);
    std::fill (pre[0].begin(), pre[0].end(), 0.0f);
    std::fill (pre[1].begin(), pre[1].end(), 0.0f);
    for (int ch = 0; ch < 2; ++ch)
        for (int k = 0; k < numDiffusers; ++k)
        {
            std::fill (apBuf[ch][k].begin(), apBuf[ch][k].end(), 0.0f);
            apPos[ch][k] = 0;
        }
    writePos = preWrite = 0;
    lowState.fill (0.0f);
    highState.fill (0.0f);
    y.fill (0.0f);
    rng.seed (vintage ? 0x2241u : 0x51A7u);
    ditherRng.seed (0xD17Eu);
    for (int i = 0; i < numLines; ++i)
    {
        lfoPhase[(size_t) i] = juce::MathConstants<double>::twoPi * lfoSpread[i];
        drift[(size_t) i] = driftTarget[(size_t) i] = 0.0f;
    }
    clear = true;
    snapToTargets();
}

void HallEngine::snapToTargets() noexcept
{
    logRt = std::log (juce::jlimit (minRt, maxRt, targets.decaySeconds));
    sizeNow = juce::jlimit (0.0f, 1.0f, targets.size);
    dampNow = targets.dampingHz;
    bassNow = targets.bassMult;
    diffNow = targets.diffusion;
    modDepthNow = targets.modDepth;
    modRateNow = targets.modRate;
    erGainNow = targets.erGain;
    erScaleNow = sizeScale (sizeNow);
    freezeAmt = targets.freeze ? 1.0f : 0.0f;
    inputGain = 1.0f - freezeAmt;
    pdA = pdB = std::round (juce::jlimit (0.0f, maxPredelayMs, targets.predelayMs) * 0.001 * rate);
    pdFading = false;
    pdFade = 0.0f;
    pdFadeInc = 1.0f / (0.05f * fr);

    // Longueurs : nombres premiers distincts (donc premiers entre eux)
    const float sc = sizeScale (sizeNow);
    int previous = 0;
    for (int i = 0; i < numLines; ++i)
    {
        int n = juce::jmax (previous + 1, juce::roundToInt (baseLineMs[i] * sc * 0.001 * rate));
        while (! isPrime (n)) ++n;
        previous = n;
        lenTarget[(size_t) i] = lenCur[(size_t) i] = delayNow[(size_t) i] = (double) n;
        delayStep[(size_t) i] = 0.0;
    }
    erScaleStep = erGainStep = inputStep = 0.0f;
    counter = 0;
}

//==============================================================================
void HallEngine::updateSubBlock() noexcept
{
    const float n = (float) subBlock;
    const float kFast = onePoleK (0.05f, fr);
    const float kMid  = onePoleK (0.12f, fr);
    const float kSlow = onePoleK (0.25f, fr);

    // --- Reglages lisses ------------------------------------------------------
    const float rtTarget = std::log (juce::jlimit (minRt, maxRt, targets.decaySeconds));
    logRt += (rtTarget - logRt) * kMid;
    const float prevSize = sizeNow;
    sizeNow += (juce::jlimit (0.0f, 1.0f, targets.size) - sizeNow) * kSlow;
    if (std::abs (sizeNow - targets.size) < 1.0e-4f) sizeNow = juce::jlimit (0.0f, 1.0f, targets.size);
    const float dampT = juce::jlimit (200.0f, 22000.0f, targets.dampingHz);
    dampNow = std::exp (std::log (dampNow) + (std::log (dampT) - std::log (dampNow)) * kMid);
    bassNow += (juce::jlimit (0.5f, 2.0f, targets.bassMult) - bassNow) * kMid;
    diffNow += (juce::jlimit (0.0f, 1.0f, targets.diffusion) - diffNow) * kFast;
    modDepthNow += (juce::jlimit (0.0f, 1.0f, targets.modDepth) - modDepthNow) * kMid;
    modRateNow += (juce::jlimit (0.01f, 10.0f, targets.modRate) - modRateNow) * kMid;

    // Freeze : fondu lineaire
    const float fStep = n / (freezeFadeSeconds * fr);
    freezeAmt = targets.freeze ? juce::jmin (1.0f, freezeAmt + fStep) : juce::jmax (0.0f, freezeAmt - fStep);
    quantStep = (vintage && freezeAmt <= 0.0f) ? 1.0f / 16384.0f : 0.0f;

    // Rampes par echantillon vers les valeurs de fin de sous-bloc
    inputStep = ((1.0f - freezeAmt) - inputGain) / n;
    erGainStep = (juce::jmax (0.0f, targets.erGain) - erGainNow) * kFast / n;
    // Prises des reflexions : meme vitesse maximale que les lignes (3 %)
    const float erMaxStep = 0.03f / (maxErMs * 0.001f * fr);
    erScaleStep = juce::jlimit (-erMaxStep, erMaxStep, (sizeScale (sizeNow) - erScaleNow) / n);

    // Pre-delai : nouveau temps -> fondu vers une seconde tete de lecture
    const double pdTarget = std::round (juce::jlimit (0.0f, maxPredelayMs, targets.predelayMs) * 0.001 * rate);
    if (! pdFading && std::abs (pdTarget - pdA) >= 1.0)
    {
        pdB = pdTarget;
        pdFade = 0.0f;
        pdFading = true;
    }

    // --- Longueurs des lignes : nombres premiers, atteints en glissant --------
    if (! juce::exactlyEqual (sizeNow, prevSize) || lenTarget[0] <= 0.0)
    {
        const float sc = sizeScale (sizeNow);
        int previous = 0;
        for (int i = 0; i < numLines; ++i)
        {
            int len = juce::jmax (previous + 1, juce::roundToInt (baseLineMs[i] * sc * 0.001 * rate));
            while (! isPrime (len)) ++len;
            previous = len;
            lenTarget[(size_t) i] = (double) len;
        }
    }
    const double kLen = (double) onePoleK (0.08f, fr);
    const double maxMove = 0.03 * (double) n;    // glissement borne a 3 % de vitesse (~50 cents)

    // --- Modulation -----------------------------------------------------------
    const float sc = sizeScale (sizeNow);
    const float depthSamples = modDepthNow * (vintage ? vintageModMs : modernModMs) * 0.001f * fr * (0.4f + 0.6f * sc);
    const float sineShare = vintage ? 0.55f : 0.78f;
    const float kDrift = 1.0f - std::exp (-n * modRateNow * 1.5f / fr);
    const double twoPi = juce::MathConstants<double>::twoPi;

    // --- Absorption (gains calcules depuis la longueur et le RT60) ------------
    const float rt = std::exp (logRt);
    const float hfRatio = vintage ? vintageHfRatio : modernHfRatio;
    const float f = freezeAmt;
    lowG = [this]
    {
        const float g = (float) std::tan (juce::MathConstants<double>::pi * lowShelfHz / rate);
        return g / (1.0f + g);
    }();
    {
        const float fc = juce::jmin (dampNow, 0.45f * fr);
        const float g = (float) std::tan (juce::MathConstants<double>::pi * fc / rate);
        highG = g / (1.0f + g);
    }

    for (int i = 0; i < numLines; ++i)
    {
        auto& L = lenCur[(size_t) i];
        const double diff = lenTarget[(size_t) i] - L;
        L += juce::jlimit (-maxMove, maxMove, diff * kLen);
        if (std::abs (lenTarget[(size_t) i] - L) < 1.0e-3) L = lenTarget[(size_t) i];

        // LFO lent + derive aleatoire (renouvelee a chaque tour du LFO)
        auto& ph = lfoPhase[(size_t) i];
        ph += twoPi * (double) (modRateNow * (0.62f + 0.76f * lfoSpread[i])) * (double) n / (double) fr;
        if (ph >= twoPi)
        {
            ph -= twoPi;
            driftTarget[(size_t) i] = rng.next();
        }
        drift[(size_t) i] += (driftTarget[(size_t) i] - drift[(size_t) i]) * kDrift;
        const float mod = depthSamples * (sineShare * (float) std::sin (ph) + (1.0f - sineShare) * drift[(size_t) i]);

        const double dTarget = juce::jlimit (3.0, (double) lineSize - 8.0, L + (double) mod);
        delayStep[(size_t) i] = (dTarget - delayNow[(size_t) i]) / (double) n;

        // Gains par passage : milieu, grave (x Bass Mult), aigu (au-dessus de Damping)
        const float lenSec = (float) (L / rate);
        float gM = std::exp (-ln1000 * lenSec / rt);
        float gL = std::exp (-ln1000 * lenSec / (rt * bassNow));
        float gH = std::exp (-ln1000 * lenSec / (rt * hfRatio));
        if (f >= 1.0f)
        {
            gM = gL = gH = 1.0f;
        }
        else if (f > 0.0f)
        {
            // Fondu sur les gains de bande (et non sur les rapports) : le gain de
            // boucle reste <= max (gM, gL, gH) <= 1 pendant tout le fondu.
            gM += (1.0f - gM) * f;
            gL += (1.0f - gL) * f;
            gH += (1.0f - gH) * f;
        }
        gainMid[(size_t) i] = gM;
        kLow[(size_t) i] = gL / gM;
        kHigh[(size_t) i] = gH / gM;
    }

    apG[0] = 0.72f * diffNow;
    apG[1] = 0.62f * diffNow;

    // Niveau de sortie : compense en partie l'accumulation d'energie des longs
    // decays et des petites tailles (la puissance du FDN croit comme RT60 / longueur).
    const float rtComp = std::pow (rt / 2.5f, -0.25f);
    const float sizeComp = std::sqrt (sc / sizeScale (0.6f));
    outScale = 0.21f * rtComp * std::pow (sizeComp, 0.5f);
}

} // namespace reverb
} // namespace ccb
