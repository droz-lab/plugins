#include "KitUsine.h"

#include <droz/filtres.h>
#include <droz/rng.h>

#include <cmath>
#include <cstring>

namespace pf
{
namespace
{
constexpr double deuxPi = 6.283185307179586;

// Origine : boucle de yoy, numero de tranche a la decoupe par defaut (sensibilite 0,5).
const SonUsine sons[nbSonsUsine] = {
    { "kit_kick_1", "Kick 1", Tag::kick }, // Heavy_Rock_Fill_L-4_02, tranche 17
    { "kit_kick_2", "Kick 2", Tag::kick }, // Heavy_Rock_Fill_L-4_02, tranche 11
    { "kit_kick_3", "Kick 3", Tag::kick }, // Drum_Fill_12, tranche 3
    { "kit_kick_4", "Kick 4", Tag::kick }, // one-shot enregistre par yoy (Kick_Reel_A1)
    { "kit_kick_5", "Deep Trance Kick", Tag::kick }, // Deep_Trance_Kick, one-shot fait par yoy
    { "kit_kick_6", "Foundation", Tag::kick }, // Foundation_, one-shot fait par yoy
    { "kit_kick_7", "Deep Kick 1", Tag::kick }, // Patafora_Deep_Kick_-1, one-shot fait par yoy
    { "kit_kick_8", "Deep Kick 2", Tag::kick }, // Patafora_Deep_Kick_-2, one-shot fait par yoy
    { "kit_kick_9", "Deep Kick 3", Tag::kick }, // Patafora_Deep_Kick_-3, one-shot fait par yoy
    { "kit_kick_10", "Patafora Kick 1", Tag::kick }, // Patafora_Kick_-1, one-shot fait par yoy
    { "kit_kick_11", "Patafora Kick 2", Tag::kick }, // Patafora_Kick_-2, one-shot fait par yoy
    { "kit_kick_12", "Patafora Kick 3", Tag::kick }, // Patafora_Kick_-3, one-shot fait par yoy
    { "kit_kick_13", "Patafora Kick 4", Tag::kick }, // Patafora_Kick_-4, one-shot fait par yoy
    { "kit_kick_14", "Patafora Kick 5", Tag::kick }, // Patafora_Kick_-5, one-shot fait par yoy
    { "kit_kick_15", "Patafora Kick 6", Tag::kick }, // Patafora_Kick-7, one-shot fait par yoy
    { "kit_snare_1", "Snare 1", Tag::snare }, // Heavy_Rock_Fill_L-4_01, tranche 1
    { "kit_snare_2", "Snare 2", Tag::snare }, // Heavy_Rock_Fill_L-4_02, tranche 18
    { "kit_snare_3", "Snare 3", Tag::snare }, // Drum_Fill_12, tranche 8, coupee avant le hat
    { "kit_snare_4", "Snare 4", Tag::snare }, // Heavy_Rock_Fill_L-4_01, tranche 9
    { "kit_snare_5", "Snare 5", Tag::snare }, // one-shot enregistre par yoy (Snare_reel_A1)
    { "kit_snare_6", "Snare indus 1", Tag::snare }, // iNDUSTRIAL_SNARE_DAMAGE-4, one-shot fait par yoy
    { "kit_snare_7", "Snare indus 2", Tag::snare }, // iNDUSTRIAL_SNARE_DAMAGE-5, one-shot fait par yoy
    { "kit_snare_8", "Snare indus 3", Tag::snare }, // iNDUSTRIAL_SNARE_DAMAGE-8, one-shot fait par yoy
    { "kit_snare_9", "Snare indus 4", Tag::snare }, // iNDUSTRIAL_SNARE_DAMAGE-9, one-shot fait par yoy
    { "kit_snare_10", "Snare indus 5", Tag::snare }, // iNDUSTRIAL_SNARE_DAMAGE-10, one-shot fait par yoy
    { "kit_snare_11", "Snare indus 6", Tag::snare }, // iNDUSTRIAL_SNARE_DAMAGE-13, one-shot fait par yoy
    { "kit_snare_12", "Snare addi 1", Tag::snare }, // Snare_addi_2026-12-08_224925-1, one-shot fait par yoy
    { "kit_snare_13", "Snare addi 2", Tag::snare }, // Snare_addi_2026-12-08_224925-2, one-shot fait par yoy
    { "kit_snare_14", "Snare addi 3", Tag::snare }, // Snare_addi_2026-12-08_224925-3, one-shot fait par yoy
    { "kit_snare_15", "Snare addi 4", Tag::snare }, // Snare_addi_2026-12-08_224925-4, one-shot fait par yoy
    { "kit_snare_16", "Snare addi 5", Tag::snare }, // Snare_addi_2026-12-08_224925-5, one-shot fait par yoy
    { "kit_snare_17", "Snare addi 6", Tag::snare }, // Snare_addi_2026-12-08_224925-6, one-shot fait par yoy
    { "kit_snare_18", "Snare addi 7", Tag::snare }, // Snare_addi_2026-12-08_224925-7, one-shot fait par yoy
    { "kit_snare_19", "Snare addi 8", Tag::snare }, // Snare_addi_2026-12-08_224925-8, one-shot fait par yoy
    { "kit_snare_20", "Snare addi 9", Tag::snare }, // Snare_addi_2026-12-08_224925, one-shot fait par yoy
    { "kit_snare_21", "Snare live", Tag::snare }, // snare_reel_2026-12-08_223844, one-shot fait par yoy
    { "kit_tom_1", "Tom 1", Tag::tom }, // Drum_Fill_Tight (2), tranche 7
    { "kit_tom_2", "Tom 2", Tag::tom }, // Drum_Fill_Tight (2), tranche 1, fondu de fin
    { "kit_tom_3", "Tom 3", Tag::tom }, // Heavy_Rock_Fill_L-4_02, tranche 14
    { "kit_tom_4", "Tom 4", Tag::tom }, // Heavy_Rock_Fill_L-4_01, tranche 12
    { "kit_tom_5", "Tom 5", Tag::tom }, // Heavy_Rock_Fill_L-4_01, tranche 13
    { "kit_tom_6", "Tom 6", Tag::tom }, // one-shot enregistre par yoy (Tom_Reel_A1, ~89 Hz, le plus aigu)
    { "kit_tom_7", "Tom 7", Tag::tom }, // one-shot enregistre par yoy (Tom_Reel_A2, ~77 Hz)
    { "kit_tom_8", "Tom 8", Tag::tom }, // one-shot enregistre par yoy (Tom_Reel_A3, ~65 Hz, le plus grave)
    { "kit_tom_9", "Tom live 1", Tag::tom }, // tom_reel_2026-12-08_223844-1, one-shot fait par yoy
    { "kit_tom_10", "Tom live 2", Tag::tom }, // tom_reel_2026-12-08_223844-2, one-shot fait par yoy
    { "kit_tom_11", "Tom live 3", Tag::tom }, // tom_reel_2026-12-08_223844-3, one-shot fait par yoy
    { "kit_tom_12", "Tom live 4", Tag::tom }, // tom_reel_2026-12-08_223844-4, one-shot fait par yoy
    { "kit_tom_13", "Tom live 5", Tag::tom }, // tom_reel_2026-12-08_223844, one-shot fait par yoy
    { "kit_tom_14", "Tom roll 1", Tag::tom }, // Tom_4_2026-12-08_224339, tranche 0, one-shot fait par yoy
    { "kit_tom_15", "Tom roll 2", Tag::tom }, // Tom_4_2026-12-08_224339, tranche 1, one-shot fait par yoy
    { "kit_tom_16", "Tom roll 3", Tag::tom }, // Tom_4_2026-12-08_224339, tranche 2, one-shot fait par yoy
    { "kit_tom_17", "Tom roll 4", Tag::tom }, // Tom_4_2026-12-08_224339, tranche 3, one-shot fait par yoy
    { "kit_hat_1", "Snare tight 1", Tag::snare }, // Drum_Fill_Tight (2), tranche 8 (une caisse claire, pas un hat)
    { "kit_hat_2", "Hat 2", Tag::hat }, // Drum_Fill_Tight (1), tranche 3, derniers 10 % retires
    { "kit_hat_3", "Hat 3", Tag::hat }, // one-shot enregistre par yoy (Hat_reel)
    { "kit_hat_4", "Hat live 1", Tag::hat }, // Hat_reel_2026-12-08_223250-1, one-shot fait par yoy
    { "kit_hat_5", "Hat live 2", Tag::hat }, // Hat_reel_2026-12-08_223250-2, one-shot fait par yoy
    { "kit_hat_6", "Hat live 3", Tag::hat }, // Hat_reel_2026-12-08_223250-3, one-shot fait par yoy
    { "kit_hat_7", "Hat live 4", Tag::hat }, // Hat_reel_2026-12-08_223250-4, one-shot fait par yoy
    { "kit_hat_8", "Hat live 5", Tag::hat }, // Hat_reel_2026-12-08_223250-5, one-shot fait par yoy
    { "kit_hat_10", "Hat live 7", Tag::hat }, // Hat_reel_2026-12-08_223250-7, one-shot fait par yoy
    { "kit_hat_11", "Hat live 8", Tag::hat }, // Hat_reel_2026-12-08_223250-8, one-shot fait par yoy
    { "kit_hat_12", "Hat live 9", Tag::hat }, // Hat_reel_2026-12-08_223250, one-shot fait par yoy
    { "kit_hat_13", "Cyberpunk hat 1", Tag::hat }, // Cyberpunk_close_hat, one-shot fait par yoy
    { "kit_hat_14", "Cyberpunk hat 2", Tag::hat }, // Cyberpunk_close_hat_13, one-shot fait par yoy
    { "kit_hat_15", "Hat sec", Tag::hat }, // Hat_7_2022-11-06_212344, one-shot fait par yoy
    { "kit_hat_16", "Shifted hat", Tag::hat }, // Shifted_Hat_23_2024-11-11_174934, one-shot fait par yoy
    { "kit_hat_17", "CCB hat 1", Tag::hat }, // CCB_Hat_2_2025-10-08_172013, one-shot fait par yoy
    { "kit_hat_18", "CCB hat 2", Tag::hat }, // CCB_Hat_2025-10-08_172013-10, one-shot fait par yoy
    { "kit_hat_19", "CCB hat 3", Tag::hat }, // CCB_Hat_2025-10-08_172014-8, one-shot fait par yoy
    { "kit_cymbale_1", "Hat tight", Tag::hat }, // Drum_Fill_Tight (1), tranche 0, premier des deux hats, fondu
    { "kit_cymbale_2", "Snare crash", Tag::snare }, // Drum_Fill_12, tranche 13, raccourcie a 0,38 s, fondu
    { "kit_perc_1", "Perc 1", Tag::perc }, // Drum_Fill_Tight (1), tranche 1
    { "kit_perc_2", "Snare tight 2", Tag::snare }, // Drum_Fill_Tight (1), tranche 7 (une caisse claire)
    { "kit_perc_3", "Djembe 1", Tag::perc }, // Perc_Djembe__2026-12-08_224108, tranche 0, one-shot fait par yoy
    { "kit_perc_4", "Djembe 2", Tag::perc }, // Perc_Djembe__2026-12-08_224108, tranche 1, one-shot fait par yoy
    { "kit_perc_5", "Djembe 3", Tag::perc }, // Perc_Djembe__2026-12-08_224108, tranche 2, one-shot fait par yoy
    { "kit_perc_6", "Djembe 4", Tag::perc }, // Perc_Djembe__2026-12-08_224108, tranche 3, one-shot fait par yoy
    { "kit_perc_7", "Bongo 1", Tag::perc }, // Perc_bongo_2026-12-08_224159, tranche 0, one-shot fait par yoy
    { "kit_perc_8", "Bongo 2", Tag::perc }, // Perc_bongo_2026-12-08_224159, tranche 1, one-shot fait par yoy
    { "kit_perc_9", "Bongo 3", Tag::perc }, // Perc_bongo_2026-12-08_224159, tranche 2, one-shot fait par yoy
    { "kit_perc_10", "Bongo 4", Tag::perc }, // Perc_bongo_2026-12-08_224159, tranche 3, one-shot fait par yoy
    { "kit_perc_11", "Bongo 5", Tag::perc }, // Perc_Bongo_2026-12-08_224229, tranche 0, one-shot fait par yoy
    { "kit_perc_12", "Bongo 6", Tag::perc }, // Perc_Bongo_2026-12-08_224229, tranche 1, one-shot fait par yoy
    { "kit_perc_13", "Bongo 7", Tag::perc }, // Perc_Bongo_2026-12-08_224229, tranche 2, one-shot fait par yoy
    { "kit_perc_14", "Perc shot 1", Tag::perc }, // Perc_shot_2026-12-08_224249, tranche 0, one-shot fait par yoy
    { "kit_perc_15", "Perc shot 2", Tag::perc }, // Perc_shot_2026-12-08_224249, tranche 1, one-shot fait par yoy
    { "kit_perc_16", "Perc shot 3", Tag::perc }, // Perc_shot_2026-12-08_224249, tranche 2, one-shot fait par yoy
    { "kit_perc_17", "Perc shot 4", Tag::perc }, // Perc_shot_2026-12-08_224249, tranche 3, one-shot fait par yoy
    { "kit_glitch_1", "Glitch 1", Tag::glitch }, // Glitch_Fill_63, tranche 0
    { "kit_glitch_2", "Glitch 2", Tag::glitch }, // Glitch_Fill_49, tranche 4
    { "kit_glitch_3", "Glitch 3", Tag::glitch }, // Glitch_Fill_49, tranche 6
    { "kit_glitch_4", "Glitch 4", Tag::glitch }, // Glitch_Fill_49, tranche 17
    { "kit_glitch_5", "Glitch 5", Tag::glitch }, // Glitch_Fill_49, tranche 18
    { "kit_glitch_6", "Glitch 6", Tag::glitch }, // Glitch_Fill_40, tranche 3
    { "kit_glitch_7", "Glitch 7", Tag::glitch }, // Glitch_Fill_40, tranche 15
    { "kit_glitch_8", "Glitch 8", Tag::glitch }, // Glitch_Fill_40, tranche 10
    { "kit_glitch_9", "Glitch 9", Tag::glitch }, // Glitch_Fill_32, tranche 6
    { "kit_glitch_10", "Glitch 10", Tag::glitch }, // Glitch_Fill_32, tranche 8
};

const Tag tagsSynth[nbSonsSynth] = { Tag::kick, Tag::snare, Tag::tom, Tag::tom, Tag::hat, Tag::hat, Tag::perc };

/** Sinus dont la frequence glisse de f0 a f1 (temps `glisse` en s), enveloppe exponentielle. */
void tonal (std::vector<float>& out, double sr, double f0, double f1, double glisse, double decay, float gain)
{
    double phase = 0.0;
    for (size_t i = 0; i < out.size(); ++i)
    {
        const double t = static_cast<double> (i) / sr;
        const double f = f1 + (f0 - f1) * std::exp (-t / glisse);
        phase += deuxPi * f / sr;
        out[i] += gain * static_cast<float> (std::sin (phase) * std::exp (-t / decay));
    }
}

void bruit (std::vector<float>& out, double sr, float hp, float lp, double decay, float gain, std::uint32_t graine)
{
    droz::Rng rng;
    rng.seed (graine);
    droz::FiltreSVF fh, fl;
    fh.regle (sr, hp, 0.7f);
    fl.regle (sr, lp, 0.7f);
    for (size_t i = 0; i < out.size(); ++i)
    {
        const double t = static_cast<double> (i) / sr;
        const float v = fl.passeBas (0, fh.passeHaut (0, rng.bi()));
        out[i] += gain * v * static_cast<float> (std::exp (-t / decay));
    }
}

void normaliser (std::vector<float>& v, float crete)
{
    float m = 0.0f;
    for (float x : v)
        m = std::max (m, std::abs (x));
    if (m > 0.0f)
        for (auto& x : v)
            x *= crete / m;
    // Fondu de fin de 5 ms : pas de clic quand le son s'arrete.
    const size_t f = std::min (v.size(), static_cast<size_t> (240));
    for (size_t i = 0; i < f; ++i)
        v[v.size() - 1 - i] *= static_cast<float> (i) / static_cast<float> (f);
}
} // namespace

const SonUsine& sonUsine (int index) noexcept
{
    return sons[(index % nbSonsUsine + nbSonsUsine) % nbSonsUsine];
}

int indexUsine (const char* id) noexcept
{
    // Retire du kit (doublon de Hat live 5) : les projets qui l'utilisaient prennent Hat live 5.
    if (std::strcmp (id, "kit_hat_9") == 0)
        id = "kit_hat_8";
    for (int i = 0; i < nbSonsUsine; ++i)
        if (std::strcmp (sons[i].id, id) == 0)
            return i;
    return -1;
}

Tag tagSynth (int index) noexcept
{
    return tagsSynth[(index % nbSonsSynth + nbSonsSynth) % nbSonsSynth];
}

std::vector<float> synthetiserSon (int index, double sr)
{
    auto duree = [sr] (double s) { return std::vector<float> (static_cast<size_t> (s * sr), 0.0f); };
    std::vector<float> v;
    switch (index)
    {
        case 0: // grosse caisse : sinus qui chute de 150 a 48 Hz, petit clic
            v = duree (0.6);
            tonal (v, sr, 150.0, 48.0, 0.035, 0.22, 1.0f);
            bruit (v, sr, 1500.0f, 6000.0f, 0.004, 0.25f, 11u);
            break;
        case 1: // caisse claire : peau a 190 Hz + timbre (bruit 1,5 a 9 kHz)
            v = duree (0.4);
            tonal (v, sr, 240.0, 185.0, 0.02, 0.07, 0.6f);
            bruit (v, sr, 1500.0f, 9000.0f, 0.11, 0.9f, 23u);
            break;
        case 2: // tom haut
            v = duree (0.7);
            tonal (v, sr, 260.0, 190.0, 0.05, 0.22, 1.0f);
            bruit (v, sr, 600.0f, 3000.0f, 0.01, 0.12f, 31u);
            break;
        case 3: // tom bas
            v = duree (0.9);
            tonal (v, sr, 160.0, 105.0, 0.06, 0.3, 1.0f);
            bruit (v, sr, 400.0f, 2500.0f, 0.012, 0.12f, 37u);
            break;
        case 4: // charleston ferme : bruit tres aigu, tres court
            v = duree (0.12);
            bruit (v, sr, 7000.0f, 16000.0f, 0.03, 1.0f, 41u);
            break;
        case 5: // cymbale : carres metalliques (rapports de la 808) + bruit aigu, longue
        {
            v = duree (2.0);
            static const double f[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
            std::vector<float> metal (v.size(), 0.0f);
            for (double base : f)
            {
                double ph = 0.0;
                for (size_t i = 0; i < metal.size(); ++i)
                {
                    ph += base * 1.7 / sr;
                    metal[i] += (ph - std::floor (ph)) < 0.5 ? 0.15f : -0.15f;
                }
            }
            droz::FiltreSVF h;
            h.regle (sr, 6000.0f, 0.8f);
            for (size_t i = 0; i < v.size(); ++i)
                v[i] += h.passeHaut (0, metal[i]) * static_cast<float> (std::exp (-static_cast<double> (i) / sr / 0.6));
            bruit (v, sr, 8000.0f, 18000.0f, 0.5, 0.5f, 43u);
            break;
        }
        default: // rim : clic boise a 1,7 kHz
            v = duree (0.15);
            tonal (v, sr, 1750.0, 1650.0, 0.01, 0.025, 1.0f);
            bruit (v, sr, 2000.0f, 8000.0f, 0.006, 0.4f, 53u);
            break;
    }
    normaliser (v, index == 4 ? 0.6f : 0.89f);
    return v;
}
} // namespace pf
