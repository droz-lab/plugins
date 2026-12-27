// Parametres automatisables de Patafill. Les identifiants ne changent JAMAIS apres une sortie (projets, automations).
#pragma once

#include "moteur/Master.h"
#include "moteur/Types.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace pf::ids
{
// Generation
inline constexpr const char* densite = "densite";
inline constexpr const char* complexite = "complexite";
inline constexpr const char* swing = "swing";
inline constexpr const char* grille = "grille";
inline constexpr const char* longueur = "longueur";
inline constexpr const char* ratchetProb = "ratchet_prob";
inline constexpr const char* ratchetMax = "ratchet_max";
inline constexpr const char* mode = "mode";
inline constexpr const char* verrou = "verrou";
inline constexpr const char* veloSens = "velo_sens";
inline constexpr const char* mutation = "mutation";
inline constexpr const char* sonsMax = "sons_max";
inline constexpr const char* genPitch = "gen_pitch";
inline constexpr const char* genSerre = "gen_serre";
inline constexpr const char* genHaas = "gen_haas";
// Master
inline constexpr const char* tsOn = "ts_on";
inline constexpr const char* tsAttaque = "ts_attaque";
inline constexpr const char* tsMaintien = "ts_maintien";
inline constexpr const char* eqOn = "eq_on";
inline constexpr const char* eqCoupeBas = "eq_coupe_bas";
inline constexpr const char* eqB1Freq = "eq_b1_freq";
inline constexpr const char* eqB1Gain = "eq_b1_gain";
inline constexpr const char* eqB2Freq = "eq_b2_freq";
inline constexpr const char* eqB2Gain = "eq_b2_gain";
inline constexpr const char* eqCoupeHaut = "eq_coupe_haut";
inline constexpr const char* eqB1Q = "eq_b1_q";
inline constexpr const char* eqB2Q = "eq_b2_q";
inline constexpr const char* eqPenteBas = "eq_pente_bas";
inline constexpr const char* eqPenteHaut = "eq_pente_haut";
inline constexpr const char* compOn = "comp_on";
inline constexpr const char* compSeuil = "comp_seuil";
inline constexpr const char* compRatio = "comp_ratio";
inline constexpr const char* compAttaque = "comp_attaque";
inline constexpr const char* compRelache = "comp_relache";
inline constexpr const char* compGain = "comp_gain";
inline constexpr const char* compGenou = "comp_genou";
inline constexpr const char* ottOn = "ott_on";
inline constexpr const char* ottMix = "ott_mix";
inline constexpr const char* ottProfondeur = "ott_profondeur";
inline constexpr const char* ottTemps = "ott_temps";
inline constexpr const char* ottEntree = "ott_entree";
inline constexpr const char* ottSortie = "ott_sortie";
inline constexpr const char* satOn = "sat_on";
inline constexpr const char* satDrive = "sat_drive";
inline constexpr const char* satMix = "sat_mix";
inline constexpr const char* revOn = "rev_on";
inline constexpr const char* revDuree = "rev_duree";
inline constexpr const char* revTaille = "rev_taille";
inline constexpr const char* revMix = "rev_mix";
inline constexpr const char* revPredelai = "rev_predelai";
inline constexpr const char* clipOn = "clip_on";
inline constexpr const char* revLargeur = "rev_largeur";
inline constexpr const char* revAmorti = "rev_amorti";
inline constexpr const char* haasOn = "haas_on";
inline constexpr const char* haasRetard = "haas_retard";
inline constexpr const char* clipEntree = "clip_entree";
inline constexpr const char* clipSeuil = "clip_seuil";
inline constexpr const char* clipGenou = "clip_genou";
inline constexpr const char* entree = "entree";
inline constexpr const char* limOn = "lim_on";
inline constexpr const char* limPlafond = "lim_plafond";
inline constexpr const char* limSeuil = "lim_seuil";
inline constexpr const char* sortie = "sortie";
inline constexpr const char* pitchOn = "pitch_on";
inline constexpr const char* pitchMode = "pitch_mode";
inline constexpr const char* pitchFreq = "pitch_freq";
inline constexpr const char* pitchDemi = "pitch_demi";
inline constexpr const char* pitchMix = "pitch_mix";
inline constexpr const char* chaos = "chaos";
inline constexpr const char* tiltOn = "tilt_on";
inline constexpr const char* tiltPente = "tilt_pente";
// Lecture (vague 4)
inline constexpr const char* pitchKit = "pitch_kit";
inline constexpr const char* gate = "gate";
inline constexpr const char* mono = "mono";
} // namespace pf::ids

namespace pf
{
juce::AudioProcessorValueTreeState::ParameterLayout creerParametres();

/** Un reglage d'effet tire par le bouton Random (valeur reelle, dans l'unite du parametre). */
struct TirageEffet
{
    const char* id;
    float valeur;
};
/** Random des effets : tirage gaussien autour de l'etat de depart, largeur suivant chaos (0..1). Jamais le limiteur,
    le clipper ni l'EQ ; reverb discrete, compresseur jamais sous -15 dB. Deterministe pour une graine donnee. */
std::vector<TirageEffet> tirerEffets (float chaos, std::uint32_t graine);
/** Identifiants remis a leur valeur de depart par Reset (toute la page Effets, sauf Chaos). */
const std::vector<const char*>& idsEffets();

/** Lecture des parametres, sans verrou (valeurs atomiques de l'APVTS). */
class LecteurParametres
{
public:
    explicit LecteurParametres (juce::AudioProcessorValueTreeState& apvts);
    ParamsGen generation() const noexcept;
    /** Reglages du master ; `ordre` vient de l'etat (pas un parametre). */
    ReglagesMaster master (Ordre ordre = ordreDefaut) const noexcept;
    float swing() const noexcept { return swingP->load() * 0.01f; }
    int mode() const noexcept { return static_cast<int> (modeP->load()); }
    bool verrou() const noexcept { return verrouP->load() > 0.5f; }
    float veloSens() const noexcept { return veloP->load() * 0.01f; }
    float mutation() const noexcept { return mutationP->load() * 0.01f; }
    bool reverbAllumee() const noexcept { return revOnP->load() > 0.5f; }
    float reverbDuree() const noexcept { return revDureeP->load(); }
    float chaos() const noexcept { return chaosP->load() * 0.01f; }
    /** Pitch de tout le kit, en demi-tons (a la source, pris a chaque coup). */
    float pitchKit() const noexcept { return pitchKitP->load(); }
    bool gate() const noexcept { return gateP->load() > 0.5f; }
    bool mono() const noexcept { return monoP->load() > 0.5f; }

private:
    std::atomic<float>* p (const char* id) const;
    juce::AudioProcessorValueTreeState& state;
    std::atomic<float>*densiteP, *complexiteP, *swingP, *grilleP, *longueurP, *ratchetP, *ratchetMaxP, *modeP, *verrouP, *veloP, *mutationP;
    std::atomic<float>*tsOnP, *tsAP, *tsMP, *eqOnP, *eqLcP, *eqB1fP, *eqB1gP, *eqB2fP, *eqB2gP, *eqHcP, *compOnP, *compSeuilP,
        *compRatioP, *compAttP, *compRelP, *compGainP, *ottOnP, *ottMixP, *ottProfP, *satOnP, *satDriveP, *satMixP, *revOnP,
        *revDureeP, *revTailleP, *revMixP, *clipOnP, *limOnP, *limPlafondP, *sortieP, *sonsMaxP, *entreeP;
    std::atomic<float>*eqB1qP, *eqB2qP, *eqPbP, *eqPhP, *compGenouP, *ottTempsP, *ottEntreeP, *ottSortieP, *revPreP, *limSeuilP;
    std::atomic<float>*genPitchP, *genSerreP, *genHaasP, *pitchOnP, *pitchModeP, *pitchFreqP, *pitchDemiP, *pitchMixP, *chaosP, *tiltOnP, *tiltPenteP, *pitchKitP, *gateP, *monoP;
    std::atomic<float>*revLargP, *revAmortiP, *haasOnP, *haasRetP, *clipEntP, *clipSeuilP, *clipGenouP;
};
} // namespace pf
