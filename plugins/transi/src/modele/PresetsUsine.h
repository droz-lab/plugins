// Les presets d'usine de la 0.3.0, dix par categorie (inclus par Presets.cpp). L'ordre ne change pas : un nouveau preset s'ajoute a la fin.

static const std::vector<Fabrique>& fabriques()
{
    static const std::vector<Fabrique> f {
        { "Whoosh sombre", 0, whooshSombre }, { "Sweep atonal", 1, sweepAtonal }, { "Riser à échos", 2, riserEchos }, { "Downfall", 3, downfall },
        { "Voiture qui passe", 1, voiture }, { "Plastique aspiré", 1, plastique }, { "Métal qui monte", 1, metal }, { "Départ", 0, presetDepart },
        { "Long souffle", 0, []
        {
            Aide a ("Long souffle", 4, .45f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pic ("whoosh-long-12", { .entree = .6, .sortie = 1.2 }).rev (30, 4).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 1800, 20000).c (pan, { { -1, -30 }, { 0, 0 }, { 1, 30 } });
            a.bruit (4, 80, -20).rev (35, 4).fx ({ fxFiltre, fxReverb }).cloche (-8).lien (f_lp, 0, 250, 6000);
            return a.fini();
        } },
        { "Spectral large", 0, []
        {
            Aide a ("Spectral large", 3, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pic ("whoosh-spectral-1", { .entree = .4, .sortie = .8 }).rev (35, 5, 8000).fx ({ fxReverb }).c (pitch, { { -1, -3 }, { 0, 2 }, { 1, -4 } });
            a.lane (G).son ("whoosh-spectral-1").v ({ { gr_size, 240 }, { gr_dens, 50 }, { gr_wide, 100 }, { gr_spray, 25 }, { pitch, 12 }, { f_hp, 500 } }).rev (50, 5, 9000).fx ({ fxFiltre, fxReverb }).cloche (-10).c (gr_pos, { { -1, 10 }, { 0, 45 }, { 1, 90 } });
            return a.fini();
        } },
        { "Passage proche", 0, []
        {
            Aide a ("Passage proche", 2, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pic ("whoosh-audio-2-2", { .v = .8 }).v ({ { passage, 85 }, { pass_w, .4f } }).rev (15, 1.5f).fx ({ fxReverb });
            a.bruit (0, 90, -35).v ({ { passage, 90 }, { pass_w, .3f }, { f_res, 20 } }).fx ({ fxFiltre }).cloche (-4).lien (f_lp, 0, 300, 9000);
            a.onde (0, 33, 45, 30).v ({ { passage, 70 } }).fx ({ fxFiltre }).cloche (-12).lien (f_lp, 0, 90, 700);
            return a.fini();
        } },
        { "Double souffle", 0, []
        {
            Aide a ("Double souffle", 2, .6f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pic ("whoosh-audio-2-4", { .v = 1.6, .pitch = 5, .gain = -5 }, -2).pic ("whoosh-audio-2-4", { .v = 1.2 }).rev (25, 2.5f).fx ({ fxReverb }).c (pan, { { -1, -60 }, { 0, 40 }, { 1, 0 } });
            a.bruit (1, 85, -10).rev (30, 3).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -60 }, { -.4f, -12 }, { -.25f, -34 }, { 0, -2 }, { 1, -60 } }).lien (f_lp, 0, 400, 8000);
            return a.fini();
        } },
        { "Whoosh de cymbale", 0, []
        {
            Aide a ("Whoosh de cymbale", 4, .6f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pic ("cymbale-transition-1", { .entree = .3 }).rev (25, 4, 10000).fx ({ fxFiltre, fxReverb }).lien (f_hp, 0, 20, 250);
            a.lane (A).envers ("perc-verb-9", { .de = .3, .entree = .8, .gain = -3 }).rev (30, 5).fx ({ fxReverb }).c (pan, { { -1, 45 }, { 0, 0 } });
            return a.fini();
        } },
        { "Vent du nord", 0, []
        {
            Aide a ("Vent du nord", 6, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (G).son ("synth-vent").v ({ { gr_size, 300 }, { gr_dens, 40 }, { gr_spray, 40 }, { gr_wide, 100 }, { f_res, 28 }, { f_hp, 180 } }).rev (45, 7, 4000).fx ({ fxFiltre, fxReverb }).cloche (0).c (gr_pos, { { -1, 5 }, { 1, 90 } }).lien (f_lp, 0, 400, 5000);
            a.bruit (4, 95).v ({ { f_res, 30 }, { l1_spd, .7f }, { l1_amt, 18 } }).lfo (0, f_lp, 4).rev (40, 6).fx ({ fxFiltre, fxReverb }).cloche (-4).lien (f_lp, 0, 300, 3500).c (pan, { { -1, -50 }, { 0, 10 }, { 1, 50 } });
            return a.fini();
        } },
        { "Souffle de métal", 0, []
        {
            Aide a ("Souffle de métal", 4, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (G).son ("texture-metal").v ({ { gr_size, 90 }, { gr_spray, 50 }, { gr_wide, 100 }, { f_hp, 700 } }).rev (50, 6, 10000).fx ({ fxFiltre, fxReverb }).cloche (-2).c (gr_dens, { { -1, 10 }, { 0, 110 }, { 1, 10 } }).c (gr_pos, { { -1, 0 }, { 1, 90 } }).lien (pitch, 0, -7, 7);
            a.lane (A).pic ("whoosh-spectral-1", { .gain = -2 }).rev (25, 4).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 900, 16000);
            return a.fini();
        } },
        { "Avion", 0, []
        {
            Aide a ("Avion", 6, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.bruit (1, 100, -30).v ({ { passage, 85 }, { pass_w, 1.6f }, { r_size, 90 } }).rev (25, 5, 3000).fx ({ fxFiltre, fxReverb }).cloche (0, .4f, -.4f).lien (f_lp, 0, 180, 5000);
            a.onde (1, 38, 60, 70, 7).v ({ { passage, 90 }, { pass_w, 1.6f }, { wt_str, 25 } }).fx ({ fxFiltre, fxDisto }).cloche (-14).lien (f_lp, 0, 150, 1800).c (pitch, { { -1, 3 }, { -.2f, 3 }, { .2f, -4 }, { 1, -4 } });
            return a.fini();
        } },
        { "Whoosh court", 0, []
        {
            Aide a ("Whoosh court", 1, .55f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pic ("whoosh-audio-2-2", { .v = 1.7 }).v ({ { f_hp, 120 } }).rev (18, 1.2f).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 1200, 20000);
            a.bruit (0, 80, 10).fx ({ fxFiltre }).cloche (-8).lien (f_lp, 0, 500, 14000).c (pan, { { -1, -70 }, { 1, 70 } });
            return a.fini();
        } },
        { "Whoosh profond", 0, []
        {
            Aide a ("Whoosh profond", 4, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pic ("whoosh-long-12", { .v = .8, .pitch = -9 }).rev (35, 6, 2500).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 300, 3500);
            a.onde (0, 28, 20, 20, 3).fx ({ fxFiltre, fxDisto }).v ({ { d_drv, 30 } }).cloche (-6).lien (f_lp, 0, 60, 500).c (pitch, { { -1, -7 }, { 0, 5 }, { 1, -12 } });
            a.bruit (4, 90, -50).rev (30, 5, 2500).fx ({ fxFiltre, fxReverb }).cloche (-6).lien (f_lp, 0, 120, 1600);
            return a.fini();
        } },
        { "Glissement", 1, []
        {
            Aide a ("Glissement", 4, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.lane (A).pic ("sweep-atonal-1", { .entree = .3 }).rev (20, 3, 9000).fx ({ fxFiltre, fxReverb }).lien (f_hp, 0, 20, 300);
            a.onde (1, 45, 40, 80, 7).v ({ { wt_str, 50 }, { f_hp, 200 } }).rev (25, 3).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -60, .2f }, { 0, -12 } }).lien (pitch, 0, -12, 26).lien (f_lp, 0, 500, 9000);
            return a.fini();
        } },
        { "Glissement double", 1, []
        {
            Aide a ("Glissement double", 4, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.lane (A).pic ("sweep-atonal-2", { .entree = .3 }).rev (18, 2.5f, 9000).fx ({ fxReverb }).c (pan, { { -1, -40 }, { 0, 0 } });
            a.lane (A).pic ("sweep-atonal-1", { .entree = 1, .pitch = 7, .gain = -8 }).v ({ { f_hp, 400 } }).rev (30, 3, 9000).fx ({ fxFiltre, fxReverb }).c (pan, { { -1, 50 }, { 0, 0 } }).c (au_hz, { { -1, 0 }, { 0, 180 } });
            return a.fini();
        } },
        { "Fractal", 1, []
        {
            Aide a ("Fractal", 5, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).pic ("sweep-fractal-riser", { .entree = .5, .sortie = .4 }).rev (22, 3, 9000).fx ({ fxFiltre, fxReverb }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -12 }, { 1, -60 } }).lien (f_hp, 0, 20, 260);
            a.lane (G).son ("sweep-fractal-riser").v ({ { gr_size, 45 }, { gr_spray, 15 }, { gr_wide, 100 }, { f_hp, 900 } }).rev (35, 3).fx ({ fxFiltre, fxReverb }).monte (-10).c (gr_pos, { { -1, 20 }, { 0, 72 } }).c (gr_dens, { { -1, 8 }, { 0, 120 } }).c (pitch, { { -1, 0 }, { 0, 12 } });
            return a.fini();
        } },
        { "Bascule grise", 1, []
        {
            Aide a ("Bascule grise", 4, .35f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pic ("sweep-ccb-transition", { .sortie = 1.5 }).rev (22, 4).fx ({ fxFiltre, fxReverb }).c (au_hz, { { -1, -80 }, { 0, 0 }, { 1, -220 } });
            a.bruit (1, 85).v ({ { f_res, 25 } }).rev (30, 4).fx ({ fxFiltre, fxReverb }).cloche (-10).lien (f_lp, 0, 250, 7000);
            return a.fini();
        } },
        { "Sirène cassée", 1, []
        {
            Aide a ("Sirène cassée", 3, .75f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.onde (1, 50, 55, 25, 3).v ({ { wt_str, 70 }, { d_drv, 40 }, { l1_spd, 6 }, { l1_amt, 12 } }).lfo (0, pitch, 1).rev (28, 3).fx ({ fxDisto, fxFiltre, fxReverb }).monte (-6).c (wt_shift, { { -1, 0, .3f }, { 0, 420 } }).lien (pitch, 0, -14, 17).lien (f_lp, 0, 700, 12000);
            a.onde (3, 43, 30, 90, 9).v ({ { wt_str, -40 } }).rev (30, 3).fx ({ fxFiltre, fxReverb }).monte (-10).lien (pitch, 0, 12, -9).lien (f_lp, 0, 400, 5000);
            return a.fini();
        } },
        { "Essaim", 1, []
        {
            Aide a ("Essaim", 5, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.onde (2, 47, 35, 100, 16).v ({ { wt_spr, 100 }, { f_hp, 150 } }).rev (30, 4).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -40 }, { 0, -4 } }).c (wt_det, { { -1, 15 }, { 0, 100 } }).lien (pitch, 0, 0, 19).lien (f_lp, 0, 400, 14000);
            a.lane (G).son ("sweep-atonal-2").v ({ { gr_size, 70 }, { gr_spray, 45 }, { gr_wide, 100 }, { f_hp, 400 } }).rev (35, 4).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -60 }, { 0, -4 } }).c (gr_pos, { { -1, 30 }, { 0, 94 } }).c (gr_dens, { { -1, 12 }, { 0, 140 } });
            return a.fini();
        } },
        { "Descente grise", 1, []
        {
            Aide a ("Descente grise", 4, .12f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).envers ("sweep-atonal-1", { .v = 1.25, .entree = .02, .sortie = 1 }, 14).rev (30, 4).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 400, 18000);
            a.onde (1, 57, 60, 80, 7).v ({ { wt_str, 45 } }).rev (35, 4).fx ({ fxFiltre, fxReverb }).chute (-8).lien (pitch, 0, -28, 7).lien (f_lp, 0, 200, 8000);
            return a.fini();
        } },
        { "Fréquences qui glissent", 1, []
        {
            Aide a ("Fréquences qui glissent", 4, .6f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).envers ("instru-pizz-verb", { .gain = 2 }).rev (35, 5, 9000).fx ({ fxFiltre, fxReverb }).c (au_hz, { { -1, -500, .3f }, { 0, 700 } });
            a.lane (A).pose ("perc-verb-2", 0, { .sortie = 1 }).rev (35, 5).fx ({ fxReverb }).c (au_hz, { { -1, 600 }, { 0, 600, -.3f }, { 1, -300 } });
            a.onde (1, 52, 20, 60).v ({ { wt_str, 30 } }).rev (30, 4).fx ({ fxFiltre, fxReverb }).cloche (-12).c (wt_shift, { { -1, 0 }, { 0, 500 }, { 1, 40 } }).lien (f_lp, 0, 500, 9000);
            return a.fini();
        } },
        { "Radio perdue", 1, []
        {
            Aide a ("Radio perdue", 3, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.bruit (6, 100).v ({ { c_bits, 7 }, { c_rate, 9000 }, { c_mix, 45 }, { f_hp, 250 } }).rev (20, 2).fx ({ fxFiltre, fxCrush, fxReverb }).monte (-2, -40).lien (f_lp, 0, 900, 12000).c (pan, { { -1, -60 }, { 0, 30 } });
            a.onde (3, 55, 70, 30, 3).v ({ { wt_str, 80 }, { c_mix, 60 }, { l1_spd, 9 }, { l1_amt, 35 } }).lfo (0, wt_pos, 4).fx ({ fxCrush, fxFiltre }).monte (-10).lien (pitch, 0, -10, 20).c (c_rate, { { -1, 1500 }, { 0, 16000 } });
            return a.fini();
        } },
        { "Masse qui avance", 1, []
        {
            Aide a ("Masse qui avance", 6, .85f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.onde (1, 29, 45, 70, 9).v ({ { wt_str, 35 }, { d_drv, 55 }, { f_hp, 40 } }).rev (18, 3).fx ({ fxDisto, fxFiltre, fxReverb }).monte (-2, -30).lien (f_lp, 0, 120, 5000).lien (pitch, 0, 0, 8);
            a.lane (A).pic ("sweep-fractal-riser", { .pitch = -12, .gain = -4 }).fx ({ fxFiltre }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).lien (f_lp, 0, 800, 14000);
            a.bruit (3, 60, -30).fx ({ fxFiltre }).monte (-14).lien (f_lp, 0, 200, 9000);
            return a.fini();
        } },
        { "Pizz en rafale", 2, []
        {
            Aide a ("Pizz en rafale", 4, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (9).lane (A).pose ("instru-pizz-verb", -12.8, { .a = .5, .sortie = .3 }).echo (200, 94, 95, 0).rev (15, 2).v ({ { dl_age, 10 }, { dl_tone, -15 } }).fx ({ fxDelai, fxFiltre, fxReverb }).c (vol, { { -1, 6 }, { -.9f, 0 }, { -.88f, -60 } }).c (dl_time, { { -1, 250 }, { -.4f, 125 }, { 0, 31 } }).c (out, { { -1, -4 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).lien (f_hp, 0, 30, 500);
            a.bruit (0, 80).rev (15, 2).fx ({ fxFiltre, fxReverb }).monte (-14).lien (f_lp, 0, 300, 14000);
            return a.fini();
        } },
        { "Cymbale mitraillée", 2, []
        {
            Aide a ("Cymbale mitraillée", 4, .75f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).pose ("cymbale-transition-1", -12, { .de = .3, .a = .5, .sortie = .4 }).echo (180, 94, 90, 1).v ({ { dl_age, 5 } }).rev (15, 2).fx ({ fxDelai, fxFiltre, fxReverb }).c (vol, { { -1, 6 }, { -.93f, 0 }, { -.9f, -60 } }).c (dl_time, { { -1, 220 }, { 0, 25 } }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).lien (f_lp, 0, 1500, 18000);
            a.lane (A).pose ("cymbale-orchestral-crash-1", 0, { .de = .38, .sortie = 1 }).rev (20, 3).fx ({ fxReverb }).v ({ { vol, -4 } });
            return a.fini();
        } },
        { "Voix en écho", 2, []
        {
            Aide a ("Voix en écho", 5, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (9).lane (A).pic ("voix-vocal-la", { .a = .6, .sortie = .5 }, -13).echo (250, 93, 85, 1).v ({ { dl_age, 20 }, { f_hp, 150 } }).rev (25, 3).fx ({ fxDelai, fxFiltre, fxReverb }).c (vol, { { -1, 0 }, { -.7f, 0 }, { -.6f, -60 } }).c (dl_time, { { -1, 375 }, { -.3f, 125 }, { 0, 40 } }).c (out, { { -1, -3 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).lien (pitch, 0, 0, 12);
            a.bruit (1, 85).rev (20, 2).fx ({ fxFiltre, fxReverb }).monte (-12).lien (f_lp, 0, 250, 12000);
            return a.fini();
        } },
        { "Marteau qui accélère", 2, []
        {
            Aide a ("Marteau qui accélère", 4, .9f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).pose ("perc-verb-1", -14.4, { .a = .2, .sortie = .3 }).echo (300, 95, 95, 0).v ({ { dl_age, 15 }, { d_drv, 30 } }).fx ({ fxDelai, fxDisto, fxFiltre }).c (vol, { { -1, 6 }, { -.94f, 0 }, { -.92f, -60 } }).c (dl_time, { { -1, 400 }, { 0, 28 } }).c (out, { { -1, -4 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).lien (f_lp, 0, 1200, 20000);
            a.lane (A).envers ("perc-verb-15", { .de = .2, .entree = 1 }).rev (20, 3).fx ({ fxReverb }).v ({ { vol, -4 } });
            return a.fini();
        } },
        { "Tambourin fou", 2, []
        {
            Aide a ("Tambourin fou", 3, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).pic ("tambourin-transition-1", { .v = 1.4, .entree = .2 }).echo (120, 80, 45, 1).rev (12, 1.5f).fx ({ fxFiltre, fxDelai, fxReverb }).c (dl_time, { { -1, 250 }, { 0, 30 } }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).lien (f_hp, 0, 60, 600);
            a.bruit (3, 80, 20).echo (90, 85, 60, 1).fx ({ fxFiltre, fxDelai }).c (vol, { { -1, -30 }, { -.6f, -20 }, { -.6f, -60 }, { -.4f, -60 }, { -.4f, -14 }, { 0, -8 }, { 0, -60 }, { 1, -60 } }).c (dl_time, { { -1, 180 }, { 0, 20 } }).lien (f_lp, 0, 800, 15000);
            return a.fini();
        } },
        { "Goutte à l'infini", 2, []
        {
            Aide a ("Goutte à l'infini", 5, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.onde (0, 81, 10, 5, 1).echo (300, 93, 90, 1).rev (25, 3, 9000).fx ({ fxDelai, fxFiltre, fxReverb }).c (vol, { { -1, 0 }, { -.97f, -10 }, { -.96f, -60 }, { 1, -60 } }).c (pitch, { { -1, 0 }, { 0, 12 } }).c (dl_time, { { -1, 330 }, { -.4f, 110 }, { 0, 24 } }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -60 }, { 1, -60 } });
            a.lane (A).etire ("synth-nappe", false, { .envers = true }).rev (35, 3).fx ({ fxFiltre, fxReverb }).monte (-4, -40).lien (f_lp, 0, 300, 8000);
            a.bruit (4, 80).fx ({ fxFiltre }).monte (-14).lien (f_lp, 0, 300, 9000);
            return a.fini();
        } },
        { "Bouzouki dub", 2, []
        {
            Aide a ("Bouzouki dub", 6, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (9).lane (A).pose ("instru-bouzouki", -19.2, { .a = .3, .sortie = .4 }).echo (375, 92, 80, 1).v ({ { dl_age, 45 }, { dl_tone, -20 }, { f_res, 20 } }).rev (25, 4).fx ({ fxDelai, fxFiltre, fxReverb }).c (vol, { { -1, 3 }, { -.85f, 0 }, { -.8f, -60 } }).c (dl_time, { { -1, 500 }, { -.5f, 250 }, { 0, 62 } }).c (out, { { -1, -2 }, { 0, 0 }, { 0, -60 }, { 1, -60 } }).lien (f_hp, 0, 30, 700);
            a.onde (0, 45, 35, 45).rev (20, 3).fx ({ fxFiltre, fxReverb }).monte (-12).lien (f_lp, 0, 150, 4000).lien (pitch, 0, 0, 12);
            return a.fini();
        } },
        { "Écho de gravier", 2, []
        {
            Aide a ("Écho de gravier", 4, .85f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (G).son ("texture-grains").v ({ { gr_size, 30 }, { gr_dens, 25 }, { gr_spray, 60 }, { gr_wide, 100 }, { f_hp, 300 } }).echo (160, 88, 60, 1).rev (15, 2).fx ({ fxFiltre, fxDelai, fxReverb }).monte (0, -34).c (gr_pos, { { -1, 0 }, { 0, 95 } }).c (dl_time, { { -1, 240 }, { 0, 25 } }).lien (pitch, 0, -12, 12);
            a.bruit (2, 100, 10).echo (120, 85, 60, 1).fx ({ fxDelai, fxFiltre }).monte (-10).c (dl_time, { { -1, 180 }, { 0, 20 } }).lien (f_lp, 0, 600, 16000);
            return a.fini();
        } },
        { "Laser en boucle", 2, []
        {
            Aide a ("Laser en boucle", 3, .75f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.onde (1, 64, 60, 10, 2).v ({ { l1_spd, 4 }, { l1_amt, 45 }, { d_drv, 30 } }).lfo (0, pitch, 2).echo (125, 82, 55, 1).rev (18, 2).fx ({ fxDisto, fxFiltre, fxDelai, fxReverb }).monte (-6).c (l1_spd, { { -1, 2 }, { 0, 24 } }).c (dl_time, { { -1, 250 }, { 0, 30 } }).lien (f_lp, 0, 600, 12000);
            a.bruit (0, 80).fx ({ fxFiltre }).monte (-14).lien (f_lp, 0, 300, 15000);
            return a.fini();
        } },
        { "Crash renversé en écho", 2, []
        {
            Aide a ("Crash renversé en écho", 4, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.lane (A).envers ("cymbale-orchestral-crash-1", { .a = .62, .entree = .4 }).echo (170, 80, 50, 1).rev (22, 3, 9000).fx ({ fxFiltre, fxDelai, fxReverb }).c (dl_time, { { -1, 280 }, { 0, 35 } }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -14 }, { 1, -60 } }).lien (f_hp, 0, 20, 300);
            a.lane (A).pose ("perc-verb-4", -11.2, { .a = .25, .sortie = .4 }).echo (250, 94, 90, 0).fx ({ fxDelai, fxFiltre }).c (vol, { { -1, 3 }, { -.92f, -60 } }).c (dl_time, { { -1, 300 }, { 0, 30 } }).c (out, { { -1, -4 }, { 0, -2 }, { 0, -60 }, { 1, -60 } }).lien (f_lp, 0, 900, 14000);
            return a.fini();
        } },
        { "Chute de crash", 3, []
        {
            Aide a ("Chute de crash", 4, .08f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pic ("cymbale-orchestral-crash-1", { .de = .32, .sortie = 1.5 }).rev (35, 6).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 500, 20000).c (pitch, { { -1, 0 }, { 0, 0, -.2f }, { 1, -12 } });
            a.onde (0, 40, 50, 40).v ({ { d_drv, 40 } }).rev (25, 4).fx ({ fxDisto, fxFiltre, fxReverb }).chute (-2).lien (pitch, 0, -26, 12).lien (f_lp, 0, 80, 5000);
            return a.fini();
        } },
        { "Bombe grave", 3, []
        {
            Aide a ("Bombe grave", 4, .06f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.onde (0, 36, 8, 8, 2).v ({ { d_drv, 35 }, { d_mix, 50 } }).fx ({ fxDisto, fxFiltre }).chute (3, -60, -.1f).lien (pitch, 0, -24, 12).v ({ { f_lp, 900 } });
            a.lane (A).pose ("perc-verb-9", 0, { .sortie = 2, .pitch = -5 }).rev (30, 7, 3000).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 400, 9000);
            a.bruit (1, 90, -20).rev (35, 6, 3000).fx ({ fxFiltre, fxReverb }).chute (-10).lien (f_lp, 0, 100, 6000);
            return a.fini();
        } },
        { "Bande qui s'arrête", 3, []
        {
            Aide a ("Bande qui s'arrête", 2, .1f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pose ("sweep-ccb-transition", -1, { .de = .15, .entree = .05, .sortie = .4 }).rev (15, 2).fx ({ fxFiltre, fxReverb }).c (pitch, { { -1, 0 }, { 0, 0, .3f }, { 1, -40 } }).lien (f_lp, 0, 200, 16000).c (vol, { { -1, 0 }, { .8f, 0 }, { 1, -60 } });
            a.onde (2, 45, 45, 35).fx ({ fxFiltre }).c (pitch, { { -1, 0 }, { 0, 0, .3f }, { 1, -40 } }).chute (-10).lien (f_lp, 0, 100, 5000);
            return a.fini();
        } },
        { "Pluie de métal", 3, []
        {
            Aide a ("Pluie de métal", 5, .1f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (G).son ("texture-metal").v ({ { gr_size, 110 }, { gr_spray, 70 }, { gr_wide, 100 }, { f_hp, 250 } }).rev (50, 7, 9000).fx ({ fxFiltre, fxReverb }).chute (2).c (gr_dens, { { -1, 60 }, { 0, 120 }, { 1, 5 } }).lien (pitch, 0, -19, 7);
            a.lane (A).pose ("perc-verb-26", 0, { .sortie = 1 }).rev (40, 6).fx ({ fxReverb }).c (pitch, { { -1, 0 }, { 0, 0 }, { 1, -9 } });
            a.bruit (5, 80).rev (30, 5).fx ({ fxFiltre, fxReverb }).chute (-10).lien (f_lp, 0, 300, 10000);
            return a.fini();
        } },
        { "Trappe", 3, []
        {
            Aide a ("Trappe", 2, .15f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.onde (1, 45, 30, 50).v ({ { wt_str, 20 }, { d_drv, 45 } }).rev (20, 2).fx ({ fxDisto, fxFiltre, fxReverb }).chute (0).c (pitch, { { -1, 0 }, { 0, 7, -.6f }, { 1, -36 } }).lien (f_lp, 0, 60, 8000);
            a.lane (A).pose ("perc-verb-15", 0, { .a = .6, .sortie = 1 }).rev (20, 2.5f).fx ({ fxReverb });
            return a.fini();
        } },
        { "Voix qui tombe", 3, []
        {
            Aide a ("Voix qui tombe", 5, .2f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.cle (7).lane (A).pic ("voix-vocal-sol-1", { .entree = .4, .sortie = 1.2 }).rev (40, 6, 4000).fx ({ fxFiltre, fxReverb }).c (pitch, { { -1, 0 }, { 0, 0, -.2f }, { 1, -24 } }).lien (f_lp, 0, 400, 16000);
            a.onde (0, 43, 40, 50).rev (30, 4).fx ({ fxFiltre, fxReverb }).chute (-8).lien (pitch, 0, -24, 0).lien (f_lp, 0, 90, 3500);
            return a.fini();
        } },
        { "Écroulement", 3, []
        {
            Aide a ("Écroulement", 4, .12f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pose ("terrain-voiture-velo-3", -2, { .entree = .2, .sortie = 1.5, .pitch = -12, .gain = 6 }).v ({ { d_drv, 40 } }).rev (30, 5, 3000).fx ({ fxDisto, fxFiltre, fxReverb }).lien (f_lp, 0, 150, 7000);
            a.lane (G).son ("texture-grains").v ({ { gr_size, 50 }, { gr_spray, 80 }, { gr_wide, 100 } }).rev (30, 4).fx ({ fxFiltre, fxReverb }).chute (2).c (gr_dens, { { -1, 30 }, { 0, 130 }, { 1, 3 } }).lien (pitch, 0, -30, 0).lien (f_lp, 0, 300, 12000);
            a.onde (0, 34, 15, 15, 3).fx ({ fxFiltre }).chute (0).lien (pitch, 0, -18, 10).v ({ { f_lp, 500 } });
            return a.fini();
        } },
        { "Échos qui coulent", 3, []
        {
            Aide a ("Échos qui coulent", 5, .1f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pose ("instru-pizz-verb", 0, { .a = .6, .sortie = .5 }).echo (190, 88, 70, 1).v ({ { dl_age, 45 } }).rev (30, 5).fx ({ fxDelai, fxFiltre, fxReverb }).c (dl_time, { { -1, 90 }, { 0, 90, -.2f }, { 1, 600 } }).lien (f_lp, 0, 350, 16000);
            a.onde (3, 50, 50, 40).echo (240, 70, 45, 1).rev (30, 4).fx ({ fxFiltre, fxDelai, fxReverb }).chute (-9).lien (pitch, 0, -24, 5).lien (f_lp, 0, 120, 6000);
            return a.fini();
        } },
        { "Moteur coupé", 3, []
        {
            Aide a ("Moteur coupé", 3, .25f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pose ("terrain-voiture-velo-1", -3, { .entree = .4, .sortie = 1.5, .gain = 4 }).rev (22, 4).fx ({ fxFiltre, fxReverb }).c (pitch, { { -1, 0 }, { 0, 0, -.2f }, { 1, -30 } }).lien (f_lp, 0, 180, 9000);
            a.onde (2, 33, 55, 30).v ({ { d_drv, 50 }, { l1_spd, 12 }, { l1_amt, 25 } }).lfo (0, vol, 2).fx ({ fxDisto, fxFiltre }).chute (-6, -20).c (l1_spd, { { -1, 18 }, { 0, 18 }, { 1, .5f } }).lien (pitch, 0, -30, 0).lien (f_lp, 0, 70, 2500);
            return a.fini();
        } },
        { "Longue descente", 3, []
        {
            Aide a ("Longue descente", 8, .06f);
            a.maitresse ({ { -1, 1, 0 }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.onde (2, 57, 40, 80, 9).rev (45, 8).fx ({ fxFiltre, fxReverb }).chute (-4).lien (pitch, 0, -36, 0).lien (f_lp, 0, 100, 14000).c (pan, { { -1, 0 }, { .5f, -40 }, { 1, 40 } });
            a.bruit (4, 90).rev (40, 8).fx ({ fxFiltre, fxReverb }).chute (-6).lien (f_lp, 0, 150, 16000);
            a.lane (A).pose ("cymbale-orchestral-crash-1", 0, { .de = .39, .sortie = 1 }).rev (40, 7).fx ({ fxReverb }).v ({ { vol, -4 } });
            return a.fini();
        } },
        { "Montée d'octave", 4, []
        {
            Aide a ("Montée d'octave", 4, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.cle (9).onde (0, 45, 55, 45, 7).rev (22, 3).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -30, .2f }, { 0, -3 } }).lien (pitch, 0, 0, 12).lien (f_lp, 0, 180, 12000);
            a.onde (0, 52, 50, 50, 7).rev (25, 3).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -44, .2f }, { 0, -8 } }).lien (pitch, 0, 0, 12).lien (f_lp, 0, 250, 9000);
            a.bruit (0, 80).fx ({ fxFiltre }).c (vol, { { -1, -60 }, { 0, -16 } }).lien (f_lp, 0, 300, 15000);
            return a.fini();
        } },
        { "Accord qui s'ouvre", 4, []
        {
            Aide a ("Accord qui s'ouvre", 6, .9f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (9).onde (2, 45, 40, 40, 7).rev (28, 4).fx ({ fxFiltre, fxReverb }).monte (-5, -28).lien (f_lp, 0, 200, 11000);
            a.onde (2, 48, 45, 45, 7).rev (28, 4).fx ({ fxFiltre, fxReverb }).monte (-8, -34).lien (f_lp, 0, 200, 9000).v ({ { pan, -30 } });
            a.onde (2, 52, 45, 45, 7).rev (28, 4).fx ({ fxFiltre, fxReverb }).monte (-8, -40).lien (f_lp, 0, 200, 9000).v ({ { pan, 30 } });
            a.lane (A).etire ("synth-nappe", false, { .envers = true }).rev (30, 4).fx ({ fxFiltre, fxReverb }).monte (-6, -40).lien (f_lp, 0, 300, 9000);
            return a.fini();
        } },
        { "Lead qui grimpe", 4, []
        {
            Aide a ("Lead qui grimpe", 4, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (9).onde (0, 57, 66, 25, 5).v ({ { d_drv, 30 }, { l1_spd, 6 }, { l1_amt, 2 } }).lfo (0, pitch).echo (187, 40, 22, 1).rev (18, 2).fx ({ fxDisto, fxFiltre, fxDelai, fxReverb }).monte (-3, -36).c (pitch, { { -1, 0 }, { -.75f, 0 }, { -.7f, 3 }, { -.5f, 3 }, { -.45f, 7 }, { -.25f, 7 }, { 0, 12 } }).lien (f_lp, 0, 500, 14000);
            a.onde (0, 33, 40, 20, 3).fx ({ fxFiltre }).monte (-6, -30).lien (f_lp, 0, 90, 1200);
            return a.fini();
        } },
        { "Orgue de verre", 4, []
        {
            Aide a ("Orgue de verre", 5, .85f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (0).onde (1, 60, 15, 12, 4).v ({ { l1_spd, 5 }, { l1_amt, 22 } }).lfo (0, vol).rev (45, 6, 10000).fx ({ fxReverb }).monte (-4, -30).c (wt_pos, { { -1, 5 }, { 0, 60 } });
            a.onde (1, 67, 10, 12, 4).rev (45, 6, 10000).fx ({ fxReverb }).monte (-9, -40).c (pitch, { { -1, 0 }, { 0, 5 } });
            a.lane (A).pic ("instru-hang-clara", { .entree = .5 }).rev (30, 5).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 900, 16000).c (out, { { -1, -2 }, { 0, -2 }, { 0, -16 }, { 1, -60 } });
            return a.fini();
        } },
        { "Trance hachée", 4, []
        {
            Aide a ("Trance hachée", 4, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.cle (9).onde (0, 57, 66, 60, 9).v ({ { l1_spd, 8 }, { l1_amt, 80 } }).lfo (0, vol, 3, true).rev (25, 3).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -20 }, { 0, -2 } }).lien (f_lp, 0, 300, 15000);
            a.onde (0, 64, 66, 60, 9).v ({ { l1_spd, 8 }, { l1_amt, 80 } }).lfo (0, vol, 3, true).rev (25, 3).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -34 }, { 0, -6 } }).lien (f_lp, 0, 300, 15000);
            a.bruit (0, 80).fx ({ fxFiltre }).c (vol, { { -1, -60 }, { 0, -14 } }).lien (f_hp, 0, 200, 4000);
            return a.fini();
        } },
        { "Tension", 4, []
        {
            Aide a ("Tension", 8, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.cle (9).lane (A).etire ("instru-string-swell", false, { .a = .34 }).rev (35, 5).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 600, 14000);
            a.onde (0, 45, 50, 35, 7).v ({ { l1_amt, 20 } }).lfo (0, vol).rev (28, 4).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -40, .3f }, { 0, -4 } }).c (l1_spd, { { -1, 1 }, { 0, 14 } }).lien (f_lp, 0, 150, 7000);
            a.onde (0, 46, 50, 35, 7).rev (28, 4).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -60 }, { -.4f, -40 }, { 0, -10 } }).lien (f_lp, 0, 150, 7000).c (pitch, { { -1, 0 }, { 0, 11 } });
            return a.fini();
        } },
        { "Basse qui enfle", 4, []
        {
            Aide a ("Basse qui enfle", 4, .75f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (9).onde (0, 33, 66, 35, 5).v ({ { d_drv, 55 }, { f_res, 28 }, { f_drv, 40 } }).ch ({ { chFiltre, 0 } }).fx ({ fxDisto, fxFiltre }).monte (0, -30).lien (f_lp, 0, 80, 4500).c (wt_pos, { { -1, 20 }, { 0, 90 } });
            a.onde (0, 45, 66, 45, 7).rev (20, 3).fx ({ fxFiltre, fxReverb }).monte (-8).lien (f_lp, 0, 150, 9000).lien (pitch, 0, 0, 12);
            return a.fini();
        } },
        { "Voyelle", 4, []
        {
            Aide a ("Voyelle", 4, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (9).onde (3, 45, 10, 35, 5).rev (28, 4).fx ({ fxFiltre, fxReverb }).monte (-2, -30).c (wt_pos, { { -1, 0 }, { -.5f, 60 }, { -.25f, 20 }, { 0, 100 } }).lien (f_lp, 0, 500, 14000);
            a.onde (3, 52, 40, 45, 5).rev (30, 4).fx ({ fxFiltre, fxReverb }).monte (-8, -40).c (wt_pos, { { -1, 80 }, { 0, 10 } }).lien (pitch, 0, 0, 5).lien (f_lp, 0, 500, 12000);
            return a.fini();
        } },
        { "Nappe retournée", 4, []
        {
            Aide a ("Nappe retournée", 4, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (9).lane (A).etire ("synth-nappe", false, { .envers = true }).rev (35, 5).fx ({ fxFiltre, fxReverb }).monte (2, -40).lien (f_lp, 0, 400, 14000);
            a.lane (A).etire ("synth-nappe", false, { .pitch = 7, .gain = -4, .envers = true }).v ({ { pan, 40 } }).rev (40, 5).fx ({ fxFiltre, fxReverb }).monte (0, -50).lien (f_lp, 0, 400, 12000);
            a.onde (0, 45, 45, 40).rev (22, 3).fx ({ fxFiltre, fxReverb }).monte (-8).lien (f_lp, 0, 120, 5000);
            return a.fini();
        } },
        { "Étoile montante", 4, []
        {
            Aide a ("Étoile montante", 6, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.cle (9).lane (G).son ("synth-nappe").v ({ { gr_size, 180 }, { gr_spray, 20 }, { gr_wide, 100 }, { f_hp, 250 } }).rev (45, 6, 10000).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -36 }, { 0, 0 } }).c (gr_dens, { { -1, 10 }, { 0, 100 } }).c (pitch, { { -1, 0 }, { -.5f, 0 }, { -.5f, 7 }, { -.2f, 7 }, { -.2f, 12 }, { 0, 12 } });
            a.onde (1, 69, 25, 15, 4).echo (187, 55, 40, 1).rev (40, 6, 11000).fx ({ fxDelai, fxReverb }).c (vol, { { -1, -44 }, { 0, -10 } }).lien (pitch, 0, 0, 12);
            return a.fini();
        } },
        { "Voix aspirée", 5, []
        {
            Aide a ("Voix aspirée", 5, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (9).lane (A).envers ("voix-vocal-la", { .de = .15, .entree = .6 }).rev (35, 5, 7000).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 600, 18000);
            a.lane (G).son ("voix-vocal-la").v ({ { gr_size, 160 }, { gr_spray, 12 }, { gr_wide, 100 }, { f_hp, 300 } }).rev (45, 5).fx ({ fxFiltre, fxReverb }).monte (-8).c (gr_pos, { { -1, 20 }, { 0, 50 } }).c (gr_dens, { { -1, 15 }, { 0, 90 } });
            return a.fini();
        } },
        { "Chant de sol", 5, []
        {
            Aide a ("Chant de sol", 4, .6f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.cle (7).lane (A).pic ("voix-vocal-sol-1", { .entree = .3, .sortie = 1 }).echo (250, 45, 25, 1).rev (32, 5).fx ({ fxFiltre, fxDelai, fxReverb }).v ({ { f_hp, 90 } });
            a.onde (0, 43, 35, 45).rev (30, 4).fx ({ fxFiltre, fxReverb }).cloche (-14).lien (f_lp, 0, 150, 3000);
            a.bruit (4, 80).rev (30, 4).fx ({ fxFiltre, fxReverb }).cloche (-16).lien (f_lp, 0, 400, 9000);
            return a.fini();
        } },
        { "Appel lointain", 5, []
        {
            Aide a ("Appel lointain", 6, .6f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.cle (7).lane (A).pic ("voix-vocal-sol-2", { .entree = .8, .sortie = 1 }).rev (60, 9, 3500).v ({ { r_size, 95 } }).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 500, 9000).c (pan, { { -1, -45 }, { 0, 0 }, { 1, 30 } });
            a.lane (A).pic ("voix-vocal-sol-2", { .entree = .8, .sortie = 1, .pitch = 12, .gain = -10 }).echo (375, 55, 60, 1).rev (60, 9, 6000).fx ({ fxDelai, fxReverb }).v ({ { pan, 35 } });
            return a.fini();
        } },
        { "Gorge", 5, []
        {
            Aide a ("Gorge", 3, .35f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.cle (1).lane (A).pic ("voix-vocal-re-bemol", { .sortie = .5 }).rev (25, 3).fx ({ fxReverb });
            a.lane (A).envers ("voix-vocal-re-bemol", { .de = .2, .a = .87, .entree = .4, .pitch = -12, .gain = -3 }).rev (30, 4).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 500, 8000);
            a.onde (0, 37, 15, 15, 3).fx ({ fxFiltre }).cloche (-6).v ({ { f_lp, 400 } });
            return a.fini();
        } },
        { "Choeur de grains", 5, []
        {
            Aide a ("Choeur de grains", 6, .75f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (4).lane (G).son ("voix-vocal-mi").v ({ { gr_size, 260 }, { gr_spray, 10 }, { gr_wide, 100 }, { gr_dens, 45 } }).rev (45, 6).fx ({ fxFiltre, fxReverb }).monte (2, -30).c (gr_pos, { { -1, 8 }, { 0, 40 } }).lien (f_lp, 0, 700, 15000);
            a.lane (G).son ("voix-vocal-mi").v ({ { gr_size, 200 }, { gr_spray, 12 }, { gr_wide, 100 }, { gr_dens, 45 }, { pitch, 7 } }).rev (50, 6).fx ({ fxFiltre, fxReverb }).monte (-6, -40).c (gr_pos, { { -1, 12 }, { 0, 34 } }).lien (f_lp, 0, 700, 13000);
            a.lane (G).son ("voix-vocal-mi").v ({ { gr_size, 300 }, { gr_spray, 12 }, { gr_wide, 100 }, { gr_dens, 40 }, { pitch, -12 } }).rev (40, 6).fx ({ fxReverb }).monte (-4, -36).c (gr_pos, { { -1, 5 }, { 0, 45 } });
            return a.fini();
        } },
        { "Patafora", 5, []
        {
            Aide a ("Patafora", 8, .6f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.cle (0).lane (A).pic ("voix-patafora", { .entree = 1, .sortie = 1.5 }).rev (35, 6).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 900, 18000);
            a.lane (G).son ("voix-patafora").v ({ { gr_size, 120 }, { gr_spray, 30 }, { gr_wide, 100 }, { pitch, 12 }, { f_hp, 500 } }).rev (50, 7, 8000).fx ({ fxFiltre, fxReverb }).cloche (-10).c (gr_pos, { { -1, 10 }, { 1, 90 } }).c (gr_dens, { { -1, 8 }, { 0, 70 }, { 1, 8 } });
            return a.fini();
        } },
        { "Voix hachée", 5, []
        {
            Aide a ("Voix hachée", 3, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (7).lane (A).pic ("voix-vocal-re", { .v = 1.1 }).v ({ { l1_amt, 95 }, { f_hp, 120 } }).lfo (0, vol, 3, true).echo (94, 45, 25, 1).rev (22, 3).fx ({ fxFiltre, fxDelai, fxReverb }).c (l1_spd, { { -1, 4 }, { -.5f, 4 }, { -.5f, 8 }, { -.2f, 8 }, { -.2f, 16 }, { 0, 16 } }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -14 }, { 1, -60 } });
            a.bruit (0, 80).fx ({ fxFiltre }).monte (-14).lien (f_lp, 0, 400, 15000);
            return a.fini();
        } },
        { "Esprit", 5, []
        {
            Aide a ("Esprit", 5, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.cle (10).lane (A).pic ("voix-vocal-la-diese", { .entree = .5, .sortie = 1.2 }).rev (55, 8, 6000).fx ({ fxReverb }).c (au_hz, { { -1, 60 }, { 0, 0 }, { 1, -40 } });
            a.lane (A).envers ("voix-vocal-la-diese", { .de = .3, .entree = 1, .gain = -4 }).rev (60, 8, 5000).fx ({ fxFiltre, fxReverb }).lien (f_hp, 0, 80, 500).v ({ { pan, -40 } });
            a.bruit (4, 75, -20).rev (45, 7).fx ({ fxFiltre, fxReverb }).cloche (-14).lien (f_lp, 0, 250, 5000);
            return a.fini();
        } },
        { "Voix démon", 5, []
        {
            Aide a ("Voix démon", 4, .4f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.cle (9).lane (A).pic ("voix-vocal-la", { .v = .85, .entree = .4, .sortie = 1, .pitch = -12 }).v ({ { d_drv, 55 }, { d_mix, 70 } }).rev (30, 5, 3000).fx ({ fxDisto, fxFiltre, fxReverb }).lien (f_lp, 0, 400, 6000);
            a.lane (A).pic ("voix-vocal-la", { .v = .85, .entree = .4, .sortie = 1, .pitch = -24, .gain = -2 }).fx ({ fxFiltre, fxMulti }).lien (f_lp, 0, 250, 2500);
            a.onde (0, 33, 40, 25).v ({ { d_drv, 50 } }).fx ({ fxDisto, fxFiltre }).cloche (-10).lien (f_lp, 0, 80, 900);
            return a.fini();
        } },
        { "Voix en montée", 5, []
        {
            Aide a ("Voix en montée", 4, 1.0f);
            a.maitresse ({ { -1, 0, .4f }, { 0, 1, 0 } });
            a.cle (4).lane (A).etire ("voix-vocal-mi", false, { .de = .1, .a = .32, .entree = .3 }).rev (30, 4).echo (187, 40, 20, 1).fx ({ fxFiltre, fxDelai, fxReverb }).lien (pitch, 0, 0, 12).c (vol, { { -1, -14 }, { 0, 3 } }).lien (f_lp, 0, 800, 18000);
            a.onde (3, 52, 50, 40).rev (30, 4).fx ({ fxFiltre, fxReverb }).c (vol, { { -1, -50 }, { 0, -8 } }).lien (pitch, 0, 0, 12).lien (f_lp, 0, 300, 9000);
            a.bruit (0, 80).fx ({ fxFiltre }).c (vol, { { -1, -60 }, { 0, -15 } }).lien (f_lp, 0, 400, 15000);
            return a.fini();
        } },
        { "Clochette inversée", 6, []
        {
            Aide a ("Clochette inversée", 1, .8f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).envers ("instru-pizz-verb", { .v = 1.6, .de = .3, .entree = .2, .pitch = 12 }).rev (45, 3, 11000).fx ({ fxReverb }).c (pan, { { -1, -70 }, { 0, 30 } });
            return a.fini();
        } },
        { "Goutte", 6, []
        {
            Aide a ("Goutte", 1, .3f);
            a.onde (0, 72, 5, 0, 1).echo (187, 45, 40, 1).rev (35, 2.5f, 10000).fx ({ fxDelai, fxReverb }).c (vol, { { -1, -60 }, { 0, -60 }, { 0, 0, -.5f }, { .2f, -60 }, { 1, -60 } }).c (pitch, { { -1, -12 }, { 0, -12, -.4f }, { .15f, 19 }, { 1, 19 } });
            return a.fini();
        } },
        { "Poussière", 6, []
        {
            Aide a ("Poussière", 2, .5f);
            a.lane (G).son ("texture-grains").v ({ { gr_size, 14 }, { gr_dens, 18 }, { gr_spray, 100 }, { gr_wide, 100 }, { f_hp, 1500 } }).echo (140, 40, 30, 1).rev (30, 2, 12000).fx ({ fxFiltre, fxDelai, fxReverb }).cloche (6).c (pitch, { { -1, 0 }, { 1, 12 } });
            a.bruit (2, 90, 20).v ({ { f_hp, 2000 } }).rev (20, 1.5f).fx ({ fxFiltre, fxReverb }).cloche (-6).c (pan, { { -1, -80 }, { 1, 80 } });
            return a.fini();
        } },
        { "Zip", 6, []
        {
            Aide a ("Zip", 1, .6f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.onde (1, 60, 50, 10, 2).v ({ { d_drv, 20 } }).rev (22, 1.2f).fx ({ fxDisto, fxReverb }).c (vol, { { -1, -60 }, { -.4f, -60 }, { -.38f, -14 }, { 0, -2 }, { 0, -60 }, { 1, -60 } }).c (pitch, { { -1, -20 }, { -.4f, -20, .3f }, { 0, 40 } });
            return a.fini();
        } },
        { "Bulles", 6, []
        {
            Aide a ("Bulles", 2, .5f);
            a.onde (0, 65, 8, 0, 1).v ({ { l1_spd, 7 }, { l1_amt, 30 }, { l2_spd, 8 }, { l2_amt, 90 } }).lfo (0, pitch, 4).lfo (1, vol, 2, true).echo (125, 35, 30, 1).rev (30, 2, 9000).fx ({ fxDelai, fxReverb }).cloche (-2).c (pan, { { -1, -60 }, { 1, 60 } });
            return a.fini();
        } },
        { "Glitch", 6, []
        {
            Aide a ("Glitch", 1, .5f);
            a.bruit (3, 100).v ({ { c_bits, 5 }, { c_rate, 6000 }, { c_mix, 70 } }).echo (47, 50, 30, 1).fx ({ fxCrush, fxDelai }).c (vol, { { -1, -60 }, { -.7f, -60 }, { -.7f, -4 }, { -.6f, -4 }, { -.6f, -60 }, { -.3f, -60 }, { -.3f, 0 }, { -.25f, 0 }, { -.25f, -60 }, { 0, -60 }, { 0, 0 }, { .15f, 0 }, { .15f, -60 }, { 1, -60 } }).c (pan, { { -1, -80 }, { -.45f, -80 }, { -.45f, 80 }, { -.1f, 80 }, { -.1f, 0 }, { 1, 0 } });
            a.onde (1, 76, 80, 5, 1).fx ({ fxCrush }).v ({ { c_bits, 4 }, { c_mix, 60 } }).c (vol, { { -1, -60 }, { -.15f, -60 }, { -.15f, -8 }, { -.08f, -8 }, { -.08f, -60 }, { .3f, -60 }, { .3f, -10 }, { .35f, -10 }, { .35f, -60 }, { 1, -60 } }).c (pitch, { { -1, 0 }, { 0, 0 }, { 0, -19 }, { 1, -19 } });
            return a.fini();
        } },
        { "Coup retourné", 6, []
        {
            Aide a ("Coup retourné", 2, .6f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).envers ("perc-verb-26", { .v = 1.8, .de = .35, .entree = .3 }).rev (25, 2).fx ({ fxReverb });
            a.lane (A).pose ("perc-verb-26", 0, { .a = .4, .sortie = 1, .pitch = 3 }).echo (187, 45, 35, 1).rev (25, 2.5f).fx ({ fxDelai, fxReverb }).v ({ { vol, -3 } });
            return a.fini();
        } },
        { "Papillon", 6, []
        {
            Aide a ("Papillon", 2, .5f);
            a.lane (G).son ("texture-plastique").v ({ { gr_size, 25 }, { gr_spray, 20 }, { gr_wide, 60 }, { gr_dens, 35 }, { pitch, 12 }, { f_hp, 900 }, { l1_spd, 13 }, { l1_amt, 70 }, { l2_spd, .8f }, { l2_amt, 80 } }).lfo (0, vol, 1).lfo (1, pan).rev (25, 2, 11000).fx ({ fxFiltre, fxReverb }).cloche (6).c (gr_pos, { { -1, 10 }, { 1, 80 } });
            return a.fini();
        } },
        { "Bip de l'espace", 6, []
        {
            Aide a ("Bip de l'espace", 2, .35f);
            a.onde (0, 84, 3, 4, 2).v ({ { l1_spd, 5.5f }, { l1_amt, 4 } }).lfo (0, pitch).echo (250, 65, 50, 1).v ({ { dl_age, 40 } }).rev (45, 5, 9000).fx ({ fxDelai, fxReverb }).c (vol, { { -1, -60 }, { -.4f, -60 }, { -.4f, -6 }, { -.3f, -60 }, { 0, -60 }, { 0, -3 }, { .08f, -60 }, { 1, -60 } }).c (pitch, { { -1, 0 }, { -.1f, 0 }, { -.1f, 7 }, { 1, 7 } });
            return a.fini();
        } },
        { "Page qui tourne", 6, []
        {
            Aide a ("Page qui tourne", 1, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pose ("texture-souffle-plastique", -1.6, { .v = 1.8, .de = .3, .a = .5, .entree = .15, .sortie = .3, .gain = 6 }).v ({ { f_hp, 400 }, { passage, 60 }, { pass_w, .2f } }).rev (15, 1).fx ({ fxFiltre, fxReverb });
            a.bruit (4, 80, 20).v ({ { f_hp, 700 } }).fx ({ fxFiltre }).cloche (-10).lien (f_lp, 0, 1500, 14000).c (pan, { { -1, 60 }, { 1, -60 } });
            return a.fini();
        } },
        { "Cordes qui gonflent", 7, []
        {
            Aide a ("Cordes qui gonflent", 4, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.cle (9).lane (A).pic ("instru-string-swell", { .v = .7, .entree = .3, .sortie = 1 }).rev (40, 6).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 900, 16000);
            a.lane (A).pic ("instru-string-swell", { .v = .7, .entree = .3, .sortie = 1, .pitch = 12, .gain = -9 }).v ({ { pan, 35 } }).rev (50, 6, 9000).fx ({ fxReverb });
            a.onde (0, 33, 30, 30).rev (25, 4).fx ({ fxFiltre, fxReverb }).cloche (-10).lien (f_lp, 0, 80, 1200);
            return a.fini();
        } },
        { "Hang vers le drop", 7, []
        {
            Aide a ("Hang vers le drop", 3, .9f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (0).lane (A).pic ("instru-hang-clara", { .entree = .2 }).rev (28, 4).fx ({ fxFiltre, fxReverb }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -14 }, { 1, -60 } }).lien (f_hp, 0, 20, 250);
            a.bruit (1, 85).rev (20, 3).fx ({ fxFiltre, fxReverb }).monte (-14).lien (f_lp, 0, 300, 12000);
            return a.fini();
        } },
        { "Piano à l'envers", 7, []
        {
            Aide a ("Piano à l'envers", 5, .8f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (0).lane (A).envers ("instru-piano-home", { .de = .2, .entree = 1 }).rev (40, 6).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 900, 18000);
            a.lane (A).pose ("instru-piano-home", 0, { .a = .5, .sortie = 1.5 }).rev (45, 6).fx ({ fxReverb }).v ({ { vol, -5 } });
            return a.fini();
        } },
        { "Pizz et retour", 7, []
        {
            Aide a ("Pizz et retour", 3, .6f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.cle (9).lane (A).envers ("instru-pizz-verb", { .entree = .4 }).rev (30, 4).fx ({ fxReverb }).c (pan, { { -1, -50 }, { 0, 0 } });
            a.lane (A).pose ("instru-pizz-verb", 0).echo (187, 45, 35, 1).rev (30, 4).fx ({ fxDelai, fxReverb });
            a.onde (0, 45, 25, 30).rev (25, 3).fx ({ fxFiltre, fxReverb }).cloche (-16).lien (f_lp, 0, 150, 2500);
            return a.fini();
        } },
        { "Bouzouki qui remonte", 7, []
        {
            Aide a ("Bouzouki qui remonte", 5, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (9).lane (A).envers ("instru-bouzouki", { .de = .1, .entree = .8 }).echo (250, 40, 22, 1).rev (32, 5).fx ({ fxFiltre, fxDelai, fxReverb }).lien (f_hp, 0, 40, 300);
            a.lane (A).pose ("instru-bouzouki", 0, { .a = .45, .sortie = 1.5, .pitch = -12 }).rev (35, 5).fx ({ fxReverb }).v ({ { vol, -4 } });
            return a.fini();
        } },
        { "Piano gelé", 7, []
        {
            Aide a ("Piano gelé", 8, .5f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.cle (0).lane (G).son ("instru-piano-home").v ({ { gr_size, 420 }, { gr_spray, 8 }, { gr_wide, 100 }, { gr_dens, 30 } }).rev (55, 9).fx ({ fxFiltre, fxReverb }).cloche (4).c (gr_pos, { { -1, 4 }, { 1, 55 } }).lien (f_lp, 0, 700, 14000);
            a.lane (G).son ("instru-piano-home").v ({ { gr_size, 250 }, { gr_spray, 10 }, { gr_wide, 100 }, { gr_dens, 25 }, { pitch, 12 } }).rev (60, 9, 9000).fx ({ fxReverb }).cloche (-6).c (gr_pos, { { -1, 2 }, { 1, 30 } });
            return a.fini();
        } },
        { "Tambourin de transition", 7, []
        {
            Aide a ("Tambourin de transition", 4, .6f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.lane (A).pic ("tambourin-transition-2", { .entree = .3, .sortie = 1 }).rev (22, 3).fx ({ fxReverb });
            a.lane (A).envers ("tambourin-transition-1", { .de = .1, .a = .64, .entree = .4, .gain = -4 }).v ({ { pan, -35 }, { f_hp, 200 } }).rev (30, 4).fx ({ fxFiltre, fxReverb });
            return a.fini();
        } },
        { "Orchestre", 7, []
        {
            Aide a ("Orchestre", 5, .55f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.cle (9).lane (A).pic ("cymbale-orchestral-crash-1", { .entree = .5, .sortie = 1.5 }).rev (30, 6).fx ({ fxReverb }).v ({ { vol, -3 } });
            a.lane (A).pic ("instru-string-swell", { .v = .6, .entree = .4, .sortie = 1.5 }).rev (40, 6).fx ({ fxFiltre, fxReverb }).lien (f_lp, 0, 1200, 16000);
            a.lane (A).pic ("instru-string-swell", { .v = .6, .entree = .4, .sortie = 1.5, .pitch = -12, .gain = -2 }).rev (35, 6).fx ({ fxReverb }).v ({ { pan, -25 } });
            return a.fini();
        } },
        { "Hang éclaté", 7, []
        {
            Aide a ("Hang éclaté", 4, .7f);
            a.maitresse ({ { -1, 0, .3f }, { 0, 1, 0 }, { 0, 0, 0 }, { 1, 0, 0 } });
            a.cle (0).lane (G).son ("instru-hang-clara").v ({ { gr_size, 60 }, { gr_spray, 18 }, { gr_wide, 100 } }).echo (125, 50, 35, 1).rev (35, 4).fx ({ fxFiltre, fxDelai, fxReverb }).monte (4, -30).c (gr_pos, { { -1, 5 }, { 0, 95 } }).c (gr_dens, { { -1, 6 }, { 0, 90 } }).lien (f_hp, 0, 20, 300);
            a.lane (A).pic ("instru-hang-clara", { .entree = .3, .pitch = -12, .gain = -4 }).rev (30, 5).fx ({ fxReverb }).c (out, { { -1, 0 }, { 0, 0 }, { 0, -10 }, { 1, -60 } });
            return a.fini();
        } },
        { "Pizz en pluie", 7, []
        {
            Aide a ("Pizz en pluie", 4, .4f);
            a.maitresse ({ { -1, 0, .25f }, { 0, 1, -.35f }, { 1, 0, 0 } });
            a.cle (9).lane (G).son ("instru-pizz-verb").v ({ { gr_size, 90 }, { gr_spray, 3 }, { gr_pos, 2 }, { gr_wide, 100 } }).echo (187, 45, 30, 1).rev (35, 4, 9000).fx ({ fxDelai, fxReverb }).cloche (2).c (gr_dens, { { -1, 3 }, { 0, 28 }, { 1, 2 } }).c (pitch, { { -1, 0 }, { -.5f, 0 }, { -.5f, 7 }, { 0, 7 }, { 0, 12 }, { .5f, 12 }, { .5f, 0 }, { 1, 0 } });
            a.lane (A).pic ("instru-string-swell", { .v = .7, .sortie = 1, .gain = -6 }).rev (40, 5).fx ({ fxReverb });
            return a.fini();
        } },
    };
    return f;
}

// Correction de niveau de chaque preset, en dB sur l'entree du master (mesuree : tests.cpp, partie rendus).
constexpr float niveaux[] {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -3.1f, -0.1f, 4.2f, 2.7f, -2.8f, -4.3f, 3.2f, 6.1f,
    5.5f, -2.0f, 6.7f, 1.0f, -0.9f, -0.7f, 8.5f, 1.0f, 1.7f, -3.3f, -1.9f, 2.0f, -0.7f, 3.6f, 1.4f, 8.9f,
    11.3f, 5.7f, 1.8f, 12.0f, 8.8f, -1.9f, -3.2f, -1.0f, 0.6f, 7.1f, 2.3f, -5.0f, -0.6f, -0.4f, 2.4f, -3.3f,
    2.8f, 2.5f, 5.2f, -2.2f, 4.2f, -4.9f, 5.9f, 7.2f, 0.4f, 0.4f, -2.9f, -5.0f, -2.9f, -1.1f, -1.0f, -5.5f,
    3.0f, -5.3f, 0.9f, -4.3f, -5.0f, 10.8f, 6.9f, 2.7f, 3.2f, 2.0f, 10.2f, 10.1f, 4.3f, 0.6f, -3.6f, -4.9f,
    -5.5f, -2.4f, -3.7f, 12.0f, 3.2f, -4.4f, -0.7f, 0.9f
};
