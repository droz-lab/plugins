#include "Master.h"

#include <cmath>

namespace pf
{
Master::Master() = default;

void Master::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate > 0.0 ? sampleRate : 48000.0;
    maxBloc = std::max (16, maxBlock);
    shaper.prepare (sr);
    comp.prepare (sr);
    eq.prepare (sr, maxBloc);
    ott.prepare (sr, maxBloc);
    reverb.prepare (sr, maxBloc);
    limiteur.prepare (sr);
    const ReglagesMaster r;
    onTs.prepare (sr, 10.0f, 0.0f);
    onComp.prepare (sr, 10.0f, 0.0f);
    onSat.prepare (sr, 10.0f, 0.0f);
    onClip.prepare (sr, 10.0f, 1.0f);
    tsA.prepare (sr, 30.0f, r.tsAttaque);
    tsM.prepare (sr, 30.0f, r.tsMaintien);
    compGain.prepare (sr, 30.0f, 1.0f);
    satDrive.prepare (sr, 30.0f, dbEnGain (r.satDrive));
    satMix.prepare (sr, 30.0f, r.satMix);
    clipDrive.prepare (sr, 30.0f, 1.0f);
    clipDur.prepare (sr, 20.0f, 0.0f);
    seuilLim.prepare (sr, 30.0f, 1.0f);
    sortie.prepare (sr, 30.0f, 1.0f);
    plafond.prepare (sr, 30.0f, dbEnGain (r.limPlafond));
    reset();
}

void Master::reset()
{
    shaper.reset();
    comp.reset();
    eq.reset();
    ott.reset();
    reverb.reset();
    sat.reset();
    clipper.reset();
    limiteur.reset();
}

void Master::process (float* g, float* d, int n, const ReglagesMaster& r) noexcept
{
    if (n <= 0)
        return;
    // Les briques CCB traitent un bloc entier : on les nourrit par morceaux de maxBloc au plus.
    if (n > maxBloc)
    {
        for (int i = 0; i < n; i += maxBloc)
            process (g + i, d + i, std::min (maxBloc, n - i), r);
        return;
    }


    // 1. Transient shaper.
    comp.regle (r.compSeuil, r.compRatio, r.compAttaque, r.compRelache, r.compGenou);
    for (int i = 0; i < n; ++i)
    {
        const float on = onTs.next (r.tsOn ? 1.0f : 0.0f);
        const float a = tsA.next (r.tsAttaque), m = tsM.next (r.tsMaintien);
        if (on > 0.0f)
        {
            const float k = shaper.gain (std::max (std::abs (g[i]), std::abs (d[i])), a, m);
            const float gk = 1.0f + on * (k - 1.0f);
            g[i] *= gk;
            d[i] *= gk;
        }
    }

    float* canaux[2] = { g, d };
    juce::AudioBuffer<float> vue (canaux, 2, n);

    // 2. EQ 4 bandes (CCB Rack) : coupe-bas, deux cloches, coupe-haut.
    {
        ccb::EqProcessor::Settings s;
        s.on = r.eqOn;
        s.lcHz = r.eqCoupeBas;
        s.b1Hz = r.eqB1Freq;
        s.b1Db = r.eqB1Gain;
        s.b2Hz = r.eqB2Freq;
        s.b2Db = r.eqB2Gain;
        s.hcHz = r.eqCoupeHaut;
        s.b1Q = r.eqB1Q;
        s.b2Q = r.eqB2Q;
        s.lcSteep = r.eqPenteBas;
        s.hcSteep = r.eqPenteHaut;
        eq.setSettings (s);
        eq.process (vue);
        if (mesures != nullptr)
            mesures->spectre.push (vue);
    }

    // 3. Compresseur de bus.
    float creteComp = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        creteComp = std::max ({ creteComp, std::abs (g[i]), std::abs (d[i]) });
        const float on = onComp.next (r.compOn ? 1.0f : 0.0f);
        const float mk = compGain.next (dbEnGain (r.compGain));
        const float k = comp.gain (std::max (std::abs (g[i]), std::abs (d[i]))) * mk;
        const float gk = 1.0f + on * (k - 1.0f);
        g[i] *= gk;
        d[i] *= gk;
    }

    if (mesures != nullptr)
    {
        Mesures::garder (mesures->compEntree, gainEnDb (creteComp));
        Mesures::garder (mesures->compReduction, r.compOn ? comp.reductionDb() : 0.0f);
    }

    // 4. OTT (multibande CCB Rack), memes reglages que dans le rack : Amount, Style, Time, Input, Output.
    {
        ccb::MultibandProcessor::Settings s;
        s.on = r.ottOn;
        s.amount = r.ottMix;
        s.style = r.ottProfondeur;
        s.time = r.ottTemps;
        s.inputDb = r.ottEntree;
        s.outputDb = r.ottSortie;
        ott.setSettings (s);
        ott.process (vue);
        if (mesures != nullptr)
            for (int b = 0; b < 3; ++b)
                mesures->ottBandes[b].store (r.ottOn ? ott.getBandGainDb (b) : 0.0f, std::memory_order_relaxed);
    }

    // 5. Saturation.
    for (int i = 0; i < n; ++i)
    {
        const float on = onSat.next (r.satOn ? 1.0f : 0.0f);
        const float drive = satDrive.next (dbEnGain (r.satDrive));
        const float m = satMix.next (r.satMix) * on;
        // Petits signaux un peu remontes, cretes arrondies : le niveau percu reste voisin quand le drive monte.
        const float apres = std::pow (std::max (drive, 1.0f), -0.6f);
        const float yg = sat.traite (0, g[i] * drive) * apres;
        const float yd = sat.traite (1, d[i] * drive) * apres;
        g[i] += m * (yg - g[i]);
        d[i] += m * (yd - d[i]);
    }

    // 6. Reverb (CCB Rack).
    {
        ccb::ReverbProcessor::Settings s;
        s.decay = std::clamp (r.revDuree, ccb::ReverbProcessor::minDecay, ccb::ReverbProcessor::maxDecay);
        s.size = r.revTaille;
        s.mix = r.revMix;
        s.predelayMs = std::clamp (r.revPredelai, 0.0f, 500.0f);
        s.bypass = ! r.revOn;
        reverb.setSettings (s);
        reverb.process (vue);
    }

    // 7. Clipper (soft / hard, fondu entre les deux), volume de sortie, limiteur (seuil puis plafond), securite.
    float creteClip = 0.0f, creteLim = 0.0f, creteSortie = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float on = onClip.next (r.clipOn ? 1.0f : 0.0f);
        const float drive = clipDrive.next (dbEnGain (r.clipDrive));
        const float dur = clipDur.next (r.clipDur ? 1.0f : 0.0f);
        creteClip = std::max ({ creteClip, std::abs (g[i]) * drive, std::abs (d[i]) * drive });
        if (on > 0.0f)
        {
            const float sg0 = clipper.traite (0, g[i] * drive), sd0 = clipper.traite (1, d[i] * drive);
            const float hg = clipper.traiteDur (0, g[i] * drive), hd = clipper.traiteDur (1, d[i] * drive);
            const float cg = (sg0 + dur * (hg - sg0)) / drive;
            const float cd = (sd0 + dur * (hd - sd0)) / drive;
            g[i] += on * (cg - g[i]);
            d[i] += on * (cd - d[i]);
        }

        const float out = sortie.next (dbEnGain (r.sortieDb));
        float yg = g[i] * out;
        float yd = d[i] * out;

        // Seuil : on pousse le signal dans le limiteur (ce qui depasse le seuil est rattrape au plafond).
        creteLim = std::max ({ creteLim, std::abs (yg), std::abs (yd) });
        const float pousse = r.limOn ? seuilLim.next (dbEnGain (-std::min (0.0f, r.limSeuil))) : seuilLim.next (1.0f);
        yg *= pousse;
        yd *= pousse;
        const float pl = plafond.next (dbEnGain (std::min (0.0f, r.limPlafond)));
        limiteur.traite (yg, yd, pl, r.limOn, 80.0f);

        // Securite : aucune valeur non finie, rien au-dessus de 0 dBFS.
        if (! std::isfinite (yg)) yg = 0.0f;
        if (! std::isfinite (yd)) yd = 0.0f;
        g[i] = std::clamp (yg, -1.0f, 1.0f);
        d[i] = std::clamp (yd, -1.0f, 1.0f);
        creteSortie = std::max ({ creteSortie, std::abs (g[i]), std::abs (d[i]) });
    }
    if (mesures != nullptr)
    {
        Mesures::garder (mesures->clipEntree, gainEnDb (creteClip));
        Mesures::garder (mesures->limEntree, gainEnDb (creteLim));
        Mesures::garder (mesures->limReduction, limiteur.lireReduction());
        Mesures::garder (mesures->sortie, gainEnDb (creteSortie));
    }
}
} // namespace pf
