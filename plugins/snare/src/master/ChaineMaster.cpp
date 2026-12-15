#include "master/ChaineMaster.h"

#include "dsp/CompProcessor.h"
#include "dsp/DistortionProcessor.h"
#include "dsp/EqProcessor.h"
#include "dsp/ReverbProcessor.h"

namespace snare
{
namespace
{
/** Clipper : antiderivee de la courbe (melange d'ecretage dur et de tanh selon la douceur). */
inline double logCosh (double a) noexcept
{
    const double x = std::abs (a);
    return x > 15.0 ? x - 0.6931471805599453 : std::log (std::cosh (x));
}

inline double courbe (double x, double c, double k) noexcept
{
    const double dur = std::clamp (x, -c, c);
    const double doux = c * std::tanh (x / c);
    return (1.0 - k) * dur + k * doux;
}

inline double primitive (double x, double c, double k) noexcept
{
    const double ax = std::abs (x);
    const double dur = ax <= c ? 0.5 * x * x : c * ax - 0.5 * c * c;
    const double doux = c * c * logCosh (x / c);
    return (1.0 - k) * dur + k * doux;
}

inline float clipADAA (double x, double& prec, double c, double k) noexcept
{
    const double d = x - prec;
    double y;
    if (std::abs (d) < 1.0e-6)
        y = courbe (0.5 * (x + prec), c, k);
    else
        y = (primitive (x, c, k) - primitive (prec, c, k)) / d;
    prec = x;
    return static_cast<float> (y);
}
} // namespace

ChaineMaster::ChaineMaster()
    : eq (std::make_unique<ccb::EqProcessor> ("mst_eq_")),
      sat (std::make_unique<ccb::DistortionProcessor>()),
      comp (std::make_unique<ccb::CompProcessor>()),
      rev (std::make_unique<ccb::ReverbProcessor>())
{
    // Modes sans latence des modules CCB : la latence reste nulle, modules allumes ou non.
    sat->setZeroLatency (true);
    comp->setZeroLatency (true);
}

ChaineMaster::~ChaineMaster() = default;

void ChaineMaster::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate > 1000.0 ? sampleRate : 48000.0;
    maxBloc = 256;
    juce::ignoreUnused (maxBlock);
    eq->prepare (sr, maxBloc);
    sat->prepare (sr, maxBloc);
    comp->prepare (sr, maxBloc);
    rev->prepare (sr, maxBloc);
    travail.setSize (2, maxBloc, false, true, false);
    for (auto& m : melange)
        m.reset (sr, 8.0f);
    rapide.reset (sr, 0.3f, 25.0f);
    lent.reset (sr, 12.0f, 25.0f);
    tenue.reset (sr, 1.0f, 120.0f);
    trGain.reset (sr, 1.0f);
    clpIn.reset (sr, 20.0f);
    clpPlaf.reset (sr, 20.0f);
    clpDouc.reset (sr, 20.0f);
    sortie.reset (sr, 20.0f);
    limRelache = static_cast<float> (std::exp (-1.0 / (0.08 * sr)));
    reset();
}

void ChaineMaster::reset()
{
    eq->reset();
    sat->reset();
    comp->reset();
    rev->reset();
    xPrec[0] = xPrec[1] = 0.0;
    limGain = 1.0f;
    for (bool& e : enService)
        e = false;
    rapide.reset (sr, 0.3f, 25.0f);
    lent.reset (sr, 12.0f, 25.0f);
    tenue.reset (sr, 1.0f, 120.0f);
}

void ChaineMaster::reglerModules (const ReglagesMaster& r) noexcept
{
    {
        ccb::EqProcessor::Settings s;
        s.on = true;
        s.lcHz = r.eqLc;
        s.b1Hz = r.eqB1f;
        s.b1Db = r.eqB1g;
        s.b2Hz = r.eqB2f;
        s.b2Db = r.eqB2g;
        s.hcHz = r.eqHc;
        eq->setSettings (s);
    }
    {
        ccb::DistortionProcessor::Settings s;
        s.mode = static_cast<ccb::DistortionProcessor::Mode> (std::clamp (r.satMode, 0, 4));
        s.drive = r.satDrive;
        s.tone = r.satTone;
        s.mix = r.satMix;
        s.oversampling = ccb::DistortionProcessor::Oversampling::x1;
        sat->setSettings (s);
    }
    {
        ccb::CompProcessor::Settings s;
        s.mode = static_cast<ccb::CompProcessor::Mode> (std::clamp (r.cmpMode, 0, 2));
        s.thresholdDb = r.cmpSeuil;
        s.ratio = r.cmpRatio;
        s.attack = r.cmpAtt;
        s.release = r.cmpRel;
        s.makeupDb = r.cmpGain;
        s.mix = r.cmpMix;
        comp->setSettings (s);
    }
    {
        ccb::ReverbProcessor::Settings s;
        s.decay = std::clamp (r.revDecay, 0.2f, 2.5f);
        s.size = r.revSize;
        s.mix = r.revMix;
        s.dampingHz = r.revDamp;
        s.predelayMs = std::clamp (r.revPre, 0.0f, 50.0f);
        s.erLevelDb = -9.0f;
        s.modDepth = 0.0f; // sans modulation : le coup exporte sonne comme le coup joue, quel que soit le moment
        s.focusLowHz = 150.0f;
        rev->setSettings (s);
    }
}

void ChaineMaster::caler (const ReglagesMaster& r) noexcept
{
    // reglages poses tout de suite (sans glissement depuis les valeurs d'usine des modules), memoires videes :
    // l'export et l'apercu, qui partent de zero, sonnent comme le coup joue
    reglerModules (r);
    eq->reset();
    sat->reset();
    comp->reset();
    rev->reset();
    const bool on[nbModules] { r.trOn, r.eqOn, r.satOn, r.cmpOn, r.revOn, r.clpOn };
    for (int i = 0; i < nbModules; ++i)
        melange[i].snap (on[i] ? 1.0f : 0.0f);
    clpIn.snap (r.clpIn);
    clpPlaf.snap (r.clpPlafond);
    clpDouc.snap (r.clpDouceur);
    sortie.snap (dbVersGainMaster (r.sortieDb));
    trGain.snap (1.0f);
}

float ChaineMaster::dbVersGainMaster (float db) noexcept { return droz::dbToGain (db, -59.9f); }

void ChaineMaster::traiter (float* L, float* R, int n, const ReglagesMaster& r) noexcept
{
    for (int pos = 0; pos < n;)
    {
        const int k = std::min (maxBloc, n - pos);
        bloc (L + pos, R + pos, k, r);
        pos += k;
    }
}

void ChaineMaster::bloc (float* L, float* R, int n, const ReglagesMaster& r) noexcept
{
    const bool on[nbModules] { r.trOn, r.eqOn, r.satOn, r.cmpOn, r.revOn, r.clpOn };
    for (int i = 0; i < nbModules; ++i)
        melange[i].setTarget (on[i] ? 1.0f : 0.0f);

    reglerModules (r);
    float* io[2] { L, R };
    auto actif = [&] (int i) { return on[i] || melange[i].current() > 0.0f; };

    // Module CCB avec fondu marche / arret : traite une copie, puis melange sec / traite.
    auto module = [&] (int i, auto&& traiterCopie, auto&& remettre) {
        if (! actif (i))
        {
            if (enService[i]) // vient de s'eteindre : on vide ses memoires une fois
                remettre();
            enService[i] = false;
            return;
        }
        enService[i] = true;
        for (int c = 0; c < 2; ++c)
            travail.copyFrom (c, 0, io[c], n);
        juce::AudioBuffer<float> vue (travail.getArrayOfWritePointers(), 2, n);
        traiterCopie (vue);
        auto& m = melange[i];
        for (int s = 0; s < n; ++s)
        {
            const float w = m.next();
            for (int c = 0; c < 2; ++c)
            {
                const float y = travail.getSample (c, s);
                io[c][s] += w * ((std::isfinite (y) ? y : 0.0f) - io[c][s]);
            }
        }
    };

    // 1. Transient shaper : attaque = ecart entre un suiveur rapide et un lent ; sustain = queue tenue.
    if (actif (mTr))
    {
        auto& m = melange[mTr];
        for (int s = 0; s < n; ++s)
        {
            const float x = 0.5f * (std::abs (L[s]) + std::abs (R[s]));
            const float fr = rapide.process (x), le = lent.process (x), te = tenue.process (x);
            const float dAtt = std::max (0.0f, droz::gainToDb (fr, -100.0f) - droz::gainToDb (le, -100.0f));
            const float dSus = std::max (0.0f, droz::gainToDb (te, -100.0f) - droz::gainToDb (fr, -100.0f));
            const float gdb = std::clamp (r.trAttaque * 0.8f * dAtt + r.trSustain * 0.6f * dSus, -18.0f, 18.0f);
            trGain.setTarget (droz::dbToGain (gdb, -100.0f));
            const float g = 1.0f + m.next() * (trGain.next() - 1.0f);
            L[s] *= g;
            R[s] *= g;
        }
    }
    else
        trGain.snap (1.0f);

    // 2. EQ 4 bandes
    module (
        mEq, [&] (juce::AudioBuffer<float>& b) {
            eq->process (b);
        },
        [&] { eq->reset(); });

    // 3. Saturation
    module (
        mSat, [&] (juce::AudioBuffer<float>& b) {
            sat->process (b);
        },
        [&] { sat->reset(); });

    // 4. Compresseur
    module (
        mCmp, [&] (juce::AudioBuffer<float>& b) {
            comp->process (b);
        },
        [&] { comp->reset(); });

    // 5. Reverb courte (reglages limites a une snare : decay 2,5 s au plus, pas de freeze)
    module (
        mRev, [&] (juce::AudioBuffer<float>& b) {
            rev->process (b);
        },
        [&] { rev->reset(); });

    // 6. Clipper (ADAA, sans latence)
    clpIn.setTarget (r.clpIn);
    clpPlaf.setTarget (r.clpPlafond);
    clpDouc.setTarget (r.clpDouceur);
    if (actif (mClp))
    {
        auto& m = melange[mClp];
        for (int s = 0; s < n; ++s)
        {
            const float gIn = droz::dbToGain (clpIn.next(), -100.0f);
            const double c = droz::dbToGain (clpPlaf.next(), -100.0f);
            const double k = std::clamp (clpDouc.next(), 0.0f, 1.0f);
            const float w = m.next();
            for (int ch = 0; ch < 2; ++ch)
            {
                const float x = io[ch][s];
                const float y = clipADAA (static_cast<double> (x) * gIn, xPrec[ch], c, k);
                io[ch][s] = x + w * (y - x);
            }
        }
    }
    else
        xPrec[0] = xPrec[1] = 0.0;

    // Volume de sortie, puis limiteur de securite (attaque immediate, relachement 80 ms) : rien de non fini ne sort.
    sortie.setTarget (dbVersGainMaster (r.sortieDb));
    float pire = 1.0f;
    for (int s = 0; s < n; ++s)
    {
        const float g = sortie.next();
        float l = L[s] * g, rr = R[s] * g;
        if (! std::isfinite (l) || ! std::isfinite (rr))
        {
            l = rr = 0.0f;
            limGain = 1.0f;
        }
        const float crete = std::max (std::abs (l), std::abs (rr));
        const float cible = crete > plafondSecurite ? plafondSecurite / crete : 1.0f;
        limGain = cible < limGain ? cible : cible + (limGain - cible) * limRelache;
        // en float, le retour au repos se bloque vers 1 - 1e-4 : on finit le trajet (memes coups, meme son)
        if (std::abs (limGain - cible) < 2.0e-4f)
            limGain = cible;
        pire = std::min (pire, limGain);
        L[s] = std::clamp (l * limGain, -plafondSecurite, plafondSecurite);
        R[s] = std::clamp (rr * limGain, -plafondSecurite, plafondSecurite);
    }
    reduction.store (-droz::gainToDb (pire, -60.0f), std::memory_order_relaxed);
}
} // namespace snare
