# Kit d'usine de Patafill

One-shots tires de cinq boucles de batterie de yoy, faites maison, plus des one-shots et des fills faits par
yoy (yoy en a les droits et les donne au projet). Chaque son : tranche de la boucle a la decoupe par defaut de Patafill (sensibilite 0,5), fin coupee 60 dB sous
la crete, fondus de 0,7 ms au debut et 4 ms a la fin, crete a -1 dBFS. FLAC 24 bits, frequence d'origine.
Compiles dans le plugin (`plugin.cmake`, `juce_add_binary_data`). L'identifiant (nom du fichier) est garde dans
l'etat des projets : ne pas renommer un fichier apres une sortie, en ajouter un nouveau.

| Fichier | Nom | Tag | Boucle d'origine | Tranche | Duree |
|---|---|---|---|---|---|
| kit_kick_1.flac | Kick 1 | kick | Heavy_Rock_Fill_L-4_02 | 17 | 0.148 s |
| kit_kick_2.flac | Kick 2 | kick | Heavy_Rock_Fill_L-4_02 | 11 | 0.099 s |
| kit_kick_3.flac | Kick 3 | kick | Drum_Fill_12 | 3 | 0.141 s |
| kit_snare_1.flac | Snare 1 | snare | Heavy_Rock_Fill_L-4_01 | 1 | 0.3 s |
| kit_snare_2.flac | Snare 2 | snare | Heavy_Rock_Fill_L-4_02 | 18 | 0.3 s |
| kit_snare_3.flac | Snare 3 | snare | Drum_Fill_12 | 8 | 0.295 s |
| kit_snare_4.flac | Snare 4 | snare | Heavy_Rock_Fill_L-4_01 | 9 | 0.15 s |
| kit_tom_1.flac | Tom 1 | tom | Drum_Fill_Tight (2) | 7 | 0.124 s |
| kit_tom_2.flac | Tom 2 | tom | Drum_Fill_Tight (2) | 1 | 0.127 s |
| kit_tom_3.flac | Tom 3 | tom | Heavy_Rock_Fill_L-4_02 | 14 | 0.153 s |
| kit_tom_4.flac | Tom 4 | tom | Heavy_Rock_Fill_L-4_01 | 12 | 0.15 s |
| kit_tom_5.flac | Tom 5 | tom | Heavy_Rock_Fill_L-4_01 | 13 | 0.299 s |
| kit_hat_1.flac | Hat 1 | hat | Drum_Fill_Tight (2) | 8 | 0.125 s |
| kit_hat_2.flac | Hat 2 | hat | Drum_Fill_Tight (1) | 3 | 0.135 s |
| kit_cymbale_1.flac | Cymbale | cymbale | Drum_Fill_Tight (1) | 0 | 0.75 s |
| kit_cymbale_2.flac | Crash final | cymbale | Drum_Fill_12 | 13 | 1.148 s |
| kit_perc_1.flac | Perc 1 | perc | Drum_Fill_Tight (1) | 1 | 0.125 s |
| kit_perc_2.flac | Perc 2 | perc | Drum_Fill_Tight (1) | 7 | 0.125 s |

One-shots enregistres par yoy (2026-12-08) : debut cale sur l'attaque, meme fin, memes fondus et meme crete que
ci-dessus, 44,1 kHz.

| Fichier | Nom | Tag | Fichier d'origine | Duree |
|---|---|---|---|---|
| kit_kick_4.flac | Kick 4 | kick | Kick_Reel_A1 | 0.317 s |
| kit_snare_5.flac | Snare 5 | snare | Snare_reel_A1 | 0.3 s |
| kit_tom_6.flac | Tom 6 | tom | Tom_Reel_A1 (~89 Hz) | 0.599 s |
| kit_tom_7.flac | Tom 7 | tom | Tom_Reel_A2 (~77 Hz) | 0.75 s |
| kit_tom_8.flac | Tom 8 | tom | Tom_Reel_A3 (~65 Hz) | 0.748 s |
| kit_hat_3.flac | Hat 3 | hat | Hat_reel | 0.277 s |
| kit_snare_6.flac | Snare indus 1 | snare | iNDUSTRIAL_SNARE_DAMAGE-4 | 0.662 s |
| kit_snare_7.flac | Snare indus 2 | snare | iNDUSTRIAL_SNARE_DAMAGE-5 | 0.600 s |
| kit_snare_8.flac | Snare indus 3 | snare | iNDUSTRIAL_SNARE_DAMAGE-8 | 0.600 s |
| kit_snare_9.flac | Snare indus 4 | snare | iNDUSTRIAL_SNARE_DAMAGE-9 | 0.523 s |
| kit_snare_10.flac | Snare indus 5 | snare | iNDUSTRIAL_SNARE_DAMAGE-10 | 0.300 s |
| kit_snare_11.flac | Snare indus 6 | snare | iNDUSTRIAL_SNARE_DAMAGE-13 | 0.386 s |

Glitch (2026-12-08) : tranches des glitch fills de yoy a la decoupe par defaut de Patafill, memes traitements que
les tranches des boucles ci-dessus. Categorie choisie a la main (l'analyse ne propose jamais "glitch").

| Fichier | Nom | Tag | Fill d'origine | Tranche | Duree |
|---|---|---|---|---|---|
| kit_glitch_1.flac | Glitch 1 | glitch | Glitch_Fill_63 | 0 | 0.316 s |
| kit_glitch_2.flac | Glitch 2 | glitch | Glitch_Fill_49 | 4 | 0.103 s |
| kit_glitch_3.flac | Glitch 3 | glitch | Glitch_Fill_49 | 6 | 0.155 s |
| kit_glitch_4.flac | Glitch 4 | glitch | Glitch_Fill_49 | 17 | 0.115 s |
| kit_glitch_5.flac | Glitch 5 | glitch | Glitch_Fill_49 | 18 | 0.185 s |
| kit_glitch_6.flac | Glitch 6 | glitch | Glitch_Fill_40 | 3 | 0.102 s |
| kit_glitch_7.flac | Glitch 7 | glitch | Glitch_Fill_40 | 15 | 0.096 s |
| kit_glitch_8.flac | Glitch 8 | glitch | Glitch_Fill_40 | 10 | 0.162 s |
| kit_glitch_9.flac | Glitch 9 | glitch | Glitch_Fill_32 | 6 | 0.225 s |
| kit_glitch_10.flac | Glitch 10 | glitch | Glitch_Fill_32 | 8 | 0.140 s |
