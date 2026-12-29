// Droz Snare : parametres de l'hote (automatisables dans Ableton). Identifiants STABLES A VIE apres la premiere
// sortie, prefixes par layer : l1_ a l6_, syn_, prt_ (Parts), fx_ (onglet FX), jeu_.
// Les mst_ de la 0.1.0 (jamais publiee) sont remplaces par fx_ ; un etat ancien est converti a la lecture.
#pragma once

#include "master/ChaineMaster.h"
#include "moteur/Types.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace snare
{
namespace ids
{
// Onglet FX (chaine reprise de Patafill) : memes noms que dans Patafill, identifiants propres a Snare.
inline constexpr const char* entree = "fx_entree";
inline constexpr const char* tsOn = "fx_ts_on";
inline constexpr const char* tsAttaque = "fx_ts_att";
inline constexpr const char* tsMaintien = "fx_ts_main";
inline constexpr const char* eqOn = "fx_eq_on";
inline constexpr const char* eqCoupeBas = "fx_eq_lc";
inline constexpr const char* eqB1Freq = "fx_eq_b1f";
inline constexpr const char* eqB1Gain = "fx_eq_b1g";
inline constexpr const char* eqB2Freq = "fx_eq_b2f";
inline constexpr const char* eqB2Gain = "fx_eq_b2g";
inline constexpr const char* eqCoupeHaut = "fx_eq_hc";
inline constexpr const char* eqB1Q = "fx_eq_b1q";
inline constexpr const char* eqB2Q = "fx_eq_b2q";
inline constexpr const char* eqPenteBas = "fx_eq_plc";
inline constexpr const char* eqPenteHaut = "fx_eq_phc";
inline constexpr const char* compOn = "fx_cmp_on";
inline constexpr const char* compSeuil = "fx_cmp_seuil";
inline constexpr const char* compRatio = "fx_cmp_ratio";
inline constexpr const char* compAttaque = "fx_cmp_att";
inline constexpr const char* compRelache = "fx_cmp_rel";
inline constexpr const char* compGain = "fx_cmp_gain";
inline constexpr const char* compGenou = "fx_cmp_genou";
inline constexpr const char* ottOn = "fx_ott_on";
inline constexpr const char* ottMix = "fx_ott_mix";
inline constexpr const char* ottProfondeur = "fx_ott_style";
inline constexpr const char* ottTemps = "fx_ott_temps";
inline constexpr const char* ottEntree = "fx_ott_in";
inline constexpr const char* ottSortie = "fx_ott_out";
inline constexpr const char* satOn = "fx_sat_on";
inline constexpr const char* satDrive = "fx_sat_drive";
inline constexpr const char* satMix = "fx_sat_mix";
inline constexpr const char* revOn = "fx_rev_on";
inline constexpr const char* revDuree = "fx_rev_duree";
inline constexpr const char* revTaille = "fx_rev_taille";
inline constexpr const char* revMix = "fx_rev_mix";
inline constexpr const char* revPredelai = "fx_rev_pre";
inline constexpr const char* revLargeur = "fx_rev_larg";
inline constexpr const char* revAmorti = "fx_rev_amorti";
inline constexpr const char* haasOn = "fx_haas_on";
inline constexpr const char* haasRetard = "fx_haas_ret";
inline constexpr const char* clipOn = "fx_clp_on";
inline constexpr const char* clipEntree = "fx_clp_in";
inline constexpr const char* clipSeuil = "fx_clp_seuil";
inline constexpr const char* clipGenou = "fx_clp_genou";
inline constexpr const char* tiltOn = "fx_tilt_on";
inline constexpr const char* tiltPente = "fx_tilt";
inline constexpr const char* limOn = "fx_lim_on";
inline constexpr const char* limPlafond = "fx_lim_plaf";
inline constexpr const char* limSeuil = "fx_lim_seuil";
inline constexpr const char* sortie = "fx_sortie";
// 0.2.0 : EQ de la reverb (sur le signal mouille seulement)
inline constexpr const char* revEqOn = "fx_reveq_on";
inline constexpr const char* revEqCoupeBas = "fx_reveq_lc";
inline constexpr const char* revEqB1Freq = "fx_reveq_b1f";
inline constexpr const char* revEqB1Gain = "fx_reveq_b1g";
inline constexpr const char* revEqB1Q = "fx_reveq_b1q";
inline constexpr const char* revEqB2Freq = "fx_reveq_b2f";
inline constexpr const char* revEqB2Gain = "fx_reveq_b2g";
inline constexpr const char* revEqB2Q = "fx_reveq_b2q";
inline constexpr const char* revEqCoupeHaut = "fx_reveq_hc";
inline constexpr const char* revEqPenteBas = "fx_reveq_plc";
inline constexpr const char* revEqPenteHaut = "fx_reveq_phc";
// 0.2.0 : hors de la chaine (pitch de tous les layers, courbe de volume du coup)
inline constexpr const char* pitchMaster = "pitch_master";
inline constexpr const char* masterEnvOn = "menv_on";
} // namespace ids

/** Prefixe d'un layer : "l1_" .. "l6_", "syn_". */
juce::String prefixe (int layer);

/** Les reglages de chaque layer, dans l'ordre de la page Layer. */
struct InfoParam
{
    const char* suffixe;   // "vol"
    const char* nom;       // "Volume"
    const char* aide;      // info-bulle
};

juce::AudioProcessorValueTreeState::ParameterLayout creerLayout();

/** Pointeurs vers les valeurs de l'hote, lus a chaque bloc sans verrou. */
class ParamsHote
{
public:
    void attacher (juce::AudioProcessorValueTreeState& apvts);
    void lire (Params& p) const noexcept;
    void lire (ReglagesMaster& m) const noexcept;

private:
    struct Layer
    {
        std::atomic<float>* on = nullptr, * mute = nullptr, * solo = nullptr, * inv = nullptr, * key = nullptr,
            * envp = nullptr, * role = nullptr, * vol = nullptr, * pan = nullptr, * pitch = nullptr, * filtre = nullptr,
            * reso = nullptr, * sat = nullptr, * fin = nullptr, * fout = nullptr, * decal = nullptr, * cin = nullptr, * cout = nullptr, * vvol = nullptr,
            * vpitch = nullptr, * vfiltre = nullptr, * vdep = nullptr, * haas = nullptr, * width = nullptr;
    } l[nbLayers];
    std::atomic<float>* harm = nullptr, * phase = nullptr;
    std::atomic<float>* hg[nbHarmoniques] {}, * hr[nbHarmoniques] {}, * hd[nbHarmoniques] {}, * hp[nbHarmoniques] {};
    std::atomic<float>* prtOn = nullptr, * f1 = nullptr, * f2 = nullptr, * x1 = nullptr, * x2 = nullptr, * a1 = nullptr,
        * a2 = nullptr, * c1 = nullptr, * c2 = nullptr;
    std::atomic<float>* sens = nullptr, * expr = nullptr, * dose = nullptr, * var = nullptr, * queues = nullptr;
    std::atomic<float>* pitchMaster = nullptr, * menvOn = nullptr;
public:
    static constexpr int nbFx = 61;

private:
    std::atomic<float>* fx[nbFx] {};
};
} // namespace snare
