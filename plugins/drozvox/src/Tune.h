#pragma once
// Droz Vox, module Tune : correction de hauteur et voix d'harmonie, en temps reel.
// Traduction du moteur du prototype (carnet/yoy/drozvox-prototype/droztune-dsp.js), qui travaillait sur un fichier
// entier, en version continue : chaque etape attend juste ce qu'il lui faut d'avance, d'ou une latence fixe.
//   1. analyse : YIN sur signal decime a ~12 kHz, affine a pleine frequence, une trame toutes les 4 ms ;
//   2. nettoyage : mediane sur 5 trames (sauts d'octave), morceaux voises de moins de 30 ms retires, trous de moins
//      de 20 ms combles ;
//   3. correction : note visee dans la gamme avec hysteresis, Vitesse, Vibrato, Force, Tolerance, anticipation 30 ms ;
//   4. marques de periode (une par cycle) puis TD-PSOLA : la note change, les formants restent ;
//   5. niveau suivi (une transposition forte deplace l'energie).
// Les harmonies passent par les memes marques avec leur propre courbe (degres de la gamme + derive "humaine").
// Tout est cale sur un compteur d'echantillons : meme sortie quelle que soit la taille des blocs.

#include "Outils.h"

#include <atomic>

namespace vox
{
constexpr int nbHarmonies = 4;
constexpr int nbVoixTune = nbHarmonies + 1; // 0 = lead

struct ReglagesTune
{
    bool on = true;
    int tonique = 0, gamme = 1; // gamme 6 = personnalisee : les notes de 'notes'
    std::array<bool, 12> notes { true, false, true, false, true, true, false, true, false, true, false, true };
    double vitesse = 40, vibrato = 70, force = 100, tolerance = 0, formant = 0, transpo = 0;
};

struct ReglagesHarmonie
{
    int degre = 2; // en degres de la gamme
    double formant = 0, humain = 40;
};

inline const int intervalles[11] = { -7, -5, -4, -3, -2, 0, 2, 3, 4, 5, 7 };

inline std::array<bool, 12> masqueGamme (int gamme, int tonique)
{
    static const int deg[6][13] = {
        { 12, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }, // chromatique (premier nombre = nombre de notes)
        { 7, 0, 2, 4, 5, 7, 9, 11 },                  // majeur
        { 7, 0, 2, 3, 5, 7, 8, 10 },                  // mineur
        { 7, 0, 2, 3, 5, 7, 8, 11 },                  // mineur harmonique
        { 5, 0, 2, 4, 7, 9 },                         // penta majeure
        { 5, 0, 3, 5, 7, 10 },                        // penta mineure
    };
    std::array<bool, 12> d {};
    const int g = clamp (gamme, 0, 5);
    for (int i = 0; i < deg[g][0]; ++i)
        d[(size_t) ((deg[g][i + 1] + tonique) % 12)] = true;
    return d;
}

constexpr int gammePerso = 6;

// Notes autorisees : la gamme choisie, ou les notes cochees au clavier (gamme personnalisee).
inline std::array<bool, 12> masque (const ReglagesTune& p)
{
    if (p.gamme == gammePerso)
    {
        for (bool b : p.notes)
            if (b)
                return p.notes;
        return masqueGamme (0, p.tonique);
    }
    return masqueGamme (p.gamme, p.tonique);
}

inline std::array<bool, 12> masqueHarmonie (const ReglagesTune& p)
{
    const int gamme = p.gamme, tonique = p.tonique;
    auto m = masque (p);
    int n = 0;
    for (bool b : m)
        n += b ? 1 : 0;
    if (n == 7)
        return m;
    const bool mineur = gamme == 5 || gamme == 2 || gamme == 3;
    return masqueGamme (mineur ? 2 : 1, tonique);
}

inline int mod12 (int q) { return ((q % 12) + 12) % 12; }

inline int noteHarmonie (int note, int degre, const std::array<bool, 12>& dans)
{
    int q = note, n = std::abs (degre);
    const int s = degre > 0 ? 1 : (degre < 0 ? -1 : 0);
    int garde = 0;
    while (! dans[(size_t) mod12 (q)] && ++garde < 24)
        --q;
    while (n > 0 && garde < 200)
    {
        q += s;
        ++garde;
        if (dans[(size_t) mod12 (q)])
            --n;
    }
    return q;
}

class Tune
{
public:
    static constexpr int nbTrames = 2048, nbMarques = 8192;

    void preparer (double frequence)
    {
        fs = frequence;
        hop = std::max (1, (int) std::lround (fs * 0.004));
        D = std::max (1, (int) std::lround (fs / 12000.0));
        fsd = fs / D;
        tauMin = std::max (2, (int) std::floor (fsd / 1100.0));
        tauMax = (int) std::ceil (fsd / 65.0);
        W = (int) std::ceil (tauMax * 1.6);
        Wf = (int) std::lround (W * (double) D);
        rayonRms = (int) std::lround (0.01 * fs);
        Aan = Wf - Wf / 2 + (tauMax + 3) * D + rayonRms + 8;
        dt = hop / fs;
        ilot = (int) std::lround (0.03 * fs / hop);
        trou = (int) std::lround (0.02 * fs / hop);
        nAvance = std::max (1, (int) std::lround (0.03 / dt));
        Tmax = fs / 60.0;
        Wmax = 2.2 * Tmax;
        Tu = (int) std::lround (fs * 0.005);
        const int K = 3 + ilot + trou + nAvance;
        L = (int) std::ceil (Wmax) + Aan + (K + 3) * hop;

        const int tailleIn = L + Aan + Wf + 3 * (int) Wmax + 2048;
        in.preparer (tailleIn);
        lpr.preparer (tailleIn);
        dec.preparer (2 * (W + tauMax) + 64);
        for (auto& a : acc)
            a.preparer ((int) (4 * Wmax) + 4 * hop + 1024);
        d.assign ((size_t) tauMax + 4, 0.0);

        bqMarque.passeBas (fs, 1200.0, 0.7071);
        for (auto& b : bqDec)
            b.passeBas (fs, fsd * 0.42, 0.7071);
        aCrete = std::exp (-1.0 / (3.0 * fs));
        aNiv = alphaFor (0.0125, fs);
        aGain = alphaFor (0.02, fs);
        aMix = alphaFor (0.02, fs);
        reinitialiser();
    }

    int latence() const { return L; }

    void reinitialiser()
    {
        n = 0;
        in.vider();
        lpr.vider();
        dec.vider();
        for (auto& a : acc)
            a.vider();
        bqMarque.vider();
        for (auto& b : bqDec)
            b.vider();
        crete = 0;
        f0raw.fill (0);
        mA.fill (0);
        mB.fill (0);
        mC.fill (0);
        rmsT.fill (0);
        segDebut.fill (0);
        cible.fill (0);
        for (auto& c : courbe)
            c.fill (0);
        jDmax = -1;
        jCmax = -1;
        dernierVoiseB = -1;
        // correction
        c = c1 = c2 = d1 = d2 = 0;
        note = 0;
        w = 1;
        attente = 0;
        silence = 1000000000;
        sens = 0;
        mPrec = 0;
        nh = 0;
        hist.fill (0);
        for (auto& h : harm)
            h = EtatHarmonie();
        // marques
        M = 0;
        tM = 0;
        prevV = false;
        for (auto& s : synth)
            s = Synthese();
        for (auto& nv : niveau)
            nv = Niveau();
        mixOn = 1;
        affFin.store (-1);
    }

    // Un echantillon mono x. Rend la lead et les 4 harmonies, retardees de latence().
    void pas (float x, const ReglagesTune& rt, const ReglagesHarmonie* rh, double& lead, double* harmonies)
    {
        in[n] = x;
        lpr[n] = (float) bqMarque.run (x, 0);
        const double xd = bqDec[1].run (bqDec[0].run (x, 0), 0);
        if (n % D == 0)
            dec[n / D] = (float) xd;
        crete = std::max ((double) std::abs (x), crete * aCrete);

        if (n >= Aan && (n - Aan) % hop == 0)
            trame ((n - Aan) / hop, rt, rh);

        // synthese : chaque voix pose ses grains jusqu'a s + Wmax
        const int64_t s = n - L;
        const double cibleT = (double) s + Wmax;
        const double formants[nbVoixTune] = { rt.formant, rh[0].formant, rh[1].formant, rh[2].formant, rh[3].formant };
        for (int v = 0; v < nbVoixTune; ++v)
            synthese (v, cibleT, formants[v]);

        lead = 0;
        for (int v = 0; v < nbHarmonies; ++v)
            harmonies[v] = 0;
        if (s >= 0)
        {
            const double sec = in.at (s);
            const double seuil = std::pow (std::max (1.0e-4, crete * 0.003), 2.0);
            double y[nbVoixTune];
            for (int v = 0; v < nbVoixTune; ++v)
            {
                y[v] = acc[(size_t) v][s];
                acc[(size_t) v][s] = 0.0f;
                y[v] = securite (suivre (niveau[(size_t) v], sec, y[v], seuil));
            }
            mixOn += aMix * ((rt.on ? 1.0 : 0.0) - mixOn);
            lead = sec + mixOn * (y[0] - sec);
            for (int v = 0; v < nbHarmonies; ++v)
                harmonies[v] = y[v + 1];
        }
        ++n;
    }

    // Affichage : hauteur detectee et hauteur de sortie (demi-tons MIDI, 0 = pas de voix), par trame.
    std::array<std::atomic<float>, nbTrames> affDet {}, affSortie {}, affCible {}, affNiv {};
    std::array<std::array<std::atomic<float>, nbTrames>, nbHarmonies> affHarm {};
    std::atomic<int64_t> affFin { -1 };
    double dureeTrame() const { return dt; }

private:
    struct EtatHarmonie
    {
        double ecart = 0, ecartL = 0;
        bool init = false;
    };
    struct Synthese
    {
        double ts = 0;
        int64_t k = 0;
    };
    struct Niveau
    {
        double ei = 0, eo = 0, g = 1;
    };

    static double midiDeHz (double f) { return 69.0 + 12.0 * std::log2 (f / 440.0); }
    static double hzDeMidi (double m) { return 440.0 * std::pow (2.0, (m - 69.0) / 12.0); }
    static int idx (int64_t k) { return (int) (k & (nbTrames - 1)); }

    double suivre (Niveau& nv, double x, double y, double seuil)
    {
        nv.ei += aNiv * (x * x - nv.ei);
        nv.eo += aNiv * (y * y - nv.eo);
        const double c = (nv.ei < seuil || nv.eo <= 1.0e-12) ? 1.0 : clamp (std::sqrt (nv.ei / nv.eo), 0.5, 8.0);
        nv.g += aGain * (c - nv.g);
        sain (nv.ei, 1.0e-30);
        sain (nv.eo, 1.0e-30);
        if (! std::isfinite (nv.g))
            nv.g = 1;
        return y * nv.g;
    }

    static double securite (double v)
    {
        v = fini (v);
        const double a = std::abs (v);
        if (a > 0.89)
            v = sgn (v) * (0.89 + 0.11 * std::tanh ((a - 0.89) / 0.11));
        return v;
    }

    //==========================================================================
    // 1. analyse d'une trame (centre c = k * hop)
    double analyser (int64_t k)
    {
        const int64_t c = k * hop;
        double e = 0;
        int cnt = 0;
        for (int64_t i = std::max<int64_t> (0, c - rayonRms); i < c + rayonRms; ++i)
        {
            const double v = in.at (i);
            e += v * v;
            ++cnt;
        }
        const double rms = cnt ? std::sqrt (e / cnt) : 0.0;
        rmsT[(size_t) idx (k)] = rms;
        const double seuilRms = std::max (1.0e-4, crete * 0.01);
        const int64_t cd = c / D - (W >> 1);
        if (rms < seuilRms || cd < 0 || c - Wf / 2 < 0)
            return 0;
        d[0] = 1;
        double somme = 0;
        for (int t = 1; t <= tauMax; ++t)
        {
            double s = 0;
            for (int i = 0; i < W; ++i)
            {
                const double v = (double) dec.at (cd + i) - (double) dec.at (cd + i + t);
                s += v * v;
            }
            somme += s;
            d[(size_t) t] = somme > 0 ? s * t / somme : 1.0;
        }
        int tau = -1;
        for (int t = tauMin; t < tauMax; ++t)
            if (d[(size_t) t] < 0.15)
            {
                while (t + 1 < tauMax && d[(size_t) t + 1] < d[(size_t) t])
                    ++t;
                tau = t;
                break;
            }
        if (tau < 0)
        {
            double best = 1e9;
            for (int t = tauMin; t < tauMax; ++t)
                if (d[(size_t) t] < best)
                {
                    best = d[(size_t) t];
                    tau = t;
                }
        }
        if (tau < 0)
            return 0;
        const double ap = d[(size_t) tau];
        double tf = tau;
        if (tau > 1 && tau < tauMax)
        {
            const double a = d[(size_t) tau - 1], b = d[(size_t) tau], cc = d[(size_t) tau + 1], den = a - 2 * b + cc;
            if (den > 0)
                tf = tau + 0.5 * (a - cc) / den;
        }
        double f0;
        const double T0 = tf * D;
        const int64_t cf = c - (Wf >> 1);
        {
            const int lo = std::max (2, (int) std::floor (T0 - D - 1)), hi = (int) std::ceil (T0 + D + 1);
            int bt = -1;
            double bv = 1e30;
            std::array<double, 160> dv {};
            const int nDv = std::min (hi - lo + 1, (int) dv.size());
            for (int j = 0; j < nDv; ++j)
            {
                const int t = lo + j;
                double s = 0;
                for (int i = 0; i < Wf; ++i)
                {
                    const double v = (double) in.at (cf + i) - (double) in.at (cf + i + t);
                    s += v * v;
                }
                dv[(size_t) j] = s;
                if (s < bv)
                {
                    bv = s;
                    bt = t;
                }
            }
            double tff = bt;
            const int j = bt - lo;
            if (j > 0 && j < nDv - 1)
            {
                const double a = dv[(size_t) j - 1], b = dv[(size_t) j], cc = dv[(size_t) j + 1], den = a - 2 * b + cc;
                if (den > 0)
                    tff = bt + 0.5 * (a - cc) / den;
            }
            f0 = tff > 1 ? fs / tff : 0.0;
        }
        if (ap > 0.35 || ! std::isfinite (f0))
            f0 = 0;
        return f0;
    }

    //==========================================================================
    // Une nouvelle trame analysee : toute la chaine avance d'un cran.
    void trame (int64_t kRaw, const ReglagesTune& rt, const ReglagesHarmonie* rh)
    {
        f0raw[(size_t) idx (kRaw)] = analyser (kRaw);

        // 2a. mediane sur 5 trames
        const int64_t jA = kRaw - 2;
        if (jA < 0)
            return;
        {
            double m = 0;
            const double f = f0raw[(size_t) idx (jA)];
            if (f > 0)
            {
                double v[5];
                int nv = 0;
                for (int64_t j = jA - 2; j <= jA + 2; ++j)
                    if (j >= 0 && f0raw[(size_t) idx (j)] > 0)
                        v[nv++] = midiDeHz (f0raw[(size_t) idx (j)]);
                std::sort (v, v + nv);
                const double med = v[nv >> 1];
                double x = midiDeHz (f);
                while (x - med > 9)
                    x -= 12;
                while (med - x > 9)
                    x += 12;
                m = std::abs (x - med) > 2 ? med : x;
            }
            mA[(size_t) idx (jA)] = m;
            if (m > 0)
            {
                const double prev = jA > 0 ? mA[(size_t) idx (jA - 1)] : 0.0;
                segDebut[(size_t) idx (jA)] = (prev > 0 && std::abs (m - prev) <= 3) ? segDebut[(size_t) idx (jA - 1)] : jA;
            }
        }

        // 2b. morceaux de moins de 30 ms (separes par un silence ou un saut impossible) : retires
        const int64_t jB = jA - ilot;
        if (jB < 0)
            return;
        {
            const double m = mA[(size_t) idx (jB)];
            double out = 0;
            if (m > 0)
            {
                const int64_t s0 = segDebut[(size_t) idx (jB)];
                int64_t e = jB + 1;
                while (e <= jA && mA[(size_t) idx (e)] > 0 && std::abs (mA[(size_t) idx (e)] - mA[(size_t) idx (e - 1)]) <= 3)
                    ++e;
                out = (e - s0 >= ilot) ? m : 0.0;
            }
            mB[(size_t) idx (jB)] = out;
        }

        // 2c. trous de moins de 20 ms entre deux notes proches : combles
        const int64_t jC = jB - (trou + 1);
        if (jC < 0)
            return;
        {
            const double m = mB[(size_t) idx (jC)];
            double out = 0;
            if (m > 0)
            {
                out = m;
                dernierVoiseB = jC;
            }
            else if (dernierVoiseB >= 0 && jC - dernierVoiseB <= trou + 1)
            {
                const int64_t hs = dernierVoiseB + 1;
                for (int64_t q = jC + 1; q <= std::min (jB, hs + trou); ++q)
                    if (mB[(size_t) idx (q)] > 0)
                    {
                        const double a = mB[(size_t) idx (dernierVoiseB)], b = mB[(size_t) idx (q)];
                        if (std::abs (b - a) < 1.5)
                            out = a + (b - a) * (double) (jC - hs + 1) / (double) (q - hs + 1);
                        break;
                    }
            }
            mC[(size_t) idx (jC)] = out;
            jCmax = jC;
        }

        // 3. correction (avec 30 ms d'avance) et courbes des harmonies
        const int64_t jD = jC - nAvance;
        if (jD >= 0)
        {
            corriger (jD, rt);
            courbesHarmonies (jD, rt, rh);
            jDmax = jD;
        }

        // 4. marques de periode jusqu'a la hauteur nettoyee connue
        marquer ((jCmax - 1) * (int64_t) hop);
    }

    //==========================================================================
    // 3. courbe de correction (demi-tons), une valeur par trame. Port fidele de corriger() du prototype.
    void corriger (int64_t k, const ReglagesTune& p)
    {
        const auto dans = masque (p);
        auto plusProche = [&] (double m) {
            const int b = (int) std::lround (m);
            int best = b;
            double bd = 99;
            for (int q = b - 6; q <= b + 6; ++q)
                if (dans[(size_t) mod12 (q)] && std::abs (q - m) < bd)
                {
                    bd = std::abs (q - m);
                    best = q;
                }
            return best;
        };
        const double vit = std::max (0.0, p.vitesse) / 1000.0, vib = clamp (p.vibrato / 100.0, 0.0, 1.0),
                     force = clamp (p.force / 100.0, 0.0, 1.0), tol = std::max (0.0, p.tolerance) / 100.0, transpo = p.transpo;
        const double aRet = vit > 0 ? std::exp (-dt / (vit / 3)) : 0.0;
        const double aC = std::exp (-dt * 2 * pi * 3.5), aD = std::exp (-dt * 2 * pi * 8);
        const int trouCourt = (int) std::lround (0.06 / dt);
        const double aTenue = std::exp (-dt / 0.15);
        const double vt = std::min (vit, 0.06);
        const double aTrans = vt > 0 ? std::exp (-dt / (vt / 3)) : 0.0;
        const int attenteMin = (int) std::lround (0.03 / dt);
        const int nStable = std::max (2, std::min ((int) hist.size(), (int) std::lround (0.04 / dt)));
        const int nVit = std::min (nStable - 1, std::max (1, (int) std::lround (0.012 / dt)));

        const double mC0 = mC[(size_t) idx (k)];
        const int ik = idx (k);
        if (mC0 <= 0)
        {
            ++silence;
            if (silence > trouCourt)
                c *= aTenue;
            courbe[0][(size_t) ik] = c + transpo;
            cible[(size_t) ik] = 0;
            affiche (k, 0, 0, 0);
            return;
        }
        const double m = mC0;
        bool depart = false;
        if (silence > trouCourt)
        {
            c1 = c2 = d1 = d2 = m;
            note = plusProche (m);
            w = 0;
            attente = 0;
            depart = true;
            nh = 0;
        }
        if (silence > 0)
            nh = 0;
        silence = 0;
        hist[(size_t) (nh % nStable)] = (float) m;
        ++nh;
        c1 = aC * c1 + (1 - aC) * m;
        c2 = aC * c2 + (1 - aC) * c1;
        d1 = aD * d1 + (1 - aD) * m;
        d2 = aD * d2 + (1 - aD) * d1;
        if (std::abs (m - note) > 1.1)
        {
            d1 = d2 = m;
            const int n2 = plusProche (m);
            if (n2 != note)
            {
                sens = sgn (n2 - note);
                note = n2;
                c1 = c2 = m;
                w = 0;
                attente = 0;
            }
        }
        const int cand = plusProche (d2);
        if (cand != note)
        {
            const double avance = std::abs (d2 - note) - std::abs (d2 - cand);
            attente = avance > 0.06 ? attente + 1 : 0;
            const bool centreDAccord = std::abs (c2 - cand) < std::abs (c2 - note);
            bool posee = false;
            if (nh >= nStable)
            {
                double lo = 1e9, hi = -1e9;
                for (int j = 0; j < nStable; ++j)
                {
                    lo = std::min (lo, (double) hist[(size_t) j]);
                    hi = std::max (hi, (double) hist[(size_t) j]);
                }
                posee = hi - lo < 0.1 && std::abs (m - cand) < std::abs (m - note) - 0.1;
            }
            if ((attente >= attenteMin && centreDAccord) || (posee && attente >= 2) || attente >= 3 * attenteMin || avance > 0.5
                || std::abs (d2 - note) > 1.5)
            {
                sens = sgn (cand - note);
                note = cand;
                c1 = c2 = m;
                w = 0;
                attente = 0;
            }
        }
        else
            attente = 0;
        if (w < 1 && sens != 0 && (m - mPrec) * sens > 0.004)
            c1 = c2 = m;
        else if (w >= 1)
            sens = 0;
        w = std::min (1.0, w + dt / 0.15);
        const double ws = w * w * (3 - 2 * w);
        const double V = clamp (m - c2, -0.8, 0.8);
        double e = note - m + vib * ws * V;
        if (tol > 0)
        {
            const double a = std::abs (e);
            e = a <= tol ? 0.0 : sgn (e) * (a - tol) * (a < 2 * tol ? (a - tol) / tol : 1.0);
        }
        e = clamp (e * force, -2.0, 2.0);
        const double aR = w < 1 ? std::min (aRet, aTrans + (aRet - aTrans) * ws) : aRet;
        double mV = m;
        {
            const double mF = mC[(size_t) idx (k + nAvance)];
            if (mF > 0)
            {
                const double v = nh > nVit ? (m - hist[(size_t) ((nh - 1 - nVit) % nStable)]) / (nVit * dt) : 0.0;
                if (std::abs (mF - m) > 0.4 && (mF - m) * v > 0 && std::abs (v) > 10)
                    mV = mF;
            }
        }
        const int cRapide = plusProche (mV);
        const bool enRoute = cRapide != note && std::abs (mV - note) - std::abs (mV - cRapide) > 0.06;
        const double gel = (! depart && (attente > 0 || enRoute)) ? clamp ((vit - 0.01) / 0.02, 0.0, 1.0) : 0.0;
        c = depart ? e : gel * c + (1 - gel) * (aR * c + (1 - aR) * e);
        if (gel > 0 && enRoute)
        {
            const double eR = force * (cRapide - m);
            c = cRapide > note ? std::min (c, eR) : std::max (c, eR);
        }
        if (w < 1 && ! depart)
        {
            const double v = (m - mPrec) / dt;
            if (std::abs (v) > 2 && sgn (v) == sgn (note - m))
                c = v > 0 ? std::min (c, std::max (0.0, e)) : std::max (c, std::min (0.0, e));
        }
        mPrec = m;
        if (! std::isfinite (c))
            c = 0;
        courbe[0][(size_t) ik] = c + transpo;
        cible[(size_t) ik] = note + transpo;
        affiche (k, m, m + c + transpo, note + transpo);
    }

    void affiche (int64_t k, double det, double sortie, double cib)
    {
        affDet[(size_t) idx (k)].store ((float) det, std::memory_order_relaxed);
        affSortie[(size_t) idx (k)].store ((float) sortie, std::memory_order_relaxed);
        affCible[(size_t) idx (k)].store ((float) cib, std::memory_order_relaxed);
        affNiv[(size_t) idx (k)].store ((float) rmsT[(size_t) idx (k)], std::memory_order_relaxed);
        affFin.store (k, std::memory_order_release);
    }

    // Derive lente et deterministe (somme de sinus a frequences non liees), entre -1 et 1
    static double derive (double t, int graine)
    {
        return (std::sin (2 * pi * (0.31 + 0.07 * graine) * t + graine * 1.7) + 0.6 * std::sin (2 * pi * (0.53 + 0.05 * graine) * t + graine * 2.9)) / 1.6;
    }

    void courbesHarmonies (int64_t k, const ReglagesTune& p, const ReglagesHarmonie* rh)
    {
        const auto dans = masqueHarmonie (p);
        const double a = std::exp (-dt / 0.012);
        const int ik = idx (k);
        const double base = p.on ? courbe[0][(size_t) ik] : 0.0;
        for (int v = 0; v < nbHarmonies; ++v)
        {
            auto& H = harm[(size_t) v];
            if (cible[(size_t) ik] != 0)
            {
                const int nt = (int) std::lround (cible[(size_t) ik] - p.transpo);
                H.ecart = noteHarmonie (nt, rh[v].degre, dans) - nt;
                if (! H.init)
                {
                    H.ecartL = H.ecart;
                    H.init = true;
                }
            }
            H.ecartL = a * H.ecartL + (1 - a) * H.ecart;
            const double hum = std::max (0.0, rh[v].humain) / 100.0;
            courbe[(size_t) v + 1][(size_t) ik] = base + H.ecartL + hum * 0.1 * derive ((double) k * dt, v + 1);
            const double det = mC[(size_t) ik];
            affHarm[(size_t) v][(size_t) ik].store (det > 0 ? (float) (det + courbe[(size_t) v + 1][(size_t) ik]) : 0.0f,
                                                    std::memory_order_relaxed);
        }
    }

    //==========================================================================
    // 4. marques de periode, posees jusqu'a tLim
    void marquer (int64_t tLim)
    {
        int64_t kMin = synth[0].k;
        for (auto& s : synth)
            kMin = std::min (kMin, s.k);
        while (tM < tLim)
        {
            const int64_t kk = clamp<int64_t> ((tM + hop / 2) / hop, 0, std::max<int64_t> (0, jCmax));
            const double mm = mC[(size_t) idx (kk)];
            if (mm > 0)
            {
                const double T = fs / hzDeMidi (mm);
                int64_t cand;
                if (! prevV)
                {
                    int64_t bi = tM;
                    double bv = -1;
                    const int64_t fin = tM + std::max<int64_t> (1, std::lround (T));
                    for (int64_t i = tM; i < fin; ++i)
                    {
                        const double v = std::abs (lpr.at (i));
                        if (v > bv)
                        {
                            bv = v;
                            bi = i;
                        }
                    }
                    cand = bi;
                    while (M > 1 && M - 1 > kMin + 2 && ! voise[(size_t) ((M - 1) & (nbMarques - 1))]
                           && (double) (cand - pos[(size_t) ((M - 1) & (nbMarques - 1))]) < Tu / 2.0)
                        --M;
                }
                else
                {
                    const int64_t p = pos[(size_t) ((M - 1) & (nbMarques - 1))], c0 = std::llround ((double) p + T);
                    const int64_t r = std::max<int64_t> (1, std::llround (T / 8)), Lc = std::llround (T / 2);
                    int64_t bc = c0;
                    double bs = -1e30;
                    for (int64_t cc = c0 - r; cc <= c0 + r; ++cc)
                    {
                        if (p - Lc < 0)
                            break;
                        double s = 0, e = 1e-12;
                        for (int64_t i = -Lc; i < Lc; i += 2)
                        {
                            s += (double) lpr.at (p + i) * lpr.at (cc + i);
                            e += (double) lpr.at (cc + i) * lpr.at (cc + i);
                        }
                        s /= std::sqrt (e);
                        if (s > bs)
                        {
                            bs = s;
                            bc = cc;
                        }
                    }
                    cand = bc;
                }
                const int64_t der = M ? pos[(size_t) ((M - 1) & (nbMarques - 1))] : -1;
                if (cand <= der)
                    cand = (M ? der : 0) + std::max<int64_t> (1, std::llround (T));
                ajouterMarque (cand, true);
                prevV = true;
                tM = cand + 1;
            }
            else
            {
                const int64_t cc = M ? pos[(size_t) ((M - 1) & (nbMarques - 1))] + Tu : 0;
                ajouterMarque (cc, false);
                prevV = false;
                tM = cc + 1;
            }
        }
    }

    void ajouterMarque (int64_t p, bool v)
    {
        pos[(size_t) (M & (nbMarques - 1))] = p;
        voise[(size_t) (M & (nbMarques - 1))] = v ? 1 : 0;
        ++M;
    }

    int64_t marque (int64_t k) const { return pos[(size_t) (k & (nbMarques - 1))]; }

    double ratioA (int v, double ts) const
    {
        const double u = ts / hop;
        const auto q = (int64_t) std::floor (u);
        const double f = u - (double) q;
        const auto& cb = courbe[(size_t) v];
        const double a = q >= 0 ? cb[(size_t) idx (q)] : 0.0, b = q + 1 >= 0 ? cb[(size_t) idx (q + 1)] : 0.0;
        return std::pow (2.0, (a + (b - a) * f) / 12.0);
    }

    // 4b. TD-PSOLA : grains de deux periodes centres sur les marques, reposes a l'ecart de la nouvelle periode.
    void synthese (int v, double cibleT, double formant)
    {
        auto& S = synth[(size_t) v];
        auto& A = acc[(size_t) v];
        const double fr = std::pow (2.0, clamp (formant, -12.0, 12.0) / 12.0);
        while (S.ts <= cibleT)
        {
            if ((int64_t) std::floor (S.ts / hop) + 1 > jDmax || M < 2)
                break;
            if (S.k < M - nbMarques + 4)
                S.k = std::max<int64_t> (0, M - nbMarques + 4);
            while (S.k + 1 < M && std::abs ((double) marque (S.k + 1) - S.ts) <= std::abs ((double) marque (S.k) - S.ts))
                ++S.k;
            if (S.k + 1 >= M)
                break;
            const int64_t a = marque (S.k);
            const double Tl = std::min (Wmax, (double) (S.k > 0 ? a - marque (S.k - 1) : marque (S.k + 1) - a));
            const double Tr = std::min (Wmax, (double) (marque (S.k + 1) - a));
            const double r = clamp (ratioA (v, S.ts), 0.125, 8.0);
            const bool vo = voise[(size_t) (S.k & (nbMarques - 1))] != 0;
            const double Wl = std::min (Wmax, vo ? Tl / fr : Tl), Wr = std::min (Wmax, vo ? Tr / fr : Tr);
            const double g = (vo ? std::sqrt (fr) : 1.0) / std::sqrt (r);
            const auto i0 = (int64_t) std::ceil (S.ts - Wl), i1 = (int64_t) std::floor (S.ts + Wr);
            for (int64_t i = std::max<int64_t> (0, i0); i <= i1; ++i)
            {
                const double u = (double) i - S.ts;
                const double wn = u < 0 ? 0.5 + 0.5 * std::cos (pi * u / Wl) : 0.5 + 0.5 * std::cos (pi * u / Wr);
                const double src = (double) a + u * (vo ? fr : 1.0);
                A[i] += (float) (wn * g * in.lire (src));
            }
            S.ts += std::max (1.0, Tr / r);
        }
    }

    //==========================================================================
    double fs = 48000, fsd = 12000, dt = 0.004, Tmax = 800, Wmax = 1760, aCrete = 0.99, aNiv = 0.01, aGain = 0.01, aMix = 0.01;
    int hop = 192, D = 4, tauMin = 10, tauMax = 185, W = 296, Wf = 1184, rayonRms = 480, Aan = 2000, ilot = 8, trou = 5,
        nAvance = 8, Tu = 240, L = 8000;
    int64_t n = 0;
    Anneau in, lpr, dec;
    std::array<Anneau, nbVoixTune> acc;
    std::vector<double> d;
    Biquad bqMarque, bqDec[2];
    double crete = 0;

    std::array<double, nbTrames> f0raw {}, mA {}, mB {}, mC {}, cible {}, rmsT {};
    std::array<int64_t, nbTrames> segDebut {};
    std::array<std::array<double, nbTrames>, nbVoixTune> courbe {};
    int64_t jDmax = -1, jCmax = -1, dernierVoiseB = -1;

    // correction
    double c = 0, c1 = 0, c2 = 0, d1 = 0, d2 = 0, w = 1, sens = 0, mPrec = 0;
    int note = 0, attente = 0, nh = 0;
    long silence = 1000000000;
    std::array<float, 64> hist {};
    std::array<EtatHarmonie, nbHarmonies> harm {};

    // marques
    std::array<int64_t, nbMarques> pos {};
    std::array<uint8_t, nbMarques> voise {};
    int64_t M = 0, tM = 0;
    bool prevV = false;
    std::array<Synthese, nbVoixTune> synth {};
    std::array<Niveau, nbVoixTune> niveau {};
    double mixOn = 1;
};
} // namespace vox
