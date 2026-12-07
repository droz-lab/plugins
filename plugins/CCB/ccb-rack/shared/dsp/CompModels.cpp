#include "CompModels.h"

namespace ccb::comp
{

//==============================================================================
// Potards -> temps
//==============================================================================
float attackMsFor (Mode m, float p) noexcept
{
    p = juce::jlimit (0.0f, 1.0f, p);
    switch (m)
    {
        case Mode::opto: return 1000.0f * OptoEngine::attackBase * OptoEngine::timeScale (p);
        case Mode::fet:  return 0.02f * std::pow (50.0f, std::pow (p, 1.6f));   // 20 us .. 1 ms, courbe 1176
        case Mode::vca:
        default:         return 0.1f * std::pow (1000.0f, p);                   // 0.1 .. 100 ms
    }
}

float releaseMsFor (Mode m, float p) noexcept
{
    p = juce::jlimit (0.0f, 1.0f, p);
    switch (m)
    {
        case Mode::opto: return 1000.0f * OptoEngine::releaseFast * OptoEngine::timeScale (p);
        case Mode::fet:  return 50.0f * std::pow (22.0f, std::pow (p, 1.6f));   // 50 ms .. 1.1 s
        case Mode::vca:
        default:         return 10.0f * std::pow (200.0f, p);                   // 10 ms .. 2 s
    }
}

//==============================================================================
// Biquad (formules RBJ)
//==============================================================================
void Biquad::set (double nb0, double nb1, double nb2, double a0, double na1, double na2) noexcept
{
    b0 = (float) (nb0 / a0); b1 = (float) (nb1 / a0); b2 = (float) (nb2 / a0);
    a1 = (float) (na1 / a0); a2 = (float) (na2 / a0);
}

static double clampFreq (double fs, double f) { return juce::jlimit (5.0, 0.45 * fs, f); }

void Biquad::setHighPass (double fs, double f, double q) noexcept
{
    const double w = juce::MathConstants<double>::twoPi * clampFreq (fs, f) / fs;
    const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
    set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
}

void Biquad::setLowPass (double fs, double f, double q) noexcept
{
    const double w = juce::MathConstants<double>::twoPi * clampFreq (fs, f) / fs;
    const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
    set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
}

void Biquad::setPeak (double fs, double f, double q, double gainDb) noexcept
{
    const double A = std::pow (10.0, gainDb / 40.0);
    const double w = juce::MathConstants<double>::twoPi * clampFreq (fs, f) / fs;
    const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
    set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
}

//==============================================================================
// Base commune
//==============================================================================
void Engine::prepare (double sampleRate, int maxBlockSize)
{
    fs = sampleRate;
    maxBlock = juce::jmax (1, maxBlockSize);

    using OS = juce::dsp::Oversampling<float>;
    if (oversample)
    {
        os = std::make_unique<OS> (2, 1, OS::filterHalfBandFIREquiripple, true, true);
        os->initProcessing ((size_t) maxBlock);
        latencySamples = (int) std::lround (os->getLatencyInSamples());
    }
    else
    {
        os = nullptr;
        latencySamples = 0;
    }

    makeupEst.assign ((size_t) maxBlock, 0.0f);
    drive.assign ((size_t) maxBlock, 1.0f);
    satMix.assign ((size_t) maxBlock, 0.0f);
    dcCoef = (float) std::exp (-juce::MathConstants<double>::twoPi * 5.0 / (2.0 * fs));

    prepareModel();
    reset();
}

void Engine::reset() noexcept
{
    if (os != nullptr) os->reset();
    scHpf.reset();
    scHpfHz = -1.0f;
    for (int c = 0; c < 2; ++c) lastGr[c] = dcState[c] = dcPrev[c] = 0.0f;
    resetModel();
}

void Engine::updateSidechain (float hz) noexcept
{
    if (std::abs (hz - scHpfHz) > 0.05f)
    {
        scHpfHz = hz;
        scHpf.setHighPass (fs, hz, 0.7071);
    }
}

void Engine::process (const float* const* in, float* const* out, int numCh, int n,
                      const BlockParams& p, float* gr) noexcept
{
    // 1. Dynamique propre au modele (out = in * gain)
    dynamics (in, out, numCh, n, p, gr);

    // 2. Makeup (manuel + auto estime) puis EQ de couleur, au rythme de base
    for (int i = 0; i < n; ++i)
    {
        const float g = dbToGain (p.makeupDb[i] + p.autoMakeup[i] * makeupEst[(size_t) i]);
        const float c = p.color[i];
        for (int ch = 0; ch < numCh; ++ch)
        {
            const float y = out[ch][i] * g;
            out[ch][i] = y + c * (colorEq (y, ch) - y);
        }
    }

    // 3. Saturation du modele, suréchantillonnee 2x (toujours active : latence constante),
    //    ou directe en mode zero latence
    if (os == nullptr)
    {
        for (int ch = 0; ch < numCh; ++ch)
            saturate (out[ch], n, ch);
        return;
    }
    juce::dsp::AudioBlock<float> block (out, (size_t) numCh, (size_t) n);
    auto up = os->processSamplesUp (block);
    for (int ch = 0; ch < numCh; ++ch)
        saturate (up.getChannelPointer ((size_t) ch), (int) up.getNumSamples(), ch);
    os->processSamplesDown (block);
}

//==============================================================================
// OPTO
//==============================================================================
void OptoEngine::prepareModel()
{
    aLight   = alphaFor (0.020, fs);   // inertie du panneau lumineux
    aMemUp   = alphaFor (2.5, fs);     // la cellule "se charge" en ~2.5 s de compression...
    aMemDown = alphaFor (8.0, fs);     // ... et oublie en ~8 s
    lowMid.setPeak (fs, 220.0, 0.8, 1.8);
    hfSoft.setLowPass (fs, 15000.0, 0.6);
}

void OptoEngine::resetModel() noexcept
{
    for (int c = 0; c < 2; ++c) fb[c] = light[c] = envFast[c] = envSlow[c] = memory[c] = 0.0f;
    cachedAtt = cachedRel = -1.0f;
    lowMid.reset(); hfSoft.reset();
}

void OptoEngine::seed (const float* g) noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        envFast[c] = envSlow[c] = lastGr[c] = juce::jmax (0.0f, g[c]);
        memory[c] = juce::jlimit (0.0f, 1.0f, g[c] / 10.0f) * 0.5f;
    }
}

float OptoEngine::colorEq (float x, int c) noexcept
{
    return lowMid.process (hfSoft.process (x, c), c);
}

void OptoEngine::dynamics (const float* const* in, float* const* out, int numCh, int n,
                           const BlockParams& p, float* gr) noexcept
{
    for (int i = 0; i < n; ++i)
    {
        if ((i & 15) == 0) updateSidechain (p.scHpfHz[i]);
        if (! juce::exactlyEqual (p.attack[i], cachedAtt))
        {
            cachedAtt = p.attack[i];
            scaleA = timeScale (cachedAtt);
        }
        if (! juce::exactlyEqual (p.release[i], cachedRel))
        {
            cachedRel = p.release[i];
            relScale = timeScale (cachedRel);
            aRelFast = alphaFor (releaseFast * relScale, fs);
        }

        const float thr = p.thresholdDb[i];
        const float R = optoRatio (p.ratio[i]);
        const float k = R - 1.0f;                // pente en feedback : ratio effectif = 1 + k
        const float aMax = 0.9f / (1.0f + k);    // stabilite de la boucle de feedback

        // Detection sur la sortie (feedback), filtree par le HPF de sidechain
        float lv[2] {};
        for (int c = 0; c < numCh; ++c)
        {
            const float a = std::abs (sidechain (fb[c], c));
            light[c] = a > light[c] ? a : light[c] + aLight * (a - light[c]);
            lv[c] = light[c];
        }
        if (numCh == 2)
        {
            const float m = juce::jmax (lv[0], lv[1]), l = p.link[i];
            lv[0] += l * (m - lv[0]);
            lv[1] += l * (m - lv[1]);
        }

        float sum = 0.0f;
        for (int c = 0; c < numCh; ++c)
        {
            const float target = kneeCurve (gainToDb (lv[c]) - thr, k, knee);
            const float now = fastShare * envFast[c] + (1.0f - fastShare) * envSlow[c];

            // Attaque dependante du programme : plus le saut est grand, plus elle est rapide
            float aA = 0.0f;
            if (target > envFast[c] || target > envSlow[c])
            {
                const float tau = attackBase * scaleA / (1.0f + 0.06f * juce::jmax (0.0f, target - now));
                aA = juce::jmin (alphaFor (tau, fs), aMax);
            }
            // Release lente : 0.5 s apres une compression breve, jusqu'a 5 s apres une forte et longue
            const float tauSlow = (releaseSlowMin + (releaseSlowMax - releaseSlowMin) * memory[c]) * relScale;
            const float aS = alphaFor (tauSlow, fs);

            envFast[c] += (target > envFast[c] ? aA : aRelFast) * (target - envFast[c]);
            envSlow[c] += (target > envSlow[c] ? aA : aS) * (target - envSlow[c]);
            const float g = fastShare * envFast[c] + (1.0f - fastShare) * envSlow[c];

            // Memoire de la cellule : elle se charge tant que le panneau l'eclaire
            // (compression en cours), et oublie lentement dans le noir.
            const float mt = juce::jlimit (0.0f, 1.0f, target / 10.0f);
            memory[c] += (mt > memory[c] ? aMemUp : aMemDown) * (mt - memory[c]);

            const float y = in[c][i] * dbToGain (-g);
            fb[c] = std::isfinite (y) ? y : 0.0f;
            out[c][i] = y;
            lastGr[c] = g;
            sum += g;
        }
        gr[i] = sum / (float) numCh;

        const float col = p.color[i];
        // Calibre a l'ecoute : la detection en feedback (crete retenue par la cellule)
        // compresse plus que la courbe theorique, on compense un peu plus.
        makeupEst[(size_t) i] = juce::jmin (24.0f, 1.3f * autoMakeupDb (thr, R));
        drive[(size_t) i]  = 0.5f + 1.3f * col;
        satMix[(size_t) i] = col;
    }
}

void OptoEngine::saturate (float* d, int len, int c) noexcept
{
    // Tube : tanh decentree -> harmoniques paires, pente unitaire au repos
    constexpr float bias = 0.35f;
    const float tb = std::tanh (bias), norm = 1.0f / (1.0f - tb * tb);
    for (int j = 0; j < len; ++j)
    {
        const int i = j >> 1;
        const float mixAmt = satMix[(size_t) i];
        const float x = d[j];
        if (mixAmt <= 0.0f) { dcBlock (0.0f, c); continue; }
        const float k = drive[(size_t) i];
        const float f = (std::tanh (k * x + bias) - tb) * norm / k;
        d[j] = x + mixAmt * dcBlock (f - x, c);
    }
}

//==============================================================================
// VCA
//==============================================================================
void VcaEngine::prepareModel()
{
    aRms      = alphaFor (rmsTime, fs);
    aSlowAtt  = alphaFor (autoSlowAtt, fs);
    aSlowRel  = alphaFor (autoSlowRel, fs);
    aAutoFast = alphaFor (autoFast, fs);
    xfCoef    = alphaFor (1.0 / (juce::MathConstants<double>::twoPi * 120.0), 2.0 * fs);
    lowBump.setPeak (fs, 70.0, 0.9, 1.2);
}

void VcaEngine::resetModel() noexcept
{
    for (int c = 0; c < 2; ++c) peak[c] = meanSq[c] = env[c] = slow[c] = xfLp[c] = 0.0f;
    cachedAtt = cachedRel = -1.0f;
    lowBump.reset();
}

void VcaEngine::seed (const float* g) noexcept
{
    for (int c = 0; c < 2; ++c)
        env[c] = slow[c] = lastGr[c] = juce::jmax (0.0f, g[c]);
}

float VcaEngine::colorEq (float x, int c) noexcept
{
    return lowBump.process (x, c);
}

void VcaEngine::dynamics (const float* const* in, float* const* out, int numCh, int n,
                          const BlockParams& p, float* gr) noexcept
{
    for (int i = 0; i < n; ++i)
    {
        if ((i & 15) == 0) updateSidechain (p.scHpfHz[i]);
        if (! juce::exactlyEqual (p.attack[i], cachedAtt))
        {
            cachedAtt = p.attack[i];
            aAtt = alphaFor (0.001 * attackMsFor (Mode::vca, cachedAtt), fs);
        }
        if (! juce::exactlyEqual (p.release[i], cachedRel))
        {
            cachedRel = p.release[i];
            const double tauR = 0.001 * releaseMsFor (Mode::vca, cachedRel);
            aRel = alphaFor (tauR, fs);
            // Detecteur de crete : retient la crete le temps d'une alternance,
            // pour que la balistique soit celle des reglages et non celle de la forme d'onde.
            peakRel = 1.0f - alphaFor (juce::jlimit (0.0005, 0.010, 0.1 * tauR), fs);
        }

        const float thr = p.thresholdDb[i];
        const float R = juce::jmax (1.0f, p.ratio[i]);
        const float slope = 1.0f - 1.0f / R;
        const float knee = p.kneeDb[i];
        const float det = p.detect[i];
        const float au = p.autoRelease[i];
        const float aRelUse = aRel + au * (aAutoFast - aRel);

        float lv[2] {};
        for (int c = 0; c < numCh; ++c)
        {
            const float s = sidechain (in[c][i], c);
            const float a = std::abs (s);
            peak[c] = juce::jmax (a, peak[c] * peakRel);
            meanSq[c] += aRms * (s * s - meanSq[c]);
            const float rms = std::sqrt (2.0f * juce::jmax (0.0f, meanSq[c])); // calibre : sinus = crete
            lv[c] = peak[c] + det * (rms - peak[c]);
        }
        if (numCh == 2)
        {
            const float m = juce::jmax (lv[0], lv[1]), l = p.link[i];
            lv[0] += l * (m - lv[0]);
            lv[1] += l * (m - lv[1]);
        }

        float sum = 0.0f;
        for (int c = 0; c < numCh; ++c)
        {
            const float target = kneeCurve (gainToDb (lv[c]) - thr, slope, knee);
            env[c]  += (target > env[c]  ? aAtt     : aRelUse)  * (target - env[c]);
            slow[c] += (target > slow[c] ? aSlowAtt : aSlowRel) * (target - slow[c]);
            const float g = env[c] + au * (juce::jmax (env[c], slow[c]) - env[c]);

            out[c][i] = in[c][i] * dbToGain (-g);
            lastGr[c] = g;
            sum += g;
        }
        gr[i] = sum / (float) numCh;

        const float col = p.color[i];
        makeupEst[(size_t) i] = autoMakeupDb (thr, R);
        drive[(size_t) i]  = 0.5f + 1.0f * col;
        satMix[(size_t) i] = col;
    }
}

void VcaEngine::saturate (float* d, int len, int c) noexcept
{
    // Transformateur de sortie : le grave sature d'abord (noyau magnetique), symetrique -> impaires
    for (int j = 0; j < len; ++j)
    {
        const int i = j >> 1;
        const float x = d[j];
        xfLp[c] += xfCoef * (x - xfLp[c]);
        const float mixAmt = satMix[(size_t) i];
        if (mixAmt <= 0.0f) { dcBlock (0.0f, c); continue; }
        const float k = 1.6f * drive[(size_t) i];
        const float low = xfLp[c];
        const float f = (x - low) + std::tanh (k * low) / k;
        const float k2 = 0.45f * drive[(size_t) i];
        const float g = std::tanh (k2 * f) / k2;
        d[j] = x + mixAmt * dcBlock (g - x, c);
    }
}

//==============================================================================
// FET
//==============================================================================
void FetEngine::prepareModel()
{
    peakRel    = 1.0f - alphaFor (0.002, fs);
    aSlowLvl   = alphaFor (0.060, fs);
    aSlowerLvl = alphaFor (0.300, fs);
    presence.setPeak (fs, 2800.0, 0.9, 2.5);
}

void FetEngine::resetModel() noexcept
{
    for (int c = 0; c < 2; ++c)
    {
        fb[c] = peak[c] = env[c] = 0.0f;
        slowLvl[c] = slowerLvl[c] = -120.0f;
    }
    cachedAtt = cachedRel = cachedAbm = -1.0f;
    presence.reset();
}

void FetEngine::seed (const float* g) noexcept
{
    for (int c = 0; c < 2; ++c)
        env[c] = lastGr[c] = juce::jmax (0.0f, g[c]);
}

float FetEngine::colorEq (float x, int c) noexcept
{
    return presence.process (x, c);
}

void FetEngine::dynamics (const float* const* in, float* const* out, int numCh, int n,
                          const BlockParams& p, float* gr) noexcept
{
    for (int i = 0; i < n; ++i)
    {
        if ((i & 15) == 0) updateSidechain (p.scHpfHz[i]);
        const float abm = p.allButtons[i];
        if (! juce::exactlyEqual (p.attack[i], cachedAtt) || ! juce::exactlyEqual (abm, cachedAbm))
        {
            cachedAtt = p.attack[i];
            cachedAbm = abm;
            // All Buttons : attaque un peu ralentie, le transitoire passe avant l'ecrasement
            aAtt = alphaFor (0.001 * attackMsFor (Mode::fet, cachedAtt) * (1.0f + 2.0f * abm), fs);
        }
        if (! juce::exactlyEqual (p.release[i], cachedRel))
        {
            cachedRel = p.release[i];
            aRel = alphaFor (0.001 * releaseMsFor (Mode::fet, cachedRel), fs);
        }

        const float R = p.fetRatio[i];
        const float kNormal = R - 1.0f;
        const float k = kNormal + abm * (40.0f - kNormal);              // All Buttons : ratio extreme
        const float kneeNormal = 2.0f + 4.0f * (20.0f - R) / 16.0f;     // 4:1 doux (6 dB) .. 20:1 dur (2 dB)
        const float knee = kneeNormal + abm * (14.0f - kneeNormal);
        const float thrUser = p.thresholdDb[i];
        const float thr = thrUser - 4.0f * abm;
        const float aMax = 0.9f / (1.0f + k);
        const float aA = juce::jmin (aAtt, aMax);

        float lv[2] {};
        for (int c = 0; c < numCh; ++c)
        {
            const float a = std::abs (sidechain (fb[c], c));
            peak[c] = juce::jmax (a, peak[c] * peakRel);
            lv[c] = peak[c];
        }
        if (numCh == 2)
        {
            const float m = juce::jmax (lv[0], lv[1]), l = p.link[i];
            lv[0] += l * (m - lv[0]);
            lv[1] += l * (m - lv[1]);
        }

        float sum = 0.0f;
        for (int c = 0; c < numCh; ++c)
        {
            const float lvlDb = gainToDb (lv[c]);
            const float over = lvlDb - thr;
            float target = kneeCurve (over, k, knee);

            if (abm > 0.0f)
            {
                // Genou "bizarre" : bosse de reduction juste au-dessus du seuil
                const float b = (over - 3.0f) * 0.25f;
                target += abm * 4.0f * std::exp (-b * b);
                // Pompage : surplus de reduction qui suit chaque attaque (~100 ms apres)
                slowLvl[c]   += aSlowLvl   * (lvlDb - slowLvl[c]);
                slowerLvl[c] += aSlowerLvl * (lvlDb - slowerLvl[c]);
                target += abm * juce::jmin (12.0f, 0.5f * juce::jmax (0.0f, slowLvl[c] - slowerLvl[c]));
            }
            else
            {
                slowLvl[c] = slowerLvl[c] = lvlDb;
            }

            env[c] += (target > env[c] ? aA : aRel) * (target - env[c]);
            const float g = env[c];
            const float y = in[c][i] * dbToGain (-g);
            fb[c] = std::isfinite (y) ? y : 0.0f;
            out[c][i] = y;
            lastGr[c] = g;
            sum += g;
        }
        const float grAvg = sum / (float) numCh;
        gr[i] = grAvg;

        const float col = p.color[i];
        makeupEst[(size_t) i] = juce::jmin (24.0f, (1.3f + 0.2f * abm) * autoMakeupDb (thrUser, 1.0f + k));
        // Le FET distord davantage quand il compresse fort ; All Buttons ajoute de la casse
        drive[(size_t) i]  = 0.6f + 2.0f * col + 0.04f * col * juce::jmin (grAvg, 30.0f) + 1.5f * abm;
        satMix[(size_t) i] = col + (1.0f - col) * 0.5f * abm;
    }
}

void FetEngine::saturate (float* d, int len, int c) noexcept
{
    // Symetrique -> harmoniques impaires, plus dur que le tube
    for (int j = 0; j < len; ++j)
    {
        const int i = j >> 1;
        const float mixAmt = satMix[(size_t) i];
        const float x = d[j];
        if (mixAmt <= 0.0f) { dcBlock (0.0f, c); continue; }
        const float k = drive[(size_t) i];
        const float u = k * x;
        const float f = (u / std::sqrt (1.0f + u * u) * 0.35f + std::tanh (u) * 0.65f) / k;
        d[j] = x + mixAmt * dcBlock (f - x, c);
    }
}

} // namespace ccb::comp
