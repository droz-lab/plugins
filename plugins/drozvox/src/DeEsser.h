#pragma once
// Droz Vox, module De-esser spectral (port de drozvox-deesser.js).
// Dans la bande Bas-Haut, chaque frequence qui depasse le niveau du corps de la voix (150 Hz - 2,5 kHz, tenu 400 ms)
// + Seuil est baissee, jusqu'a Reduction. STFT racine de Hann, 75 % de recouvrement, ~21 ms ; reconstruction exacte
// quand rien n'est baisse. Latence fixe N, module allume ou non. Large : une baisse unique. Delta : ce qui est retire.

#include "Outils.h"

#include <atomic>

namespace vox
{
struct ReglagesDeEsser
{
    bool on = true;
    double bas = 4500, haut = 12000, seuil = -12, reduction = 8;
    bool large = false, delta = false;
};

inline int tailleFFT (double fs)
{
    int n = 256;
    while (n < 0.0213 * fs)
        n <<= 1;
    return n;
}

class FFT
{
public:
    void preparer (int taille)
    {
        n = taille;
        cs.assign ((size_t) n / 2, 0.0);
        sn.assign ((size_t) n / 2, 0.0);
        rev.assign ((size_t) n, 0);
        for (int i = 0; i < n / 2; ++i)
        {
            cs[(size_t) i] = std::cos (2 * pi * i / n);
            sn[(size_t) i] = std::sin (2 * pi * i / n);
        }
        int bits = 0;
        while ((1 << bits) < n)
            ++bits;
        for (int i = 0; i < n; ++i)
        {
            int r = 0;
            for (int b = 0; b < bits; ++b)
                r |= ((i >> b) & 1) << (bits - 1 - b);
            rev[(size_t) i] = r;
        }
    }
    void run (double* re, double* im, bool inverse) const
    {
        const double s = inverse ? -1.0 : 1.0;
        for (int i = 0; i < n; ++i)
        {
            const int j = rev[(size_t) i];
            if (j > i)
            {
                std::swap (re[i], re[j]);
                std::swap (im[i], im[j]);
            }
        }
        for (int len = 2; len <= n; len <<= 1)
        {
            const int half = len >> 1, pas = n / len;
            for (int i = 0; i < n; i += len)
                for (int k = 0; k < half; ++k)
                {
                    const double c = cs[(size_t) (k * pas)], si = s * sn[(size_t) (k * pas)];
                    const int a = i + k, b = a + half;
                    const double tr = re[b] * c + im[b] * si, ti = im[b] * c - re[b] * si;
                    re[b] = re[a] - tr;
                    im[b] = im[a] - ti;
                    re[a] += tr;
                    im[a] += ti;
                }
        }
    }

private:
    int n = 0;
    std::vector<double> cs, sn;
    std::vector<int> rev;
};

class DeEsser
{
public:
    static constexpr int nbPoints = 96; // affichage

    void preparer (double frequence, const ReglagesDeEsser& r)
    {
        fs = frequence;
        N = tailleFFT (fs);
        hop = N / 4;
        K = N / 2 + 1;
        fifoL = N - hop;
        fft.preparer (N);
        win.assign ((size_t) N, 0.0);
        for (int i = 0; i < N; ++i)
            win[(size_t) i] = std::sqrt (0.5 - 0.5 * std::cos (2 * pi * i / N));
        for (int c = 0; c < 2; ++c)
        {
            inF[c].assign ((size_t) N, 0.0);
            outF[c].assign ((size_t) N, 0.0);
            accu[c].assign ((size_t) N, 0.0);
            re[c].assign ((size_t) N, 0.0);
            im[c].assign ((size_t) N, 0.0);
            ret[c].assign ((size_t) N, 0.0);
        }
        p2.assign ((size_t) K, 0.0);
        p2l.assign ((size_t) K, 0.0);
        red.assign ((size_t) K, 0.0);
        tmp.assign ((size_t) K, 0.0);
        gain.assign ((size_t) K, 1.0);
        poids.assign ((size_t) K, 0.0);
        pRet = 0;
        rover = fifoL;
        binHz = fs / N;
        const double tf = hop / fs;
        aAtt = 1 - std::exp (-tf / 0.004);
        aRel = 1 - std::exp (-tf / 0.06);
        aTen = std::exp (-tf / 0.4);
        corps = 0;
        k0 = std::max (1, (int) std::lround (150.0 / binHz));
        k1 = std::max (k0 + 1, (int) std::lround (2500.0 / binHz));
        plancher = 1e-8 * N / 2;
        mixOn = r.on ? 1 : 0;
        mixDelta = r.delta ? 1 : 0;
        aF = 1 - std::exp (-1 / (0.005 * fs));
        derBas = derHaut = -1;
        majPoids (r);
        redMax = 0;
        for (int p = 0; p < nbAff; ++p)
        {
            const double f = 20.0 * std::pow (1000.0, (double) p / (nbAff - 1));
            affK[(size_t) p] = clamp ((int) std::lround (f / binHz), 1, K - 1);
            affE[(size_t) p].store (-120.0f);
            affR[(size_t) p].store (0.0f);
        }
    }

    int latence() const { return N; }

    void pas (double& x0, double& x1, const ReglagesDeEsser& r)
    {
        if (r.bas != derBas || r.haut != derHaut)
            majPoids (r);
        mixOn += aF * ((r.on ? 1.0 : 0.0) - mixOn);
        mixDelta += aF * ((r.delta ? 1.0 : 0.0) - mixDelta);
        const int ro = rover;
        double* xs[2] = { &x0, &x1 };
        for (int c = 0; c < 2; ++c)
        {
            const double x = *xs[c];
            inF[c][(size_t) ro] = x;
            const double sec = ret[c][(size_t) pRet];
            ret[c][(size_t) pRet] = x;
            const double mouille = outF[c][(size_t) (ro - fifoL)];
            const double traite = sec + mixOn * (mouille - sec);
            *xs[c] = fini (traite + mixDelta * (sec - traite - traite));
        }
        pRet = pRet + 1 == N ? 0 : pRet + 1;
        if (++rover >= N)
        {
            rover = fifoL;
            trame (r);
            for (int c = 0; c < 2; ++c)
            {
                auto& a = accu[c];
                for (int k = 0; k < hop; ++k)
                    outF[c][(size_t) k] = a[(size_t) k];
                std::copy (a.begin() + hop, a.end(), a.begin());
                std::fill (a.end() - hop, a.end(), 0.0);
                std::copy (inF[c].begin() + hop, inF[c].end(), inF[c].begin());
            }
        }
    }

    double reduction() const { return redMax; }

    // Pour l'ecran : spectre de la voix (dB) et baisse (dB) sur nbAff points de 20 Hz a 20 kHz (log), plafond (dB).
    static constexpr int nbAff = 160;
    std::array<std::atomic<float>, nbAff> affE {}, affR {};
    std::atomic<float> affPlafond { -200.0f };
    // Reduction (dB) a la frequence f, pour l'ecran (lecture sans verrou : une valeur approchee suffit).
    double reductionA (double f) const
    {
        const int k = clamp ((int) std::lround (f / binHz), 0, K - 1);
        return red.empty() ? 0.0 : red[(size_t) k];
    }

private:
    void majPoids (const ReglagesDeEsser& r)
    {
        derBas = r.bas;
        derHaut = r.haut;
        const double ny = 0.47 * fs;
        double bas = clamp (r.bas, 1000.0, ny), haut = clamp (r.haut, 1000.0, ny);
        if (haut < bas)
            std::swap (bas, haut);
        const double b = std::log2 (bas), h = std::log2 (haut), bord = std::min (1.0 / 6.0, (h - b) / 2 + 1e-9);
        for (int k = 0; k < K; ++k)
        {
            const double f = k * binHz;
            if (f <= 0)
            {
                poids[(size_t) k] = 0;
                continue;
            }
            const double l = std::log2 (f);
            double w = 0;
            if (l >= b && l <= h)
                w = std::min ({ 1.0, (l - b) / bord, (h - l) / bord });
            poids[(size_t) k] = w <= 0 ? 0 : 0.5 - 0.5 * std::cos (pi * std::min (1.0, w));
        }
    }

    void trame (const ReglagesDeEsser& r)
    {
        std::fill (p2.begin(), p2.end(), 0.0);
        for (int c = 0; c < 2; ++c)
        {
            auto& R = re[c];
            auto& I = im[c];
            for (int i = 0; i < N; ++i)
            {
                R[(size_t) i] = inF[c][(size_t) i] * win[(size_t) i];
                I[(size_t) i] = 0;
            }
            fft.run (R.data(), I.data(), false);
            for (int k = 0; k < K; ++k)
                p2[(size_t) k] += (R[(size_t) k] * R[(size_t) k] + I[(size_t) k] * I[(size_t) k]) / 2;
        }
        double e = 0;
        for (int k = k0; k < k1; ++k)
            e += p2[(size_t) k];
        const double dens = e / (k1 - k0);
        corps = std::max (dens, corps * aTen);
        if (! std::isfinite (corps))
            corps = 0;
        const double plafond = 10 * std::log10 (std::max (corps, plancher)) + clamp (r.seuil, -60.0, 20.0);
        for (int k = 0; k < K; ++k)
        {
            double s = 0;
            int nn = 0;
            for (int j = k - 2; j <= k + 2; ++j)
                if (j >= 0 && j < K)
                {
                    s += p2[(size_t) j];
                    ++nn;
                }
            p2l[(size_t) k] = s / nn;
        }
        const double rmax = clamp (r.reduction, 0.0, 40.0), genou = 6, pente = 0.8;
        double somme = 0, pds = 0;
        for (int k = 0; k < K; ++k)
        {
            const double w = poids[(size_t) k];
            if (w <= 0)
            {
                tmp[(size_t) k] = 0;
                continue;
            }
            const double ex = 10 * std::log10 (p2l[(size_t) k] + 1e-30) - plafond;
            const double dd = ex <= -genou / 2 ? 0 : (ex >= genou / 2 ? pente * ex : pente * (ex + genou / 2) * (ex + genou / 2) / (2 * genou));
            tmp[(size_t) k] = std::min (rmax, dd);
            somme += tmp[(size_t) k] * p2l[(size_t) k] * w;
            pds += p2l[(size_t) k] * w;
        }
        if (r.large)
        {
            const double m = pds > 0 ? somme / pds : 0;
            std::fill (tmp.begin(), tmp.end(), m);
        }
        for (int p = 0; p < 2; ++p)
        {
            double prev = tmp[0];
            for (int k = 1; k < K - 1; ++k)
            {
                const double cur = tmp[(size_t) k];
                tmp[(size_t) k] = 0.25 * prev + 0.5 * cur + 0.25 * tmp[(size_t) k + 1];
                prev = cur;
            }
        }
        double rm = 0;
        for (int k = 0; k < K; ++k)
        {
            const double cible = tmp[(size_t) k] * poids[(size_t) k], s = red[(size_t) k];
            double v = s + (cible > s ? aAtt : aRel) * (cible - s);
            if (! std::isfinite (v))
                v = 0;
            red[(size_t) k] = v;
            gain[(size_t) k] = std::pow (10.0, -v / 20);
            rm = std::max (rm, v);
        }
        redMax = rm;
        const double normN = 10 * std::log10 (N / 2.0);
        for (int p = 0; p < nbAff; ++p)
        {
            const int k = affK[(size_t) p];
            affE[(size_t) p].store ((float) (10 * std::log10 (p2l[(size_t) k] + 1e-30) - normN), std::memory_order_relaxed);
            affR[(size_t) p].store ((float) red[(size_t) k], std::memory_order_relaxed);
        }
        affPlafond.store ((float) (plafond - normN), std::memory_order_relaxed);
        const double g = 0.5 / N;
        for (int c = 0; c < 2; ++c)
        {
            auto& R = re[c];
            auto& I = im[c];
            for (int k = 0; k < K; ++k)
            {
                R[(size_t) k] *= gain[(size_t) k];
                I[(size_t) k] *= gain[(size_t) k];
            }
            for (int k = 1; k < N / 2; ++k)
            {
                R[(size_t) (N - k)] = R[(size_t) k];
                I[(size_t) (N - k)] = -I[(size_t) k];
            }
            fft.run (R.data(), I.data(), true);
            for (int i = 0; i < N; ++i)
                accu[c][(size_t) i] += R[(size_t) i] * win[(size_t) i] * g;
        }
    }

    double fs = 48000, binHz = 46.875, aAtt = 0, aRel = 0, aTen = 0, corps = 0, plancher = 0, mixOn = 1, mixDelta = 0, aF = 0,
           derBas = -1, derHaut = -1, redMax = 0;
    int N = 1024, hop = 256, K = 513, fifoL = 768, pRet = 0, rover = 768, k0 = 3, k1 = 53;
    std::array<int, nbAff> affK {};
    FFT fft;
    std::vector<double> win, inF[2], outF[2], accu[2], re[2], im[2], ret[2], p2, p2l, red, tmp, gain, poids;
};
} // namespace vox
