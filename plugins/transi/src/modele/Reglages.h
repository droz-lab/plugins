#pragma once

// Les reglages de Droz Transi : une table, reprise de la maquette validee par yoy (carnet/yoy/transi/maquette).
// Une valeur de reglage circule partout entre 0 et 1 ; vraie() et norme() font l'aller-retour avec l'unite affichee.
// X (identifiant, nom, nom court, famille, minimum, maximum, defaut, unite, echelle log, random de, random a)
// L'identifiant est ecrit dans les projets : il ne change JAMAIS. random de = a : le hasard n'y touche pas.

#include <juce_core/juce_core.h>
#include <array>
#include <vector>

namespace transi
{
enum class Famille { niveau, pan, pitch, source, filtre, crush, disto, multibande, delai, reverb, lfo, eq, comp };
enum class Unite { dB, pan, Hz, dt, fois, s, ms, pc, parS, ratio, bits, tenu };

#define TRANSI_REGLAGES(X) \
    X (vol, "Volume", "Volume", niveau, -60, 6, 0, dB, 0, -9, 0) \
    X (pan, "Pan", "Pan", pan, -100, 100, 0, pan, 0, -60, 60) \
    X (pitch, "Pitch", "Pitch", pitch, -48, 48, 0, dt, 0, -14, 14) \
    X (out, "Sortie", "Sortie", niveau, -60, 6, 0, dB, 0, 0, 0) \
    X (passage, "Passage", "Passage", pan, 0, 100, 0, pc, 0, 0, 80) \
    X (pass_w, "Passage durée", "Durée", pan, .05, 3, .5, s, 1, .2, 1.5) \
    X (wt_lvl, "Onde niveau", "Niveau", source, 0, 100, 70, pc, 0, 20, 100) \
    X (wt_pos, "Onde position", "Position", source, 0, 100, 30, pc, 0, 0, 100) \
    X (wt_det, "Désaccord", "Désaccord", source, 0, 100, 20, pc, 0, 5, 70) \
    X (wt_bld, "Unisson blend", "Blend", source, 0, 100, 75, pc, 0, 40, 100) \
    X (wt_spr, "Unisson spread", "Spread", source, 0, 100, 70, pc, 0, 30, 100) \
    X (wt_str, "Stretch", "Stretch", source, -100, 100, 0, pc, 0, -40, 60) \
    X (wt_shift, "Shift", "Shift", source, 0, 600, 0, Hz, 0, 0, 160) \
    X (nz_lvl, "Noise niveau", "Niveau", source, 0, 100, 60, pc, 0, 15, 100) \
    X (nz_tone, "Noise couleur", "Couleur", source, -100, 100, 0, pc, 0, -70, 50) \
    X (sm_scan, "Vitesse de scan", "Scan", source, .05, 4, 1, fois, 1, .4, 1.8) \
    X (gr_pos, "Grain position", "Position", source, 0, 100, 25, pc, 0, 5, 90) \
    X (gr_size, "Grain taille", "Taille", source, 5, 1000, 280, ms, 1, 40, 400) \
    X (gr_dens, "Grain densité", "Densité", source, 1, 150, 28, parS, 1, 10, 90) \
    X (gr_spray, "Grain spray", "Spray", source, 0, 100, 1, pc, 0, 0, 20) \
    X (gr_rev, "Grain envers", "Envers", source, 0, 100, 0, pc, 0, 0, 100) \
    X (gr_wide, "Grain largeur", "Largeur", source, 0, 100, 60, pc, 0, 30, 100) \
    X (f_lp, "Coupe-haut", "Coupe-haut", filtre, 40, 20000, 20000, Hz, 1, 250, 12000) \
    X (f_hp, "Coupe-bas", "Coupe-bas", filtre, 20, 10000, 20, Hz, 1, 20, 400) \
    X (f_res, "Résonance", "Résonance", filtre, 0, 100, 10, pc, 0, 0, 30) \
    X (f_drv, "Filtre drive", "Drive", filtre, 0, 100, 0, pc, 0, 0, 40) \
    X (c_bits, "Crush bits", "Bits", crush, 1, 16, 8, bits, 0, 3, 12) \
    X (c_rate, "Crush rate", "Rate", crush, 200, 44100, 9000, Hz, 1, 1500, 20000) \
    X (c_mix, "Crush mix", "Mix", crush, 0, 100, 50, pc, 0, 10, 70) \
    X (d_drv, "Disto drive", "Drive", disto, 0, 100, 35, pc, 0, 10, 75) \
    X (d_tone, "Disto tone", "Tone", disto, 300, 20000, 9000, Hz, 1, 1500, 14000) \
    X (d_mix, "Disto mix", "Mix", disto, 0, 100, 60, pc, 0, 20, 100) \
    X (m_amt, "Multibande dose", "Dose", multibande, 0, 100, 40, pc, 0, 10, 70) \
    X (m_time, "Multibande temps", "Temps", multibande, 10, 400, 80, ms, 1, 30, 250) \
    X (dl_time, "Délai temps", "Temps", delai, 10, 1500, 300, ms, 1, 60, 700) \
    X (dl_fb, "Délai feedback", "Feedback", delai, 0, 95, 45, pc, 0, 15, 75) \
    X (dl_tone, "Délai tone", "Tone", delai, -100, 100, 0, pc, 0, -60, 40) \
    X (dl_age, "Délai age", "Age", delai, 0, 100, 25, pc, 0, 0, 70) \
    X (dl_wid, "Délai largeur", "Largeur", delai, 0, 150, 100, pc, 0, 60, 150) \
    X (dl_foc, "Délai M/S Focus", "M/S Focus", delai, -100, 100, 0, pc, 0, -70, 70) \
    X (dl_off, "Délai offset", "Offset", delai, -50, 50, 0, pc, 0, -20, 20) \
    X (dl_duck, "Délai ducking", "Ducking", delai, 0, 100, 0, pc, 0, 0, 0) \
    X (dl_mix, "Délai mix", "Mix", delai, 0, 100, 30, pc, 0, 10, 60) \
    X (r_dec, "Reverb durée", "Durée", reverb, .2, 20, 3.5, s, 1, 1, 9) \
    X (r_size, "Reverb taille", "Taille", reverb, 10, 100, 60, pc, 0, 30, 100) \
    X (r_damp, "Reverb amorti", "Amorti", reverb, 1000, 18000, 4500, Hz, 1, 1200, 9000) \
    X (r_mix, "Reverb mix", "Mix", reverb, 0, 100, 30, pc, 0, 10, 65) \
    X (r_pre, "Reverb pre-delay", "Pre-delay", reverb, 0, 500, 20, ms, 0, 0, 90) \
    X (r_diff, "Reverb diffusion", "Diffusion", reverb, 0, 100, 75, pc, 0, 40, 100) \
    X (r_er, "Reverb ER Level", "ER Level", reverb, -40, 0, -12, dB, 0, -30, -4) \
    X (r_lo, "Reverb Focus Lo", "Focus Lo", reverb, 20, 1000, 80, Hz, 1, 40, 400) \
    X (r_hi, "Reverb Focus Hi", "Focus Hi", reverb, 1000, 20000, 14000, Hz, 1, 3000, 18000) \
    X (r_bass, "Reverb Bass Mult", "Bass Mult", reverb, .5, 2, 1, fois, 1, .6, 1.5) \
    X (r_mod, "Reverb mod", "Mod", reverb, 0, 100, 35, pc, 0, 10, 70) \
    X (r_rate, "Reverb mod vitesse", "Vitesse", reverb, .05, 5, .5, Hz, 1, .1, 2) \
    X (r_wid, "Reverb largeur", "Largeur", reverb, 0, 150, 100, pc, 0, 70, 150) \
    X (r_duck, "Reverb duck", "Duck", reverb, 0, 100, 0, pc, 0, 0, 0) \
    X (r_drel, "Reverb duck release", "Release", reverb, 50, 2000, 400, ms, 1, 0, 0) \
    X (r_frz, "Reverb freeze", "Freeze", reverb, 0, 1, 0, tenu, 0, 0, 0) \
    X (l1_spd, "LFO 1 vitesse", "Vitesse", lfo, .05, 40, 2, Hz, 1, .3, 14) \
    X (l1_amt, "LFO 1 dose", "Dose", lfo, 0, 100, 30, pc, 0, 5, 70) \
    X (l2_spd, "LFO 2 vitesse", "Vitesse", lfo, .05, 40, .5, Hz, 1, .1, 8) \
    X (l2_amt, "LFO 2 dose", "Dose", lfo, 0, 100, 30, pc, 0, 5, 70) \
    X (e_low, "EQ grave", "Grave", eq, -18, 18, 0, dB, 0, -4, 5) \
    X (e_mid, "EQ médium", "Médium", eq, -18, 18, 0, dB, 0, -5, 4) \
    X (e_freq, "EQ fréquence", "Fréq.", eq, 150, 8000, 1000, Hz, 1, 300, 4000) \
    X (e_high, "EQ aigu", "Aigu", eq, -18, 18, 0, dB, 0, -5, 5) \
    X (k_thr, "Comp seuil", "Seuil", comp, -48, 0, -18, dB, 0, -28, -8) \
    X (k_rat, "Comp ratio", "Ratio", comp, 1, 20, 3, ratio, 1, 1.5, 8) \
    X (k_mix, "Comp mix", "Mix", comp, 0, 100, 100, pc, 0, 40, 100) \
    X (m_in, "Entrée", "Entrée", niveau, -60, 12, 0, dB, 0, 0, 0) \
    X (au_hz, "Décalage Hz", "Décalage", pitch, -1000, 1000, 0, Hz, 0, -120, 120) \
    X (au_gain, "Gain du sample", "Gain", source, -36, 24, 0, dB, 0, 0, 0)

enum Id : int
{
#define X(id, ...) id,
    TRANSI_REGLAGES (X)
#undef X
    nbIds,
    aucunId = -1
};

struct Reglage
{
    const char *cle, *nom, *court;
    Famille famille;
    float a, b, defaut;
    Unite unite;
    bool log;
    float r0, r1;
    bool auHasard() const noexcept { return r1 > r0; }
};
const Reglage& reglage (int id) noexcept;
juce::String nomDe (int id);
juce::String courtDe (int id);
int idDepuisCle (const juce::String& cle) noexcept; // aucunId si inconnue

float vraie (int id, float y) noexcept;
float norme (int id, float x) noexcept;
inline float defautDe (int id) noexcept { return norme (id, reglage (id).defaut); }
juce::String texteDe (int id, float y);
/** Lit un nombre tape au clavier dans l'unite affichee ("3 kHz", "-12"). */
float normeDepuisTexte (int id, const juce::String& t);

// ---------------------------------------------------------------- sources, effets, choix
// Les numeros sont ecrits dans les projets : un nouveau type s'ajoute a la fin.
// sample : retire en 0.3.0, garde pour relire les anciens projets, qui deviennent audio.
// noise : separe du synthe en 0.4.0 ; un ancien projet qui melait les deux est coupe en deux lanes.
enum class Type { synth, sample, grain, master, audio, noise };
/** Les types qu'une lane peut prendre, dans l'ordre d'affichage. */
constexpr Type typesDeLane[] { Type::synth, Type::noise, Type::audio, Type::grain };
/** Lit un sample de la banque. */
constexpr bool aUnSon (Type t) noexcept { return t == Type::sample || t == Type::grain || t == Type::audio; }
enum Fx : int { fxFiltre, fxCrush, fxDisto, fxMulti, fxDelai, fxReverb, fxEq, fxComp, nbFx };
enum Choix : int { chTable, chNoise, chFiltre, chCrush, chDisto, chDelai, chReverb, chDelaiSync, chDelaiTemps, chPingPong, chPreSync, chUni, chNote, chLfo1Sync, chLfo2Sync,
                   nbChoix,
                   // ces trois-la ne sont pas des choix ranges dans Lane::ch, mais ils ont leur cadenas
                   vSample = nbChoix, vForme1, vForme2, nbVerrousChoix };

struct InfoFx
{
    const char *cle, *nom;
    std::vector<int> ids, carte; // carte : ceux montres sur la carte repliee
    int mode;                    // choix montre en tete de carte, -1 = aucun
};
const InfoFx& infoFx (int fx) noexcept;
/** L'effet auquel appartient un reglage, -1 sinon. */
int fxDe (int id) noexcept;
/** Peut-on lui dessiner une courbe, le lier ou y brancher un LFO ? Non pour l'interieur du delai et de la reverb. */
bool automatisable (int id) noexcept;
const std::vector<int>& fxPossibles (Type t) noexcept;

const char* cleChoix (int c) noexcept;
/** Les noms d'un choix ; vide pour l'unisson et la note de base (des nombres). */
const juce::StringArray& nomsChoix (int c);
const juce::StringArray& nomsFormes();

/** Vitesses d'un LFO cale sur le tempo. Le meme reglage (l1_spd, l2_spd) les parcourt, de la plus lente a la plus rapide. */
struct Division { const char* nom; double temps; }; // temps : duree d'un tour, une noire = 1
const std::vector<Division>& divisions() noexcept;
/** La division d'une vitesse entre 0 et 1, et l'inverse. */
int divisionDe (float y) noexcept;
float normeDivision (int d) noexcept;

/** Reglages d'une lane, dans l'ordre d'affichage. */
const std::vector<int>& reglagesDe (Type t);
const std::vector<int>& reglagesSource (Type t);
juce::String nomType (Type t);
} // namespace transi
