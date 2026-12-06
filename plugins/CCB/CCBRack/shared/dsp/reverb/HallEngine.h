#pragma once

// Moteur "hall" de CCB Reverb : reseau a retards retroactifs (FDN) a 16 lignes.
// Aucune dependance a l'interface, aucune allocation hors de prepare().

#include "dsp/DspCommon.h"
#include <array>
#include <vector>

namespace ccb
{
namespace reverb
{

/** Reglages cibles du moteur (unites reelles). Le moteur les lisse lui-meme,
    par sous-blocs de 16 echantillons : aucun clic, aucun "zipper". */
struct EngineTargets
{
    float decaySeconds = 2.5f;    // RT60 (0.2 .. 20 s)
    float size         = 0.6f;    // 0 .. 1
    float predelayMs   = 20.0f;   // 0 .. maxPredelayMs
    float diffusion    = 0.7f;    // 0 .. 1
    float erGain       = 0.3f;    // lineaire
    float dampingHz    = 6000.0f; // au-dessus : les aigus decroissent plus vite
    float bassMult     = 1.0f;    // 0.5 .. 2 : multiplicateur du RT60 dans le grave
    float modDepth     = 0.35f;   // 0 .. 1
    float modRate      = 0.6f;    // Hz
    bool  freeze       = false;
};

/** FDN 16 lignes, matrice de Hadamard 16 x 16 (orthogonale, transformee rapide).

    entree -> pre-delai -> reflexions precoces (lignes a prises)
                       -> diffusion (4 all-pass en serie par canal) -> FDN
    Chaque ligne : lecture a retard fractionnaire module (Hermite, 3e ordre),
    puis absorption : gain calcule depuis sa longueur et le RT60
    (g = 10^(-3 L / (RT60 fs))), avec deux plateaux du 1er ordre (grave : Bass Mult,
    aigu : Damping). Le module de la reponse d'un filtre du 1er ordre est monotone :
    le gain de boucle reste toujours < 1, le reseau est stable a tous les reglages.

    Freeze : gains de boucle -> 1, plateaux -> neutres, entree coupee, en fondu.

    Le meme moteur tourne a la frequence de l'hote (caractere Modern) ou a une
    frequence interne reduite (caractere Vintage, voir ReverbProcessor). Toutes les
    durees sont exprimees en secondes : le son ne depend pas de la frequence. */
class HallEngine
{
public:
    static constexpr int numLines = 16;
    static constexpr int subBlock = 16;
    static constexpr float maxPredelayMs = 2000.0f;

    /** vintage : modulation plus marquee, grain (quantification), aigus plus courts. */
    void prepare (double rate, bool vintage);
    void reset();

    void setTargets (const EngineTargets& t) noexcept { targets = t; }
    /** Place tous les reglages lisses directement sur leur cible. */
    void snapToTargets() noexcept;

    /** Un echantillon stereo. */
    inline void process (float inL, float inR, float& outL, float& outR) noexcept;

    double getRate() const noexcept { return rate; }
    float getFreezeAmount() const noexcept { return freezeAmt; }
    /** Vrai si toutes les memoires sont a zero (inutile de les effacer). */
    bool isClear() const noexcept { return clear; }

    /** Longueurs des lignes (ms) pour une taille donnee (tests). */
    static float lineLengthMs (int line, float size) noexcept;

private:
    void updateSubBlock() noexcept;
    inline float readLine (int line, double delay) const noexcept;
    inline float grain (float x) const noexcept;

    EngineTargets targets;
    double rate = 48000.0;
    float fr = 48000.0f;
    bool vintage = false;
    bool clear = true;

    // Lignes du FDN : un seul tableau, une tranche (puissance de 2) par ligne
    std::vector<float> lines;
    int lineSize = 0, lineMask = 0, writePos = 0;

    // Pre-delai + reflexions precoces (stereo)
    std::vector<float> pre[2];
    int preSize = 0, preMask = 0, preWrite = 0;

    // Diffusion d'entree : 4 all-pass par canal
    static constexpr int numDiffusers = 4;
    std::vector<float> apBuf[2][numDiffusers];
    int apLen[2][numDiffusers] {};
    int apPos[2][numDiffusers] {};

    // Etat de chaque ligne
    std::array<double, numLines> lenCur {}, lenTarget {};    // longueur (ech.)
    std::array<double, numLines> delayNow {}, delayStep {};  // longueur + modulation, rampe par echantillon
    std::array<float, numLines> gainMid {}, kLow {}, kHigh {};
    std::array<float, numLines> lowState {}, highState {};
    std::array<double, numLines> lfoPhase {};
    std::array<float, numLines> drift {}, driftTarget {};
    std::array<float, numLines> y {};

    // Valeurs lissees (mises a jour par sous-bloc)
    float logRt = 0.0f, sizeNow = 0.6f, dampNow = 6000.0f, bassNow = 1.0f, diffNow = 0.7f;
    float modDepthNow = 0.35f, modRateNow = 0.6f, erGainNow = 0.3f, freezeAmt = 0.0f;
    // Pre-delai : deux tetes de lecture, fondu de 50 ms a chaque changement
    // (pas de glissement : il ferait "chanter" la reverb pendant le reglage)
    double pdA = 0.0, pdB = 0.0;
    float pdFade = 0.0f, pdFadeInc = 0.0f;
    bool pdFading = false;
    float erScaleNow = 1.0f, erScaleStep = 0.0f;
    float lowG = 0.0f, highG = 0.0f;           // coefficients des plateaux (TPT 1er ordre)
    float apG[2] {};                          // coefficients des all-pass
    float inputGain = 1.0f, inputStep = 0.0f;
    float erGainStep = 0.0f;
    float outScale = 0.0f;
    float quantStep = 0.0f;                   // Vintage : pas de quantification dans la boucle
    int counter = 0;
    detail::Noise rng, ditherRng;
};

//==============================================================================
// Signes d'injection et de sortie : motifs "pseudo-aleatoires", volontairement
// differents de toute ligne de Hadamard (sinon l'energie se concentrerait dans
// une seule ligne apres la matrice).
namespace tables
{
    constexpr float inSignL[HallEngine::numLines]  = { 1, 0, -1, 0, 1, 0, 1, 0, -1, 0, 1, 0, -1, 0, -1, 0 };
    constexpr float inSignR[HallEngine::numLines]  = { 0, 1, 0, 1, 0, -1, 0, 1, 0, -1, 0, -1, 0, 1, 0, 1 };
    constexpr float outSignL[HallEngine::numLines] = { 1, -1, 1, 1, -1, 1, -1, -1, 1, 1, 1, -1, -1, 1, -1, 1 };
    constexpr float outSignR[HallEngine::numLines] = { 1, 1, -1, 1, 1, -1, -1, 1, -1, 1, -1, -1, 1, 1, 1, -1 };
}

inline float HallEngine::readLine (int line, double d) const noexcept
{
    // Hermite 4 points a la position (ecriture - d)
    const double pos = (double) writePos - d;
    const double fl = std::floor (pos);
    const float t = (float) (pos - fl);
    const int i = (int) fl;
    const float* b = lines.data() + (size_t) line * (size_t) lineSize;
    const float xm1 = b[(i - 1) & lineMask];
    const float x0  = b[i & lineMask];
    const float x1  = b[(i + 1) & lineMask];
    const float x2  = b[(i + 2) & lineMask];
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * t + c2) * t + c1) * t + x0;
}

inline float HallEngine::grain (float x) const noexcept
{
    // Convertisseur a "gain-ranging" des annees 80 : mantisse de 10 bits.
    // L'erreur suit le niveau du signal : un grain discret, jamais de souffle fixe.
    // (en dessous de 1e-30, le pas serait sous-normal : on renvoie 0)
    if (! (std::abs (x) > 1.0e-30f) || ! std::isfinite (x))
        return 0.0f;
    int e = 0;
    std::frexp (x, &e);
    const float step = std::ldexp (1.0f, e - 10);
    return std::round (x / step) * step;
}

inline void HallEngine::process (float inL, float inR, float& outL, float& outR) noexcept
{
    if (counter == 0)
        updateSubBlock();
    if (++counter >= subBlock)
        counter = 0;
    clear = false;

    if (vintage)
    {
        inL = grain (inL);
        inR = grain (inR);
    }

    // --- Pre-delai (interpolation lineaire) et reflexions precoces ------------
    float* const pL = pre[0].data();
    float* const pR = pre[1].data();
    pL[preWrite] = inL;
    pR[preWrite] = inR;

    auto readPre = [this] (const float* buf, double d) noexcept
    {
        const double pos = (double) preWrite - d;
        const double fl = std::floor (pos);
        const float t = (float) (pos - fl);
        const int i = (int) fl;
        const float a = buf[i & preMask], b = buf[(i + 1) & preMask];
        return a + (b - a) * t;
    };

    erScaleNow += erScaleStep;
    erGainNow += erGainStep;
    inputGain += inputStep;

    // Reflexions precoces : 12 prises par canal, mises a l'echelle par Size
    static constexpr float erMsL[12] = { 7.1f, 11.3f, 17.9f, 23.4f, 29.8f, 36.5f, 43.1f, 51.7f, 58.2f, 67.9f, 76.4f, 88.3f };
    static constexpr float erMsR[12] = { 8.3f, 12.9f, 16.1f, 25.7f, 31.2f, 38.9f, 41.6f, 54.3f, 61.9f, 70.2f, 79.8f, 91.5f };
    static constexpr float erG[12]   = { 0.84f, -0.72f, 0.66f, -0.58f, 0.52f, 0.47f, -0.41f, 0.36f, -0.31f, 0.27f, -0.23f, 0.19f };
    const bool withEr = erGainNow > 1.0e-5f;
    auto readHead = [&] (double pd, float& xl, float& xr, float& el, float& er) noexcept
    {
        xl = readPre (pL, pd);
        xr = readPre (pR, pd);
        el = er = 0.0f;
        if (withEr)
        {
            const double msToS = 0.001 * rate * (double) erScaleNow;
            for (int k = 0; k < 12; ++k)
            {
                el += erG[k] * readPre (pL, pd + erMsL[k] * msToS);
                er += erG[(k + 5) % 12] * readPre (pR, pd + erMsR[k] * msToS);
            }
        }
    };

    float xL, xR, erL, erR;
    readHead (pdA, xL, xR, erL, erR);
    if (pdFading)
    {
        float xL2, xR2, erL2, erR2;
        readHead (pdB, xL2, xR2, erL2, erR2);
        const float f = pdFade;
        xL += (xL2 - xL) * f;  xR += (xR2 - xR) * f;
        erL += (erL2 - erL) * f; erR += (erR2 - erR) * f;
        pdFade += pdFadeInc;
        if (pdFade >= 1.0f) { pdA = pdB; pdFading = false; pdFade = 0.0f; }
    }
    if (withEr)
    {
        // Un peu de croisement : la salle n'est pas deux pieces separees
        const float cL = erL, cR = erR;
        erL = (cL + 0.3f * cR) * erGainNow;
        erR = (cR + 0.3f * cL) * erGainNow;
    }
    preWrite = (preWrite + 1) & preMask;

    // --- Diffusion d'entree (all-pass de Schroeder en serie) ------------------
    auto diffuse = [this] (int ch, float x) noexcept
    {
        for (int k = 0; k < numDiffusers; ++k)
        {
            auto& buf = apBuf[ch][k];
            int& p = apPos[ch][k];
            const float g = apG[k >> 1];
            const float delayed = buf[(size_t) p];
            const float v = x - g * delayed;
            x = g * v + delayed;
            buf[(size_t) p] = v;
            if (++p >= apLen[ch][k]) p = 0;
        }
        return x;
    };
    xL = diffuse (0, xL) * inputGain;
    xR = diffuse (1, xR) * inputGain;

    // --- FDN : lecture, absorption, sorties --------------------------------
    float oL = 0.0f, oR = 0.0f;
    for (int i = 0; i < numLines; ++i)
    {
        delayNow[(size_t) i] += delayStep[(size_t) i];
        float v = readLine (i, delayNow[(size_t) i]);

        // Plateau grave (DC -> kLow), puis plateau aigu (Nyquist -> kHigh)
        float& ls = lowState[(size_t) i];
        const float lv = (v - ls) * lowG;
        const float lp = lv + ls;
        ls = lp + lv;
        v += (kLow[(size_t) i] - 1.0f) * lp;

        float& hs = highState[(size_t) i];
        const float hv = (v - hs) * highG;
        const float hp = hv + hs;
        hs = hp + hv;
        v = gainMid[(size_t) i] * (hp + kHigh[(size_t) i] * (v - hp));

        y[(size_t) i] = v;
        oL += tables::outSignL[i] * v;
        oR += tables::outSignR[i] * v;
    }

    // Matrice de Hadamard 16 x 16 (transformee rapide), normalisee : orthogonale
    for (int h = 1; h < numLines; h <<= 1)
        for (int i = 0; i < numLines; i += h << 1)
            for (int j = i; j < i + h; ++j)
            {
                const float a = y[(size_t) j], b = y[(size_t) (j + h)];
                y[(size_t) j] = a + b;
                y[(size_t) (j + h)] = a - b;
            }

    float* const base = lines.data();
    for (int i = 0; i < numLines; ++i)
    {
        float w = 0.25f * y[(size_t) i] + tables::inSignL[i] * xL + tables::inSignR[i] * xR;
        if (quantStep > 0.0f)
        {
            // Vintage : memoire de 16 bits environ, avec un dither triangulaire (pas de cycles limites)
            const float d = 0.5f * (ditherRng.next() + ditherRng.next());
            w = quantStep * std::round (w / quantStep + d);
        }
        // Garde-fou numerique : sans effet en usage normal (|w| reste tres en dessous)
        w = juce::jlimit (-64.0f, 64.0f, w);
        base[(size_t) i * (size_t) lineSize + (size_t) writePos] = w;
    }
    writePos = (writePos + 1) & lineMask;

    outL = oL * outScale + erL;
    outR = oR * outScale + erR;
}

} // namespace reverb
} // namespace ccb
