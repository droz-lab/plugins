#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <memory>
#include <vector>

/** Les trois moteurs de CCB Comp (Opto, VCA, FET).

    Un moteur = detection + lissage (balistique) + calcul de gain + makeup +
    coloration propre au modele (EQ subtile + saturation suréchantillonnee 2x).
    Aucune allocation dans process(), tout est prepare dans prepare().

    Convention : la reduction de gain (GR) est en dB POSITIFS. */
namespace ccb::comp
{

enum class Mode { opto = 0, vca = 1, fet = 2 };

//==============================================================================
// Outils
//==============================================================================
inline float dbToGain (float db) noexcept { return std::exp (db * 0.11512925f); }
inline float gainToDb (float g) noexcept  { return 8.6858896f * std::log (std::fmax (g, 1.0e-6f)); }

/** Coefficient d'un lissage du 1er ordre "y += a (x - y)" de constante de temps tau :
    apres tau secondes, 63,2 % du chemin est fait. Correct a toute frequence d'echantillonnage. */
inline float alphaFor (double seconds, double fs) noexcept
{
    return (float) (1.0 - std::exp (-1.0 / (std::fmax (seconds, 1.0e-7) * fs)));
}

/** Courbe statique a genou doux : reduction de gain (dB, >= 0) pour un depassement
    "over" = niveau - seuil, une pente "slope" (= 1 - 1/ratio en feedforward,
    = ratio - 1 en feedback) et une largeur de genou "knee" en dB. */
inline float kneeCurve (float over, float slope, float knee) noexcept
{
    if (knee > 1.0e-3f)
    {
        const float h = 0.5f * knee;
        if (over <= -h) return 0.0f;
        if (over < h)   { const float t = over + h; return slope * t * t / (2.0f * knee); }
    }
    else if (over <= 0.0f)
        return 0.0f;
    return slope * over;
}

/** Ratio FET cranté, comme les boutons d'un 1176 : 4, 8, 12, 20. */
/** Potard (0..1) -> temps, propre a chaque modele. */
float attackMsFor  (Mode m, float position) noexcept;
float releaseMsFor (Mode m, float position) noexcept;

inline float fetRatioStep (float r) noexcept
{
    if (r < 6.0f)  return 4.0f;
    if (r < 10.0f) return 8.0f;
    if (r < 16.0f) return 12.0f;
    return 20.0f;
}

/** Ratio "musical" de l'Opto : 1:1 -> 1:1, 4:1 -> ~3.4:1, plafonne a 4:1. */
inline float optoRatio (float r) noexcept
{
    r = std::fmax (1.0f, r);
    return 1.0f + 3.0f * (1.0f - 1.0f / r) / (1.0f - 1.0f / 20.0f);
}

/** Compensation automatique estimee : la reduction subie par un signal de
    reference (-12 dBFS), un peu moins pour ne pas surcompenser. */
inline float autoMakeupDb (float thresholdDb, float ratio) noexcept
{
    const float over = std::fmax (0.0f, -12.0f - thresholdDb);
    return std::fmin (24.0f, 0.8f * over * (1.0f - 1.0f / std::fmax (1.0f, ratio)));
}

/** Biquad DF-II transposee, 2 canaux, coefficients RBJ. */
struct Biquad
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float s1[2] {}, s2[2] {};

    void reset() noexcept { s1[0] = s1[1] = s2[0] = s2[1] = 0.0f; }
    inline float process (float x, int c) noexcept
    {
        const float y = b0 * x + s1[c];
        s1[c] = b1 * x - a1 * y + s2[c];
        s2[c] = b2 * x - a2 * y;
        return y;
    }
    void setHighPass (double fs, double f, double q) noexcept;
    void setPeak (double fs, double f, double q, double gainDb) noexcept;
    void setLowPass (double fs, double f, double q) noexcept;

private:
    void set (double b0, double b1, double b2, double a0, double a1, double a2) noexcept;
};

//==============================================================================
/** Parametres lisses, une valeur par echantillon (tableaux de n valeurs). */
struct BlockParams
{
    const float* thresholdDb = nullptr;
    const float* ratio = nullptr;       // ratio brut 1..20
    const float* fetRatio = nullptr;    // ratio FET cranté (lisse entre les crans)
    const float* allButtons = nullptr;  // 0..1
    const float* attack = nullptr;      // position 0..1
    const float* release = nullptr;     // position 0..1
    const float* autoRelease = nullptr; // 0..1
    const float* kneeDb = nullptr;
    const float* detect = nullptr;      // 0 peak .. 1 rms
    const float* scHpfHz = nullptr;
    const float* link = nullptr;        // 0..1
    const float* color = nullptr;       // 0..1
    const float* makeupDb = nullptr;
    const float* autoMakeup = nullptr;  // 0..1
};

//==============================================================================
/** Base commune : filtre de sidechain, makeup, EQ de couleur et etage de
    saturation suréchantillonne 2x. Les modeles derives fournissent la
    dynamique (dynamics) et la forme de leur saturation (saturate). */
class Engine
{
public:
    virtual ~Engine() = default;

    void prepare (double sampleRate, int maxBlockSize);
    void reset() noexcept;
    /** Demarre avec une reduction de gain deja etablie (fondu entre modeles). */
    virtual void seed (const float* grPerChannel) noexcept = 0;

    /** in -> out (numCh <= 2, n <= maxBlockSize). gr[i] = reduction moyenne des canaux. */
    void process (const float* const* in, float* const* out, int numCh, int n,
                  const BlockParams& p, float* gr) noexcept;

    int getLatencySamples() const noexcept { return latencySamples; }
    /** Avant prepare() : false = saturation sans suréchantillonnage (aucune latence,
        un peu plus de repliement). Mode zero latence de CCB Rack. */
    void setOversampling (bool shouldOversample) noexcept { oversample = shouldOversample; }
    /** Reduction de gain courante par canal. */
    float currentGr (int c) const noexcept { return lastGr[c]; }

protected:
    /** Dynamique : ecrit out = in * gain, remplit gr[i], makeupEst[i] (dB d'auto makeup
        pour ce modele) et drive[i] (pilotage de la saturation). */
    virtual void dynamics (const float* const* in, float* const* out, int numCh, int n,
                           const BlockParams& p, float* gr) noexcept = 0;
    /** Saturation, a 2x la frequence d'echantillonnage (len = 2 n). */
    virtual void saturate (float* data, int len, int c) noexcept = 0;
    virtual void resetModel() noexcept = 0;
    virtual void prepareModel() {}

    /** EQ de couleur : y = x + color * (eq(x) - x). A color = 0, identite exacte. */
    virtual float colorEq (float x, int c) noexcept { juce::ignoreUnused (c); return x; }

    /** Filtre passe-haut de sidechain, frequence mise a jour par paquets de 16 echantillons. */
    inline float sidechain (float x, int c) noexcept { return scHpf.process (x, c); }
    void updateSidechain (float hz) noexcept;

    double fs = 44100.0;
    int maxBlock = 512;
    float lastGr[2] {};
    std::vector<float> makeupEst;   // auto makeup estime (dB) pour ce modele
    std::vector<float> drive;       // pilotage de la saturation (par echantillon)
    std::vector<float> satMix;      // dosage de la saturation, 0 = propre
    /** Anti-DC sur la seule difference sature - propre : a dosage nul, identite exacte. */
    inline float dcBlock (float d, int c) noexcept
    {
        const float y = d - dcPrev[c] + dcCoef * dcState[c];
        dcPrev[c] = d; dcState[c] = y;
        return y;
    }
    float dcState[2] {}, dcPrev[2] {};
    float dcCoef = 0.0f;

    // Etat de la detection commune a plusieurs modeles
    Biquad scHpf;
    float scHpfHz = -1.0f;

private:
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    int latencySamples = 0;
    bool oversample = true;
};

//==============================================================================
/** OPTO (esprit LA-2A) : feedback, genou tres doux, ratio plafonne a ~4:1,
    attaque ~10 ms dependante du programme, release en deux temps avec memoire
    de la cellule. Couleur : tube, harmoniques paires, rondeur bas-medium. */
class OptoEngine : public Engine
{
public:
    void seed (const float* gr) noexcept override;

    // Constantes du modele (a l'oreille)
    static constexpr float knee           = 12.0f;  // genou tres doux
    static constexpr float attackBase     = 0.010f; // 10 ms
    static constexpr float releaseFast    = 0.060f; // 1re phase : 60 ms
    static constexpr float releaseSlowMin = 0.5f;   // 2e phase : 0.5 s ...
    static constexpr float releaseSlowMax = 5.0f;   // ... a 5 s apres forte et longue compression
    static constexpr float fastShare      = 0.5f;   // part de la GR rendue en 1re phase

    /** Echelle de temps du potard (0..1 -> x1/3 .. x3). */
    static float timeScale (float pos) noexcept { return std::pow (3.0f, (pos - 0.5f) * 2.0f); }

protected:
    void dynamics (const float* const* in, float* const* out, int numCh, int n,
                   const BlockParams& p, float* gr) noexcept override;
    void saturate (float* data, int len, int c) noexcept override;
    float colorEq (float x, int c) noexcept override;
    void resetModel() noexcept override;
    void prepareModel() override;

private:
    float fb[2] {};            // sortie precedente (feedback)
    float light[2] {};         // panneau electroluminescent (niveau detecte)
    float envFast[2] {}, envSlow[2] {}, memory[2] {};
    float aLight = 0.0f, aMemUp = 0.0f, aMemDown = 0.0f;
    float cachedAtt = -1.0f, cachedRel = -1.0f, scaleA = 1.0f, aRelFast = 0.0f, relScale = 1.0f;
    Biquad lowMid, hfSoft;
};

//==============================================================================
/** VCA (esprit SSL bus / dbx) : feedforward, Peak <-> RMS, ratio exact,
    genou reglable, attaque 0.1-100 ms, release 10 ms-2 s ou Auto Release.
    Couleur : propre, saturation de transformateur (surtout dans le grave). */
class VcaEngine : public Engine
{
public:
    void seed (const float* gr) noexcept override;

    static constexpr float rmsTime      = 0.008f;
    static constexpr float autoFast     = 0.100f;
    static constexpr float autoSlowAtt  = 0.400f;
    static constexpr float autoSlowRel  = 1.500f;

protected:
    void dynamics (const float* const* in, float* const* out, int numCh, int n,
                   const BlockParams& p, float* gr) noexcept override;
    void saturate (float* data, int len, int c) noexcept override;
    float colorEq (float x, int c) noexcept override;
    void resetModel() noexcept override;
    void prepareModel() override;

private:
    float peak[2] {}, meanSq[2] {}, env[2] {}, slow[2] {};
    float aRms = 0.0f, aSlowAtt = 0.0f, aSlowRel = 0.0f, aAutoFast = 0.0f;
    float cachedAtt = -1.0f, cachedRel = -1.0f, aAtt = 0.0f, aRel = 0.0f, peakRel = 0.0f;
    float xfLp[2] {};
    float xfCoef = 0.0f;
    Biquad lowBump;
};

//==============================================================================
/** FET (esprit 1176) : feedback, attaque 20 us - 1 ms, release 50 ms - 1.1 s
    (courbes non lineaires), ratios 4/8/12/20 et mode All Buttons.
    Couleur : grain agressif, harmoniques impaires, presence dans les mediums. */
class FetEngine : public Engine
{
public:
    void seed (const float* gr) noexcept override;

protected:
    void dynamics (const float* const* in, float* const* out, int numCh, int n,
                   const BlockParams& p, float* gr) noexcept override;
    void saturate (float* data, int len, int c) noexcept override;
    float colorEq (float x, int c) noexcept override;
    void resetModel() noexcept override;
    void prepareModel() override;

private:
    float fb[2] {}, peak[2] {}, env[2] {}, slowLvl[2] {}, slowerLvl[2] {};
    float peakRel = 0.0f, aSlowLvl = 0.0f, aSlowerLvl = 0.0f;
    float cachedAtt = -1.0f, cachedRel = -1.0f, cachedAbm = -1.0f, aAtt = 0.0f, aRel = 0.0f;
    Biquad presence;
};

} // namespace ccb::comp
