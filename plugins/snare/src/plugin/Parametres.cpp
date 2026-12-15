#include "plugin/Parametres.h"

namespace snare
{
namespace
{
using Layout = juce::AudioProcessorValueTreeState::ParameterLayout;
using Range = juce::NormalisableRange<float>;

juce::String fr (const char* s) { return juce::String::fromUTF8 (s); }

void ajouterFloat (Layout& l, const juce::String& id, const juce::String& nom, Range r, float defaut, const juce::String& unite = {})
{
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, nom, r, defaut,
                                                        juce::AudioParameterFloatAttributes().withLabel (unite)));
}

// Interrupteurs en liste a deux choix (docs/PIEGES.md : AudioParameterBool ne retrouve pas sa valeur brute).
void ajouterInter (Layout& l, const juce::String& id, const juce::String& nom, bool defaut)
{
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, nom,
                                                         juce::StringArray { fr ("Éteint"), fr ("Allumé") }, defaut ? 1 : 0));
}

void ajouterChoix (Layout& l, const juce::String& id, const juce::String& nom, const juce::StringArray& choix, int defaut)
{
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, nom, choix, defaut));
}

Range centree (float lo, float hi, float centre, float pas = 0.01f)
{
    Range r (lo, hi, pas);
    r.setSkewForCentre (centre);
    return r;
}

bool vrai (const std::atomic<float>* p) { return p != nullptr && p->load (std::memory_order_relaxed) > 0.5f; }
float val (const std::atomic<float>* p, float d = 0.0f) { return p != nullptr ? p->load (std::memory_order_relaxed) : d; }
} // namespace

juce::String prefixe (int layer)
{
    return layer == idxSynth ? juce::String ("syn_") : "l" + juce::String (layer + 1) + "_";
}

Layout creerLayout()
{
    Layout l;
    for (int k = 0; k < nbLayers; ++k)
    {
        const auto p = prefixe (k);
        const auto n = k == idxSynth ? juce::String ("SYNTH ") : "S" + juce::String (k + 1) + " ";
        ajouterInter (l, p + "on", n + "On", true);
        ajouterInter (l, p + "mute", n + "Mute", false);
        ajouterInter (l, p + "solo", n + "Solo", false);
        ajouterInter (l, p + "inv", n + fr ("Polarité"), false);
        ajouterInter (l, p + "key", n + "Keytrack", false);
        ajouterInter (l, p + "envp", n + fr ("Enveloppe de pitch"), true);
        if (k != idxSynth)
            ajouterChoix (l, p + "role", n + fr ("Rôle"), { "Libre", "Attaque", "Corps", "Queue" }, 0);
        ajouterFloat (l, p + "vol", n + "Volume", centree (-60.0f, 12.0f, -9.0f), 0.0f, "dB");
        ajouterFloat (l, p + "pan", n + "Pan", Range (-100.0f, 100.0f, 0.1f), 0.0f, "%");
        ajouterFloat (l, p + "pitch", n + "Pitch", Range (-24.0f, 24.0f, 0.01f), 0.0f, "st");
        ajouterFloat (l, p + "filtre", n + "Filtre", Range (-100.0f, 100.0f, 0.1f), 0.0f);
        ajouterFloat (l, p + "reso", n + fr ("Résonance"), Range (0.0f, 100.0f, 0.1f), 0.0f, "%");
        ajouterFloat (l, p + "sat", n + "Saturation", Range (0.0f, 100.0f, 0.1f), 0.0f, "%");
        ajouterFloat (l, p + "fin", n + fr ("Fondu d'entrée"), centree (0.0f, 200.0f, 20.0f), 0.0f, "ms");
        ajouterFloat (l, p + "fout", n + "Fondu de sortie", centree (0.0f, 1000.0f, 80.0f), 5.0f, "ms");
        ajouterFloat (l, p + "decal", n + fr ("Décalage"), centree (0.0f, 500.0f, 40.0f), 0.0f, "ms");
        ajouterFloat (l, p + "vvol", n + "Variation volume", Range (0.0f, 100.0f, 0.1f), 0.0f, "%");
        ajouterFloat (l, p + "vpitch", n + "Variation pitch", Range (0.0f, 100.0f, 0.1f), 0.0f, "%");
        ajouterFloat (l, p + "vfiltre", n + "Variation filtre", Range (0.0f, 100.0f, 0.1f), 0.0f, "%");
        ajouterFloat (l, p + "vdep", n + fr ("Variation départ"), Range (0.0f, 100.0f, 0.1f), 0.0f, "%");
    }
    ajouterFloat (l, "syn_harm", "SYNTH Harmoniques", Range (0.0f, 100.0f, 0.1f), 0.0f, "%");
    ajouterFloat (l, "syn_phase", "SYNTH Phase", Range (0.0f, 360.0f, 0.1f), 0.0f, fr ("°"));
    const float gains[] { 50.0f, 30.0f, 20.0f, 10.0f }, ratios[] { 2.0f, 3.0f, 4.0f, 5.0f }, decays[] { 60.0f, 40.0f, 30.0f, 20.0f };
    for (int h = 0; h < nbHarmoniques; ++h)
    {
        const auto p = "syn_h" + juce::String (h + 1);
        const auto n = "SYNTH H" + juce::String (h + 1) + " ";
        ajouterFloat (l, p + "g", n + "Gain", Range (0.0f, 100.0f, 0.1f), gains[h], "%");
        ajouterFloat (l, p + "r", n + "Ratio", centree (0.5f, 16.0f, 3.0f), ratios[h]);
        ajouterFloat (l, p + "d", n + "Decay", centree (1.0f, 500.0f, 60.0f), decays[h], "ms");
        ajouterFloat (l, p + "p", n + "Phase", Range (0.0f, 360.0f, 0.1f), 0.0f, fr ("°"));
    }

    ajouterInter (l, "prt_on", "Parts", false);
    ajouterFloat (l, "prt_f1", fr ("Frontière attaque / corps"), centree (1.0f, 100.0f, 20.0f), 15.0f, "ms");
    ajouterFloat (l, "prt_f2", fr ("Frontière corps / queue"), centree (5.0f, 500.0f, 90.0f), 90.0f, "ms");
    ajouterFloat (l, "prt_x1", fr ("Fondu attaque / corps"), centree (0.1f, 50.0f, 8.0f), 6.0f, "ms");
    ajouterFloat (l, "prt_x2", fr ("Fondu corps / queue"), centree (0.1f, 200.0f, 25.0f), 20.0f, "ms");
    ajouterChoix (l, "prt_a1", "Courbe attaque / corps", { "Auto", fr ("Réglée") }, 0);
    ajouterChoix (l, "prt_a2", "Courbe corps / queue", { "Auto", fr ("Réglée") }, 0);
    ajouterFloat (l, "prt_c1", fr ("Courbe réglée attaque / corps"), Range (0.0f, 100.0f, 0.1f), 50.0f, "%");
    ajouterFloat (l, "prt_c2", fr ("Courbe réglée corps / queue"), Range (0.0f, 100.0f, 0.1f), 50.0f, "%");

    ajouterFloat (l, "jeu_sens", fr ("Sensibilité vélocité"), Range (0.0f, 100.0f, 0.1f), 70.0f, "%");
    ajouterInter (l, "jeu_expr", fr ("Vélocité expressive"), false);
    ajouterFloat (l, "jeu_dose", "Dose expressive", Range (0.0f, 100.0f, 0.1f), 50.0f, "%");
    ajouterFloat (l, "jeu_var", "Micro-variations", Range (0.0f, 100.0f, 0.1f), 100.0f, "%");
    ajouterInter (l, "jeu_queues", "Queues", false);

    ajouterInter (l, "mst_tr_on", "Transient On", false);
    ajouterFloat (l, "mst_tr_att", "Transient Attaque", Range (-100.0f, 100.0f, 0.1f), 0.0f, "%");
    ajouterFloat (l, "mst_tr_sus", "Transient Sustain", Range (-100.0f, 100.0f, 0.1f), 0.0f, "%");
    ajouterInter (l, "mst_eq_on", "EQ On", false);
    ajouterFloat (l, "mst_eq_lc", "EQ Coupe-bas", centree (20.0f, 1000.0f, 120.0f, 0.1f), 20.0f, "Hz");
    ajouterFloat (l, "mst_eq_b1f", "EQ Grave Hz", centree (30.0f, 16000.0f, 700.0f, 0.1f), 200.0f, "Hz");
    ajouterFloat (l, "mst_eq_b1g", "EQ Grave dB", Range (-15.0f, 15.0f, 0.01f), 0.0f, "dB");
    ajouterFloat (l, "mst_eq_b2f", "EQ Aigu Hz", centree (30.0f, 16000.0f, 700.0f, 0.1f), 5000.0f, "Hz");
    ajouterFloat (l, "mst_eq_b2g", "EQ Aigu dB", Range (-15.0f, 15.0f, 0.01f), 0.0f, "dB");
    ajouterFloat (l, "mst_eq_hc", "EQ Coupe-haut", centree (1500.0f, 20000.0f, 8000.0f, 1.0f), 20000.0f, "Hz");
    ajouterInter (l, "mst_sat_on", "Saturation On", false);
    ajouterChoix (l, "mst_sat_mode", "Saturation Mode", { "Doux", "Lampe", "Diode", "Fuzz", "Repli" }, 1);
    ajouterFloat (l, "mst_sat_drive", "Saturation Drive", Range (0.0f, 100.0f, 0.1f), 30.0f, "%");
    ajouterFloat (l, "mst_sat_tone", "Saturation Ton", Range (-100.0f, 100.0f, 0.1f), 0.0f, "%");
    ajouterFloat (l, "mst_sat_mix", "Saturation Mix", Range (0.0f, 100.0f, 0.1f), 100.0f, "%");
    ajouterInter (l, "mst_cmp_on", "Compresseur On", false);
    ajouterChoix (l, "mst_cmp_mode", "Compresseur Mode", { "Opto", "VCA", "FET" }, 1);
    ajouterFloat (l, "mst_cmp_seuil", "Compresseur Seuil", Range (-40.0f, 0.0f, 0.01f), -18.0f, "dB");
    ajouterFloat (l, "mst_cmp_ratio", "Compresseur Ratio", centree (1.0f, 20.0f, 4.0f), 4.0f);
    ajouterFloat (l, "mst_cmp_att", "Compresseur Attaque", Range (0.0f, 100.0f, 0.1f), 60.0f, "%");
    ajouterFloat (l, "mst_cmp_rel", "Compresseur Release", Range (0.0f, 100.0f, 0.1f), 45.0f, "%");
    ajouterFloat (l, "mst_cmp_gain", "Compresseur Gain", Range (0.0f, 24.0f, 0.01f), 0.0f, "dB");
    ajouterFloat (l, "mst_cmp_mix", "Compresseur Mix", Range (0.0f, 100.0f, 0.1f), 100.0f, "%");
    ajouterInter (l, "mst_rev_on", "Reverb On", false);
    ajouterFloat (l, "mst_rev_decay", "Reverb Decay", centree (0.2f, 2.5f, 0.8f), 0.8f, "s");
    ajouterFloat (l, "mst_rev_size", "Reverb Taille", Range (0.0f, 100.0f, 0.1f), 40.0f, "%");
    ajouterFloat (l, "mst_rev_mix", "Reverb Mix", Range (0.0f, 100.0f, 0.1f), 15.0f, "%");
    ajouterFloat (l, "mst_rev_damp", "Reverb Amorti", centree (1000.0f, 20000.0f, 6000.0f, 1.0f), 7000.0f, "Hz");
    ajouterFloat (l, "mst_rev_pre", fr ("Reverb Pré-délai"), Range (0.0f, 50.0f, 0.1f), 5.0f, "ms");
    ajouterInter (l, "mst_clp_on", "Clipper On", false);
    ajouterFloat (l, "mst_clp_in", fr ("Clipper Entrée"), Range (0.0f, 24.0f, 0.01f), 0.0f, "dB");
    ajouterFloat (l, "mst_clp_plaf", "Clipper Plafond", Range (-12.0f, 0.0f, 0.01f), -1.0f, "dB");
    ajouterFloat (l, "mst_clp_douc", "Clipper Douceur", Range (0.0f, 100.0f, 0.1f), 30.0f, "%");
    ajouterFloat (l, "mst_out", "Volume de sortie", centree (-60.0f, 12.0f, -9.0f), 0.0f, "dB");
    return l;
}

void ParamsHote::attacher (juce::AudioProcessorValueTreeState& s)
{
    auto g = [&s] (const juce::String& id) { return s.getRawParameterValue (id); };
    for (int k = 0; k < nbLayers; ++k)
    {
        const auto p = prefixe (k);
        auto& x = l[k];
        x.on = g (p + "on");
        x.mute = g (p + "mute");
        x.solo = g (p + "solo");
        x.inv = g (p + "inv");
        x.key = g (p + "key");
        x.envp = g (p + "envp");
        x.role = k == idxSynth ? nullptr : g (p + "role");
        x.vol = g (p + "vol");
        x.pan = g (p + "pan");
        x.pitch = g (p + "pitch");
        x.filtre = g (p + "filtre");
        x.reso = g (p + "reso");
        x.sat = g (p + "sat");
        x.fin = g (p + "fin");
        x.fout = g (p + "fout");
        x.decal = g (p + "decal");
        x.vvol = g (p + "vvol");
        x.vpitch = g (p + "vpitch");
        x.vfiltre = g (p + "vfiltre");
        x.vdep = g (p + "vdep");
    }
    harm = g ("syn_harm");
    phase = g ("syn_phase");
    for (int h = 0; h < nbHarmoniques; ++h)
    {
        const auto p = "syn_h" + juce::String (h + 1);
        hg[h] = g (p + "g");
        hr[h] = g (p + "r");
        hd[h] = g (p + "d");
        hp[h] = g (p + "p");
    }
    prtOn = g ("prt_on");
    f1 = g ("prt_f1");
    f2 = g ("prt_f2");
    x1 = g ("prt_x1");
    x2 = g ("prt_x2");
    a1 = g ("prt_a1");
    a2 = g ("prt_a2");
    c1 = g ("prt_c1");
    c2 = g ("prt_c2");
    sens = g ("jeu_sens");
    expr = g ("jeu_expr");
    dose = g ("jeu_dose");
    var = g ("jeu_var");
    queues = g ("jeu_queues");
    m = { g ("mst_tr_on"), g ("mst_tr_att"), g ("mst_tr_sus"), g ("mst_eq_on"), g ("mst_eq_lc"), g ("mst_eq_b1f"),
          g ("mst_eq_b1g"), g ("mst_eq_b2f"), g ("mst_eq_b2g"), g ("mst_eq_hc"), g ("mst_sat_on"), g ("mst_sat_mode"),
          g ("mst_sat_drive"), g ("mst_sat_tone"), g ("mst_sat_mix"), g ("mst_cmp_on"), g ("mst_cmp_mode"),
          g ("mst_cmp_seuil"), g ("mst_cmp_ratio"), g ("mst_cmp_att"), g ("mst_cmp_rel"), g ("mst_cmp_gain"),
          g ("mst_cmp_mix"), g ("mst_rev_on"), g ("mst_rev_decay"), g ("mst_rev_size"), g ("mst_rev_mix"),
          g ("mst_rev_damp"), g ("mst_rev_pre"), g ("mst_clp_on"), g ("mst_clp_in"), g ("mst_clp_plaf"),
          g ("mst_clp_douc"), g ("mst_out") };
}

void ParamsHote::lire (Params& p) const noexcept
{
    for (int k = 0; k < nbLayers; ++k)
    {
        const auto& x = l[k];
        auto& o = p.l[k];
        o.on = vrai (x.on);
        o.mute = vrai (x.mute);
        o.solo = vrai (x.solo);
        o.inverse = vrai (x.inv);
        o.keytrack = vrai (x.key);
        o.envPitch = vrai (x.envp);
        o.role = x.role != nullptr ? static_cast<Role> (std::clamp (static_cast<int> (std::lround (val (x.role))), 0, 3)) : Role::libre;
        o.volDb = val (x.vol);
        o.pan = val (x.pan) * 0.01f;
        o.pitch = val (x.pitch);
        o.filtre = val (x.filtre) * 0.01f;
        o.reso = val (x.reso) * 0.01f;
        o.sat = val (x.sat) * 0.01f;
        o.fin = val (x.fin);
        o.fout = val (x.fout, 5.0f);
        o.decal = val (x.decal);
        o.varVol = val (x.vvol) * 0.01f;
        o.varPitch = val (x.vpitch) * 0.01f;
        o.varFiltre = val (x.vfiltre) * 0.01f;
        o.varDepart = val (x.vdep) * 0.01f;
    }
    auto& s = p.l[idxSynth];
    s.harm = val (harm) * 0.01f;
    s.phase = val (phase);
    for (int h = 0; h < nbHarmoniques; ++h)
    {
        s.hGain[h] = val (hg[h]) * 0.01f;
        s.hRatio[h] = val (hr[h], 2.0f);
        s.hDecay[h] = val (hd[h], 50.0f);
        s.hPhase[h] = val (hp[h]);
    }
    p.parts = vrai (prtOn);
    p.frontiere[0] = val (f1, 15.0f);
    p.frontiere[1] = val (f2, 90.0f);
    p.fondu[0] = val (x1, 6.0f);
    p.fondu[1] = val (x2, 20.0f);
    p.autoCourbe[0] = ! vrai (a1);
    p.autoCourbe[1] = ! vrai (a2);
    p.courbe[0] = val (c1) * 0.01f;
    p.courbe[1] = val (c2) * 0.01f;
    p.sensibilite = val (sens) * 0.01f;
    p.expressive = vrai (expr);
    p.doseExpressive = val (dose) * 0.01f;
    p.variation = val (var) * 0.01f;
    p.queues = vrai (queues);
}

void ParamsHote::lire (ReglagesMaster& r) const noexcept
{
    r.trOn = vrai (m.trOn);
    r.trAttaque = val (m.trAtt) * 0.01f;
    r.trSustain = val (m.trSus) * 0.01f;
    r.eqOn = vrai (m.eqOn);
    r.eqLc = val (m.eqLc, 20.0f);
    r.eqB1f = val (m.eqB1f, 200.0f);
    r.eqB1g = val (m.eqB1g);
    r.eqB2f = val (m.eqB2f, 5000.0f);
    r.eqB2g = val (m.eqB2g);
    r.eqHc = val (m.eqHc, 20000.0f);
    r.satOn = vrai (m.satOn);
    r.satMode = static_cast<int> (std::lround (val (m.satMode, 1.0f)));
    r.satDrive = val (m.satDrive) * 0.01f;
    r.satTone = val (m.satTone) * 0.01f;
    r.satMix = val (m.satMix, 100.0f) * 0.01f;
    r.cmpOn = vrai (m.cmpOn);
    r.cmpMode = static_cast<int> (std::lround (val (m.cmpMode, 1.0f)));
    r.cmpSeuil = val (m.cmpSeuil, -18.0f);
    r.cmpRatio = val (m.cmpRatio, 4.0f);
    r.cmpAtt = val (m.cmpAtt) * 0.01f;
    r.cmpRel = val (m.cmpRel) * 0.01f;
    r.cmpGain = val (m.cmpGain);
    r.cmpMix = val (m.cmpMix, 100.0f) * 0.01f;
    r.revOn = vrai (m.revOn);
    r.revDecay = val (m.revDecay, 0.8f);
    r.revSize = val (m.revSize) * 0.01f;
    r.revMix = val (m.revMix) * 0.01f;
    r.revDamp = val (m.revDamp, 7000.0f);
    r.revPre = val (m.revPre);
    r.clpOn = vrai (m.clpOn);
    r.clpIn = val (m.clpIn);
    r.clpPlafond = val (m.clpPlaf, -1.0f);
    r.clpDouceur = val (m.clpDouc) * 0.01f;
    r.sortieDb = val (m.out);
}
} // namespace snare
