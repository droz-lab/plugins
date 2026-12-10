#pragma once
// Droz Vox, modules Comp, Multibande et Doubleur (port de drozvox-dyn.js). Latence nulle, reglages lisses.
// Comp : 3 etages (Opto / VCA / FET de CCB Comp, sans coloration ; Clipper avec antiderivee), gain d'entree,
//        gain auto par etage (eteint par defaut), Mix parallele, Sortie.
// Multibande : 1 a 5 bandes LR4 en arbre + passe-tout de compensation (somme plate), par bande vers le bas et vers le
//        haut (moteur d'enveloppes de CCB Rack), gain, solo. Changement du nombre de bandes : fondu de 5 ms vers le sec.
// Doubleur : deux copies desaccordees (decaleur a deux tetes croisees), decalees, ouvertes en stereo, derive semee.

#include "Outils.h"

namespace vox
{
inline double kneeCurve (double over, double slope, double knee)
{
    if (knee > 1e-3)
    {
        const double h = 0.5 * knee;
        if (over <= -h)
            return 0;
        if (over < h)
        {
            const double t = over + h;
            return slope * t * t / (2 * knee);
        }
    }
    else if (over <= 0)
        return 0;
    return slope * over;
}
inline double optoRatio (double r) { return 1 + 3 * (1 - 1 / std::max (1.0, r)) / (1 - 1 / 20.0); }
inline double autoMakeupDb (double thr, double ratio) { return std::min (24.0, 0.8 * std::max (0.0, -12 - thr) * (1 - 1 / std::max (1.0, ratio))); }
inline double timeScale (double p) { return std::pow (3.0, (p - 0.5) * 2); }

//==============================================================================
// COMP
enum TypeComp { eteint = 0, opto, vca, fet, clip };

struct EtageComp
{
    int type = opto;
    double seuil = -18, ratio = 2.5, vitesse = 0.5;
};

struct ReglagesComp
{
    bool on = true, autoGain = false;
    double entree = 0, mix = 100, sortie = 0;
    std::array<EtageComp, 3> et { { { opto, -18, 2.5, 0.5 }, { fet, -10, 4, 0.35 }, { clip, -3, 10.5, 0.5 } } };
};

// Clipper : la durete (0 a 0,95) vient du ratio (1 a 20).
inline double dureteClip (double ratio) { return clamp ((ratio - 1) / 19.0, 0.0, 0.95); }

class EtageDyn
{
public:
    void preparer (double frequence)
    {
        fs = frequence;
        hp.passeHaut (fs, 100, 0.707);
        hp.vider();
        aLight = alphaFor (0.02, fs);
        aMemUp = alphaFor (2.5, fs);
        aMemDown = alphaFor (8, fs);
        aRms = alphaFor (0.008, fs);
        aSlowAtt = alphaFor (0.4, fs);
        aSlowRel = alphaFor (1.5, fs);
        aAutoFast = alphaFor (0.1, fs);
        fetPeakRel = 1 - alphaFor (0.002, fs);
        vit = -1;
        type = eteint;
        for (int c = 0; c < 2; ++c)
            fb[c] = light[c] = envF[c] = envS[c] = mem[c] = env[c] = peak[c] = ms[c] = slow[c] = xp[c] = Fp[c] = 0;
        g = 0;
        makeup = 0;
        regClip (1, 0.5);
    }

    void changer (int t)
    {
        if (t == type)
            return;
        type = t;
        for (int c = 0; c < 2; ++c)
        {
            envF[c] = envS[c] = env[c] = slow[c] = g;
            mem[c] = clamp (g / 10, 0.0, 1.0) * 0.5;
            Fp[c] = F (xp[c]);
        }
    }

    void temps (double p)
    {
        if (p == vit)
            return;
        vit = p;
        optoScale = timeScale (p);
        optoRelF = alphaFor (0.06 * optoScale, fs);
        const double vA = 0.1 * std::pow (1000.0, p * 0.75), vR = 10 * std::pow (200.0, p);
        vcaAtt = alphaFor (vA / 1000, fs);
        vcaRel = alphaFor (vR / 1000, fs);
        vcaPeakRel = 1 - alphaFor (clamp (0.1 * vR / 1000, 0.0005, 0.01), fs);
        fetAtt = alphaFor (0.02 * std::pow (50.0, std::pow (p, 1.6)) / 1000, fs);
        fetRel = alphaFor (50 * std::pow (22.0, std::pow (p, 1.6)) / 1000, fs);
    }

    void regClip (double T, double dur)
    {
        a = clamp (dur, 0.0, 0.95) * T;
        b = std::max (1e-9, T - a);
        Fp[0] = F (xp[0]); // antiderivee recalculee avec la nouvelle courbe : sinon un saut a chaque reglage
        Fp[1] = F (xp[1]);
    }
    double f (double x) const
    {
        const double u = std::abs (x);
        if (u <= a)
            return x;
        return sgn (x) * (a + b * std::tanh ((u - a) / b));
    }
    double F (double x) const
    {
        const double u = std::abs (x);
        if (u <= a)
            return 0.5 * x * x;
        const double v = (u - a) / b;
        return 0.5 * a * a + a * (u - a) + b * b * (v + std::log1p (std::exp (-2 * v)) - 0.6931471805599453);
    }

    void pas (double x0, double x1, double seuil, double ratio)
    {
        if (type == clip)
        {
            const double F0 = F (x0), F1 = F (x1), dd0 = x0 - xp[0], dd1 = x1 - xp[1];
            y0 = std::abs (dd0) > 1e-6 ? (F0 - Fp[0]) / dd0 : f (0.5 * (x0 + xp[0]));
            y1 = std::abs (dd1) > 1e-6 ? (F1 - Fp[1]) / dd1 : f (0.5 * (x1 + xp[1]));
            xp[0] = x0;
            xp[1] = x1;
            Fp[0] = F0;
            Fp[1] = F1;
            const double m = std::max (std::abs (x0), std::abs (x1));
            g = m > a ? std::max (0.0, gainToDb (m, 1e-6) - gainToDb (std::abs (f (m)), 1e-6)) : 0.0;
            y0 = fini (y0);
            y1 = fini (y1);
            return;
        }
        xp[0] = x0;
        xp[1] = x1;
        double gg = 0;
        if (type == opto)
        {
            const double R = optoRatio (ratio), k = R - 1, aMax = 0.9 / (1 + k);
            double lv = 0;
            for (int c = 0; c < 2; ++c)
            {
                const double av = std::abs (hp.run (fb[c], c));
                light[c] = av > light[c] ? av : light[c] + aLight * (av - light[c]);
                lv = std::max (lv, light[c]);
            }
            const double target = kneeCurve (gainToDb (lv, 1e-6) - seuil, k, 12), now = 0.5 * envF[0] + 0.5 * envS[0];
            double aA = 0;
            if (target > envF[0] || target > envS[0])
                aA = std::min (alphaFor (0.01 * optoScale / (1 + 0.06 * std::max (0.0, target - now)), fs), aMax);
            const double aSl = alphaFor ((0.5 + 4.5 * mem[0]) * optoScale, fs);
            envF[0] += (target > envF[0] ? aA : optoRelF) * (target - envF[0]);
            envS[0] += (target > envS[0] ? aA : aSl) * (target - envS[0]);
            gg = 0.5 * envF[0] + 0.5 * envS[0];
            const double mt = clamp (target / 10, 0.0, 1.0);
            mem[0] += (mt > mem[0] ? aMemUp : aMemDown) * (mt - mem[0]);
            makeup = std::min (24.0, 1.3 * autoMakeupDb (seuil, R));
        }
        else if (type == vca)
        {
            const double R = std::max (1.0, ratio), slope = 1 - 1 / R;
            double lv = 0;
            for (int c = 0; c < 2; ++c)
            {
                const double s = hp.run (c ? x1 : x0, c), av = std::abs (s);
                peak[c] = std::max (av, peak[c] * vcaPeakRel);
                ms[c] += aRms * (s * s - ms[c]);
                const double rms = std::sqrt (2 * std::max (0.0, ms[c]));
                lv = std::max (lv, peak[c] + 0.6 * (rms - peak[c]));
            }
            const double target = kneeCurve (gainToDb (lv, 1e-6) - seuil, slope, 6), rl = vcaRel + 0.5 * (aAutoFast - vcaRel);
            env[0] += (target > env[0] ? vcaAtt : rl) * (target - env[0]);
            slow[0] += (target > slow[0] ? aSlowAtt : aSlowRel) * (target - slow[0]);
            gg = env[0] + 0.5 * (std::max (env[0], slow[0]) - env[0]);
            makeup = autoMakeupDb (seuil, R);
        }
        else if (type == fet)
        {
            const double R = clamp (ratio, 1.0, 20.0), k = R - 1, knee = 2 + 4 * (20 - std::max (4.0, R)) / 16, aA = std::min (fetAtt, 0.9 / (1 + k));
            double lv = 0;
            for (int c = 0; c < 2; ++c)
            {
                const double av = std::abs (hp.run (fb[c], c));
                peak[c] = std::max (av, peak[c] * fetPeakRel);
                lv = std::max (lv, peak[c]);
            }
            const double target = kneeCurve (gainToDb (lv, 1e-6) - seuil, k, knee);
            env[0] += (target > env[0] ? aA : fetRel) * (target - env[0]);
            gg = env[0];
            makeup = std::min (24.0, 1.3 * autoMakeupDb (seuil, 1 + k));
        }
        const double gl = dbToGain (-gg);
        y0 = fini (x0 * gl);
        y1 = fini (x1 * gl);
        fb[0] = y0;
        fb[1] = y1;
        g = gg;
    }

    void nettoyer()
    {
        hp.nettoyer();
        for (double* v : { &light[0], &light[1], &envF[0], &envS[0], &mem[0], &env[0], &peak[0], &peak[1], &ms[0], &ms[1], &slow[0], &fb[0], &fb[1] })
            sain (*v, 1e-30);
        if (! std::isfinite (g))
            g = 0;
    }

    int type = eteint;
    double g = 0, makeup = 0, y0 = 0, y1 = 0, cibleOn = 0;

private:
    double fs = 48000;
    Biquad hp;
    double fb[2] {}, light[2] {}, envF[2] {}, envS[2] {}, mem[2] {}, env[2] {}, peak[2] {}, ms[2] {}, slow[2] {}, xp[2] {}, Fp[2] {};
    double aLight = 0, aMemUp = 0, aMemDown = 0, aRms = 0, aSlowAtt = 0, aSlowRel = 0, aAutoFast = 0, fetPeakRel = 0;
    double vit = -1, optoScale = 1, optoRelF = 0, vcaAtt = 0, vcaRel = 0, vcaPeakRel = 0, fetAtt = 0, fetRel = 0;
    double a = 0.5, b = 0.5;
};

class Comp
{
public:
    void preparer (double frequence, const ReglagesComp& r)
    {
        fs = frequence;
        aL = alphaFor (0.02, fs);
        aOn = alphaFor (0.005, fs);
        for (int i = 0; i < 3; ++i)
        {
            auto& E = et[(size_t) i];
            E.preparer (fs);
            const auto& e = r.et[(size_t) i];
            if (e.type != eteint)
                E.changer (e.type);
            E.temps (clamp (e.vitesse, 0.0, 1.0));
            E.cibleOn = e.type == eteint ? 0 : 1;
            auto& s = sm[(size_t) i];
            s.seuil = e.seuil;
            s.ratio = e.ratio;
            s.on = E.cibleOn;
            s.mk = 0;
            E.regClip (dbToGain (e.seuil), dureteClip (e.ratio));
        }
        entree = dbToGain (clamp (r.entree, -24.0, 24.0));
        on = r.on ? 1 : 0;
        mix = clamp (r.mix, 0.0, 100.0) / 100;
        sortie = dbToGain (clamp (r.sortie, -24.0, 24.0));
        cpt = 0;
    }

    void pas (double& x0, double& x1, const ReglagesComp& r)
    {
        if ((cpt++ & 15) == 0)
            for (int i = 0; i < 3; ++i)
            {
                auto& E = et[(size_t) i];
                const auto& e = r.et[(size_t) i];
                if (e.type != eteint)
                    E.changer (e.type);
                E.temps (clamp (e.vitesse, 0.0, 1.0));
                E.cibleOn = e.type == eteint ? 0 : 1;
                E.nettoyer();
            }
        const double vIn = dbToGain (clamp (r.entree, -24.0, 24.0)), vMix = clamp (r.mix, 0.0, 100.0) / 100, vOut = dbToGain (clamp (r.sortie, -24.0, 24.0));
        on += aOn * ((r.on ? 1.0 : 0.0) - on);
        entree += aL * (vIn - entree);
        mix += aL * (vMix - mix);
        sortie += aL * (vOut - sortie);
        const double e0 = x0 * entree, e1 = x1 * entree;
        double y0 = e0, y1 = e1;
        for (int k = 0; k < 3; ++k)
        {
            auto& E = et[(size_t) k];
            const auto& e = r.et[(size_t) k];
            auto& s = sm[(size_t) k];
            s.on += aOn * (E.cibleOn - s.on);
            s.seuil += aL * (clamp (e.seuil, -60.0, 0.0) - s.seuil);
            s.ratio += aL * (clamp (e.ratio, 1.0, 20.0) - s.ratio);
            if (s.on < 1e-4 && E.cibleOn == 0)
            {
                E.g = 0;
                continue;
            }
            if (E.type == clip && (cpt & 15) == 1)
                E.regClip (dbToGain (s.seuil), dureteClip (s.ratio));
            E.pas (y0, y1, s.seuil, s.ratio);
            s.mk += aL * ((r.autoGain && E.type != clip ? E.makeup : 0.0) - s.mk);
            const double m = dbToGain (s.mk);
            y0 += s.on * (E.y0 * m - y0);
            y1 += s.on * (E.y1 * m - y1);
        }
        const double w0 = e0 + mix * (y0 - e0), w1 = e1 + mix * (y1 - e1);
        x0 = fini (x0 + on * (w0 * sortie - x0));
        x1 = fini (x1 + on * (w1 * sortie - x1));
    }

    double reduction (int k) const { return et[(size_t) k].g * sm[(size_t) k].on; }

private:
    struct Lisses
    {
        double seuil = 0, ratio = 1, mk = 0, on = 0;
    };
    double fs = 48000, aL = 0, aOn = 0, entree = 1, on = 1, mix = 1, sortie = 1;
    uint32_t cpt = 0;
    std::array<EtageDyn, 3> et {};
    std::array<Lisses, 3> sm {};
};

//==============================================================================
// MULTIBANDE
constexpr int mbMax = 5;

struct BandeMb
{
    double gain = 0, seuil = -24, ratio = 3, seuilHaut = -45, ratioHaut = 1.5, maxHaut = 6, vitesse = 40;
    bool on = true, solo = false;
};

struct ReglagesMb
{
    bool on = false;
    double entree = 0, sortie = 0, quantite = 100;
    int bandes = 3;
    std::array<double, mbMax - 1> coupures { { 120, 2500, 6000, 10000 } };
    std::array<BandeMb, mbMax> b {};
};

inline double bandeGainDb (double L, const BandeMb& b)
{
    const double down = -kneeCurve (L - clamp (b.seuil, -80.0, 0.0), 1 - 1 / std::max (1.0, b.ratio), 6);
    double up = std::min (clamp (b.maxHaut, 0.0, 24.0), kneeCurve (clamp (b.seuilHaut, -80.0, 0.0) - L, 1 - 1 / std::max (1.0, b.ratioHaut), 6));
    up *= clamp ((L + 90) / 15, 0.0, 1.0);
    return down + up;
}

class Multibande
{
public:
    void preparer (double frequence, const ReglagesMb& r)
    {
        fs = frequence;
        pasF = 1 / (0.005 * fs);
        aS = alphaFor (0.02, fs);
        aOn = alphaFor (0.005, fs);
        cible = clamp (r.bandes, 1, mbMax);
        rb = r;
        topologie (r);
        fondu = 1;
        temps (r);
        S.quantite = clamp (r.quantite, 0.0, 100.0) / 100;
        S.entree = dbToGain (clamp (r.entree, -24.0, 24.0));
        S.sortie = dbToGain (clamp (r.sortie, -24.0, 24.0));
        S.on = r.on ? 1 : 0;
        bool solo = false;
        for (int b = 0; b < nb; ++b)
            solo = solo || r.b[(size_t) b].solo;
        for (int b = 0; b < mbMax; ++b)
        {
            const auto& B = r.b[(size_t) b];
            gb[b] = dbToGain (clamp (B.gain, -24.0, 24.0));
            act[b] = solo ? (B.solo ? 1 : 0) : 1;
        }
        kc = 0;
    }

    void pas (double& x0, double& x1, const ReglagesMb& r)
    {
        cible = clamp (r.bandes, 1, mbMax);
        if (cible == nb)
            rb = r;
        if (--kc <= 0)
        {
            kc = 32;
            if (cible == nb)
            {
                double c[mbMax - 1];
                coupures (r, c);
                const double kb = 1 - std::exp (-32 / (0.03 * fs));
                for (int k = 0; k < nb - 1; ++k)
                    fc[k] *= std::pow (c[k] / fc[k], kb);
                filtres();
            }
            temps (rb);
            nettoyer();
        }
        if (cible != nb)
        {
            fondu -= pasF;
            if (fondu <= 0)
            {
                fondu = 0;
                rb = r;
                topologie (r);
            }
        }
        else if (fondu < 1)
            fondu = std::min (1.0, fondu + pasF);
        S.entree += aS * (dbToGain (clamp (r.entree, -24.0, 24.0)) - S.entree);
        S.sortie += aS * (dbToGain (clamp (r.sortie, -24.0, 24.0)) - S.sortie);
        S.quantite += aS * (clamp (r.quantite, 0.0, 100.0) / 100 - S.quantite);
        S.on += aOn * ((r.on ? 1.0 : 0.0) - S.on);
        if (S.on < 1e-5 && ! r.on)
            return; // eteint et fondu fini : la voix passe telle quelle
        const int N = nb;
        bool solo = false;
        for (int b = 0; b < N; ++b)
            solo = solo || rb.b[(size_t) b].solo;
        for (int c = 0; c < 2; ++c)
        {
            double rest = (c ? x1 : x0) * S.entree;
            for (int k = 0; k < N - 1; ++k)
            {
                bs[k * 2 + c] = lp[k][1].run (lp[k][0].run (rest, c), c);
                rest = hp[k][1].run (hp[k][0].run (rest, c), c);
            }
            bs[(N - 1) * 2 + c] = rest;
            for (int b = 0; b < N - 2; ++b)
            {
                double v = bs[b * 2 + c];
                for (int k = b + 1; k < N - 1; ++k)
                    v = ap[b][k].run (v, c);
                bs[b * 2 + c] = v;
            }
        }
        double y0 = 0, y1 = 0;
        const double fastFall = 60 / (0.02 * fs);
        for (int b = 0; b < N; ++b)
        {
            const auto& B = rb.b[(size_t) b];
            const double v0 = bs[b * 2], v1 = bs[b * 2 + 1];
            const double lvl = gainToDb (std::max (std::abs (v0), std::abs (v1)), 1e-6);
            env[b] += (lvl > env[b] ? att[b] : rel[b]) * (lvl - env[b]);
            fastEnv[b] = lvl > fastEnv[b] ? lvl : fastEnv[b] - fastFall;
            const double target = B.on ? std::min (bandeGainDb (env[b], B), bandeGainDb (fastEnv[b], B)) : 0.0;
            gainDb[b] += 0.02 * (target - gainDb[b]);
            gb[b] += aS * ((B.on ? dbToGain (clamp (B.gain, -24.0, 24.0)) : 1.0) - gb[b]);
            act[b] += aS * ((solo ? (B.solo ? 1.0 : 0.0) : 1.0) - act[b]);
            const double g = dbToGain (gainDb[b] * S.quantite) * gb[b] * act[b];
            y0 += v0 * g;
            y1 += v1 * g;
            mesure[b] = gainDb[b] * S.quantite;
        }
        const double w = S.on * fondu;
        x0 = fini (y0 * S.sortie * w + x0 * (1 - w));
        x1 = fini (y1 * S.sortie * w + x1 * (1 - w));
    }

    int bandes() const { return nb; }
    double gainBande (int b) const { return mesure[b]; }
    double niveauBande (int b) const { return env[b]; }

private:
    void coupures (const ReglagesMb& r, double* out) const
    {
        const int n = clamp (r.bandes, 1, mbMax);
        for (int k = 0; k < n - 1; ++k)
        {
            double f = clamp (std::isfinite (r.coupures[(size_t) k]) ? r.coupures[(size_t) k] : 1000.0, 30.0, 0.4 * fs);
            if (k)
                f = std::max (f, out[k - 1] * 1.26);
            out[k] = std::min (f, 0.4 * fs);
        }
    }
    void filtres()
    {
        const double q = 0.70710678;
        for (int k = 0; k < nb - 1; ++k)
        {
            for (int s = 0; s < 2; ++s)
            {
                lp[k][s].lp (fs, fc[k], q);
                hp[k][s].hp (fs, fc[k], q);
            }
            for (int b = 0; b < mbMax; ++b)
                ap[b][k].ap (fs, fc[k], q);
        }
    }
    void topologie (const ReglagesMb& r)
    {
        nb = cible;
        double c[mbMax - 1];
        coupures (r, c);
        for (int k = 0; k < nb - 1; ++k)
            fc[k] = c[k];
        for (int k = 0; k < mbMax - 1; ++k)
            for (int s = 0; s < 2; ++s)
            {
                lp[k][s].vider();
                hp[k][s].vider();
            }
        for (auto& a : ap)
            for (auto& t : a)
                t.vider();
        for (int b = 0; b < mbMax; ++b)
        {
            env[b] = fastEnv[b] = -100;
            gainDb[b] = 0;
        }
        filtres();
    }
    void temps (const ReglagesMb& r)
    {
        for (int b = 0; b < nb; ++b)
        {
            const double t = clamp (r.b[(size_t) b].vitesse, 0.0, 100.0) / 100;
            att[b] = 1 - std::exp (-1000 / (lerp (0.3, 25, t * t) * fs));
            rel[b] = 1 - std::exp (-1000 / (lerp (25, 600, t) * fs));
        }
    }
    void nettoyer()
    {
        for (int k = 0; k < mbMax - 1; ++k)
            for (int s = 0; s < 2; ++s)
            {
                lp[k][s].nettoyer();
                hp[k][s].nettoyer();
            }
        for (auto& a : ap)
            for (auto& t : a)
                t.nettoyer();
        for (int b = 0; b < mbMax; ++b)
        {
            if (! std::isfinite (env[b]))
                env[b] = -100;
            if (! std::isfinite (fastEnv[b]))
                fastEnv[b] = -100;
            fastEnv[b] = std::max (fastEnv[b], -200.0);
            if (! std::isfinite (gainDb[b]))
                gainDb[b] = 0;
        }
    }

    struct Lisses
    {
        double quantite = 1, entree = 1, sortie = 1, on = 1;
    } S;
    double fs = 48000, pasF = 0, aS = 0, aOn = 0, fondu = 1;
    int nb = 3, cible = 3, kc = 0;
    ReglagesMb rb;
    Svf lp[mbMax - 1][2], hp[mbMax - 1][2], ap[mbMax][mbMax - 1];
    double fc[mbMax - 1] {}, env[mbMax] {}, fastEnv[mbMax] {}, gainDb[mbMax] {}, mesure[mbMax] {}, bs[mbMax * 2] {}, gb[mbMax] {}, act[mbMax] {},
        att[mbMax] {}, rel[mbMax] {};
};

//==============================================================================
// DOUBLEUR
struct ReglagesDoubleur
{
    bool on = false;
    double volume = -9, largeur = 80, ecart = 18, desaccord = 9, variation = 40;
};

class Doubleur
{
public:
    void preparer (double frequence, const ReglagesDoubleur& r)
    {
        fs = frequence;
        buf.preparer ((int) (0.2 * fs));
        w = 0;
        Wd = std::lround (0.05 * fs);
        t[0] = Tete { 1, 12345 };
        t[1] = Tete { -1, 67891 };
        hp.passeHaut (fs, 140, 0.707);
        hp.vider();
        aS = alphaFor (0.03, fs);
        aDer = alphaFor (0.6, fs);
        aOn = alphaFor (0.01, fs);
        pasDerive = std::lround (0.25 * fs);
        S.vol = dbToGain (clamp (r.volume, -36.0, 0.0));
        S.larg = clamp (r.largeur, 0.0, 100.0) / 100;
        S.ecart = clamp (r.ecart, 5.0, 60.0);
        S.des = clamp (r.desaccord, 0.0, 40.0);
        S.varia = clamp (r.variation, 0.0, 100.0) / 100;
        S.on = r.on ? 1 : 0;
    }

    void pas (double& x0, double& x1, const ReglagesDoubleur& r)
    {
        S.vol += aS * (dbToGain (clamp (r.volume, -36.0, 0.0)) - S.vol);
        S.larg += aS * (clamp (r.largeur, 0.0, 100.0) / 100 - S.larg);
        S.ecart += aS * (clamp (r.ecart, 5.0, 60.0) - S.ecart);
        S.des += aS * (clamp (r.desaccord, 0.0, 40.0) - S.des);
        S.varia += aS * (clamp (r.variation, 0.0, 100.0) / 100 - S.varia);
        S.on += aOn * ((r.on ? 1.0 : 0.0) - S.on);
        const double mono = 0.5 * (x0 + x1);
        buf[w] = (float) hp.run (mono, 0);
        ++w;
        if (S.on < 1e-5 && ! r.on)
            return;
        double dl = 0, dr = 0;
        for (int v = 0; v < 2; ++v)
        {
            auto& T = t[v];
            if (--T.k <= 0)
            {
                T.k = pasDerive;
                T.cA = T.rnd();
                T.cB = T.rnd();
            }
            T.drA += aDer * (T.cA - T.drA);
            T.drB += aDer * (T.cB - T.drB);
            const double cents = T.signe * S.des * (1 + 0.35 * S.varia * T.drB), rap = std::pow (2.0, cents / 1200);
            T.ph += (1 - rap) / (double) Wd;
            T.ph -= std::floor (T.ph);
            if (! std::isfinite (T.ph))
                T.ph = 0;
            const double base = (S.ecart * (v ? 1.27 : 1) + 4 * S.varia * T.drA) * 0.001 * fs;
            const double p1 = T.ph, p2 = std::fmod (T.ph + 0.5, 1.0), w1 = std::pow (std::sin (pi * p1), 2.0), w2 = 1 - w1;
            const double y = w1 * lire (base + p1 * Wd) + w2 * lire (base + p2 * Wd);
            const double g = 1 + 0.12 * S.varia * T.drB;
            if (v == 0)
                dl = y * g;
            else
                dr = y * g;
        }
        const double p = S.larg, gC = std::cos (0.25 * pi * (1 - p)), gX = std::sin (0.25 * pi * (1 - p));
        const double vv = S.vol * S.on * 0.7071;
        x0 = fini (x0 + vv * (gC * dl + gX * dr));
        x1 = fini (x1 + vv * (gC * dr + gX * dl));
    }

    // derive lente de chaque copie (retard, justesse), entre -1 et 1, pour l'ecran
    double deriveA (int v) const { return t[v].drA; }
    double deriveB (int v) const { return t[v].drB; }

private:
    struct Tete
    {
        double signe = 1;
        int64_t seed = 1;
        double ph = 0, drA = 0, drB = 0, cA = 0, cB = 0;
        int64_t k = 0;
        double rnd()
        {
            seed = (seed * 16807) % 2147483647;
            return (double) seed / 2147483647.0 * 2 - 1;
        }
    };
    double lire (double dd) const { return buf.lire ((double) w - dd); }

    struct Lisses
    {
        double vol = 0, larg = 0, ecart = 0, des = 0, varia = 0, on = 0;
    } S;
    double fs = 48000, aS = 0, aDer = 0, aOn = 0;
    int64_t w = 0, Wd = 2400, pasDerive = 12000;
    Anneau buf;
    Tete t[2];
    Biquad hp;
};
} // namespace vox
