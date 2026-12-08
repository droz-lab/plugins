// Traitements de dynamique et de saturation de Patafill, sans allocation dans process.
// Transient shaper (par voix et en master), compresseur de bus, saturation et soft clipper (antiderivee, ADAA),
// limiteur a anticipation.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace pf
{
inline float dbEnGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }
inline float gainEnDb (float g) noexcept { return 20.0f * std::log10 (std::max (g, 1.0e-9f)); }
inline float coefTemps (double sr, float ms) noexcept
{
    return ms <= 0.0f ? 0.0f : static_cast<float> (std::exp (-1.0 / (0.001 * ms * sr)));
}

//==============================================================================
/** Transient shaper : compare des enveloppes rapides et lentes. attaque / maintien de -1 a 1 (+/- 12 dB environ). */
class TransientShaper
{
public:
    void prepare (double sr) noexcept
    {
        aRapide = coefTemps (sr, 0.3f);
        aLente = coefTemps (sr, 12.0f);
        rCourt = coefTemps (sr, 40.0f);
        rLong = coefTemps (sr, 350.0f);
        reset();
    }

    void reset() noexcept { e1 = e2 = e3 = e4 = 0.0f; }

    /** Gain a appliquer a cet echantillon (niveau = |x| max des canaux). */
    float gain (float niveau, float attaque, float maintien) noexcept
    {
        e1 = suivre (e1, niveau, aRapide, rCourt);
        e2 = suivre (e2, niveau, aLente, rCourt);
        e3 = suivre (e3, niveau, aRapide, rCourt);
        e4 = suivre (e4, niveau, aRapide, rLong);
        if (e1 < 1.0e-6f)
            return 1.0f;
        const float dA = std::clamp (gainEnDb (e1) - gainEnDb (e2), 0.0f, 18.0f);
        const float dM = std::clamp (gainEnDb (e4) - gainEnDb (e3), 0.0f, 18.0f);
        const float db = std::clamp (attaque * dA * 0.9f + maintien * dM * 0.9f, -18.0f, 18.0f);
        return dbEnGain (db);
    }

private:
    static float suivre (float e, float x, float a, float r) noexcept
    {
        const float c = x > e ? a : r;
        e = x + c * (e - x);
        return e < 1.0e-9f ? 0.0f : e;
    }

    float aRapide = 0.0f, aLente = 0.0f, rCourt = 0.0f, rLong = 0.0f;
    float e1 = 0.0f, e2 = 0.0f, e3 = 0.0f, e4 = 0.0f;
};

//==============================================================================
/** Compresseur de bus, stereo lie, genou doux de 6 dB. */
class Compresseur
{
public:
    void prepare (double sr) noexcept { fs = sr; reset(); }
    void reset() noexcept { env = 0.0f; reduction = 0.0f; }

    void regle (float seuilDb, float ratio, float attaqueMs, float relacheMs) noexcept
    {
        seuil = seuilDb;
        pente = 1.0f - 1.0f / std::max (1.0f, ratio);
        aAtt = coefTemps (fs, std::max (0.05f, attaqueMs));
        aRel = coefTemps (fs, std::max (5.0f, relacheMs));
        aDet = coefTemps (fs, 2.0f);
    }

    /** Gain (lineaire) pour ce niveau d'entree. */
    float gain (float niveau) noexcept
    {
        env = niveau > env ? niveau : niveau + aDet * (env - niveau);
        const float db = gainEnDb (env);
        const float genou = 6.0f;
        float voulu = 0.0f;
        const float d = db - seuil;
        if (d > genou * 0.5f)
            voulu = d * pente;
        else if (d > -genou * 0.5f)
            voulu = pente * (d + genou * 0.5f) * (d + genou * 0.5f) / (2.0f * genou);
        const float c = voulu > reduction ? aAtt : aRel;
        reduction = voulu + c * (reduction - voulu);
        return dbEnGain (-reduction);
    }

    float reductionDb() const noexcept { return reduction; }

private:
    double fs = 48000.0;
    float seuil = -12.0f, pente = 0.5f, aAtt = 0.0f, aRel = 0.0f, aDet = 0.0f;
    float env = 0.0f, reduction = 0.0f;
};

//==============================================================================
/** Saturation tanh par antiderivee du premier ordre (moins de repliement qu'un tanh direct). Un etat par canal. */
class Saturation
{
public:
    void reset() noexcept { x1[0] = x1[1] = 0.0f; }

    float traite (int canal, float x) noexcept
    {
        const float a = x1[canal];
        x1[canal] = x;
        const float dx = x - a;
        if (std::abs (dx) < 1.0e-4f)
            return std::tanh (0.5f * (x + a));
        return static_cast<float> ((logcosh (x) - logcosh (a)) / static_cast<double> (dx));
    }

private:
    static double logcosh (double x) noexcept
    {
        const double ax = std::abs (x);
        return ax + std::log1p (std::exp (-2.0 * ax)) - 0.6931471805599453;
    }
    float x1[2] {};
};

/** Soft clipper : polynome x - x^3/3 sature a 2/3, par antiderivee. Sortie normalisee : plafond a 1 (0 dBFS). */
class Clipper
{
public:
    void reset() noexcept { x1[0] = x1[1] = 0.0f; }

    float traite (int canal, float entree) noexcept
    {
        const float x = entree / 1.5f;
        const float a = x1[canal];
        x1[canal] = x;
        const float dx = x - a;
        float y;
        if (std::abs (dx) < 1.0e-4f)
            y = f (0.5f * (x + a));
        else
            y = static_cast<float> ((F (x) - F (a)) / static_cast<double> (dx));
        return 1.5f * y;
    }

private:
    static float f (float x) noexcept
    {
        if (x >= 1.0f) return 2.0f / 3.0f;
        if (x <= -1.0f) return -2.0f / 3.0f;
        return x - x * x * x / 3.0f;
    }
    static double F (double x) noexcept
    {
        const double ax = std::abs (x);
        if (ax <= 1.0)
            return x * x / 2.0 - x * x * x * x / 12.0;
        return 2.0 / 3.0 * ax - 0.25;
    }
    float x1[2] {};
};

//==============================================================================
/** Limiteur a anticipation : minimum glissant du gain voulu puis moyenne glissante de meme longueur
    (le gain est deja descendu quand la crete arrive), relache exponentielle, puis ecretage de securite. */
class Limiteur
{
public:
    void prepare (double sr)
    {
        fs = sr;
        longueur = std::max (1, static_cast<int> (std::lround (0.0015 * sr)));
        const size_t taille = static_cast<size_t> (longueur + 1);
        retardG.assign (taille, 0.0f);
        retardD.assign (taille, 0.0f);
        minVal.assign (taille, 1.0f);
        minPos.assign (taille, 0);
        moy.assign (taille, 1.0f);
        rel = coefTemps (sr, 80.0f);
        reset();
    }

    void reset() noexcept
    {
        std::fill (retardG.begin(), retardG.end(), 0.0f);
        std::fill (retardD.begin(), retardD.end(), 0.0f);
        std::fill (moy.begin(), moy.end(), 1.0f);
        somme = static_cast<double> (longueur + 1);
        tete = queue = 0;
        compte = 0;
        ecrit = 0;
        gRel = 1.0f;
        reductionMax = 0.0f;
    }

    int latence() const noexcept { return longueur; }

    /** plafond en lineaire ; actif = false : le signal passe seulement retarde (latence constante). */
    void traite (float& g, float& d, float plafond, bool actif, float relacheMs) noexcept
    {
        rel = coefTemps (fs, relacheMs);
        const float niveau = std::max (std::abs (g), std::abs (d));
        const float voulu = actif && niveau > plafond ? plafond / niveau : 1.0f;

        // Minimum glissant sur longueur + 1 echantillons (file monotone de taille fixe).
        const int taille = longueur + 1;
        while (compte > 0 && minVal[static_cast<size_t> ((queue + taille - 1) % taille)] >= voulu)
        {
            queue = (queue + taille - 1) % taille;
            --compte;
        }
        minVal[static_cast<size_t> (queue)] = voulu;
        minPos[static_cast<size_t> (queue)] = ecrit;
        queue = (queue + 1) % taille;
        ++compte;
        while (compte > 0 && minPos[static_cast<size_t> (tete)] <= ecrit - taille)
        {
            tete = (tete + 1) % taille;
            --compte;
        }
        const float mini = minVal[static_cast<size_t> (tete)];

        gRel = mini < gRel ? mini : mini + rel * (gRel - mini);

        // Moyenne glissante de meme longueur.
        const auto k = static_cast<size_t> (ecrit % taille);
        somme += static_cast<double> (gRel) - moy[k];
        moy[k] = gRel;
        const float gain = static_cast<float> (somme / taille);

        // Retard du signal.
        const auto r = static_cast<size_t> ((ecrit + 1) % taille);
        retardG[k] = g;
        retardD[k] = d;
        g = retardG[r] * (actif ? gain : 1.0f);
        d = retardD[r] * (actif ? gain : 1.0f);
        if (actif)
        {
            g = std::clamp (g, -plafond, plafond);
            d = std::clamp (d, -plafond, plafond);
            reductionMax = std::max (reductionMax, -gainEnDb (gain));
        }
        ++ecrit;
    }

    /** Reduction maximale depuis le dernier appel (dB), pour l'affichage. */
    float lireReduction() noexcept
    {
        const float r = reductionMax;
        reductionMax = 0.0f;
        return r;
    }

private:
    double fs = 48000.0;
    int longueur = 72;
    std::vector<float> retardG, retardD, minVal, moy;
    std::vector<long long> minPos;
    int tete = 0, queue = 0, compte = 0;
    long long ecrit = 0;
    double somme = 0.0;
    float rel = 0.0f, gRel = 1.0f, reductionMax = 0.0f;
};
} // namespace pf
