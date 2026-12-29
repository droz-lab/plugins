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
enum F : int { entree, tsOn, tsAttaque, tsMaintien, eqOn, eqCoupeBas, eqB1Freq, eqB1Gain, eqB2Freq, eqB2Gain, eqCoupeHaut, eqB1Q, eqB2Q, eqPenteBas, eqPenteHaut, compOn, compSeuil, compRatio, compAttaque, compRelache, compGain, compGenou, ottOn, ottMix, ottProfondeur, ottTemps, ottEntree, ottSortie, satOn, satDrive, satMix, revOn, revDuree, revTaille, revMix, revPredelai, revLargeur, revAmorti, haasOn, haasRetard, clipOn, clipEntree, clipSeuil, clipGenou, tiltOn, tiltPente, limOn, limPlafond, limSeuil, sortie, revEqOn, revEqCoupeBas, revEqB1Freq, revEqB1Gain, revEqB1Q, revEqB2Freq, revEqB2Gain, revEqB2Q, revEqCoupeHaut, revEqPenteBas, revEqPenteHaut, nbFxF };
const char* const idsFx[] { ids::entree, ids::tsOn, ids::tsAttaque, ids::tsMaintien, ids::eqOn, ids::eqCoupeBas, ids::eqB1Freq, ids::eqB1Gain, ids::eqB2Freq, ids::eqB2Gain, ids::eqCoupeHaut, ids::eqB1Q, ids::eqB2Q, ids::eqPenteBas, ids::eqPenteHaut, ids::compOn, ids::compSeuil, ids::compRatio, ids::compAttaque, ids::compRelache, ids::compGain, ids::compGenou, ids::ottOn, ids::ottMix, ids::ottProfondeur, ids::ottTemps, ids::ottEntree, ids::ottSortie, ids::satOn, ids::satDrive, ids::satMix, ids::revOn, ids::revDuree, ids::revTaille, ids::revMix, ids::revPredelai, ids::revLargeur, ids::revAmorti, ids::haasOn, ids::haasRetard, ids::clipOn, ids::clipEntree, ids::clipSeuil, ids::clipGenou, ids::tiltOn, ids::tiltPente, ids::limOn, ids::limPlafond, ids::limSeuil, ids::sortie, ids::revEqOn, ids::revEqCoupeBas, ids::revEqB1Freq, ids::revEqB1Gain, ids::revEqB1Q, ids::revEqB2Freq, ids::revEqB2Gain, ids::revEqB2Q, ids::revEqCoupeHaut, ids::revEqPenteBas, ids::revEqPenteHaut };
static_assert (nbFxF == ParamsHote::nbFx);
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
        ajouterInter (l, p + "mute", n + "Mute", k == idxSynth); // SYNTH : coupe au depart
        ajouterInter (l, p + "solo", n + "Solo", false);
        ajouterInter (l, p + "inv", n + fr ("Polarité"), false);
        ajouterInter (l, p + "key", n + "Keytrack", false);
        ajouterInter (l, p + "envp", n + fr ("Enveloppe de pitch"), true);
        if (k != idxSynth)
            ajouterChoix (l, p + "role", n + fr ("Rôle"), { "Libre", "Attaque", "Corps", "Queue" }, 0);
        ajouterFloat (l, p + "vol", n + "Volume", centree (-60.0f, 12.0f, -9.0f), 0.0f, "dB");
        if (k != idxSynth) // SYNTH : mono, au centre
            ajouterFloat (l, p + "pan", n + "Pan", Range (-100.0f, 100.0f, 0.1f), 0.0f, "%");
        ajouterFloat (l, p + "pitch", n + "Pitch", Range (-24.0f, 24.0f, 0.01f), 0.0f, "st");
        ajouterFloat (l, p + "filtre", n + "Filtre", Range (-100.0f, 100.0f, 0.1f), 0.0f);
        ajouterFloat (l, p + "reso", n + fr ("Résonance"), Range (0.0f, 100.0f, 0.1f), 0.0f, "%");
        ajouterFloat (l, p + "sat", n + "Saturation", Range (0.0f, 100.0f, 0.1f), 0.0f, "%");
        // 0.2.0
        ajouterFloat (l, p + "haas", n + "Haas", Range (-haasMaxMs, haasMaxMs, 0.01f), 0.0f, "ms");
        if (k != idxSynth) // SYNTH est mono : pas de stereo a doser
            ajouterFloat (l, p + "width", n + "Width", Range (0.0f, 200.0f, 0.1f), 100.0f, "%");
        ajouterFloat (l, p + "fin", n + fr ("Fondu d'entrée"), centree (0.0f, 200.0f, 20.0f), 0.0f, "ms");
        ajouterFloat (l, p + "fout", n + "Fondu de sortie", centree (0.0f, 1000.0f, 80.0f), 5.0f, "ms");
        ajouterFloat (l, p + "decal", n + fr ("Décalage"), centree (0.0f, 500.0f, 40.0f), 0.0f, "ms");
        ajouterFloat (l, p + "cin", n + fr ("Courbe du fondu d'entrée"), Range (-100.0f, 100.0f, 0.1f), 0.0f, "%");
        ajouterFloat (l, p + "cout", n + "Courbe du fondu de sortie", Range (-100.0f, 100.0f, 0.1f), 0.0f, "%");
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
    ajouterFloat (l, ids::pitchMaster, "Pitch master", Range (-24.0f, 24.0f, 0.01f), 0.0f, "st");
    ajouterInter (l, ids::masterEnvOn, "Master env", true);

    // Onglet FX : memes plages et memes valeurs de depart que Patafill (tout allume, tout neutre).
    auto pourcent = [&l] (const char* id, const char* nom, float defaut, float mini = 0.0f) {
        ajouterFloat (l, id, fr (nom), Range (mini, 100.0f, 0.1f), defaut, "%");
    };
    auto reel = [&l] (const char* id, const char* nom, float lo, float hi, float defaut, const char* unite, float centre = 0.0f) {
        Range r (lo, hi, 0.01f);
        if (centre > 0.0f)
            r.setSkewForCentre (centre);
        ajouterFloat (l, id, fr (nom), r, defaut, unite);
    };
    auto inter = [&l] (const char* id, const char* nom, bool defaut = true) { ajouterInter (l, id, fr (nom), defaut); };
    reel (ids::entree, "FX Entrée", -24.0f, 24.0f, 0.0f, "dB");
    inter (ids::tsOn, "FX Transient On");
    reel (ids::tsAttaque, "FX Transient Attaque", -100.0f, 100.0f, 0.0f, "%");
    reel (ids::tsMaintien, "FX Transient Maintien", -100.0f, 100.0f, 0.0f, "%");
    inter (ids::eqOn, "FX EQ On");
    reel (ids::eqCoupeBas, "FX EQ Coupe-bas", 20.0f, 20000.0f, 20.0f, "Hz", 632.0f);
    reel (ids::eqB1Freq, "FX EQ Bande 1 Fréquence", 20.0f, 20000.0f, 200.0f, "Hz", 632.0f);
    reel (ids::eqB1Gain, "FX EQ Bande 1 Gain", -15.0f, 15.0f, 0.0f, "dB");
    reel (ids::eqB2Freq, "FX EQ Bande 2 Fréquence", 20.0f, 20000.0f, 5000.0f, "Hz", 632.0f);
    reel (ids::eqB2Gain, "FX EQ Bande 2 Gain", -15.0f, 15.0f, 0.0f, "dB");
    reel (ids::eqCoupeHaut, "FX EQ Coupe-haut", 20.0f, 20000.0f, 20000.0f, "Hz", 632.0f);
    reel (ids::eqB1Q, "FX EQ Bande 1 Q", 0.3f, 6.0f, 0.8f, "", 1.3f);
    reel (ids::eqB2Q, "FX EQ Bande 2 Q", 0.3f, 6.0f, 0.8f, "", 1.3f);
    ajouterChoix (l, ids::eqPenteBas, fr ("FX EQ Pente coupe-bas"), { "12 dB/oct", "24 dB/oct" }, 0);
    ajouterChoix (l, ids::eqPenteHaut, fr ("FX EQ Pente coupe-haut"), { "12 dB/oct", "24 dB/oct" }, 0);
    inter (ids::compOn, "FX Comp On");
    reel (ids::compSeuil, "FX Comp Seuil", -60.0f, 0.0f, -18.0f, "dB");
    reel (ids::compRatio, "FX Comp Ratio", 1.0f, 30.0f, 1.0f, ":1", 4.0f);
    reel (ids::compAttaque, "FX Comp Attaque", 0.05f, 300.0f, 10.0f, "ms", 10.0f);
    reel (ids::compRelache, "FX Comp Relâche", 5.0f, 3000.0f, 120.0f, "ms", 150.0f);
    reel (ids::compGain, "FX Comp Gain", 0.0f, 30.0f, 0.0f, "dB");
    reel (ids::compGenou, "FX Comp Genou", 0.0f, 24.0f, 6.0f, "dB");
    inter (ids::ottOn, "FX OTT On", false); // meme a 0 % le multibande dephase un peu : eteint au depart
    pourcent (ids::ottMix, "FX OTT Amount", 0.0f);
    pourcent (ids::ottProfondeur, "FX OTT Style", 80.0f);
    pourcent (ids::ottTemps, "FX OTT Temps", 30.0f);
    reel (ids::ottEntree, "FX OTT Entrée", -24.0f, 24.0f, 0.0f, "dB");
    reel (ids::ottSortie, "FX OTT Sortie", -24.0f, 24.0f, 0.0f, "dB");
    inter (ids::satOn, "FX Saturation On");
    reel (ids::satDrive, "FX Saturation Drive", 0.0f, 30.0f, 0.0f, "dB");
    pourcent (ids::satMix, "FX Saturation Mix", 50.0f);
    inter (ids::revOn, "FX Reverb On");
    reel (ids::revDuree, "FX Reverb Durée", 0.2f, 2.5f, 0.6f, "s", 0.8f);
    pourcent (ids::revTaille, "FX Reverb Taille", 50.0f);
    pourcent (ids::revMix, "FX Reverb Mix", 0.0f);
    reel (ids::revPredelai, "FX Reverb Prédélai", 0.0f, 200.0f, 10.0f, "ms", 40.0f);
    reel (ids::revLargeur, "FX Reverb Largeur", 0.0f, 150.0f, 100.0f, "%");
    reel (ids::revAmorti, "FX Reverb Amorti", 1000.0f, 20000.0f, 6500.0f, "Hz", 5000.0f);
    inter (ids::haasOn, "FX Haas On");
    reel (ids::haasRetard, "FX Haas Retard", -20.0f, 20.0f, 0.0f, "ms");
    inter (ids::clipOn, "FX Clipper On", false); // a 0 dB il rogne deja ce qui depasse : eteint au depart
    reel (ids::clipEntree, "FX Clipper Entrée", 0.0f, 24.0f, 0.0f, "dB");
    reel (ids::clipSeuil, "FX Clipper Seuil", -24.0f, 0.0f, 0.0f, "dB");
    pourcent (ids::clipGenou, "FX Clipper Genou", 0.0f);
    inter (ids::tiltOn, "FX Tilt On");
    reel (ids::tiltPente, "FX Tilt", -6.0f, 6.0f, 0.0f, "dB");
    inter (ids::limOn, "FX Limiteur On");
    reel (ids::limPlafond, "FX Limiteur Plafond", -12.0f, 0.0f, -0.3f, "dB");
    reel (ids::limSeuil, "FX Limiteur Seuil", -24.0f, 0.0f, 0.0f, "dB");
    reel (ids::sortie, "FX Sortie", -24.0f, 12.0f, 0.0f, "dB");
    inter (ids::revEqOn, "FX Reverb EQ On");
    reel (ids::revEqCoupeBas, "FX Reverb EQ Coupe-bas", 20.0f, 20000.0f, 20.0f, "Hz", 632.0f);
    reel (ids::revEqB1Freq, "FX Reverb EQ Bande 1 Fréquence", 20.0f, 20000.0f, 400.0f, "Hz", 632.0f);
    reel (ids::revEqB1Gain, "FX Reverb EQ Bande 1 Gain", -15.0f, 15.0f, 0.0f, "dB");
    reel (ids::revEqB1Q, "FX Reverb EQ Bande 1 Q", 0.3f, 6.0f, 0.8f, "", 1.3f);
    reel (ids::revEqB2Freq, "FX Reverb EQ Bande 2 Fréquence", 20.0f, 20000.0f, 4000.0f, "Hz", 632.0f);
    reel (ids::revEqB2Gain, "FX Reverb EQ Bande 2 Gain", -15.0f, 15.0f, 0.0f, "dB");
    reel (ids::revEqB2Q, "FX Reverb EQ Bande 2 Q", 0.3f, 6.0f, 0.8f, "", 1.3f);
    reel (ids::revEqCoupeHaut, "FX Reverb EQ Coupe-haut", 20.0f, 20000.0f, 20000.0f, "Hz", 632.0f);
    ajouterChoix (l, ids::revEqPenteBas, fr ("FX Reverb EQ Pente coupe-bas"), { "12 dB/oct", "24 dB/oct" }, 0);
    ajouterChoix (l, ids::revEqPenteHaut, fr ("FX Reverb EQ Pente coupe-haut"), { "12 dB/oct", "24 dB/oct" }, 0);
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
        x.cin = g (p + "cin");
        x.cout = g (p + "cout");
        x.vvol = g (p + "vvol");
        x.vpitch = g (p + "vpitch");
        x.vfiltre = g (p + "vfiltre");
        x.vdep = g (p + "vdep");
        x.haas = g (p + "haas");
        x.width = k == idxSynth ? nullptr : g (p + "width");
    }
    pitchMaster = g (ids::pitchMaster);
    menvOn = g (ids::masterEnvOn);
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
    for (int i = 0; i < nbFx; ++i)
        fx[i] = g (idsFx[i]);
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
        o.courbeIn = val (x.cin) * 0.01f;
        o.courbeOut = val (x.cout) * 0.01f;
        o.varVol = val (x.vvol) * 0.01f;
        o.varPitch = val (x.vpitch) * 0.01f;
        o.varFiltre = val (x.vfiltre) * 0.01f;
        o.varDepart = val (x.vdep) * 0.01f;
        o.haasMs = val (x.haas);
        o.largeur = val (x.width, 100.0f) * 0.01f;
    }
    p.pitchMaster = val (pitchMaster);
    p.masterEnvOn = menvOn == nullptr || vrai (menvOn);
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
    const ReglagesMaster defaut;
    r.entreeDb = val (fx[F::entree], defaut.entreeDb);
    r.tsOn = vrai (fx[F::tsOn]);
    r.tsAttaque = val (fx[F::tsAttaque], defaut.tsAttaque * 100.0f) * 0.01f;
    r.tsMaintien = val (fx[F::tsMaintien], defaut.tsMaintien * 100.0f) * 0.01f;
    r.eqOn = vrai (fx[F::eqOn]);
    r.eqCoupeBas = val (fx[F::eqCoupeBas], defaut.eqCoupeBas);
    r.eqB1Freq = val (fx[F::eqB1Freq], defaut.eqB1Freq);
    r.eqB1Gain = val (fx[F::eqB1Gain], defaut.eqB1Gain);
    r.eqB2Freq = val (fx[F::eqB2Freq], defaut.eqB2Freq);
    r.eqB2Gain = val (fx[F::eqB2Gain], defaut.eqB2Gain);
    r.eqCoupeHaut = val (fx[F::eqCoupeHaut], defaut.eqCoupeHaut);
    r.eqB1Q = val (fx[F::eqB1Q], defaut.eqB1Q);
    r.eqB2Q = val (fx[F::eqB2Q], defaut.eqB2Q);
    r.eqPenteBas = vrai (fx[F::eqPenteBas]);
    r.eqPenteHaut = vrai (fx[F::eqPenteHaut]);
    r.compOn = vrai (fx[F::compOn]);
    r.compSeuil = val (fx[F::compSeuil], defaut.compSeuil);
    r.compRatio = val (fx[F::compRatio], defaut.compRatio);
    r.compAttaque = val (fx[F::compAttaque], defaut.compAttaque);
    r.compRelache = val (fx[F::compRelache], defaut.compRelache);
    r.compGain = val (fx[F::compGain], defaut.compGain);
    r.compGenou = val (fx[F::compGenou], defaut.compGenou);
    r.ottOn = vrai (fx[F::ottOn]);
    r.ottMix = val (fx[F::ottMix], defaut.ottMix * 100.0f) * 0.01f;
    r.ottProfondeur = val (fx[F::ottProfondeur], defaut.ottProfondeur * 100.0f) * 0.01f;
    r.ottTemps = val (fx[F::ottTemps], defaut.ottTemps * 100.0f) * 0.01f;
    r.ottEntree = val (fx[F::ottEntree], defaut.ottEntree);
    r.ottSortie = val (fx[F::ottSortie], defaut.ottSortie);
    r.satOn = vrai (fx[F::satOn]);
    r.satDrive = val (fx[F::satDrive], defaut.satDrive);
    r.satMix = val (fx[F::satMix], defaut.satMix * 100.0f) * 0.01f;
    r.revOn = vrai (fx[F::revOn]);
    r.revDuree = val (fx[F::revDuree], defaut.revDuree);
    r.revTaille = val (fx[F::revTaille], defaut.revTaille * 100.0f) * 0.01f;
    r.revMix = val (fx[F::revMix], defaut.revMix * 100.0f) * 0.01f;
    r.revPredelai = val (fx[F::revPredelai], defaut.revPredelai);
    r.revLargeur = val (fx[F::revLargeur], defaut.revLargeur * 100.0f) * 0.01f;
    r.revAmorti = val (fx[F::revAmorti], defaut.revAmorti);
    r.haasOn = vrai (fx[F::haasOn]);
    r.haasRetard = val (fx[F::haasRetard], defaut.haasRetard);
    r.clipOn = vrai (fx[F::clipOn]);
    r.clipEntree = val (fx[F::clipEntree], defaut.clipEntree);
    r.clipSeuil = val (fx[F::clipSeuil], defaut.clipSeuil);
    r.clipGenou = val (fx[F::clipGenou], defaut.clipGenou * 100.0f) * 0.01f;
    r.tiltOn = vrai (fx[F::tiltOn]);
    r.tiltPente = val (fx[F::tiltPente], defaut.tiltPente);
    r.limOn = vrai (fx[F::limOn]);
    r.limPlafond = val (fx[F::limPlafond], defaut.limPlafond);
    r.limSeuil = val (fx[F::limSeuil], defaut.limSeuil);
    r.sortieDb = val (fx[F::sortie], defaut.sortieDb);
    r.revEqOn = vrai (fx[F::revEqOn]);
    r.revEqCoupeBas = val (fx[F::revEqCoupeBas], defaut.revEqCoupeBas);
    r.revEqB1Freq = val (fx[F::revEqB1Freq], defaut.revEqB1Freq);
    r.revEqB1Gain = val (fx[F::revEqB1Gain], defaut.revEqB1Gain);
    r.revEqB1Q = val (fx[F::revEqB1Q], defaut.revEqB1Q);
    r.revEqB2Freq = val (fx[F::revEqB2Freq], defaut.revEqB2Freq);
    r.revEqB2Gain = val (fx[F::revEqB2Gain], defaut.revEqB2Gain);
    r.revEqB2Q = val (fx[F::revEqB2Q], defaut.revEqB2Q);
    r.revEqCoupeHaut = val (fx[F::revEqCoupeHaut], defaut.revEqCoupeHaut);
    r.revEqPenteBas = vrai (fx[F::revEqPenteBas]);
    r.revEqPenteHaut = vrai (fx[F::revEqPenteHaut]);
}
} // namespace snare
