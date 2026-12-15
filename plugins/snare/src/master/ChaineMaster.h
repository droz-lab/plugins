// Droz Snare : chaine master, separee du moteur (elle depend de JUCE et des modules du CCB Rack).
// Ordre fixe : transient shaper, EQ 4 bandes, saturation, compresseur, reverb courte, clipper, volume, limiteur.
// Latence nulle dans tous les cas (modules CCB en mode sans latence, clipper en ADAA).
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <droz/dsp.h>

#include <atomic>
#include <memory>

namespace ccb
{
class EqProcessor;
class DistortionProcessor;
class CompProcessor;
class ReverbProcessor;
} // namespace ccb

namespace snare
{
struct ReglagesMaster
{
    bool trOn = false;
    float trAttaque = 0.0f, trSustain = 0.0f;                 // -1..1
    bool eqOn = false;
    float eqLc = 20.0f, eqB1f = 200.0f, eqB1g = 0.0f, eqB2f = 5000.0f, eqB2g = 0.0f, eqHc = 20000.0f;
    bool satOn = false;
    int satMode = 1;
    float satDrive = 0.3f, satTone = 0.0f, satMix = 1.0f;
    bool cmpOn = false;
    int cmpMode = 1;
    float cmpSeuil = -18.0f, cmpRatio = 4.0f, cmpAtt = 0.6f, cmpRel = 0.45f, cmpGain = 0.0f, cmpMix = 1.0f;
    bool revOn = false;
    float revDecay = 0.8f, revSize = 0.4f, revMix = 0.15f, revDamp = 7000.0f, revPre = 5.0f;
    bool clpOn = false;
    float clpIn = 0.0f, clpPlafond = -1.0f, clpDouceur = 0.3f;
    float sortieDb = 0.0f;
};

class ChaineMaster
{
public:
    ChaineMaster();
    ~ChaineMaster();

    void prepare (double sampleRate, int maxBlock);
    void reset();
    /** Traite L et R sur place. Jamais d'allocation. Sortie bornee et finie (limiteur de securite). */
    void traiter (float* L, float* R, int n, const ReglagesMaster& r) noexcept;
    /** Modules a leur etat cible sans fondu (debut d'un rendu hors ligne). */
    void caler (const ReglagesMaster& r) noexcept;

    float reductionDb() const noexcept { return reduction.load (std::memory_order_relaxed); }
    static constexpr float plafondSecurite = 0.966f; // -0,3 dBFS

private:
    void bloc (float* L, float* R, int n, const ReglagesMaster& r) noexcept;
    void reglerModules (const ReglagesMaster& r) noexcept;
    static float dbVersGainMaster (float db) noexcept;

    double sr = 48000.0;
    int maxBloc = 256;
    std::unique_ptr<ccb::EqProcessor> eq;
    std::unique_ptr<ccb::DistortionProcessor> sat;
    std::unique_ptr<ccb::CompProcessor> comp;
    std::unique_ptr<ccb::ReverbProcessor> rev;
    juce::AudioBuffer<float> travail;

    // fondu marche / arret de chaque module (pas de clic)
    enum { mTr, mEq, mSat, mCmp, mRev, mClp, nbModules };
    droz::Smoother melange[nbModules];
    bool enService[nbModules] {};

    // transient shaper
    droz::EnvelopeFollower rapide, lent, tenue;
    droz::Smoother trGain;
    // clipper ADAA
    double xPrec[2] {};
    droz::Smoother clpIn, clpPlaf, clpDouc;
    // sortie et limiteur
    droz::Smoother sortie;
    float limGain = 1.0f, limRelache = 0.999f;
    std::atomic<float> reduction { 0.0f };
};
} // namespace snare
