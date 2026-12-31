// Les presets d'usine, par categorie (inclus par Presets.cpp). Un projet ne garde pas leur numero, seulement leur nom.
// nom, categorie, niveau (dB ajoutes a l'entree du master, mesures pour que tous jouent aussi fort), silence retire au debut (en temps),
// puis la recette, ou le fichier de presets-usine/ (ceux que yoy a faits dans le plugin).

static const std::vector<Fabrique>& fabriques()
{
    static const std::vector<Fabrique> f {
        { "Init", 0, 0, 0, nullptr, "init" },
        { "Long souffle", 0, -0.4, 3.66, []
        {
            Aide a ("Long souffle", 4, .45f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pic ("whoosh-long-12", { .entree = .6, .sortie = 1.2 }).rev (30, 4).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 1800, 20000).c (pan, { { -1, -30 }, { 0, 0 }, { 1, 30 } });
            a.bruit (4, 80, -20).rev (35, 4).fx ({ fxFiltre, fxReverb }).cloche (-8).lien (f_lp, 0, 250, 6000);
            return a.fini();
        } },
        { "Vent du nord", 0, 4.1, 8.38, nullptr, "vent-du-nord" },
        { "Souffle de métal", 0, 3.2, 5.38, []
        {
            Aide a ("Souffle de métal", 4, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (G).son ("texture-metal").v ({ { gr_size, 90 }, { gr_spray, 50 }, { gr_wide, 100 }, { f_hp, 700 } }).rev (50, 6, 10000).fx ({ fxFiltre, fxReverb }).cloche (-2).c (gr_dens, { { -1, 10 }, { 0, 110 }, { 1, 10 } }).c (gr_pos, { { -1, 0 }, { 1, 90 } }).lien (pitch, 0, -7, 7);
            a.lane (A).pic ("whoosh-spectral-1", { .gain = -2 }).rev (25, 4).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 900, 16000);
            return a.fini();
        } },
        { "Avion", 0, 6.1, 8.84, []
        {
            Aide a ("Avion", 6, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.bruit (1, 100, -30).v ({ { passage, 85 }, { pass_w, 1.6f }, { r_size, 90 } }).rev (25, 5, 3000).fx ({ fxFiltre, fxReverb }).cloche (0, .4f, -.4f).lien (f_lp, 0, 180, 5000);
            a.onde (1, 38, 60, 70, 7).v ({ { passage, 90 }, { pass_w, 1.6f }, { wt_str, 25 } }).fx ({ fxFiltre, fxDisto }).cloche (-14).lien (f_lp, 0, 150, 1800).c (pitch, { { -1, 3 }, { -.2f, 3 }, { .2f, -4 }, { 1, -4 } });
            return a.fini();
        } },
        { "Whoosh court", 0, 6.2, 1.3, []
        {
            Aide a ("Whoosh court", 1, .55f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pic ("whoosh-audio-2-2", { .v = 1.7 }).v ({ { f_hp, 120 } }).rev (18, 1.2f).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 1200, 20000);
            a.bruit (0, 80, 10).fx ({ fxFiltre }).cloche (-8).lien (f_lp, 0, 500, 14000).c (pan, { { -1, -70 }, { 1, 70 } });
            return a.fini();
        } },
        { "Mystic", 0, 2.5, 2.16, nullptr, "mystic" },
        { "Basic Woosh", 0, 4.7, 2.88, nullptr, "basic-woosh" },
        { "Crunchy woosh", 0, -2.2, 1.8, nullptr, "crunchy-woosh" },
        { "Sweep atonal", 1, -5.9, 0, sweepAtonal },
        { "Voiture qui passe", 1, -5.2, 1.98, voiture },
        { "Plastique aspiré", 1, 2, 5.7, plastique },
        { "Métal qui monte", 1, 0, 4.9, metal },
        { "Glissement", 1, 4.3, 0.34, []
        {
            Aide a ("Glissement", 4, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.lane (A).pic ("sweep-atonal-1", { .entree = .3 }).rev (20, 3, 9000).fx ({ fxFiltre, fxReverb }).lien (f_hp, 0, 20, 300);
            a.onde (1, 45, 40, 80, 7).v ({ { wt_str, 50 }, { f_hp, 200 } }).rev (25, 3).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -60, .2f }, { 0, -12 } }).lien (pitch, 0, -12, 26).lien (f_lp, 0, 500, 9000);
            return a.fini();
        } },
        { "Glissement double", 1, 1, 0, []
        {
            Aide a ("Glissement double", 4, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.lane (A).pic ("sweep-atonal-2", { .entree = .3 }).rev (18, 2.5f, 9000).fx ({ fxReverb }).c (pan, { { -1, -40 }, { 0, 0 } });
            a.lane (A).pic ("sweep-atonal-1", { .entree = 1, .pitch = 7, .gain = -8 }).v ({ { f_hp, 400 } }).rev (30, 3, 9000).fx ({ fxFiltre, fxReverb }).c (pan, { { -1, 50 }, { 0, 0 } }).c (au_hz, { { -1, 0 }, { 0, 180 } });
            return a.fini();
        } },
        { "Fractal", 1, -0.9, 2.1, []
        {
            Aide a ("Fractal", 5, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).pic ("sweep-fractal-riser", { .entree = .5, .sortie = .4 }).rev (22, 3, 9000).fx ({ fxFiltre, fxReverb }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -12 }, { 1, -60 } }).lien (f_hp, 0, 20, 260);
            a.lane (G).son ("sweep-fractal-riser").v ({ { gr_size, 45 }, { gr_spray, 15 }, { gr_wide, 100 }, { f_hp, 900 } }).rev (35, 3).fx ({ fxFiltre, fxReverb }).monte (-10).c (gr_pos, { { -1, 20 }, { 0, 72 } }).c (gr_dens, { { -1, 8 }, { 0, 120 } }).c (pitch, { { -1, 0 }, { 0, 12 } });
            return a.fini();
        } },
        { "Essaim", 1, -0.6, 5.4, []
        {
            Aide a ("Essaim", 5, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.onde (2, 47, 35, 100, 16).v ({ { wt_spr, 100 }, { f_hp, 150 } }).rev (30, 4).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -40 }, { 0, -4 } }).c (wt_det, { { -1, 15 }, { 0, 100 } }).lien (pitch, 0, 0, 19).lien (f_lp, 0, 400, 14000);
            a.lane (G).son ("sweep-atonal-2").v ({ { gr_size, 70 }, { gr_spray, 45 }, { gr_wide, 100 }, { f_hp, 400 } }).rev (35, 4).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -60 }, { 0, -4 } }).c (gr_pos, { { -1, 30 }, { 0, 94 } }).c (gr_dens, { { -1, 12 }, { 0, 140 } });
            return a.fini();
        } },
        { "Fréquences qui glissent", 1, -3.7, 3.14, []
        {
            Aide a ("Fréquences qui glissent", 4, .6f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).envers ("instru-pizz-verb", { .gain = 2 }).rev (35, 5, 9000).fx ({ fxFiltre, fxReverb }).c (au_hz, { { -1, -500, .3f }, { 0, 700 } });
            a.lane (A).pose ("perc-verb-2", 0, { .sortie = 1 }).rev (35, 5).fx ({ fxReverb }).c (au_hz, { { -1, 600 }, { 0, 600, -.3f }, { 1, -300 } });
            a.onde (1, 52, 20, 60).v ({ { wt_str, 30 } }).rev (30, 4).fx ({ fxFiltre, fxReverb }).cloche (-12).c (wt_shift, { { -1, 0 }, { 0, 500 }, { 1, 40 } }).lien (f_lp, 0, 500, 9000);
            return a.fini();
        } },
        { "Radio perdue", 1, -1.4, 3.8, []
        {
            Aide a ("Radio perdue", 3, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.bruit (6, 100).v ({ { c_bits, 7 }, { c_rate, 9000 }, { c_mix, 45 }, { f_hp, 250 } }).rev (20, 2).fx ({ fxFiltre, fxCrush, fxReverb }).monte (-2, -40).lien (f_lp, 0, 900, 12000).c (pan, { { -1, -60 }, { 0, 30 } });
            a.onde (3, 55, 70, 30, 3).v ({ { wt_str, 80 }, { c_mix, 60 }, { l1_spd, 9 }, { l1_amt, 35 } }).lfo (0, wt_pos, 4).fx ({ fxCrush, fxFiltre }).monte (-10).lien (pitch, 0, -10, 20).c (c_rate, { { -1, 1500 }, { 0, 16000 } });
            return a.fini();
        } },
        { "Masse qui avance", 1, 3, 1.04, []
        {
            Aide a ("Masse qui avance", 6, .85f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.onde (1, 29, 45, 70, 9).v ({ { wt_str, 35 }, { d_drv, 55 }, { f_hp, 40 } }).rev (18, 3).fx ({ fxDisto, fxFiltre, fxReverb }).monte (-2, -30).lien (f_lp, 0, 120, 5000).lien (pitch, 0, 0, 8);
            a.lane (A).pic ("sweep-fractal-riser", { .pitch = -12, .gain = -4 }).fx ({ fxFiltre }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).lien (f_lp, 0, 800, 14000);
            a.bruit (3, 60, -30).fx ({ fxFiltre }).monte (-14).lien (f_lp, 0, 200, 9000);
            return a.fini();
        } },
        { "Riser à échos", 2, 0.6, 0, riserEchos },
        { "Pizz en rafale", 2, -0.7, 0, []
        {
            Aide a ("Pizz en rafale", 4, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).pose ("instru-pizz-verb", -12.8, { .a = .5, .sortie = .3 }).echo (200, 94, 95, 0).rev (15, 2).v ({ { dl_age, 10 }, { dl_tone, -15 } }).fx ({ fxDelai, fxFiltre, fxReverb }).c (vol, { { -1, 6 }, { -.9f, 0 }, { -.88f, -60 } }).c (dl_time, { { -1, 250 }, { -.4f, 125 }, { 0, 31 } }).c (out, { { -1, -4 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).lien (f_hp, 0, 30, 500);
            a.bruit (0, 80).rev (15, 2).fx ({ fxFiltre, fxReverb }).monte (-14).lien (f_lp, 0, 300, 14000);
            return a.fini();
        } },
        { "Cymbale mitraillée", 2, 3.6, 0, []
        {
            Aide a ("Cymbale mitraillée", 4, .75f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).pose ("cymbale-transition-1", -12, { .de = .3, .a = .5, .sortie = .4 }).echo (180, 94, 90, 1).v ({ { dl_age, 5 } }).rev (15, 2).fx ({ fxDelai, fxFiltre, fxReverb }).c (vol, { { -1, 6 }, { -.93f, 0 }, { -.9f, -60 } }).c (dl_time, { { -1, 220 }, { 0, 25 } }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).lien (f_lp, 0, 1500, 18000);
            a.lane (A).pose ("cymbale-orchestral-crash-1", 0, { .de = .38, .sortie = 1 }).rev (20, 3).fx ({ fxReverb }).v ({ { vol, -4 } });
            return a.fini();
        } },
        { "Voix en écho", 2, 1.4, 0, []
        {
            Aide a ("Voix en écho", 5, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).pic ("voix-vocal-la", { .a = .6, .sortie = .5 }, -13).echo (250, 93, 85, 1).v ({ { dl_age, 20 }, { f_hp, 150 } }).rev (25, 3).fx ({ fxDelai, fxFiltre, fxReverb }).c (vol, { { -1, 0 }, { -.7f, 0 }, { -.6f, -60 } }).c (dl_time, { { -1, 375 }, { -.3f, 125 }, { 0, 40 } }).c (out, { { -1, -3 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).lien (pitch, 0, 0, 12);
            a.bruit (1, 85).rev (20, 2).fx ({ fxFiltre, fxReverb }).monte (-12).lien (f_lp, 0, 250, 12000);
            return a.fini();
        } },
        { "Marteau qui accélère", 2, 8.9, 0, []
        {
            Aide a ("Marteau qui accélère", 4, .9f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).pose ("perc-verb-1", -14.4, { .a = .2, .sortie = .3 }).echo (300, 95, 95, 0).v ({ { dl_age, 15 }, { d_drv, 30 } }).fx ({ fxDelai, fxDisto, fxFiltre }).c (vol, { { -1, 6 }, { -.94f, 0 }, { -.92f, -60 } }).c (dl_time, { { -1, 400 }, { 0, 28 } }).c (out, { { -1, -4 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).lien (f_lp, 0, 1200, 20000);
            a.lane (A).envers ("perc-verb-15", { .de = .2, .entree = 1 }).rev (20, 3).fx ({ fxReverb }).v ({ { vol, -4 } });
            return a.fini();
        } },
        { "Goutte à l'infini", 2, 7.4, 0, []
        {
            Aide a ("Goutte à l'infini", 5, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.onde (0, 81, 10, 5, 1).echo (300, 93, 90, 1).rev (25, 3, 9000).fx ({ fxDelai, fxFiltre, fxReverb }).c (vol, { { -1, 0 }, { -.97f, -10 }, { -.96f, -60 }, { 1, -60 } }).c (pitch, { { -1, 0 }, { 0, 12 } }).c (dl_time, { { -1, 330 }, { -.4f, 110 }, { 0, 24 } }).c (out, { { -1, -8 }, { 0, -8 }, { 0, -60 }, { 1, -60 } });
            a.lane (A).etire ("synth-nappe", false, { .envers = true }).rev (35, 3).fx ({ fxFiltre, fxReverb }).monte (-4, -40).lien (f_lp, 0, 300, 8000);
            a.bruit (4, 80).fx ({ fxFiltre }).monte (-14).lien (f_lp, 0, 300, 9000);
            return a.fini();
        } },
        { "Laser en boucle", 2, 8.8, 5.16, []
        {
            Aide a ("Laser en boucle", 3, .75f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.onde (1, 64, 60, 10, 2).v ({ { l1_spd, 4 }, { l1_amt, 45 }, { d_drv, 30 } }).lfo (0, pitch, 2).echo (125, 82, 55, 1).rev (18, 2).fx ({ fxDisto, fxFiltre, fxDelai, fxReverb }).monte (-6).c (l1_spd, { { -1, 2 }, { 0, 24 } }).c (dl_time, { { -1, 250 }, { 0, 30 } }).lien (f_lp, 0, 600, 12000);
            a.bruit (0, 80).fx ({ fxFiltre }).monte (-14).lien (f_lp, 0, 300, 15000);
            return a.fini();
        } },
        { "Crash renversé en écho", 2, -1.9, 0, []
        {
            Aide a ("Crash renversé en écho", 4, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).envers ("cymbale-orchestral-crash-1", { .a = .62, .entree = .4 }).echo (170, 80, 50, 1).rev (22, 3, 9000).fx ({ fxFiltre, fxDelai, fxReverb }).c (dl_time, { { -1, 280 }, { 0, 35 } }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -14 }, { 1, -60 } }).lien (f_hp, 0, 20, 300);
            a.lane (A).pose ("perc-verb-4", -11.2, { .a = .25, .sortie = .4 }).echo (250, 94, 90, 0).fx ({ fxDelai, fxFiltre }).c (vol, { { -1, 3 }, { -.92f, -60 } }).c (dl_time, { { -1, 300 }, { 0, 30 } }).c (out, { { -1, -4 }, { 0, -2 }, { 0, -60 }, { 1, -60 } }).lien (f_lp, 0, 900, 14000);
            return a.fini();
        } },
        { "Downfall", 3, -10, 0, downfall },
        { "Descente grise", 3, -6.7, 1.5, nullptr, "descente-grise" },
        { "Bombe grave", 3, -0.6, 0.66, []
        {
            Aide a ("Bombe grave", 4, .06f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.onde (0, 36, 8, 8, 2).v ({ { d_drv, 35 }, { d_mix, 50 } }).fx ({ fxDisto, fxFiltre }).chute (3, -60, -.1f).lien (pitch, 0, -24, 12).v ({ { f_lp, 900 } });
            a.lane (A).pose ("perc-verb-9", 0, { .sortie = 2, .pitch = -5 }).rev (30, 7, 3000).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 400, 9000);
            a.bruit (1, 90, -20).rev (35, 6, 3000).fx ({ fxFiltre, fxReverb }).chute (-10).lien (f_lp, 0, 100, 6000);
            return a.fini();
        } },
        { "Bande qui s'arrête", 3, 0.6, 0, []
        {
            Aide a ("Bande qui s'arrête", 2, .1f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pose ("sweep-ccb-transition", -1, { .de = .15, .entree = .05, .sortie = .4 }).rev (15, 2).fx ({ fxFiltre, fxReverb }).c (pitch, { { -1, 0 }, { 0, 0, .3f }, { 1, -40 } }).lien (f_lp, 0, 200, 16000).c (vol, { { -1, 0 }, { .8f, 0 }, { 1, -60 } });
            return a.fini();
        } },
        { "Pluie de métal", 3, 10.3, 1.5, []
        {
            Aide a ("Pluie de métal", 5, .1f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (G).son ("texture-metal").v ({ { gr_size, 110 }, { gr_spray, 70 }, { gr_wide, 100 }, { f_hp, 250 } }).rev (50, 7, 9000).fx ({ fxFiltre, fxReverb }).chute (2).c (gr_dens, { { -1, 60 }, { 0, 120 }, { 1, 5 } }).lien (pitch, 0, -19, 7);
            a.lane (A).pose ("perc-verb-26", 0, { .sortie = 1 }).rev (40, 6).fx ({ fxReverb }).c (pitch, { { -1, 0 }, { 0, 0 }, { 1, -9 } });
            a.bruit (5, 80).rev (30, 5).fx ({ fxFiltre, fxReverb }).chute (-10).lien (f_lp, 0, 300, 10000);
            return a.fini();
        } },
        { "Trappe", 3, 2.3, 0.86, []
        {
            Aide a ("Trappe", 2, .15f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.onde (1, 45, 30, 50).v ({ { wt_str, 20 }, { d_drv, 45 } }).rev (20, 2).fx ({ fxDisto, fxFiltre, fxReverb }).chute (0).c (pitch, { { -1, 0 }, { 0, 7, -.6f }, { 1, -36 } }).lien (f_lp, 0, 60, 8000);
            a.lane (A).pose ("perc-verb-15", 0, { .a = .6, .sortie = 1 }).rev (20, 2.5f).fx ({ fxReverb });
            return a.fini();
        } },
        { "Longue descente", 3, -6.1, 1.3, []
        {
            Aide a ("Longue descente", 8, .06f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.onde (2, 57, 40, 80, 9).rev (45, 8).fx ({ fxFiltre, fxReverb }).chute (-4).lien (pitch, 0, -36, 0).lien (f_lp, 0, 100, 14000).c (pan, { { -1, 0 }, { .5f, -40 }, { 1, 40 } });
            a.bruit (4, 90).rev (40, 8).fx ({ fxFiltre, fxReverb }).chute (-6).lien (f_lp, 0, 150, 16000);
            a.lane (A).pose ("cymbale-orchestral-crash-1", 0, { .de = .39, .sortie = 1 }).rev (40, 7).fx ({ fxReverb }).v ({ { vol, -4 } });
            return a.fini();
        } },
        { "Montée d'octave", 4, 2.8, 0.2, []
        {
            Aide a ("Montée d'octave", 4, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.onde (0, 45, 55, 45, 7).rev (22, 3).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -30, .2f }, { 0, -3 } }).lien (pitch, 0, 0, 12).lien (f_lp, 0, 180, 12000);
            a.onde (0, 52, 50, 50, 7).rev (25, 3).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -44, .2f }, { 0, -8 } }).lien (pitch, 0, 0, 12).lien (f_lp, 0, 250, 9000);
            a.bruit (0, 80).fx ({ fxFiltre }).c (vol, { { -1, -60 }, { 0, -16 } }).lien (f_lp, 0, 300, 15000);
            return a.fini();
        } },
        { "Accord qui s'ouvre", 4, 2.5, 0, []
        {
            Aide a ("Accord qui s'ouvre", 6, .9f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.onde (2, 45, 40, 40, 7).rev (28, 4).fx ({ fxFiltre, fxReverb }).monte (-5, -28).lien (f_lp, 0, 200, 11000);
            a.onde (2, 48, 45, 45, 7).rev (28, 4).fx ({ fxFiltre, fxReverb }).monte (-8, -34).lien (f_lp, 0, 200, 9000).v ({ { pan, -30 } });
            a.onde (2, 52, 45, 45, 7).rev (28, 4).fx ({ fxFiltre, fxReverb }).monte (-8, -40).lien (f_lp, 0, 200, 9000).v ({ { pan, 30 } });
            a.lane (A).etire ("synth-nappe", false, { .envers = true }).rev (30, 4).fx ({ fxFiltre, fxReverb }).monte (-6, -40).lien (f_lp, 0, 300, 9000);
            return a.fini();
        } },
        { "Trance hachée", 4, 4.2, 0, []
        {
            Aide a ("Trance hachée", 4, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.onde (0, 57, 66, 60, 9).v ({ { l1_spd, 8 }, { l1_amt, 80 } }).lfo (0, vol, 3, true).rev (25, 3).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -20 }, { 0, -2 } }).lien (f_lp, 0, 300, 15000);
            a.onde (0, 64, 66, 60, 9).v ({ { l1_spd, 8 }, { l1_amt, 80 } }).lfo (0, vol, 3, true).rev (25, 3).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -34 }, { 0, -6 } }).lien (f_lp, 0, 300, 15000);
            a.bruit (0, 80).fx ({ fxFiltre }).c (vol, { { -1, -60 }, { 0, -14 } }).lien (f_hp, 0, 200, 4000);
            return a.fini();
        } },
        { "Tension", 4, -4.9, 0, []
        {
            Aide a ("Tension", 8, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.lane (A).etire ("instru-string-swell", false, { .a = .34 }).rev (35, 5).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 600, 14000);
            a.onde (0, 45, 50, 35, 7).v ({ { l1_amt, 20 } }).lfo (0, vol).rev (28, 4).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -40, .3f }, { 0, -4 } }).c (l1_spd, { { -1, 1 }, { 0, 14 } }).lien (f_lp, 0, 150, 7000);
            a.onde (0, 46, 50, 35, 7).rev (28, 4).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -60 }, { -.4f, -40 }, { 0, -10 } }).lien (f_lp, 0, 150, 7000).c (pitch, { { -1, 0 }, { 0, 11 } });
            return a.fini();
        } },
        { "Basse qui enfle", 4, 5.9, 0, []
        {
            Aide a ("Basse qui enfle", 4, .75f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.onde (0, 33, 66, 35, 5).v ({ { d_drv, 55 }, { f_res, 28 }, { f_drv, 40 } }).ch ({ { chFiltre, 0 } }).fx ({ fxDisto, fxFiltre }).monte (0, -30).lien (f_lp, 0, 80, 4500).c (wt_pos, { { -1, 20 }, { 0, 90 } });
            a.onde (0, 45, 66, 45, 7).rev (20, 3).fx ({ fxFiltre, fxReverb }).monte (-8).lien (f_lp, 0, 150, 9000).lien (pitch, 0, 0, 12);
            return a.fini();
        } },
        { "Nappe retournée", 4, 2.2, 3.92, []
        {
            Aide a ("Nappe retournée", 4, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).etire ("synth-nappe", false, { .envers = true }).rev (35, 5).fx ({ fxFiltre, fxReverb }).monte (2, -40).lien (f_lp, 0, 400, 14000);
            a.lane (A).etire ("synth-nappe", false, { .pitch = 7, .gain = -4, .envers = true }).v ({ { pan, 40 } }).rev (40, 5).fx ({ fxFiltre, fxReverb }).monte (0, -50).lien (f_lp, 0, 400, 12000);
            a.onde (0, 45, 45, 40).rev (22, 3).fx ({ fxFiltre, fxReverb }).monte (-8).lien (f_lp, 0, 120, 5000);
            return a.fini();
        } },
        { "Étoile montante", 4, 0.1, 4.92, []
        {
            Aide a ("Étoile montante", 6, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.lane (G).son ("synth-nappe").v ({ { gr_size, 180 }, { gr_spray, 20 }, { gr_wide, 100 }, { f_hp, 250 } }).rev (45, 6, 10000).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -36 }, { 0, 0 } }).c (gr_dens, { { -1, 10 }, { 0, 100 } }).c (pitch, { { -1, 0 }, { -.5f, 0 }, { -.5f, 7 }, { -.2f, 7 }, { -.2f, 12 }, { 0, 12 } });
            a.onde (1, 69, 25, 15, 4).echo (187, 55, 40, 1).rev (40, 6, 11000).fx ({ fxDelai, fxReverb }).c (vol, { { -1, -44 }, { 0, -10 } }).lien (pitch, 0, 0, 12);
            return a.fini();
        } },
        { "Gorge", 5, 3.1, 0, nullptr, "gorge" },
        { "Choeur de grains", 5, 0, 3.28, []
        {
            Aide a ("Choeur de grains", 6, .75f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (G).son ("voix-vocal-mi").v ({ { gr_size, 260 }, { gr_spray, 10 }, { gr_wide, 100 }, { gr_dens, 45 } }).rev (45, 6).fx ({ fxFiltre, fxReverb }).monte (2, -30).c (gr_pos, { { -1, 8 }, { 0, 40 } }).lien (f_lp, 0, 700, 15000);
            a.lane (G).son ("voix-vocal-mi").v ({ { gr_size, 200 }, { gr_spray, 12 }, { gr_wide, 100 }, { gr_dens, 45 }, { pitch, 7 } }).rev (50, 6).fx ({ fxFiltre, fxReverb }).monte (-6, -40).c (gr_pos, { { -1, 12 }, { 0, 34 } }).lien (f_lp, 0, 700, 13000);
            a.lane (G).son ("voix-vocal-mi").v ({ { gr_size, 300 }, { gr_spray, 12 }, { gr_wide, 100 }, { gr_dens, 40 }, { pitch, -12 } }).rev (40, 6).fx ({ fxReverb }).monte (-4, -36).c (gr_pos, { { -1, 5 }, { 0, 45 } });
            return a.fini();
        } },
        { "Patafora", 5, 7, 3.56, nullptr, "patafora" },
        { "Voix hachée", 5, 3, 4.78, []
        {
            Aide a ("Voix hachée", 3, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).pic ("voix-vocal-re", { .v = 1.1 }).v ({ { l1_amt, 95 }, { f_hp, 120 } }).lfo (0, vol, 3, true).cale (0, 9).echo (94, 45, 25, 1).rev (22, 3).fx ({ fxFiltre, fxDelai, fxReverb }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -14 }, { 1, -60 } });
            a.bruit (0, 80).fx ({ fxFiltre }).monte (-14).lien (f_lp, 0, 400, 15000);
            return a.fini();
        } },
        { "Esprit", 5, -2, 0, nullptr, "esprit" },
        { "Voix en montée", 5, -5.2, 0.26, []
        {
            Aide a ("Voix en montée", 4, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.lane (A).etire ("voix-vocal-mi", false, { .de = .1, .a = .32, .entree = .3 }).rev (30, 4).echo (187, 40, 20, 1).fx ({ fxFiltre, fxDelai, fxReverb }).lien (pitch, 0, 0, 12).c (vol, { { -1, -14 }, { 0, 3 } }).lien (f_lp, 0, 800, 18000);
            a.onde (3, 52, 50, 40).rev (30, 4).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -50 }, { 0, -8 } }).lien (pitch, 0, 0, 12).lien (f_lp, 0, 300, 9000);
            a.bruit (0, 80).fx ({ fxFiltre }).c (vol, { { -1, -60 }, { 0, -15 } }).lien (f_lp, 0, 400, 15000);
            return a.fini();
        } },
        { "Dune", 5, 1.7, 1.82, nullptr, "dune" },
        { "Valhalla", 5, 0.3, 1.74, nullptr, "valhalla" },
        { "Zip", 6, 2.7, 1.38, []
        {
            Aide a ("Zip", 1, .6f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.onde (1, 60, 50, 10, 2).v ({ { d_drv, 20 } }).rev (22, 1.2f).fx ({ fxDisto, fxReverb }).c (vol, { { -1, -60 }, { -.4f, -60 }, { -.38f, -14 }, { 0, -2 }, { 0, -60 }, { 1, -60 } }).c (pitch, { { -1, -20 }, { -.4f, -20, .3f }, { 0, 40 } });
            return a.fini();
        } },
        { "Coup retourné", 6, 0.5, 3.42, nullptr, "coup-retourne" },
        { "Papillon", 6, 13.3, 2.28, []
        {
            Aide a ("Papillon", 2, .5f);
            a.lane (G).son ("texture-plastique").v ({ { gr_size, 25 }, { gr_spray, 20 }, { gr_wide, 60 }, { gr_dens, 35 }, { pitch, 12 }, { f_hp, 900 }, { l1_spd, 13 }, { l1_amt, 70 }, { l2_spd, .8f }, { l2_amt, 80 } }).lfo (0, vol, 1).lfo (1, pan).rev (25, 2, 11000).fx ({ fxFiltre, fxReverb }).cloche (6).c (gr_pos, { { -1, 10 }, { 1, 80 } });
            return a.fini();
        } },
        { "bloup", 6, 3.6, 1.26, nullptr, "bloup" },
        { "Bouzouki qui remonte", 7, -4.6, 7.6, []
        {
            Aide a ("Bouzouki qui remonte", 5, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).envers ("instru-bouzouki", { .de = .1, .entree = .8 }).echo (250, 40, 22, 1).rev (32, 5).fx ({ fxFiltre, fxDelai, fxReverb }).lien (f_hp, 0, 40, 300);
            a.lane (A).pose ("instru-bouzouki", 0, { .a = .45, .sortie = 1.5, .pitch = -12 }).rev (35, 5).fx ({ fxReverb }).v ({ { vol, -4 } });
            return a.fini();
        } },
        { "Piano gelé", 7, 12, 7.96, []
        {
            Aide a ("Piano gelé", 8, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (G).son ("instru-piano-home").v ({ { out, 6 }, { gr_size, 420 }, { gr_spray, 8 }, { gr_wide, 100 }, { gr_dens, 30 } }).rev (55, 9).fx ({ fxFiltre, fxReverb }).cloche (4).c (gr_pos, { { -1, 4 }, { 1, 55 } }).lien (f_lp, 0, 700, 14000);
            a.lane (G).son ("instru-piano-home").v ({ { out, 6 }, { gr_size, 250 }, { gr_spray, 10 }, { gr_wide, 100 }, { gr_dens, 25 }, { pitch, 12 } }).rev (60, 9, 9000).fx ({ fxReverb }).cloche (-6).c (gr_pos, { { -1, 2 }, { 1, 30 } });
            return a.fini();
        } },
        { "Hang éclaté", 7, -0.9, 7.04, []
        {
            Aide a ("Hang éclaté", 4, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (G).son ("instru-hang-clara").v ({ { gr_size, 60 }, { gr_spray, 18 }, { gr_wide, 100 } }).echo (125, 50, 35, 1).rev (35, 4).fx ({ fxFiltre, fxDelai, fxReverb }).monte (4, -30).c (gr_pos, { { -1, 5 }, { 0, 95 } }).c (gr_dens, { { -1, 6 }, { 0, 90 } }).lien (f_hp, 0, 20, 300);
            a.lane (A).pic ("instru-hang-clara", { .entree = .3, .pitch = -12, .gain = -4 }).rev (30, 5).fx ({ fxReverb }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -10 }, { 1, -60 } });
            return a.fini();
        } },
        { "Suspicious piano", 7, -5.2, 0.88, nullptr, "suspicious-piano" },
        { "Scoring", 7, -0.9, 0, nullptr, "scoring" },
        { "Deep Boom", 8, 0, 0, nullptr, "deep-boom" },
        { "Deep Wob", 8, -1.8, 0, nullptr, "deep-wob" },
    };
    return f;
}
