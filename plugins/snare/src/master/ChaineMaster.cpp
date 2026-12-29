#include "master/ChaineMaster.h"

#include "dsp/EqProcessor.h"
#include "dsp/MultibandProcessor.h"
#include "dsp/ReverbProcessor.h"

namespace snare
{
using namespace fx;

ChaineMaster::ChaineMaster()
    : eq (std::make_unique<ccb::EqProcessor> ("fx_eq_")),
      ott (std::make_unique<ccb::MultibandProcessor>()),
      reverb (std::make_unique<ccb::ReverbProcessor>()),
      eqRev (std::make_unique<ccb::EqProcessor> ("fx_reveq_"))
{
}

ChaineMaster::~ChaineMaster() = default;

void ChaineMaster::prepare (double sampleRate, int maxBlock)
{
    juce::ignoreUnused (maxBlock);
    sr = sampleRate > 1000.0 ? sampleRate : 48000.0;
    maxBloc = 256; // les briques CCB sont nourries par morceaux fixes : meme decoupe en direct et a l'export
    shaper.prepare (sr);
    comp.prepare (sr);
    eq->prepare (sr, maxBloc);
    ott->prepare (sr, maxBloc);
    reverb->prepare (sr, maxBloc);
    eqRev->prepare (sr, maxBloc);
    mouille.setSize (2, maxBloc, false, true, false);
    limiteur.prepare (sr);
    haas.prepare (sr);
    tilt.prepare (sr);
    const ReglagesMaster r;
    onRev.prepare (sr, 10.0f, 1.0f);
    mixRev.prepare (sr, 50.0f, r.revMix); // meme lissage que le Mix de la reverb CCB
    onTs.prepare (sr, 10.0f, 1.0f);
    onComp.prepare (sr, 10.0f, 1.0f);
    onSat.prepare (sr, 10.0f, 1.0f);
    onClip.prepare (sr, 10.0f, 1.0f);
    onHaas.prepare (sr, 10.0f, 1.0f);
    onTilt.prepare (sr, 10.0f, 1.0f);
    penteTilt.prepare (sr, 30.0f, 0.0f);
    tsA.prepare (sr, 30.0f, r.tsAttaque);
    tsM.prepare (sr, 30.0f, r.tsMaintien);
    compGain.prepare (sr, 30.0f, 1.0f);
    satDrive.prepare (sr, 30.0f, dbEnGain (r.satDrive));
    satMix.prepare (sr, 30.0f, r.satMix);
    clipEntree.prepare (sr, 30.0f, 1.0f);
    clipSeuil.prepare (sr, 30.0f, 1.0f);
    clipGenou.prepare (sr, 30.0f, r.clipGenou);
    entree.prepare (sr, 30.0f, 1.0f);
    seuilLim.prepare (sr, 30.0f, 1.0f);
    sortie.prepare (sr, 30.0f, 1.0f);
    plafond.prepare (sr, 30.0f, dbEnGain (r.limPlafond));
    reglerModules (r);
    reset();
}

void ChaineMaster::reset()
{
    shaper.reset();
    comp.reset();
    eq->reset();
    ott->reset();
    reverb->reset();
    eqRev->reset();
    mouille.clear();
    sat.reset();
    clipper.reset();
    haas.reset();
    tilt.reset();
    limiteur.reset();
}

void ChaineMaster::reglerModules (const ReglagesMaster& r) noexcept
{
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
        eq->setSettings (s);
    }
    {
        ccb::MultibandProcessor::Settings s;
        s.on = r.ottOn;
        s.amount = r.ottMix;
        s.style = r.ottProfondeur;
        s.time = r.ottTemps;
        s.inputDb = r.ottEntree;
        s.outputDb = r.ottSortie;
        ott->setSettings (s);
    }
    {
        ccb::ReverbProcessor::Settings s;
        s.decay = std::clamp (r.revDuree, ccb::ReverbProcessor::minDecay, 2.5f);
        s.size = r.revTaille;
        s.mix = 1.0f; // tout mouille : l'EQ de la reverb passe dessus, puis le melange sec / mouille est fait ici
        s.predelayMs = std::clamp (r.revPredelai, 0.0f, 200.0f);
        s.width = std::clamp (r.revLargeur, 0.0f, 1.5f);
        s.dampingHz = std::clamp (r.revAmorti, 1000.0f, 20000.0f);
        s.modDepth = 0.0f; // sans modulation : le coup exporte sonne comme le coup joue, quel que soit le moment
        s.bypass = false; // l'interrupteur est fait ici (fondu de 10 ms)
        reverb->setSettings (s);
    }
    {
        ccb::EqProcessor::Settings s;
        s.on = r.revEqOn;
        s.lcHz = r.revEqCoupeBas;
        s.b1Hz = r.revEqB1Freq;
        s.b1Db = r.revEqB1Gain;
        s.b1Q = r.revEqB1Q;
        s.b2Hz = r.revEqB2Freq;
        s.b2Db = r.revEqB2Gain;
        s.b2Q = r.revEqB2Q;
        s.hcHz = r.revEqCoupeHaut;
        s.lcSteep = r.revEqPenteBas;
        s.hcSteep = r.revEqPenteHaut;
        eqRev->setSettings (s);
    }
    comp.regle (r.compSeuil, r.compRatio, r.compAttaque, r.compRelache, r.compGenou);
}

void ChaineMaster::caler (const ReglagesMaster& r) noexcept
{
    // reglages poses tout de suite (sans glissement depuis les valeurs d'usine des modules), memoires videes
    reglerModules (r);
    reset();
    onTs.snap (r.tsOn ? 1.0f : 0.0f);
    onComp.snap (r.compOn ? 1.0f : 0.0f);
    onSat.snap (r.satOn ? 1.0f : 0.0f);
    onRev.snap (r.revOn ? 1.0f : 0.0f);
    mixRev.snap (r.revMix);
    reverbAReprendre = false;
    onClip.snap (r.clipOn ? 1.0f : 0.0f);
    onHaas.snap (r.haasOn ? 1.0f : 0.0f);
    onTilt.snap (r.tiltOn ? 1.0f : 0.0f);
    penteTilt.snap (std::clamp (r.tiltPente, -6.0f, 6.0f));
    tsA.snap (r.tsAttaque);
    tsM.snap (r.tsMaintien);
    compGain.snap (dbEnGain (r.compGain));
    satDrive.snap (dbEnGain (r.satDrive));
    satMix.snap (r.satMix);
    clipEntree.snap (dbEnGain (r.clipEntree));
    clipSeuil.snap (dbEnGain (std::min (0.0f, r.clipSeuil)));
    clipGenou.snap (r.clipGenou);
    entree.snap (dbEnGain (r.entreeDb));
    seuilLim.snap (r.limOn ? dbEnGain (-std::min (0.0f, r.limSeuil)) : 1.0f);
    sortie.snap (dbEnGain (r.sortieDb));
    plafond.snap (dbEnGain (std::min (0.0f, r.limPlafond)));
}

void ChaineMaster::traiter (float* L, float* R, int n, const ReglagesMaster& r) noexcept
{
    for (int pos = 0; pos < n;)
    {
        const int k = std::min (maxBloc, n - pos);
        bloc (L + pos, R + pos, k, r);
        pos += k;
    }
}

void ChaineMaster::bloc (float* g, float* d, int n, const ReglagesMaster& r) noexcept
{
    reglerModules (r);

    // Gain d'entree, toujours en tete.
    for (int i = 0; i < n; ++i)
    {
        const float k = entree.next (dbEnGain (r.entreeDb));
        g[i] *= k;
        d[i] *= k;
    }

    float* canaux[2] = { g, d };
    juce::AudioBuffer<float> vue (canaux, 2, n);

    // Modules dans l'ordre choisi (ordre invalide : ordre de depart).
    const Ordre ordre = ordreValide (r.ordre) ? r.ordre : ordreDefaut;
    for (int place = 0; place < nbModules; ++place)
        module (moduleA (ordre, place), g, d, n, r, vue);

    // Volume de sortie, limiteur (seuil puis plafond), securite.
    float creteLim = 0.0f, creteSortie = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float out = sortie.next (dbEnGain (r.sortieDb));
        float yg = g[i] * out;
        float yd = d[i] * out;
        if (! std::isfinite (yg) || ! std::isfinite (yd))
            yg = yd = 0.0f;

        // Seuil : on pousse le signal dans le limiteur (ce qui depasse le seuil est rattrape au plafond).
        creteLim = std::max ({ creteLim, std::abs (yg), std::abs (yd) });
        const float pousse = seuilLim.next (r.limOn ? dbEnGain (-std::min (0.0f, r.limSeuil)) : 1.0f);
        yg *= pousse;
        yd *= pousse;
        // Limiteur eteint : il reste une securite a 0 dBFS (anticipation gardee, latence constante).
        const float pl = plafond.next (r.limOn ? dbEnGain (std::min (0.0f, r.limPlafond)) : 1.0f);
        limiteur.traite (yg, yd, pl, true, 80.0f);

        // Securite : aucune valeur non finie, rien au-dessus de 0 dBFS.
        if (! std::isfinite (yg))
            yg = 0.0f;
        if (! std::isfinite (yd))
            yd = 0.0f;
        g[i] = std::clamp (yg, -1.0f, 1.0f);
        d[i] = std::clamp (yd, -1.0f, 1.0f);
        creteSortie = std::max ({ creteSortie, std::abs (g[i]), std::abs (d[i]) });
    }
    const float red = limiteur.lireReduction();
    reduction.store (red, std::memory_order_relaxed);
    if (mesures != nullptr)
    {
        Mesures::garder (mesures->limEntree, gainEnDb (creteLim));
        Mesures::garder (mesures->limReduction, red);
        Mesures::garder (mesures->sortie, gainEnDb (creteSortie));
    }
}

void ChaineMaster::module (int m, float* g, float* d, int n, const ReglagesMaster& r, juce::AudioBuffer<float>& vue) noexcept
{
    switch (static_cast<Module> (m))
    {
        case Module::transient:
            for (int i = 0; i < n; ++i)
            {
                const float on = onTs.next (r.tsOn ? 1.0f : 0.0f);
                const float a = tsA.next (r.tsAttaque), mt = tsM.next (r.tsMaintien);
                // le suiveur tourne toujours : rallumer le module ne fait pas de saut
                const float k = shaper.gain (std::max (std::abs (g[i]), std::abs (d[i])), a, mt);
                const float gk = 1.0f + on * (k - 1.0f);
                g[i] *= gk;
                d[i] *= gk;
            }
            break;

        case Module::eq:
            eq->process (vue);
            if (mesures != nullptr)
                mesures->spectre.push (vue);
            break;

        case Module::comp:
        {
            float crete = 0.0f;
            for (int i = 0; i < n; ++i)
            {
                crete = std::max ({ crete, std::abs (g[i]), std::abs (d[i]) });
                const float on = onComp.next (r.compOn ? 1.0f : 0.0f);
                const float mk = compGain.next (dbEnGain (r.compGain));
                const float k = comp.gain (std::max (std::abs (g[i]), std::abs (d[i]))) * mk;
                const float gk = 1.0f + on * (k - 1.0f);
                g[i] *= gk;
                d[i] *= gk;
            }
            if (mesures != nullptr)
            {
                Mesures::garder (mesures->compEntree, gainEnDb (crete));
                Mesures::garder (mesures->compReduction, r.compOn ? comp.reductionDb() : 0.0f);
            }
            break;
        }

        case Module::ott:
            ott->process (vue);
            if (mesures != nullptr)
                for (int b = 0; b < 3; ++b)
                    mesures->ottBandes[b].store (r.ottOn ? ott->getBandGainDb (b) : 0.0f, std::memory_order_relaxed);
            break;

        case Module::sat:
        {
            float creteE = 0.0f, creteS = 0.0f;
            for (int i = 0; i < n; ++i)
            {
                const float on = onSat.next (r.satOn ? 1.0f : 0.0f);
                const float drive = satDrive.next (dbEnGain (r.satDrive));
                // Snare : a 0 dB de drive la saturation est transparente (le mouille arrive sur les 6 premiers dB)
                const float mx = satMix.next (r.satMix) * on * std::clamp (gainEnDb (drive) / 6.0f, 0.0f, 1.0f);
                creteE = std::max ({ creteE, std::abs (g[i]), std::abs (d[i]) });
                // Petits signaux un peu remontes, cretes arrondies : le niveau percu reste voisin quand le drive monte.
                const float apres = std::pow (std::max (drive, 1.0f), -0.6f);
                const float yg = sat.traite (0, g[i] * drive) * apres;
                const float yd = sat.traite (1, d[i] * drive) * apres;
                g[i] += mx * (yg - g[i]);
                d[i] += mx * (yd - d[i]);
                creteS = std::max ({ creteS, std::abs (g[i]), std::abs (d[i]) });
            }
            if (mesures != nullptr)
            {
                Mesures::garder (mesures->satEntree, gainEnDb (creteE));
                Mesures::garder (mesures->satSortie, gainEnDb (creteS));
            }
            break;
        }

        case Module::reverb:
        {
            // eteinte (ou mix a 0) et fondu termine : rien a calculer (la memoire sera videe a la reprise)
            if ((! r.revOn && onRev.s.current() <= 0.0f) || (r.revMix <= 0.0f && mixRev.s.current() <= 0.0f))
            {
                reverbAReprendre = true;
                break;
            }
            if (reverbAReprendre)
            {
                reverb->reset();
                eqRev->reset();
                reverbAReprendre = false;
            }
            float* mg = mouille.getWritePointer (0);
            float* md = mouille.getWritePointer (1);
            std::copy (g, g + n, mg);
            std::copy (d, d + n, md);
            juce::AudioBuffer<float> vm (mouille.getArrayOfWritePointers(), 2, n);
            reverb->process (vm);
            eqRev->process (vm);
            for (int i = 0; i < n; ++i)
            {
                // meme loi que la reverb CCB : sec plein jusqu'a 50 %, mouille plein a partir de 50 %
                const float mx = mixRev.next (r.revMix);
                const float sec = std::min (1.0f, 2.0f * (1.0f - mx)), mou = std::min (1.0f, 2.0f * mx);
                const float on = onRev.next (r.revOn ? 1.0f : 0.0f);
                const float yg = g[i] * sec + mg[i] * mou, yd = d[i] * sec + md[i] * mou;
                g[i] += on * (yg - g[i]);
                d[i] += on * (yd - d[i]);
            }
            break;
        }

        case Module::haas:
            for (int i = 0; i < n; ++i)
            {
                const float on = onHaas.next (r.haasOn ? 1.0f : 0.0f);
                float hg = g[i], hd = d[i];
                haas.traite (hg, hd, r.haasRetard);
                g[i] += on * (hg - g[i]);
                d[i] += on * (hd - d[i]);
            }
            break;

        case Module::tilt:
        {
            const float cible = std::clamp (r.tiltPente, -6.0f, 6.0f);
            for (int i = 0; i < n; ++i)
            {
                const float on = onTilt.next (r.tiltOn ? 1.0f : 0.0f);
                const float p = penteTilt.next (cible);
                float hg = g[i], hd = d[i];
                tilt.traite (hg, hd, p);
                g[i] += on * (hg - g[i]);
                d[i] += on * (hd - d[i]);
            }
            break;
        }

        case Module::clipper:
        {
            float crete = 0.0f;
            for (int i = 0; i < n; ++i)
            {
                const float on = onClip.next (r.clipOn ? 1.0f : 0.0f);
                const float e = clipEntree.next (dbEnGain (r.clipEntree));
                const float t = clipSeuil.next (dbEnGain (std::min (0.0f, r.clipSeuil)));
                const float k = clipGenou.next (r.clipGenou);
                const float xg = g[i] * e, xd = d[i] * e;
                crete = std::max ({ crete, std::abs (xg), std::abs (xd) });
                const float cg = clipper.traite (0, xg / t, k) * t;
                const float cd = clipper.traite (1, xd / t, k) * t;
                g[i] += on * (cg - g[i]);
                d[i] += on * (cd - d[i]);
            }
            if (mesures != nullptr)
                Mesures::garder (mesures->clipEntree, gainEnDb (crete));
            break;
        }
    }
}
} // namespace snare
