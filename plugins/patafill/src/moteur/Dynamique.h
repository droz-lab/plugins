// Traitements de dynamique et de saturation de Patafill, sans allocation dans process.
// Transient shaper (par voix et en master), compresseur de bus, saturation et soft clipper (antiderivee, ADAA),
// limiteur a anticipation.
#pragma once

#include <droz/dsp.h>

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
/** Compresseur de bus, stereo lie, genou doux reglable. Sans bornes de style "VCA" : seuil, ratio et temps
    vont la ou on veut (du collage doux a l'ecrasement). */
class Compresseur
{
public:
    void prepare (double sr) noexcept { fs = sr; reset(); }
    void reset() noexcept { env = 0.0f; reduction = 0.0f; }

    /** Courbe statique : reduction de gain (dB, positive) pour un niveau d'entree (dB). Sert aussi a l'affichage. */
    static float reductionStatique (float db, float seuilDb, float ratio, float genouDb) noexcept
    {
        const float p = 1.0f - 1.0f / std::max (1.0f, ratio);
        const float d = db - seuilDb;
        const float k = std::max (0.0f, genouDb);
        if (d > k * 0.5f)
            return d * p;
        if (k > 0.0f && d > -k * 0.5f)
            return p * (d + k * 0.5f) * (d + k * 0.5f) / (2.0f * k);
        return 0.0f;
    }

    void regle (float seuilDb, float ratio, float attaqueMs, float relacheMs, float genouDb = 6.0f) noexcept
    {
        seuil = seuilDb;
        ratioC = ratio;
        genouC = genouDb;
        pente = 1.0f - 1.0f / std::max (1.0f, ratio);
        aAtt = coefTemps (fs, std::max (0.05f, attaqueMs));
        aRel = coefTemps (fs, std::max (5.0f, relacheMs));
        aDet = coefTemps (fs, 2.0f);
    }

    /** Gain (lineaire) pour ce niveau d'entree. */
    float gain (float niveau) noexcept
    {
        env = niveau > env ? niveau : niveau + aDet * (env - niveau);
        const float voulu = reductionStatique (gainEnDb (env), seuil, ratioC, genouC);
        const float c = voulu > reduction ? aAtt : aRel;
        reduction = voulu + c * (reduction - voulu);
        return dbEnGain (-reduction);
    }

    float reductionDb() const noexcept { return reduction; }
    float niveauDb() const noexcept { return gainEnDb (env); }

private:
    double fs = 48000.0;
    float ratioC = 2.0f, genouC = 6.0f;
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

//==============================================================================
/** Clipper a genou reglable, seuil normalise a 1 : lineaire jusqu'a 1 - genou, puis arrondi parabolique qui
    atteint 1 avec une pente nulle a 1 + genou. genou 0 = ecretage net, 1 = tres doux. Antiderivee (ADAA) :
    moins de repliement qu'une courbe appliquee telle quelle. */
class Clipper
{
public:
    void reset() noexcept { x1[0] = x1[1] = 0.0f; }

    /** Courbe statique (affichage et cas degeneres). */
    static float statique (float x, float genou) noexcept
    {
        const float k = std::clamp (genou, 0.0f, 1.0f);
        const float u = std::abs (x), a = 1.0f - k;
        float y;
        if (u <= a)
            y = u;
        else if (u < 1.0f + k && k > 1.0e-4f)
            y = u - (u - a) * (u - a) / (4.0f * k);
        else
            y = 1.0f;
        return x < 0.0f ? -y : y;
    }

    /** x deja divise par le seuil ; le resultat est a remultiplier par le seuil. */
    float traite (int canal, float x, float genou) noexcept
    {
        const float a = x1[canal];
        x1[canal] = x;
        const float dx = x - a;
        if (std::abs (dx) < 1.0e-4f)
            return statique (0.5f * (x + a), genou);
        const double k = std::clamp (static_cast<double> (genou), 0.0, 1.0);
        const double y = (F (x, k) - F (a, k)) / static_cast<double> (dx);
        return std::clamp (static_cast<float> (y), -1.0f, 1.0f);
    }

private:
    static double F (double x, double k) noexcept
    {
        const double u = std::abs (x), a = 1.0 - k;
        if (u <= a)
            return u * u * 0.5;
        if (k > 1.0e-4 && u <= 1.0 + k)
            return u * u * 0.5 - (u - a) * (u - a) * (u - a) / (12.0 * k);
        const double fin = k > 1.0e-4 ? (1.0 + k) * (1.0 + k) * 0.5 - 2.0 * k * k / 3.0 : 0.5;
        return fin + (u - (1.0 + k));
    }
    float x1[2] {};
};

//==============================================================================
/** Effet Haas : retarde un cote de quelques millisecondes (retard lisse, lecture interpolee). */
/** Tilt (comme la sortie de CCB Rack) : separation complementaire a 800 Hz par un passe-bas a un pole ; graves
    a -pente/2, aigus a +pente/2. A 0 dB la somme rend exactement l'entree. */
class Tilt
{
public:
    void prepare (double sr)
    {
        coef = 1.0f - static_cast<float> (std::exp (-6.283185307179586 * 800.0 / sr));
        reset();
    }
    void reset() noexcept { lp[0] = lp[1] = 0.0f; }
    void traite (float& g, float& d, float penteDb) noexcept
    {
        const float gl = std::pow (10.0f, -0.025f * penteDb), gh = std::pow (10.0f, 0.025f * penteDb);
        lp[0] += coef * (g - lp[0]);
        lp[1] += coef * (d - lp[1]);
        g = lp[0] * gl + (g - lp[0]) * gh;
        d = lp[1] * gl + (d - lp[1]) * gh;
    }

private:
    float coef = 0.1f;
    float lp[2] {};
};

class Haas
{
public:
    void prepare (double sr)
    {
        fs = sr;
        taille = static_cast<int> (std::ceil (0.021 * sr)) + 4;
        tampon[0].assign (static_cast<size_t> (taille), 0.0f);
        tampon[1].assign (static_cast<size_t> (taille), 0.0f);
        rg.reset (sr, 40.0f);
        rd.reset (sr, 40.0f);
        reset();
    }
    void reset() noexcept
    {
        for (auto& t : tampon)
            std::fill (t.begin(), t.end(), 0.0f);
        ecr = 0;
        rg.snap (0.0f);
        rd.snap (0.0f);
    }
    /** retardMs < 0 : la gauche est retardee ; > 0 : la droite. */
    void traite (float& g, float& d, float retardMs) noexcept
    {
        const float r = std::clamp (retardMs, -20.0f, 20.0f) * 0.001f * static_cast<float> (fs);
        rg.setTarget (std::max (0.0f, -r));
        rd.setTarget (std::max (0.0f, r));
        tampon[0][static_cast<size_t> (ecr)] = g;
        tampon[1][static_cast<size_t> (ecr)] = d;
        g = lire (0, rg.next());
        d = lire (1, rd.next());
        ecr = (ecr + 1) % taille;
    }

private:
    float lire (int c, float retard) const noexcept
    {
        const int i = static_cast<int> (retard);
        const float fr = retard - static_cast<float> (i);
        auto at = [&] (int k) { return tampon[c][static_cast<size_t> (((ecr - k) % taille + taille) % taille)]; };
        return at (i) + fr * (at (i + 1) - at (i));
    }
    double fs = 48000.0;
    int taille = 8, ecr = 0;
    std::vector<float> tampon[2];
    droz::Smoother rg, rd;
};

//==============================================================================
/** Hauteur globale. Frequency shifter : transformee de Hilbert par deux chaines de passe-tout (Niemitalo),
    puis modulation en quadrature. Pitch shifter : deux lectures d'une ligne a retard qui glissent,
    fondu sin^2 sur une fenetre de 40 ms. A 0 Hz / 0 demi-ton le module laisse passer le signal sec. */
class Hauteur
{
public:
    void prepare (double sr)
    {
        fs = sr;
        fenetre = static_cast<float> (0.040 * sr);
        taille = static_cast<int> (std::ceil (fenetre * 2.0f)) + 8;
        for (auto& t : tampon)
            t.assign (static_cast<size_t> (taille), 0.0f);
        reset();
    }
    void reset() noexcept
    {
        for (auto& t : tampon)
            std::fill (t.begin(), t.end(), 0.0f);
        for (auto& c : etat)
            for (auto& e : c)
                e = {};
        for (auto& r : retard1)
            r = 0.0f;
        ecr = 0;
        phaseOsc = 0.0;
        phaseGrain = 0.0f;
    }
    /** mode 0 : decalage de frequence (hz) ; mode 1 : transposition (demi). Renvoie le signal traite (100 % mouille). */
    void traite (float& g, float& d, int mode, float hz, float demi) noexcept
    {
        if (mode == 0)
        {
            phaseOsc += static_cast<double> (hz) / fs;
            phaseOsc -= std::floor (phaseOsc);
            const float c = static_cast<float> (std::cos (6.283185307179586 * phaseOsc));
            const float s = static_cast<float> (std::sin (6.283185307179586 * phaseOsc));
            g = decaler (0, g, c, s);
            d = decaler (1, d, c, s);
            return;
        }
        tampon[0][static_cast<size_t> (ecr)] = g;
        tampon[1][static_cast<size_t> (ecr)] = d;
        const float rapport = std::pow (2.0f, std::clamp (demi, -12.0f, 12.0f) / 12.0f);
        phaseGrain += (1.0f - rapport) / fenetre;
        phaseGrain -= std::floor (phaseGrain);
        float p2 = phaseGrain + 0.5f;
        p2 -= std::floor (p2);
        const float w1 = std::sin (3.14159265f * phaseGrain), w2 = std::sin (3.14159265f * p2);
        const float r1 = 2.0f + phaseGrain * fenetre, r2 = 2.0f + p2 * fenetre;
        g = w1 * w1 * lire (0, r1) + w2 * w2 * lire (0, r2);
        d = w1 * w1 * lire (1, r1) + w2 * w2 * lire (1, r2);
        ecr = (ecr + 1) % taille;
    }

private:
    struct Passe { float x1 = 0, x2 = 0, y1 = 0, y2 = 0; };
    static constexpr float coefA[4] = { 0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f };
    static constexpr float coefB[4] = { 0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f };

    static float chaine (Passe* p, const float* a, float x) noexcept
    {
        for (int k = 0; k < 4; ++k)
        {
            const float a2 = a[k] * a[k];
            const float y = a2 * (x + p[k].y2) - p[k].x2;
            p[k].x2 = p[k].x1;
            p[k].x1 = x;
            p[k].y2 = p[k].y1;
            p[k].y1 = y;
            x = y;
        }
        return x;
    }
    float decaler (int c, float x, float co, float si) noexcept
    {
        const float re = retard1[c];
        retard1[c] = chaine (etat[c], coefA, x);
        const float im = chaine (etat[c] + 4, coefB, x);
        return re * co + im * si;
    }
    float lire (int c, float r) const noexcept
    {
        const int i = static_cast<int> (r);
        const float fr = r - static_cast<float> (i);
        auto at = [&] (int k) { return tampon[c][static_cast<size_t> (((ecr - k) % taille + taille) % taille)]; };
        return at (i) + fr * (at (i + 1) - at (i));
    }

    double fs = 48000.0, phaseOsc = 0.0;
    float fenetre = 1920.0f, phaseGrain = 0.0f;
    int taille = 8, ecr = 0;
    std::vector<float> tampon[2];
    Passe etat[2][8];
    float retard1[2] {};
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
