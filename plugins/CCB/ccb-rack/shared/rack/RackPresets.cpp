// Presets d'usine de CCB Rack : la base "Init" (ambiance ~20 %) et 50 presets,
// 10 par categorie. Valeurs en unites reelles des parametres (%, Hz, dB, index).
// Un parametre absent garde la valeur de la base Init.

#include "RackController.h"

namespace ccb
{

namespace
{
    using V = std::vector<std::pair<juce::String, float>>;

    // Raccourcis : module coupe
    const std::pair<juce::String, float> noFilter { "filt_bypass", 1.0f }, noDist { "dist_bypass", 1.0f },
        noTape { "tape_bypass", 1.0f }, noComp { "comp_bypass", 1.0f }, noCrush { "crush_bypass", 1.0f },
        noNoise { "noise_bypass", 1.0f }, noDelay { "dly_bypass", 1.0f }, noReverb { "rev_bypass", 1.0f };

    /** Dans le rack, Filter et Tape n'ont pas de melange sec / traite (filtres internes,
        wow = phasing) : leur ancien Mix devient leur Amount, qui dose l'intensite des reglages.
        La brique reste a 100 % de traite. Les autres modules gardent leur Mix. */
    V convertMixes (V values)
    {
        const std::pair<const char*, ccb::RackSlot> map[] = {
            { "filt_mix", ccb::RackSlot::filter }, { "tape_mix", ccb::RackSlot::tape } };
        for (auto& [id, v] : values)
            for (const auto& [mixID, slot] : map)
                if (id == mixID)
                    id = ccb::RackEngine::moduleAmountID (slot);
        return values;
    }

    RackPreset make (const char* cat, const char* name, V values, const char* order = "")
    {
        values = convertMixes (std::move (values));
        RackPreset p;
        p.category = cat;
        p.name = name;
        p.order = order;
        p.values = std::move (values);
        return p;
    }
}

juce::StringArray RackController::categories()
{
    return { "Pad", "Keys", "Drums", "Percussion", "Basse" };
}

const RackPreset& RackController::initPreset()
{
    static const RackPreset init = make ("", "Init", {
        // Base du rack : Filter et Tape ecrits en "Mix", convertis en Amount
        // Filter : on ouvre a peine les deux bouts, un souffle de drive et de derive
        { "filt_hpFreq", 15.0f }, { "filt_lpFreq", 16000.0f }, { "filt_drive", 10.0f }, { "filt_drift", 10.0f },
        // Distortion : tube discret en parallele
        { "dist_mode", 1.0f }, { "dist_drive", 15.0f }, { "dist_mix", 30.0f },
        // Tape : un peu de bande, un peu de mouvement
        { "tape_drive", 30.0f }, { "tape_wow", 10.0f }, { "tape_flutter", 8.0f },
        // Comp : opto doux en parallele
        { "comp_mode", 0.0f }, { "comp_threshold", -24.0f }, { "comp_ratio", 3.0f }, { "comp_mix", 60.0f }, { "comp_color", 30.0f }, { "comp_makeup", 6.0f },
        // Crush : a peine
        { "crush_bits", 12.0f }, { "crush_rate", 24000.0f }, { "crush_mix", 15.0f },
        // Noise : vinyle tres bas, qui suit le jeu
        { "noise_aType", 0.0f }, { "noise_aLevel", -42.0f }, { "noise_envAmount", 60.0f },
        // Delay et Reverb : presents mais en retrait
        { "dly_mix", 12.0f }, { "dly_feedback", 30.0f },
        { "rev_mix", 15.0f }, { "rev_decay", 2.2f }, { "rev_size", 55.0f },
    });
    return init;
}

const std::vector<RackPreset>& RackController::factoryPresets()
{
    static const std::vector<RackPreset> list = {
        //======================================================================
        // PAD
        make ("Pad", "Dusty Cloud", { { "tape_wow", 30 }, { "tape_flutter", 15 }, { "tape_hiss", 15 }, { "noise_aLevel", -34 },
                                      { "rev_mix", 35 }, { "rev_decay", 5 }, { "rev_size", 80 }, { "dly_mix", 18 }, { "dly_feedback", 45 },
                                      { "dly_div", 15 }, { "filt_lpFreq", 9000 }, noCrush }),
        make ("Pad", "Velvet Haze", { { "filt_lpFreq", 7000 }, { "filt_lpRes", 15 }, { "tape_drive", 45 }, { "tape_speed", 0 },
                                      { "comp_threshold", -28 }, { "comp_mix", 70 }, { "rev_mix", 30 }, { "rev_decay", 4 },
                                      { "rev_character", 1 }, { "xy_y", 0.35f }, noDist, noCrush }),
        make ("Pad", "Broken Choir", { { "crush_bits", 8 }, { "crush_rate", 12000 }, { "crush_mix", 30 }, { "tape_wow", 45 },
                                       { "rev_decay", 8 }, { "rev_mix", 40 }, { "rev_size", 90 }, noDelay }),
        make ("Pad", "Lofi Sunrise", { { "tape_speed", 0 }, { "tape_wow", 25 }, { "tape_hiss", 20 }, { "noise_aType", 1 },
                                       { "noise_aLevel", -38 }, { "filt_lpFreq", 8000 }, { "xy_x", 0.3f }, { "xy_y", 0.4f } }),
        make ("Pad", "Frozen Glass", { { "rev_decay", 12 }, { "rev_mix", 45 }, { "rev_modDepth", 60 }, { "rev_focusHigh", 9000 },
                                       { "dly_mix", 20 }, { "dly_feedback", 55 }, { "dly_mode", 1 }, { "filt_hpFreq", 150 },
                                       noDist, noCrush }),
        make ("Pad", "Wobbly VHS", { { "tape_wow", 60 }, { "tape_flutter", 35 }, { "tape_wowRate", 0.5f }, { "tape_stereoDrift", 60 },
                                     { "noise_aType", 2 }, { "noise_aLevel", -36 }, { "filt_lpFreq", 6500 }, { "crush_bits", 10 },
                                     { "crush_mix", 20 } }),
        make ("Pad", "Warm Blanket", { { "xy_y", 0.6f }, { "tape_drive", 50 }, { "comp_threshold", -26 }, { "comp_mix", 80 },
                                       { "filt_lpFreq", 10000 }, { "rev_mix", 22 } }),
        make ("Pad", "Distant Station", { { "noise_aType", 4 }, { "noise_aLevel", -30 }, { "filt_hpFreq", 300 }, { "filt_lpFreq", 4500 },
                                          { "filt_lpRes", 20 }, { "crush_mode", 1 }, { "crush_bits", 8 }, { "crush_mix", 35 },
                                          { "rev_mix", 30 }, { "rev_decay", 3 } }),
        make ("Pad", "Slow Bloom", { { "dly_div", 13 }, { "dly_feedback", 60 }, { "dly_mix", 25 }, { "dly_age", 50 },
                                     { "rev_decay", 6 }, { "rev_mix", 35 }, { "rev_duckAmount", 40 }, noComp },
              "filter,eq1,distortion,tape,crush,eq2,noise,reverb,delay,comp,multiband"),
        make ("Pad", "Shimmer Dust", { { "filt_hpFreq", 200 }, { "rev_decay", 7 }, { "rev_mix", 40 }, { "rev_size", 85 },
                                       { "rev_focusLow", 300 }, { "dly_mix", 20 }, { "dly_feedback", 40 }, { "dly_mode", 1 },
                                       { "dly_tone", 30 }, { "noise_aType", 6 }, { "noise_aLevel", -48 }, { "tape_wow", 15 } }),

        //======================================================================
        // KEYS
        make ("Keys", "Old Rhodes", { { "tape_drive", 45 }, { "tape_wow", 18 }, { "tape_flutter", 10 }, { "comp_threshold", -22 },
                                      { "comp_mix", 70 }, { "dist_drive", 20 }, { "dist_mix", 35 }, { "rev_mix", 18 },
                                      { "rev_decay", 1.8f }, { "noise_aLevel", -40 } }),
        make ("Keys", "Cassette Piano", { { "tape_speed", 0 }, { "tape_wow", 30 }, { "tape_flutter", 20 }, { "tape_hiss", 12 },
                                          { "noise_aType", 2 }, { "noise_aLevel", -38 }, { "filt_lpFreq", 7500 }, noCrush }),
        make ("Keys", "Smoky Wurli", { { "dist_drive", 35 }, { "dist_mix", 50 }, { "dist_tone", -20 }, { "tape_drive", 40 },
                                       { "comp_mode", 2 }, { "comp_threshold", -20 }, { "comp_ratio", 4 }, { "comp_mix", 60 },
                                       { "rev_character", 1 }, { "rev_mix", 18 } }),
        make ("Keys", "Felt Room", { { "filt_lpFreq", 6000 }, { "comp_threshold", -26 }, { "comp_mix", 70 }, { "rev_decay", 1.2f },
                                     { "rev_size", 35 }, { "rev_mix", 25 }, { "rev_erLevel", -6 }, { "noise_aLevel", -44 },
                                     noDelay, noCrush }),
        make ("Keys", "Sampler Keys", { { "crush_mode", 2 }, { "crush_bits", 12 }, { "crush_rate", 26000 }, { "crush_mix", 60 },
                                        { "filt_lpFreq", 11000 }, { "tape_drive", 25 }, noDist }),
        make ("Keys", "Bit Organ", { { "crush_bits", 7 }, { "crush_rate", 16000 }, { "crush_mix", 45 }, { "dist_mode", 0 },
                                     { "dist_drive", 30 }, { "dly_mix", 15 }, { "dly_mode", 1 }, { "rev_mix", 20 } }),
        make ("Keys", "Late Night EP", { { "tape_drive", 35 }, { "tape_wow", 12 }, { "comp_mix", 60 }, { "dly_div", 12 },
                                         { "dly_feedback", 35 }, { "dly_mix", 16 }, { "dly_age", 40 }, { "rev_mix", 22 },
                                         { "rev_decay", 2.6f }, { "rev_duckAmount", 30 }, { "xy_y", 0.3f } }),
        make ("Keys", "Thin Upright", { { "xy_x", 0.6f }, { "xy_y", 0.1f }, { "filt_hpFreq", 120 }, { "comp_mode", 1 },
                                        { "comp_threshold", -20 }, { "comp_mix", 50 } }),
        make ("Keys", "Toy Box", { { "crush_bits", 9 }, { "crush_rate", 18000 }, { "crush_mix", 35 }, { "tape_wow", 35 },
                                   { "tape_speed", 0 }, { "filt_hpFreq", 200 }, { "filt_lpFreq", 9000 }, { "rev_size", 30 },
                                   { "rev_decay", 1.2f }, { "rev_mix", 20 } }),
        make ("Keys", "Radio Keys", { { "noise_aType", 4 }, { "noise_aLevel", -34 }, { "filt_hpFreq", 400 }, { "filt_lpFreq", 5000 },
                                      { "filt_lpRes", 25 }, { "dist_mode", 2 }, { "dist_drive", 25 }, { "dist_mix", 40 },
                                      { "rev_mix", 10 } }),

        //======================================================================
        // DRUMS
        make ("Drums", "Dusty Breaks", { { "comp_mode", 2 }, { "comp_threshold", -24 }, { "comp_ratio", 8 }, { "comp_mix", 60 },
                                         { "tape_drive", 50 }, { "crush_rate", 26000 }, { "crush_mix", 25 }, { "filt_lpFreq", 12000 },
                                         { "noise_aLevel", -40 }, { "rev_mix", 10 }, { "rev_decay", 0.8f }, { "rev_size", 25 },
                                         noDelay }),
        make ("Drums", "SP Crunch", { { "crush_mode", 2 }, { "crush_bits", 12 }, { "crush_rate", 26040 }, { "crush_mix", 70 },
                                      { "crush_drive", 6 }, { "comp_mode", 2 }, { "comp_threshold", -22 }, { "comp_ratio", 4 },
                                      { "comp_mix", 70 }, { "tape_drive", 40 }, noDist, noDelay, noReverb }),
        make ("Drums", "Smashed Room", { { "comp_mode", 2 }, { "comp_allButtons", 1 }, { "comp_mix", 45 }, { "rev_decay", 1.0f },
                                         { "rev_size", 30 }, { "rev_mix", 22 }, { "rev_erLevel", -4 }, { "dist_drive", 25 },
                                         noDelay },
               "filter,eq1,distortion,tape,crush,eq2,noise,reverb,comp,delay,multiband"),
        make ("Drums", "Tape Glue", { { "tape_drive", 60 }, { "comp_threshold", -20 }, { "comp_mix", 80 }, { "rev_mix", 8 },
                                      noDist, noCrush, noDelay }),
        make ("Drums", "Lo-Fi Kit", { { "filt_hpFreq", 60 }, { "filt_lpFreq", 7000 }, { "filt_lpRes", 10 }, { "crush_bits", 10 },
                                      { "crush_rate", 20000 }, { "crush_mix", 40 }, { "noise_aLevel", -36 }, { "rev_mix", 12 },
                                      { "rev_decay", 0.9f }, noDelay }),
        make ("Drums", "Parallel Punch", { { "comp_mode", 1 }, { "comp_threshold", -30 }, { "comp_ratio", 8 }, { "comp_attack", 0.7f },
                                           { "comp_mix", 50 }, { "comp_autoMakeup", 1 }, { "dist_mode", 0 }, { "dist_drive", 25 },
                                           { "mb_on", 1 }, { "mb_amount", 25 }, { "mb_style", 30 }, { "rev_mix", 8 }, noDelay }),
        make ("Drums", "OTT Drums", { { "mb_on", 1 }, { "mb_amount", 55 }, { "mb_style", 100 }, { "mb_time", 30 }, { "rev_mix", 8 },
                                      noComp, noDelay, noCrush }),
        make ("Drums", "Trashy Box", { { "dist_mode", 3 }, { "dist_drive", 40 }, { "dist_mix", 35 }, { "crush_bits", 8 },
                                       { "crush_mix", 30 }, { "filt_hpFreq", 80 }, { "comp_mode", 2 }, { "comp_mix", 60 },
                                       noDelay, noReverb }),
        make ("Drums", "Vintage Bus", { { "xy_y", 0.5f }, { "tape_drive", 45 }, { "comp_threshold", -22 }, { "comp_mix", 70 },
                                        { "filt_lpFreq", 14000 }, { "rev_mix", 10 }, noDelay }),
        make ("Drums", "Room Tone", { { "rev_decay", 1.4f }, { "rev_size", 40 }, { "rev_mix", 25 }, { "rev_erLevel", -3 },
                                      { "rev_character", 1 }, { "comp_mode", 1 }, { "comp_mix", 55 }, { "noise_aType", 1 },
                                      { "noise_aLevel", -44 }, noDelay, noCrush }),

        //======================================================================
        // PERCUSSION
        make ("Percussion", "Shaker Dust", { { "filt_hpFreq", 250 }, { "dly_div", 10 }, { "dly_feedback", 25 }, { "dly_mix", 15 },
                                             { "dly_mode", 1 }, { "rev_mix", 18 }, { "rev_decay", 1.2f }, { "crush_bits", 11 },
                                             { "crush_mix", 20 }, { "tape_wow", 10 } }),
        make ("Percussion", "Ping Pong Hands", { { "dly_mode", 1 }, { "dly_div", 9 }, { "dly_feedback", 40 }, { "dly_mix", 25 },
                                                 { "rev_mix", 15 }, { "comp_mode", 1 }, { "comp_mix", 50 } }),
        make ("Percussion", "Clay Pots", { { "filt_lpFreq", 6000 }, { "filt_lpRes", 20 }, { "tape_drive", 40 }, { "rev_size", 30 },
                                           { "rev_decay", 0.8f }, { "rev_mix", 22 }, noDelay }),
        make ("Percussion", "Tribal Space", { { "rev_decay", 3.5f }, { "rev_mix", 30 }, { "rev_size", 70 }, { "dly_div", 12 },
                                              { "dly_feedback", 35 }, { "dly_mix", 18 }, { "dly_age", 40 }, { "comp_mix", 60 } }),
        make ("Percussion", "Bit Clicks", { { "crush_bits", 6 }, { "crush_rate", 12000 }, { "crush_mix", 50 }, { "filt_hpFreq", 300 },
                                            { "dly_div", 7 }, { "dly_feedback", 30 }, { "dly_mix", 18 }, noReverb }),
        make ("Percussion", "Wooden Room", { { "rev_decay", 0.7f }, { "rev_size", 20 }, { "rev_erLevel", -2 }, { "rev_mix", 28 },
                                             { "comp_mode", 2 }, { "comp_threshold", -20 }, { "comp_mix", 50 }, { "filt_lpFreq", 11000 },
                                             noDelay }),
        make ("Percussion", "Dub Perc", { { "dly_div", 12 }, { "dly_feedback", 70 }, { "dly_mix", 30 }, { "dly_age", 60 },
                                          { "dly_tone", -30 }, { "rev_mix", 20 }, { "rev_decay", 2.5f }, { "filt_hpFreq", 150 },
                                          noCrush }),
        make ("Percussion", "Vinyl Congas", { { "noise_aLevel", -32 }, { "noise_aTexture", 70 }, { "tape_drive", 35 },
                                              { "tape_wow", 15 }, { "filt_lpFreq", 9000 }, { "rev_mix", 15 } }),
        make ("Percussion", "Thin Tops", { { "xy_x", 0.7f }, { "comp_mode", 1 }, { "comp_mix", 50 }, { "dly_mix", 10 }, { "rev_mix", 12 } }),
        make ("Percussion", "Metal Garden", { { "dist_mode", 4 }, { "dist_drive", 30 }, { "dist_mix", 25 }, { "rev_decay", 4 },
                                              { "rev_mix", 30 }, { "rev_modDepth", 60 }, { "dly_mode", 1 }, { "dly_feedback", 45 },
                                              { "dly_mix", 20 } }),

        //======================================================================
        // BASSE
        make ("Basse", "Warm Sub", { { "filt_lpFreq", 3000 }, { "tape_drive", 50 }, { "comp_threshold", -22 }, { "comp_mix", 70 },
                                     noDelay, noReverb, noNoise, noCrush }),
        make ("Basse", "Tape Bass", { { "tape_drive", 65 }, { "tape_speed", 0 }, { "comp_mode", 2 }, { "comp_threshold", -20 },
                                      { "comp_ratio", 4 }, { "comp_mix", 60 }, { "noise_aLevel", -46 }, noDelay, noReverb, noCrush }),
        make ("Basse", "Fuzz Bass", { { "dist_mode", 3 }, { "dist_drive", 45 }, { "dist_mix", 45 }, { "dist_tight", 120 },
                                      { "filt_lpFreq", 5000 }, { "filt_lpRes", 10 }, { "comp_mode", 1 }, { "comp_mix", 60 },
                                      noDelay, noReverb, noCrush }),
        make ("Basse", "8-Bit Bass", { { "crush_bits", 6 }, { "crush_rate", 16000 }, { "crush_mix", 60 }, { "filt_lpFreq", 8000 },
                                       noDist, noDelay, noReverb }),
        make ("Basse", "Dub Bass", { { "filt_lpFreq", 1500 }, { "filt_lpRes", 20 }, { "tape_drive", 45 }, { "tape_wow", 8 },
                                     { "comp_threshold", -24 }, { "comp_mix", 80 }, { "rev_mix", 6 }, { "rev_decay", 0.8f },
                                     noDelay, noCrush }),
        make ("Basse", "Growl", { { "dist_mode", 2 }, { "dist_drive", 50 }, { "dist_mix", 40 }, { "dist_character", 70 },
                                  { "filt_lpFreq", 4000 }, { "filt_lpRes", 35 }, { "filt_drive", 30 }, { "comp_mode", 2 },
                                  { "comp_threshold", -18 }, { "comp_mix", 60 }, noDelay, noReverb }),
        make ("Basse", "Round Glue", { { "mb_on", 1 }, { "mb_amount", 35 }, { "mb_style", 20 }, { "mb_time", 50 }, { "comp_mix", 60 },
                                       { "tape_drive", 40 }, noDelay, noReverb, noCrush }),
        make ("Basse", "Lo-Fi Bass", { { "crush_mode", 2 }, { "crush_bits", 12 }, { "crush_rate", 22050 }, { "crush_mix", 40 },
                                       { "tape_speed", 0 }, { "tape_drive", 50 }, { "tape_wow", 10 }, { "noise_aLevel", -42 },
                                       noDelay, noReverb }),
        make ("Basse", "Acid Line", { { "filt_mode", 1 }, { "filt_lpFreq", 2500 }, { "filt_lpRes", 55 }, { "filt_drive", 40 },
                                      { "dist_mode", 2 }, { "dist_drive", 25 }, { "dist_mix", 30 }, { "dly_div", 12 },
                                      { "dly_feedback", 30 }, { "dly_mix", 12 }, noReverb }),
        make ("Basse", "OTT Bass", { { "mb_on", 1 }, { "mb_amount", 50 }, { "mb_style", 100 }, { "mb_time", 30 }, { "dist_drive", 25 },
                                     { "dist_mix", 35 }, noDelay, noReverb, noCrush }),
    };
    return list;
}

} // namespace ccb
