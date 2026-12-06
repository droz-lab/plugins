#pragma once

// Generateurs de bruit proceduraux de CCB Noise.
// Aucun echantillon enregistre, aucune boucle : tout est calcule en continu
// a partir de generateurs pseudo-aleatoires, de filtres et d'evenements de Poisson.
// Aucune allocation ni verrou dans render() ; aucune dependance a l'interface.

#include "NoiseCommon.h"

namespace ccb::noise
{

enum class NoiseType
{
    vinyl = 0, tapeHiss, cassette, hum, radio, digital, white, pink, brown,
    count
};

/** Noms affiches (ordre = index du parametre de type). */
inline const char* const* noiseTypeNames() noexcept
{
    static const char* const names[] = { "Vinyl", "Tape Hiss", "Cassette", "Hum", "Radio",
                                         "Digital", "White", "Pink", "Brown" };
    return names;
}

/** Reglages lus par les generateurs (deja lisses par le processeur). */
struct GenParams
{
    float texture = 0.5f;   // 0..1 : densite / caractere propre au type
    float age     = 0.3f;   // 0..1 : usure / salete propre au type
    float humHz   = 50.0f;  // 50 ou 60 Hz (Hum, et le moteur de la Cassette)
};

/** Interface commune. Chaque generateur produit deux canaux decorreles
    (gauche / droite) a un niveau nominal d'environ -12 dBFS RMS ;
    la largeur stereo et le niveau sont appliques par le processeur. */
class NoiseGenerator
{
public:
    virtual ~NoiseGenerator() = default;

    /** Hors fil audio. */
    virtual void prepare (double sampleRate) { fs = (float) sampleRate; densityScale = std::sqrt (fs / 44100.0f); }
    /** Remet l'etat a zero (graine fixe : rendu reproductible). */
    virtual void reset (uint32_t seed) noexcept = 0;
    /** Ajoute (ecrase) n echantillons dans l, r. Temps reel. */
    virtual void render (float* l, float* r, int n, const GenParams& p) noexcept = 0;
    /** Vrai si le signal est essentiellement mono (Hum) : la largeur ne
        doit alors pas compenser le niveau. */
    virtual bool isMostlyMono() const noexcept { return false; }

protected:
    float fs = 44100.0f;
    /** Un bruit blanc a variance fixe par echantillon a moins d'energie dans
        la bande audible quand fs monte. On le compense pour que la densite
        spectrale (et donc ce qu'on entend) soit la meme a 44.1 et a 192 kHz. */
    float densityScale = 1.0f;
};

//==============================================================================
/** Vinyle : crackle (petits clics de Poisson, stereo), pops occasionnels,
    souffle de surface module par la rotation (33 tours) et rumble grave. */
class VinylGenerator final : public NoiseGenerator
{
public:
    void prepare (double sampleRate) override;
    void reset (uint32_t seed) noexcept override;
    void render (float* l, float* r, int n, const GenParams& p) noexcept override;

private:
    void updateFilters (const GenParams& p) noexcept;
    Rng rng, hissRng[2], rumbleRng;
    ClickBank<12> crackle;
    ClickBank<3> pops;
    Svf crackleHp[2], crackleLp[2], popLp[2], popHp[2], hissBp[2], rumbleLp, rumbleHp;
    SlowRandom surfaceWander;
    double rotation = 0.0;
    float cachedTone = -1.0f;
};

/** Souffle de bande : bruit blanc mis en forme (bosse 3-8 kHz), legerement module. */
class TapeHissGenerator final : public NoiseGenerator
{
public:
    void reset (uint32_t seed) noexcept override;
    void render (float* l, float* r, int n, const GenParams& p) noexcept override;

private:
    Rng rng[2];
    Svf hp[2], peak[2], lp[2];
    SlowRandom mod[2];
    float cachedTexture = -1.0f;
};

/** Cassette : souffle plus sombre, modulation lente (pleurage du niveau)
    et petit bruit mecanique grave (moteur, galet presseur). */
class CassetteGenerator final : public NoiseGenerator
{
public:
    void reset (uint32_t seed) noexcept override;
    void render (float* l, float* r, int n, const GenParams& p) noexcept override;

private:
    Rng rng[2], mechRng;
    Svf hp[2], body[2], lp[2], mechBp, mechLp;
    SlowRandom slow, flutter[2];
    double capstan = 0.0, roller = 0.0;
    float cachedTone = -1.0f;
};

/** Ronflement secteur : fondamentale 50/60 Hz et harmoniques (recurrence de
    Tchebychev, pas un sinus par harmonique), buzz de redresseur, derive lente. */
class HumGenerator final : public NoiseGenerator
{
public:
    void reset (uint32_t seed) noexcept override;
    void render (float* l, float* r, int n, const GenParams& p) noexcept override;
    bool isMostlyMono() const noexcept override { return true; }

private:
    static constexpr int maxHarmonics = 24;
    Rng rng[2];
    SlowRandom drift, wander;
    Svf buzzHp[2], buzzLp[2];
    double phase = 0.0;
    float weights[maxHarmonics + 1] {};
};

/** Statique radio AM / ondes courtes : bruit en bande etroite, evanouissements,
    crepitements, et un sifflement d'heterodyne qui derive (avec l'age). */
class RadioGenerator final : public NoiseGenerator
{
public:
    void reset (uint32_t seed) noexcept override;
    void render (float* l, float* r, int n, const GenParams& p) noexcept override;

private:
    Rng rng[2], eventRng;
    Svf band1[2], band2[2], crackleBp[2];
    SlowRandom fading, burstiness, whistleDrift, centreDrift;
    ClickBank<6> crackles;
    double whistlePhase = 0.0;
    int filterCountdown = 0;
};

/** Vieux convertisseur : bruit faible quantifie sur peu de bits, echantillonne-bloque
    a cadence reduite (aliasing), et rares glitches numeriques. */
class DigitalGenerator final : public NoiseGenerator
{
public:
    void reset (uint32_t seed) noexcept override;
    void render (float* l, float* r, int n, const GenParams& p) noexcept override;

private:
    Rng rng[2], eventRng;
    Svf shape[2];
    float holdPhase = 0.0f, held[2] {};
    float glitchRemaining = 0.0f, glitchValue[2] {}, glitchHoldPhase = 0.0f;
    float cachedTexture = -1.0f;
};

/** Bruits classiques. Texture = brillance ; Age = instabilite lente du niveau. */
class ColouredGenerator final : public NoiseGenerator
{
public:
    enum class Colour { white, pink, brown };
    explicit ColouredGenerator (Colour c) : colour (c) {}

    void prepare (double sampleRate) override;
    void reset (uint32_t seed) noexcept override;
    void render (float* l, float* r, int n, const GenParams& p) noexcept override;

private:
    Colour colour;
    Rng rng[2];
    float pinkState[2][3] {};
    float pinkPole[3] {};
    OnePole brownLp[2], tilt[2];
    Svf dcHp[2];
    SlowRandom wobble;
    float cachedTexture = -1.0f;
};

} // namespace ccb::noise
