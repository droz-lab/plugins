// Chaine master de Patafill, ordre fixe :
// transient shaper -> EQ 4 bandes (CCB Rack) -> compresseur de bus -> OTT (multibande CCB Rack) -> saturation
// -> reverb (CCB Rack) -> soft clipper -> melange sec / traite -> volume de sortie -> limiteur -> securite.
// Les reglages continus sont lisses ; chaque module s'allume et s'eteint par un fondu.
#pragma once

#include "Dynamique.h"

#include <dsp/EqProcessor.h>
#include <dsp/MultibandProcessor.h>
#include <dsp/ReverbProcessor.h>

#include <droz/dsp.h>

#include <juce_audio_basics/juce_audio_basics.h>

namespace pf
{
struct ReglagesMaster
{
    bool tsOn = false;
    float tsAttaque = 0.3f, tsMaintien = 0.0f;
    bool eqOn = false;
    float eqCoupeBas = 20.0f, eqB1Freq = 120.0f, eqB1Gain = 0.0f, eqB2Freq = 4000.0f, eqB2Gain = 0.0f, eqCoupeHaut = 20000.0f;
    bool compOn = false;
    float compSeuil = -18.0f, compRatio = 4.0f, compAttaque = 10.0f, compRelache = 120.0f, compGain = 0.0f;
    bool ottOn = false;
    float ottMix = 0.4f, ottProfondeur = 0.8f;
    bool satOn = false;
    float satDrive = 6.0f, satMix = 1.0f;
    bool revOn = false;
    float revDuree = 1.6f, revTaille = 0.5f, revMix = 0.2f;
    bool clipOn = true;
    float clipDrive = 0.0f;
    bool limOn = true;
    float limPlafond = -0.3f;
    float mix = 1.0f;
    float sortieDb = 0.0f;
};

class Master
{
public:
    Master();

    void prepare (double sampleRate, int maxBlock);
    void reset();
    /** Traite g et d (n echantillons) en place. */
    void process (float* g, float* d, int n, const ReglagesMaster& r) noexcept;
    int latence() const noexcept { return limiteur.latence(); }

    float reductionComp() const noexcept { return comp.reductionDb(); }
    float lireReductionLimiteur() noexcept { return limiteur.lireReduction(); }

private:
    struct Lisse
    {
        droz::Smoother s;
        void prepare (double sr, float ms, float v) { s.reset (sr, ms); s.snap (v); }
        float next (float cible) noexcept { s.setTarget (cible); return s.next(); }
    };

    double sr = 48000.0;
    int maxBloc = 512;
    juce::AudioBuffer<float> sec, travail;

    TransientShaper shaper;
    ccb::EqProcessor eq { "eq_" };
    Compresseur comp;
    ccb::MultibandProcessor ott;
    Saturation sat;
    ccb::ReverbProcessor reverb;
    Clipper clipper;
    Limiteur limiteur;

    Lisse onTs, onComp, onSat, onClip, tsA, tsM, compGain, satDrive, satMix, clipDrive, mix, sortie, plafond;
};
} // namespace pf
