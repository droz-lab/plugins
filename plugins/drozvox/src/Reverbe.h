#pragma once
// Droz Vox, module Reverbe : moteur "hall" de CCB Rack (plugins/CCB/ccb-rack/shared/dsp, via droztune-reverb.js),
// caractere Modern seulement. 16 lignes, matrice de Hadamard, amorti en trois bandes, premieres reflexions,
// Focus (coupe-bas / coupe-haut 12 dB/oct) avant le moteur, anti-DC, Largeur, plafond doux. Rend le wet seul.

#include "Outils.h"

namespace vox
{
struct ReglagesReverbe
{
    bool on = true;
    double decay = 1.6, taille = 0.5, predelai = 20, diffusion = 0.75, amorti = 6500, graves = 1, premieres = -12,
           profondeur = 0.35, vitMod = 0.5, focusBas = 150, focusHaut = 12000, largeur = 1, retour = 0;
};

class HallEngine
{
public:
    static constexpr int lignes = 16, sousBloc = 16;
    static constexpr double preMaxMs = 500;

    void preparer (double frequence)
    {
        rate = frequence;
        lineSize = puissance2 ((int) std::ceil ((maxLineMs + modernModMs + 2) * 0.001 * rate) + 8);
        lineMask = lineSize - 1;
        lines.assign ((size_t) lineSize * lignes, 0.0f);
        preSize = puissance2 ((int) std::ceil ((preMaxMs + maxErMs + 5) * 0.001 * rate) + 8);
        preMask = preSize - 1;
        for (auto& p : pre)
            p.assign ((size_t) preSize, 0.0f);
        for (int ch = 0; ch < 2; ++ch)
            for (int k = 0; k < 4; ++k)
            {
                apLen[ch][k] = std::max (1, (int) std::lround (apMs[ch][k] * 0.001 * rate));
                apBuf[ch][k].assign ((size_t) apLen[ch][k], 0.0f);
            }
    }

    void reinitialiser (const ReglagesReverbe& r)
    {
        std::fill (lines.begin(), lines.end(), 0.0f);
        for (auto& p : pre)
            std::fill (p.begin(), p.end(), 0.0f);
        for (int ch = 0; ch < 2; ++ch)
            for (int k = 0; k < 4; ++k)
            {
                std::fill (apBuf[ch][k].begin(), apBuf[ch][k].end(), 0.0f);
                apPos[ch][k] = 0;
            }
        writePos = preWrite = 0;
        for (int i = 0; i < lignes; ++i)
        {
            lowState[i] = highState[i] = y[i] = 0;
            lfoPhase[i] = 2 * pi * lfoSpread[i];
            drift[i] = driftTarget[i] = 0;
        }
        rng = 0x51A7;
        cibles (r);
        logRt = std::log (clamp (t.decay, minRt, maxRt));
        sizeNow = t.size;
        dampNow = t.damp;
        bassNow = t.bass;
        diffNow = t.diff;
        modDepthNow = t.modDepth;
        modRateNow = t.modRate;
        erGainNow = t.erGain;
        erScaleNow = sizeScale (sizeNow);
        pdA = pdB = (int) std::lround (t.predelai * 0.001 * rate);
        pdFading = false;
        pdFade = 0;
        pdFadeInc = 1 / (0.05 * rate);
        const double sc = sizeScale (sizeNow);
        int prev = 0;
        for (int i = 0; i < lignes; ++i)
        {
            int nn = std::max (prev + 1, (int) std::lround (baseLineMs[i] * sc * 0.001 * rate));
            while (! premier (nn))
                ++nn;
            prev = nn;
            lenTarget[i] = lenCur[i] = delayNow[i] = nn;
            delayStep[i] = 0;
        }
        erScaleStep = erGainStep = 0;
        counter = 0;
        lowG = highG = outScale = 0;
    }

    void cibles (const ReglagesReverbe& r)
    {
        t.decay = clamp (r.decay, 0.2, 20.0);
        t.size = clamp (r.taille, 0.0, 1.0);
        t.predelai = clamp (r.predelai, 0.0, preMaxMs);
        t.diff = clamp (r.diffusion, 0.0, 1.0);
        t.erGain = r.premieres <= -59.95 ? 0.0 : dbToGain (clamp (r.premieres, -60.0, 0.0));
        t.damp = clamp (r.amorti, 1000.0, 20000.0);
        t.bass = clamp (r.graves, 0.5, 2.0);
        t.modDepth = clamp (r.profondeur, 0.0, 1.0);
        t.modRate = clamp (r.vitMod, 0.05, 5.0);
    }

    void process (double inL, double inR, double& oL, double& oR)
    {
        if (counter == 0)
            updateSubBlock();
        if (++counter >= sousBloc)
            counter = 0;
        auto& pL = pre[0];
        auto& pR = pre[1];
        const int pw = preWrite;
        pL[(size_t) pw] = (float) inL;
        pR[(size_t) pw] = (float) inR;
        erScaleNow += erScaleStep;
        erGainNow += erGainStep;
        const bool withEr = erGainNow > 1e-5;
        auto readPre = [&] (const std::vector<float>& b, double dd) {
            const double p = pw - dd, fl = std::floor (p), tt = p - fl;
            const auto i = (int) fl;
            const double a = b[(size_t) (i & preMask)], bb = b[(size_t) ((i + 1) & preMask)];
            return a + (bb - a) * tt;
        };
        auto tete = [&] (int pd, double* o) {
            o[0] = readPre (pL, pd);
            o[1] = readPre (pR, pd);
            o[2] = o[3] = 0;
            if (withEr)
            {
                const double ms = 0.001 * rate * erScaleNow;
                for (int k = 0; k < 12; ++k)
                {
                    o[2] += erG[k] * readPre (pL, pd + erMsL[k] * ms);
                    o[3] += erG[(k + 5) % 12] * readPre (pR, pd + erMsR[k] * ms);
                }
            }
        };
        double h[4], h2[4];
        tete (pdA, h);
        double xL = h[0], xR = h[1], erL = h[2], erR = h[3];
        if (pdFading)
        {
            tete (pdB, h2);
            const double f = pdFade;
            xL += (h2[0] - xL) * f;
            xR += (h2[1] - xR) * f;
            erL += (h2[2] - erL) * f;
            erR += (h2[3] - erR) * f;
            pdFade += pdFadeInc;
            if (pdFade >= 1)
            {
                pdA = pdB;
                pdFading = false;
                pdFade = 0;
            }
        }
        if (withEr)
        {
            const double cL = erL, cR = erR;
            erL = (cL + 0.3 * cR) * erGainNow;
            erR = (cR + 0.3 * cL) * erGainNow;
        }
        preWrite = (pw + 1) & preMask;
        for (int ch = 0; ch < 2; ++ch)
        {
            double x = ch ? xR : xL;
            for (int k = 0; k < 4; ++k)
            {
                auto& b = apBuf[ch][k];
                const int p = apPos[ch][k];
                const double g = apG[k >> 1], dl = b[(size_t) p], v = x - g * dl;
                x = g * v + dl;
                b[(size_t) p] = (float) v;
                apPos[ch][k] = p + 1 >= apLen[ch][k] ? 0 : p + 1;
            }
            if (ch)
                xR = x;
            else
                xL = x;
        }
        double sL = 0, sR = 0;
        const int wp = writePos;
        for (int i = 0; i < lignes; ++i)
        {
            delayNow[i] += delayStep[i];
            const double p = wp - delayNow[i], fl = std::floor (p), tt = p - fl;
            const auto f = (int) fl;
            const size_t b = (size_t) i * (size_t) lineSize;
            const double xm1 = lines[b + (size_t) ((f - 1) & lineMask)], x0 = lines[b + (size_t) (f & lineMask)],
                         x1 = lines[b + (size_t) ((f + 1) & lineMask)], x2 = lines[b + (size_t) ((f + 2) & lineMask)];
            double v = hermite (xm1, x0, x1, x2, tt);
            const double lsv = lowState[i], lv = (v - lsv) * lowG, lp = lv + lsv;
            lowState[i] = lp + lv;
            v += (kLow[i] - 1) * lp;
            const double hsv = highState[i], hv = (v - hsv) * highG, hpv = hv + hsv;
            highState[i] = hpv + hv;
            v = gainMid[i] * (hpv + kHigh[i] * (v - hpv));
            y[i] = v;
            sL += outSignL[i] * v;
            sR += outSignR[i] * v;
        }
        for (int hh = 1; hh < lignes; hh <<= 1)
            for (int i = 0; i < lignes; i += hh << 1)
                for (int j = i; j < i + hh; ++j)
                {
                    const double a = y[j], bb = y[j + hh];
                    y[j] = a + bb;
                    y[j + hh] = a - bb;
                }
        for (int i = 0; i < lignes; ++i)
        {
            const double ww = 0.25 * y[i] + inSignL[i] * xL + inSignR[i] * xR;
            lines[(size_t) i * (size_t) lineSize + (size_t) wp] = (float) clamp (fini (ww), -64.0, 64.0);
        }
        writePos = (wp + 1) & lineMask;
        oL = sL * outScale + erL;
        oR = sR * outScale + erR;
    }

    void nettoyer()
    {
        for (int i = 0; i < lignes; ++i)
        {
            sain (lowState[i], 1e-20);
            sain (highState[i], 1e-20);
        }
    }

private:
    struct Cibles
    {
        double decay = 1.6, size = 0.5, predelai = 20, diff = 0.75, erGain = 0.25, damp = 6500, bass = 1, modDepth = 0.35, modRate = 0.5;
    } t;

    static constexpr double maxLineMs = 104.9, maxErMs = 92, modernModMs = 0.8, lowShelfHz = 220, modernHfRatio = 0.3, minRt = 0.2,
                            maxRt = 20, ln1000 = 6.907755;
    static constexpr double baseLineMs[16] = { 33.1, 35.7, 38.9, 41.3, 44.9, 48.2, 52.3, 56.1, 60.7, 65.3, 70.9, 76.2, 82.7, 89.3, 96.8, 104.9 };
    static constexpr double lfoSpread[16] = { 0.00, 0.53, 0.27, 0.80, 0.13, 0.67, 0.40, 0.93, 0.07, 0.60, 0.33, 0.87, 0.20, 0.73, 0.47, 1.00 };
    static constexpr double apMs[2][4] = { { 2.3, 3.4, 5.6, 7.9 }, { 2.6, 3.1, 6.1, 7.4 } };
    static constexpr double inSignL[16] = { 1, 0, -1, 0, 1, 0, 1, 0, -1, 0, 1, 0, -1, 0, -1, 0 };
    static constexpr double inSignR[16] = { 0, 1, 0, 1, 0, -1, 0, 1, 0, -1, 0, -1, 0, 1, 0, 1 };
    static constexpr double outSignL[16] = { 1, -1, 1, 1, -1, 1, -1, -1, 1, 1, 1, -1, -1, 1, -1, 1 };
    static constexpr double outSignR[16] = { 1, 1, -1, 1, 1, -1, -1, 1, -1, 1, -1, -1, 1, 1, 1, -1 };
    static constexpr double erMsL[12] = { 7.1, 11.3, 17.9, 23.4, 29.8, 36.5, 43.1, 51.7, 58.2, 67.9, 76.4, 88.3 };
    static constexpr double erMsR[12] = { 8.3, 12.9, 16.1, 25.7, 31.2, 38.9, 41.6, 54.3, 61.9, 70.2, 79.8, 91.5 };
    static constexpr double erG[12] = { 0.84, -0.72, 0.66, -0.58, 0.52, 0.47, -0.41, 0.36, -0.31, 0.27, -0.23, 0.19 };

    static double sizeScale (double s) { return 0.22 + 0.78 * clamp (s, 0.0, 1.0); }
    static bool premier (int n)
    {
        if (n < 2)
            return false;
        if (n % 2 == 0)
            return n == 2;
        for (int d = 3; d * d <= n; d += 2)
            if (n % d == 0)
                return false;
        return true;
    }
    double onePoleK (double sec) const { return 1 - std::exp (-sousBloc / (sec * rate)); }
    double bruit()
    {
        uint32_t s = rng;
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        rng = s;
        return s * (1.0 / 2147483648.0) - 1;
    }

    void updateSubBlock()
    {
        const double n = sousBloc;
        const double kFast = onePoleK (0.05), kMid = onePoleK (0.12), kSlow = onePoleK (0.25);
        logRt += (std::log (t.decay) - logRt) * kMid;
        const double prevSize = sizeNow;
        sizeNow += (t.size - sizeNow) * kSlow;
        if (std::abs (sizeNow - t.size) < 1e-4)
            sizeNow = t.size;
        dampNow = std::exp (std::log (dampNow) + (std::log (t.damp) - std::log (dampNow)) * kMid);
        bassNow += (t.bass - bassNow) * kMid;
        diffNow += (t.diff - diffNow) * kFast;
        modDepthNow += (t.modDepth - modDepthNow) * kMid;
        modRateNow += (t.modRate - modRateNow) * kMid;
        erGainStep = (std::max (0.0, t.erGain) - erGainNow) * kFast / n;
        const double erMaxStep = 0.03 / (maxErMs * 0.001 * rate);
        erScaleStep = clamp ((sizeScale (sizeNow) - erScaleNow) / n, -erMaxStep, erMaxStep);
        const int pdTarget = (int) std::lround (t.predelai * 0.001 * rate);
        if (! pdFading && std::abs (pdTarget - pdA) >= 1)
        {
            pdB = pdTarget;
            pdFade = 0;
            pdFading = true;
        }
        const double sc = sizeScale (sizeNow);
        if (sizeNow != prevSize)
        {
            int prev = 0;
            for (int i = 0; i < lignes; ++i)
            {
                int len = std::max (prev + 1, (int) std::lround (baseLineMs[i] * sc * 0.001 * rate));
                while (! premier (len))
                    ++len;
                prev = len;
                lenTarget[i] = len;
            }
        }
        const double kLen = onePoleK (0.08), maxMove = 0.03 * n;
        const double depthSamples = modDepthNow * modernModMs * 0.001 * rate * (0.4 + 0.6 * sc);
        const double sineShare = 0.78, kDrift = 1 - std::exp (-n * modRateNow * 1.5 / rate), twoPi = 2 * pi;
        const double rt = std::exp (logRt);
        {
            const double g = std::tan (pi * lowShelfHz / rate);
            lowG = g / (1 + g);
        }
        {
            const double fc = std::min (dampNow, 0.45 * rate), g = std::tan (pi * fc / rate);
            highG = g / (1 + g);
        }
        for (int i = 0; i < lignes; ++i)
        {
            const double diff = lenTarget[i] - lenCur[i];
            lenCur[i] += clamp (diff * kLen, -maxMove, maxMove);
            if (std::abs (lenTarget[i] - lenCur[i]) < 1e-3)
                lenCur[i] = lenTarget[i];
            lfoPhase[i] += twoPi * (modRateNow * (0.62 + 0.76 * lfoSpread[i])) * n / rate;
            if (lfoPhase[i] >= twoPi)
            {
                lfoPhase[i] -= twoPi;
                driftTarget[i] = bruit();
            }
            drift[i] += (driftTarget[i] - drift[i]) * kDrift;
            const double mod = depthSamples * (sineShare * std::sin (lfoPhase[i]) + (1 - sineShare) * drift[i]);
            const double dTarget = clamp (lenCur[i] + mod, 3.0, (double) lineSize - 8);
            delayStep[i] = (dTarget - delayNow[i]) / n;
            const double lenSec = lenCur[i] / rate;
            const double gM = std::exp (-ln1000 * lenSec / rt), gL = std::exp (-ln1000 * lenSec / (rt * bassNow)),
                         gH = std::exp (-ln1000 * lenSec / (rt * modernHfRatio));
            gainMid[i] = gM;
            kLow[i] = gL / gM;
            kHigh[i] = gH / gM;
        }
        apG[0] = 0.72 * diffNow;
        apG[1] = 0.62 * diffNow;
        const double rtComp = std::pow (rt / 2.5, -0.25), sizeComp = std::sqrt (sc / sizeScale (0.6));
        outScale = 0.21 * rtComp * std::pow (sizeComp, 0.5);
    }

    double rate = 48000;
    int lineSize = 0, lineMask = 0, preSize = 0, preMask = 0, writePos = 0, preWrite = 0, counter = 0;
    std::vector<float> lines, pre[2], apBuf[2][4];
    int apLen[2][4] {}, apPos[2][4] {};
    double lenCur[16] {}, lenTarget[16] {}, delayNow[16] {}, delayStep[16] {}, lfoPhase[16] {}, gainMid[16] {}, kLow[16] {}, kHigh[16] {},
        lowState[16] {}, highState[16] {}, drift[16] {}, driftTarget[16] {}, y[16] {};
    double apG[2] { 0.54, 0.465 };
    double logRt = 0, sizeNow = 0.5, dampNow = 6500, bassNow = 1, diffNow = 0.75, modDepthNow = 0.35, modRateNow = 0.5, erGainNow = 0,
           erScaleNow = 1, erScaleStep = 0, erGainStep = 0, pdFade = 0, pdFadeInc = 0, lowG = 0, highG = 0, outScale = 0;
    int pdA = 0, pdB = 0;
    bool pdFading = false;
    uint32_t rng = 0x51A7;
};

class Reverbe
{
public:
    void preparer (double frequence, const ReglagesReverbe& r)
    {
        fs = frequence;
        moteur.preparer (fs);
        moteur.reinitialiser (r);
        dcR = std::exp (-2 * pi * 5 / fs);
        kSm = 1 - std::exp (-1 / (0.05 * fs / 6));
        dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0;
        focusBas = clamp (r.focusBas, 20.0, 2000.0);
        focusHaut = clamp (r.focusHaut, 1000.0, 20000.0);
        largeur = clamp (r.largeur, 0.0, 1.5);
        sortie = dbToGain (clamp (r.retour, -24.0, 12.0));
        hpF.vider();
        lpF.vider();
        majFocus (true, r);
        cpt = 0;
    }

    // Entree stereo -> wet stereo (ajoute avec le gain g).
    void pas (double xl, double xr, double& oL, double& oR, const ReglagesReverbe& r)
    {
        if ((cpt++ & 31) == 0)
        {
            moteur.cibles (r);
            majFocus (false, r);
            moteur.nettoyer();
            hpF.nettoyer();
            lpF.nettoyer();
        }
        const double fL = lpF.run (hpF.run (xl, 0), 0), fR = lpF.run (hpF.run (xr, 1), 1);
        double wL, wR;
        moteur.process (fL, fR, wL, wR);
        const double dL = wL - dcX[0] + dcR * dcY[0];
        dcX[0] = wL;
        dcY[0] = fini (dL);
        const double dR = wR - dcX[1] + dcR * dcY[1];
        dcX[1] = wR;
        dcY[1] = fini (dR);
        largeur += (clamp (r.largeur, 0.0, 1.5) - largeur) * kSm;
        sortie += (dbToGain (clamp (r.retour, -24.0, 12.0)) - sortie) * kSm;
        const double mid = 0.5 * (dL + dR), side = 0.5 * (dL - dR) * largeur;
        oL = fini (softLimit (mid + side) * sortie);
        oR = fini (softLimit (mid - side) * sortie);
    }

private:
    static double softLimit (double x)
    {
        const double ax = std::abs (x);
        if (ax <= 1)
            return x;
        const double y = 1 + 0.6 * std::tanh ((ax - 1) / 0.6);
        return x < 0 ? -y : y;
    }
    void majFocus (bool immediat, const ReglagesReverbe& r)
    {
        const double tb = clamp (r.focusBas, 20.0, 2000.0), th = clamp (r.focusHaut, 1000.0, 20000.0);
        if (! immediat)
        {
            const double k = 1 - std::exp (-32 / (0.06 * fs));
            focusBas = std::exp (std::log (focusBas) + (std::log (tb) - std::log (focusBas)) * k);
            focusHaut = std::exp (std::log (focusHaut) + (std::log (th) - std::log (focusHaut)) * k);
        }
        hpF.hp (fs, focusBas, 0.70710678);
        lpF.lp (fs, focusHaut, 0.70710678);
    }

    double fs = 48000, dcR = 0, kSm = 0, focusBas = 150, focusHaut = 12000, largeur = 1, sortie = 1;
    double dcX[2] {}, dcY[2] {};
    uint32_t cpt = 0;
    Svf hpF, lpF;
    HallEngine moteur;
};
} // namespace vox
