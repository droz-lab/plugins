// L'elan : ce qui monte avant un coup (presnare, prekick, preperc). Deux pieces : VoixElan le joue, Devin sait quand.
// Rien n'est retarde : le Devin annonce le coup d'apres ceux deja joues, une a seize mesures plus tot.
#pragma once

#include "Voix.h"

#include <vector>

namespace ddm
{
/** Le son qui monte. Il retient le dernier coup franc de la piste pour pouvoir le jouer a l'envers. */
class VoixElan
{
public:
    void prepare (double frequence)
    {
        sr = (float) frequence;
        taille = (int) (secondesMax * sr);
        for (auto& p : prises)
        {
            for (auto& t : p.son)
                t.assign ((size_t) taille, 0.0f);
            p.niveau.assign ((size_t) (taille / grain + 2), 0.0f);
        }
        coup.prepare (frequence);
        reset();
    }

    void reset() noexcept
    {
        for (auto& p : prises)
            p.n = 0;
        ecrit = -1;
        reste = 0;
        coup.arreter();
    }

    bool active() const noexcept { return reste > 0 || coup.active(); }
    int restant() const noexcept { return reste; }
    const float* sample() const noexcept { return coup.sample(); }
    void lacher (float ms) noexcept { coup.couper (ms); }

    /** Un vrai coup part : l'elan s'efface, et un coup franc devient la nouvelle prise. */
    void frappe (float force) noexcept
    {
        couper();
        if (force < 0.4f)
            return finPrise();
        const int autre = lue == 0 ? 1 : 0;
        ecrit = autre;
        prises[autre].n = 0;
        prises[autre].gain = 1.0f / std::pow (std::max (0.4f, force), 1.35f);
    }

    /** Coupe l'elan en deux millisecondes. */
    void couper() noexcept
    {
        if (reste > 0)
            reste = std::min (reste, std::max (1, (int) (0.002f * sr)));
        coup.couper (3.0f);
    }

    /** Retient ce que la piste vient de jouer. */
    void retenir (const float* g, const float* d, int n) noexcept
    {
        if (ecrit < 0)
            return;
        auto& p = prises[ecrit];
        for (int i = 0; i < n; ++i)
        {
            if (p.n >= taille)
                return finPrise();
            p.son[0][(size_t) p.n] = g[i];
            p.son[1][(size_t) p.n] = d[i];
            auto& e = p.niveau[(size_t) (p.n / grain)];
            const float a = std::max (std::abs (g[i]), std::abs (d[i]));
            e = p.n % grain == 0 ? a : std::max (e, a);
            ++p.n;
        }
    }
    void finPrise() noexcept
    {
        if (ecrit >= 0 && prises[ecrit].n > (int) (0.03f * sr))
            lue = ecrit;
        ecrit = -1;
    }

    /** Part maintenant, pour un coup attendu dans `duree` echantillons. niveauSon : le poids du son de la piste. */
    void lancer (const Elan& e, int duree, float force, float niveauSon, float hzCible, uint32_t graine) noexcept
    {
        el = e;
        total = std::max (32, duree - (int) (std::clamp (e.creuxMs, 0.0f, 80.0f) * 0.001f * sr));
        reste = total;
        gain = dbGain (std::clamp (e.niveauDb, -60.0f, 12.0f)) * std::pow (std::clamp (force, 0.0f, 1.0f), 1.35f);
        niveau = niveauSon;
        hz = hzCible;
        rng.seed (graine * 2654435761u + 191u);
        rngD.seed (graine * 2246822519u + 397u);
        for (int i = 0; i < 4; ++i) { rng.next(); rngD.next(); }
        for (auto* q : { &f1, &f2, &f3, &f4 })
            q->reset();
        phase = 0.0f;
        frappesFaites = 0;
        if ((TypeElan) el.type == TypeElan::aspire)
        {
            if (ecrit >= 0 && prises[ecrit].n > (int) (0.03f * sr)) // la prise en cours suffit : on la fige
                finPrise();
            auto& p = prises[lue];
            crete = 1.0e-4f;
            for (int i = 0; i * grain < p.n; ++i)
                crete = std::max (crete, p.niveau[(size_t) i]);
            // Un son plus court que l'elan est lu un peu plus lentement, jusqu'a une octave : il monte de plus loin.
            vitesse = p.n > 0 ? std::clamp ((float) p.n / (float) total, 0.5f, 1.0f) : 1.0f;
        }
    }

    /** La frappe a lancer sur cet echantillon (type Frappes), force 0 sinon. */
    float frappeDue() const noexcept
    {
        if ((TypeElan) el.type != TypeElan::frappes || reste <= 0)
            return 0.0f;
        const int n = std::clamp ((int) el.coups, 1, 6);
        if (frappesFaites >= n || total - reste < (int) ((float) frappesFaites / (float) n * (float) total))
            return 0.0f;
        return n == 1 ? 0.6f : 0.32f + 0.38f * (float) frappesFaites / (float) (n - 1);
    }
    void lancerFrappe (const Piste& p, const Macros& m, const Piste* mere, const Macros* mMere, float force, Son2 son, uint32_t graine) noexcept
    {
        const int n = std::clamp ((int) el.coups, 1, 6);
        Frappe f;
        f.force = force;
        f.duree = std::clamp ((float) total / (float) n / (0.18f * sr), 0.15f, 1.0f);
        f.demiTons = (el.timbre - 0.5f) * 14.0f;
        f.graine = graine + (uint32_t) frappesFaites * 7919u;
        coup.lancer (p, m, mere, mMere, f, son);
        ++frappesFaites;
    }

    void rendre (float* g, float* d, int n) noexcept
    {
        if ((TypeElan) el.type == TypeElan::frappes)
        {
            float x[64], y[64];
            for (int fait = 0; fait < n;)
            {
                const int bloc = std::min (n - fait, 64);
                std::fill_n (x, bloc, 0.0f);
                std::fill_n (y, bloc, 0.0f);
                coup.rendre (x, y, bloc);
                for (int i = 0; i < bloc; ++i)
                {
                    g[fait + i] += x[i] * gain;
                    d[fait + i] += y[i] * gain;
                }
                fait += bloc;
            }
            reste = std::max (0, reste - n);
            if (reste == 0)
                coup.couper (3.0f);
            return;
        }
        for (int i = 0; i < n && reste > 0; ++i, --reste)
        {
            const int age = total - reste;
            const float t = (float) age / (float) total;
            if (age % 16 == 0)
                regler (t);
            float l = 0.0f, r = 0.0f;
            switch ((int) el.type)
            {
                case (int) TypeElan::aspire:
                {
                    const auto& p = prises[lue];
                    const float place = (float) (reste - 1) * vitesse;
                    const int k = (int) place;
                    if (k + 1 < p.n)
                    {
                        const float f = place - (float) k;
                        // La queue remonte : un son qui s'eteint vite monte quand meme sur toute la longueur.
                        const float w = (place - (float) (k / grain * grain)) / (float) grain;
                        const float env = melange (p.niveau[(size_t) (k / grain)], (k / grain + 1) * grain < p.n ? p.niveau[(size_t) (k / grain + 1)] : 0.0f, w);
                        const float q = p.gain * std::pow (crete / std::max (env, crete * 0.002f), 0.55f) * t * std::sqrt (t);
                        f1.traite (melange (p.son[0][(size_t) k], p.son[0][(size_t) k + 1], f) * q);
                        f2.traite (melange (p.son[1][(size_t) k], p.son[1][(size_t) k + 1], f) * q);
                        l = f1.bas;
                        r = f2.bas;
                    }
                    break;
                }
                case (int) TypeElan::souffle:
                {
                    const float a = rng.bi(), b = melange (a, rngD.bi(), 0.7f);
                    f1.traite (a);
                    f2.traite (b);
                    const float q = niveau * 5.0f * t * t * std::sqrt (t);
                    l = f1.bande * q;
                    r = f2.bande * q;
                    break;
                }
                case (int) TypeElan::montee:
                {
                    // Timbre a gauche : la note monte vers le son ; a droite, elle descend dessus.
                    const float ecart = (el.timbre - 0.5f) * 48.0f;
                    phase += hz * std::pow (2.0f, ecart * (1.0f - t) * (1.0f - t) / 12.0f) / sr;
                    phase -= std::floor (phase);
                    const float s = std::sin (deuxPi * phase);
                    l = r = (s + 0.12f * s * s * s) * niveau * 2.6f * t * t;
                    break;
                }
                default: break;
            }
            const float bord = std::min (1.0f, (float) reste / (0.0025f * sr));
            g[i] += l * gain * bord;
            d[i] += r * gain * bord;
        }
    }

private:
    static constexpr float secondesMax = 1.0f;
    static constexpr int grain = 128;
    struct Prise { std::vector<float> son[2], niveau; int n = 0; float gain = 1.0f; };

    void regler (float t) noexcept
    {
        if ((TypeElan) el.type == TypeElan::aspire)
        {
            f1.regle (sr, expo (300.0f, expo (1200.0f, 19000.0f, el.timbre), std::sqrt (t)), 0.8f);
            f2 = copieReglage (f1, f2);
        }
        else if ((TypeElan) el.type == TypeElan::souffle)
        {
            f1.regle (sr, expo (expo (180.0f, 900.0f, el.timbre), expo (1400.0f, 11000.0f, el.timbre), t), 0.9f + 1.4f * t);
            f2 = copieReglage (f1, f2);
        }
    }
    static Svf copieReglage (const Svf& de, Svf vers) noexcept
    {
        vers.a1 = de.a1;
        vers.a2 = de.a2;
        vers.a3 = de.a3;
        vers.k = de.k;
        return vers;
    }

    float sr = 48000.0f;
    int taille = 0;
    Prise prises[2];
    int ecrit = -1, lue = 0; // prise en cours d'ecriture (-1 : aucune), prise complete
    Voix coup;
    Elan el;
    int total = 1, reste = 0, frappesFaites = 0;
    float gain = 1.0f, niveau = 0.1f, hz = 200.0f, crete = 1.0f, vitesse = 1.0f, phase = 0.0f;
    Svf f1, f2, f3, f4;
    droz::Rng rng, rngD;
};

//==============================================================================
/** Retient les coups d'une piste (dates en noires) et annonce le suivant : la periode (boucle de l'hote, 1, 2 ou 4
    mesures) qui explique le mieux la derniere mesure. */
class Devin
{
public:
    void oublier() noexcept { n = 0; debut = 1.0e18; boucle = 0.0; cran = -1; laPeriode = 0.0; }
    /** Le transport saute (boucle) : le passe glisse avec lui. */
    void sauter (double ecart) noexcept
    {
        for (int i = 0; i < nbMax; ++i)
            dates[(size_t) i] += ecart;
        debut += ecart;
        if (ecart < -0.2)
            boucle = -ecart;
        cran = -1;
    }
    void noter (double date, float force) noexcept
    {
        debut = std::min (debut, date);
        dates[(size_t) (n % nbMax)] = date;
        forces[(size_t) (n % nbMax)] = force;
        ++n;
    }
    /** Le transport tourne depuis cette date (meme sans coup). */
    void depuis (double date) noexcept { debut = std::min (debut, date); }

    /** Un coup franc attendu dans [de, a[ ? Rien si un autre coup de la piste tombe dans les `libre` noires d'avant. */
    bool attendu (double de, double a, double maintenant, double mesure, double libre, double& date, float& force) noexcept
    {
        // La periode se recalcule a chaque double croche : meme reponse a toute taille de bloc.
        if (const auto k = (int64_t) std::floor (maintenant * 4.0); k != cran || cran < 0)
        {
            cran = k;
            laPeriode = periode ((double) k * 0.25, mesure);
        }
        const double p = laPeriode;
        if (p <= 0.0)
            return false;
        int trouve = -1;
        for (int i = 0; i < std::min (n, nbMax); ++i)
            if (const double t = dates[(size_t) i] + p; t >= de && t < a && forces[(size_t) i] >= 0.45f && (trouve < 0 || t < dates[(size_t) trouve] + p))
                trouve = i;
        if (trouve < 0)
            return false;
        date = dates[(size_t) trouve] + p;
        force = forces[(size_t) trouve];
        for (int i = 0; i < std::min (n, nbMax); ++i)
            if (const double t = dates[(size_t) i] + p; i != trouve && t > date - libre + 0.02 && t < date - 0.02)
                return false;
        return true;
    }

private:
    static constexpr int nbMax = 256;

    double periode (double maintenant, double mesure) const noexcept
    {
        double mieux = 0.0;
        float note = 0.0f;
        const double essais[] = { boucle, mesure, 2.0 * mesure, 4.0 * mesure };
        for (const double p : essais)
        {
            if (p < 0.24 || p > 64.0 || maintenant - p < debut - 0.03)
                continue;
            float s = 0.5f; // pas encore de quoi comparer
            const double fen = std::min (mesure, maintenant - p - debut);
            if (fen > 0.9 * mesure)
            {
                int a = 0, b = 0, communs = 0;
                for (int i = 0; i < std::min (n, nbMax); ++i)
                {
                    const double t = dates[(size_t) i];
                    a += t > maintenant - fen && t <= maintenant ? 1 : 0;
                    if (t > maintenant - p - fen && t <= maintenant - p)
                    {
                        ++b;
                        for (int j = 0; j < std::min (n, nbMax); ++j)
                            if (std::abs (dates[(size_t) j] - t - p) < 0.04)
                            {
                                ++communs;
                                break;
                            }
                    }
                }
                s = a + b > 0 ? 2.0f * (float) communs / (float) (a + b) : 0.5f;
            }
            if (s > note + 0.05f)
            {
                note = s;
                mieux = p;
            }
        }
        return note >= 0.4f ? mieux : 0.0;
    }

    std::array<double, nbMax> dates {};
    std::array<float, nbMax> forces {};
    int n = 0;
    double debut = 1.0e18, boucle = 0.0, laPeriode = 0.0;
    int64_t cran = -1;
};
} // namespace ddm
