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
    haas.prepare (sr);
    hauteur.prepare (sr);
    tilt.prepare (sr);
    onTilt.prepare (sr, 10.0f, 1.0f);
    penteTilt.prepare (sr, 30.0f, 0.0f);
    mouilleHauteur.prepare (sr, 30.0f, 0.0f);
    pitchHz.prepare (sr, 30.0f, 0.0f);
    pitchDemi.prepare (sr, 30.0f, 0.0f);
    const ReglagesMaster r;
    onTs.prepare (sr, 10.0f, 0.0f);
    onComp.prepare (sr, 10.0f, 0.0f);
    onSat.prepare (sr, 10.0f, 0.0f);
    onClip.prepare (sr, 10.0f, 1.0f);
    onHaas.prepare (sr, 10.0f, 1.0f);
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
    haas.reset();
    hauteur.reset();
    tilt.reset();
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
        Mesures::garder (mesures->limEntree, gainEnDb (creteLim));
        Mesures::garder (mesures->limReduction, limiteur.lireReduction());
        Mesures::garder (mesures->sortie, gainEnDb (creteSortie));
    }
}

void Master::module (int m, float* g, float* d, int n, const ReglagesMaster& r, juce::AudioBuffer<float>& vue) noexcept
{
    switch (static_cast<Module> (m))
    {
        case Module::transient:
            for (int i = 0; i < n; ++i)
            {
                const float on = onTs.next (r.tsOn ? 1.0f : 0.0f);
                const float a = tsA.next (r.tsAttaque), mt = tsM.next (r.tsMaintien);
                if (on > 0.0f)
                {
                    const float k = shaper.gain (std::max (std::abs (g[i]), std::abs (d[i])), a, mt);
                    const float gk = 1.0f + on * (k - 1.0f);
                    g[i] *= gk;
                    d[i] *= gk;
                }
            }
            break;

        case Module::eq:
        {
            // EQ 4 bandes (CCB Rack) : coupe-bas, deux cloches, coupe-haut.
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
            break;
        }

        case Module::comp:
        {
            comp.regle (r.compSeuil, r.compRatio, r.compAttaque, r.compRelache, r.compGenou);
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
        {
            // Multibande CCB Rack, memes reglages que dans le rack : Amount, Style, Time, Input, Output.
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
            break;
        }

        case Module::sat:
        {
            float creteE = 0.0f, creteS = 0.0f;
            for (int i = 0; i < n; ++i)
            {
                const float on = onSat.next (r.satOn ? 1.0f : 0.0f);
                const float drive = satDrive.next (dbEnGain (r.satDrive));
                const float mx = satMix.next (r.satMix) * on;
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
            ccb::ReverbProcessor::Settings s;
            s.decay = std::clamp (r.revDuree, ccb::ReverbProcessor::minDecay, ccb::ReverbProcessor::maxDecay);
            s.size = r.revTaille;
            s.mix = r.revMix;
            s.predelayMs = std::clamp (r.revPredelai, 0.0f, 500.0f);
            s.width = std::clamp (r.revLargeur, 0.0f, 1.5f);
            s.dampingHz = std::clamp (r.revAmorti, 1000.0f, 20000.0f);
            s.bypass = ! r.revOn;
            reverb.setSettings (s);
            reverb.process (vue);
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
            if (std::abs (cible) < 1.0e-3f && std::abs (penteTilt.s.current()) < 1.0e-3f)
            {
                // Neutre : rien a faire, mais le passe-bas suit le signal pour repartir sans saut.
                for (int i = 0; i < n; ++i)
                {
                    float hg = g[i], hd = d[i];
                    tilt.traite (hg, hd, 0.0f);
                    onTilt.next (r.tiltOn ? 1.0f : 0.0f);
                }
                break;
            }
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

        case Module::hauteur:
        {
            // Neutre a 0 : le mouille retombe a zero, et un changement de mode passe par le sec.
            const bool actif = r.pitchOn && (r.pitchMode == 0 ? std::abs (r.pitchFreq) > 0.05f : std::abs (r.pitchDemi) > 0.005f);
            const float cible = actif && r.pitchMode == modeHauteur ? std::clamp (r.pitchMix, 0.0f, 1.0f) : 0.0f;
            for (int i = 0; i < n; ++i)
            {
                const float w = mouilleHauteur.next (cible);
                const float hz = pitchHz.next (std::clamp (r.pitchFreq, -500.0f, 500.0f));
                const float st = pitchDemi.next (std::clamp (r.pitchDemi, -12.0f, 12.0f));
                float hg = g[i], hd = d[i];
                hauteur.traite (hg, hd, modeHauteur, hz, st);
                g[i] += w * (hg - g[i]);
                d[i] += w * (hd - d[i]);
            }
            if (r.pitchMode != modeHauteur && mouilleHauteur.s.current() < 1.0e-4f)
            {
                modeHauteur = std::clamp (r.pitchMode, 0, 1);
                hauteur.reset();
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
} // namespace pf
