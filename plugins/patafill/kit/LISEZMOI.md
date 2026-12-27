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
| kit_snare_3.flac | Snare 3 | snare | Drum_Fill_12 | 8, coupee avant le hat | 0.135 s |
| kit_snare_4.flac | Snare 4 | snare | Heavy_Rock_Fill_L-4_01 | 9 | 0.15 s |
| kit_tom_1.flac | Tom 1 | tom | Drum_Fill_Tight (2) | 7 | 0.124 s |
| kit_tom_2.flac | Tom 2 | tom | Drum_Fill_Tight (2) | 1, fondu de fin | 0.127 s |
| kit_tom_3.flac | Tom 3 | tom | Heavy_Rock_Fill_L-4_02 | 14 | 0.153 s |
| kit_tom_4.flac | Tom 4 | tom | Heavy_Rock_Fill_L-4_01 | 12 | 0.15 s |
| kit_tom_5.flac | Tom 5 | tom | Heavy_Rock_Fill_L-4_01 | 13 | 0.299 s |
| kit_hat_1.flac | Snare tight 1 | snare | Drum_Fill_Tight (2) | 8 | 0.125 s |
| kit_hat_2.flac | Hat 2 | hat | Drum_Fill_Tight (1) | 3, derniers 10 % retires | 0.118 s |
| kit_cymbale_1.flac | Hat tight | hat | Drum_Fill_Tight (1) | 0, premier hat seul, fondu | 0.46 s |
| kit_cymbale_2.flac | Snare crash | snare | Drum_Fill_12 | 13, raccourcie, fondu | 0.38 s |
| kit_perc_1.flac | Perc 1 | perc | Drum_Fill_Tight (1) | 1 | 0.125 s |
| kit_perc_2.flac | Snare tight 2 | snare | Drum_Fill_Tight (1) | 7 | 0.125 s |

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
Snares indus raccourcies (2026-12-08, demande yoy : trop violentes) : 6 ms intactes, puis chute exponentielle
(constante 30 ms), coupees a 180 ms, crete a -1 dBFS.

| kit_snare_6.flac | Snare indus 1 | snare | iNDUSTRIAL_SNARE_DAMAGE-4 | 0.180 s |
| kit_snare_7.flac | Snare indus 2 | snare | iNDUSTRIAL_SNARE_DAMAGE-5 | 0.180 s |
| kit_snare_8.flac | Snare indus 3 | snare | iNDUSTRIAL_SNARE_DAMAGE-8 | 0.180 s |
| kit_snare_9.flac | Snare indus 4 | snare | iNDUSTRIAL_SNARE_DAMAGE-9 | 0.180 s |
| kit_snare_10.flac | Snare indus 5 | snare | iNDUSTRIAL_SNARE_DAMAGE-10 | 0.180 s |
| kit_snare_11.flac | Snare indus 6 | snare | iNDUSTRIAL_SNARE_DAMAGE-13 | 0.180 s |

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

Banque de yoy (2026-12-08, sons faits par yoy dans sa propre banque, droits donnes au projet) : debut cale sur
l'attaque, fin coupee 60 dB sous la crete, fondus de 0,7 ms et 4 ms, crete a -1 dBFS, frequence d'origine. Les
fichiers "Tranche" viennent de courtes boucles de yoy decoupees sur leurs attaques. Patafora Kick -6 ecarte
(quasi identique a -5, choix de yoy).

| Fichier | Nom | Tag | Fichier d'origine | Tranche | Duree |
|---|---|---|---|---|---|
| kit_kick_5.flac | Deep Trance Kick | kick | Deep_Trance_Kick |  | 0.251 s |
| kit_kick_6.flac | Foundation | kick | Foundation_ |  | 0.348 s |
| kit_kick_7.flac | Deep Kick 1 | kick | Patafora_Deep_Kick_-1 |  | 0.276 s |
| kit_kick_8.flac | Deep Kick 2 | kick | Patafora_Deep_Kick_-2 |  | 0.167 s |
| kit_kick_9.flac | Deep Kick 3 | kick | Patafora_Deep_Kick_-3 |  | 0.208 s |
| kit_kick_10.flac | Patafora Kick 1 | kick | Patafora_Kick_-1 |  | 0.299 s |
| kit_kick_11.flac | Patafora Kick 2 | kick | Patafora_Kick_-2 |  | 0.298 s |
| kit_kick_12.flac | Patafora Kick 3 | kick | Patafora_Kick_-3 |  | 0.299 s |
| kit_kick_13.flac | Patafora Kick 4 | kick | Patafora_Kick_-4 |  | 0.297 s |
| kit_kick_14.flac | Patafora Kick 5 | kick | Patafora_Kick_-5 |  | 0.288 s |
| kit_kick_15.flac | Patafora Kick 6 | kick | Patafora_Kick-7 |  | 0.334 s |
| kit_hat_4.flac | Hat live 1 | hat | Hat_reel_2026-12-08_223250-1 |  | 0.153 s |
| kit_hat_5.flac | Hat live 2 | hat | Hat_reel_2026-12-08_223250-2 |  | 0.500 s |
| kit_hat_6.flac | Hat live 3 | hat | Hat_reel_2026-12-08_223250-3 |  | 0.256 s |
| kit_hat_7.flac | Hat live 4 | hat | Hat_reel_2026-12-08_223250-4 |  | 0.356 s |
| kit_hat_8.flac | Hat live 5 | hat | Hat_reel_2026-12-08_223250-5 |  | 0.273 s |
| kit_hat_10.flac | Hat live 7 | hat | Hat_reel_2026-12-08_223250-7 |  | 0.386 s |
| kit_hat_11.flac | Hat live 8 | hat | Hat_reel_2026-12-08_223250-8 |  | 0.382 s |
| kit_hat_12.flac | Hat live 9 | hat | Hat_reel_2026-12-08_223250 |  | 0.208 s |
| kit_hat_13.flac | Cyberpunk hat 1 | hat | Cyberpunk_close_hat |  | 0.123 s |
| kit_hat_14.flac | Cyberpunk hat 2 | hat | Cyberpunk_close_hat_13 |  | 0.319 s |
| kit_hat_15.flac | Hat sec | hat | Hat_7_2022-11-06_212344 |  | 0.022 s |
| kit_hat_16.flac | Shifted hat | hat | Shifted_Hat_23_2024-11-11_174934 |  | 0.339 s |
| kit_hat_17.flac | CCB hat 1 | hat | CCB_Hat_2_2025-10-08_172013 |  | 0.061 s |
| kit_hat_18.flac | CCB hat 2 | hat | CCB_Hat_2025-10-08_172013-10 |  | 0.174 s |
| kit_hat_19.flac | CCB hat 3 | hat | CCB_Hat_2025-10-08_172014-8 |  | 0.141 s |
| kit_snare_12.flac | Snare addi 1 | snare | Snare_addi_2026-12-08_224925-1 |  | 0.189 s |
| kit_snare_13.flac | Snare addi 2 | snare | Snare_addi_2026-12-08_224925-2 |  | 0.133 s |
| kit_snare_14.flac | Snare addi 3 | snare | Snare_addi_2026-12-08_224925-3 |  | 0.201 s |
| kit_snare_15.flac | Snare addi 4 | snare | Snare_addi_2026-12-08_224925-4 |  | 0.318 s |
| kit_snare_16.flac | Snare addi 5 | snare | Snare_addi_2026-12-08_224925-5 |  | 0.499 s |
| kit_snare_17.flac | Snare addi 6 | snare | Snare_addi_2026-12-08_224925-6 |  | 0.500 s |
| kit_snare_18.flac | Snare addi 7 | snare | Snare_addi_2026-12-08_224925-7 |  | 0.500 s |
| kit_snare_19.flac | Snare addi 8 | snare | Snare_addi_2026-12-08_224925-8 |  | 0.276 s |
| kit_snare_20.flac | Snare addi 9 | snare | Snare_addi_2026-12-08_224925 |  | 0.243 s |
| kit_tom_9.flac | Tom live 1 | tom | tom_reel_2026-12-08_223844-1 |  | 0.690 s |
| kit_tom_10.flac | Tom live 2 | tom | tom_reel_2026-12-08_223844-2 |  | 0.784 s |
| kit_tom_11.flac | Tom live 3 | tom | tom_reel_2026-12-08_223844-3 |  | 1.497 s |
| kit_tom_12.flac | Tom live 4 | tom | tom_reel_2026-12-08_223844-4 |  | 0.468 s |
| kit_tom_13.flac | Tom live 5 | tom | tom_reel_2026-12-08_223844 |  | 0.758 s |
| kit_snare_21.flac | Snare live | snare | snare_reel_2026-12-08_223844 |  | 0.495 s |
| kit_tom_14.flac | Tom roll 1 | tom | Tom_4_2026-12-08_224339 | 0 | 0.184 s |
| kit_tom_15.flac | Tom roll 2 | tom | Tom_4_2026-12-08_224339 | 1 | 0.184 s |
| kit_tom_16.flac | Tom roll 3 | tom | Tom_4_2026-12-08_224339 | 2 | 0.189 s |
| kit_tom_17.flac | Tom roll 4 | tom | Tom_4_2026-12-08_224339 | 3 | 0.187 s |
| kit_perc_3.flac | Djembe 1 | perc | Perc_Djembe__2026-12-08_224108 | 0 | 0.117 s |
| kit_perc_4.flac | Djembe 2 | perc | Perc_Djembe__2026-12-08_224108 | 1 | 0.244 s |
| kit_perc_5.flac | Djembe 3 | perc | Perc_Djembe__2026-12-08_224108 | 2 | 0.124 s |
| kit_perc_6.flac | Djembe 4 | perc | Perc_Djembe__2026-12-08_224108 | 3 | 0.205 s |
| kit_perc_7.flac | Bongo 1 | perc | Perc_bongo_2026-12-08_224159 | 0 | 0.137 s |
| kit_perc_8.flac | Bongo 2 | perc | Perc_bongo_2026-12-08_224159 | 1 | 0.132 s |
| kit_perc_9.flac | Bongo 3 | perc | Perc_bongo_2026-12-08_224159 | 2 | 0.261 s |
| kit_perc_10.flac | Bongo 4 | perc | Perc_bongo_2026-12-08_224159 | 3 | 0.260 s |
| kit_perc_11.flac | Bongo 5 | perc | Perc_Bongo_2026-12-08_224229 | 0 | 0.252 s |
| kit_perc_12.flac | Bongo 6 | perc | Perc_Bongo_2026-12-08_224229 | 1 | 0.119 s |
| kit_perc_13.flac | Bongo 7 | perc | Perc_Bongo_2026-12-08_224229 | 2 | 0.228 s |
| kit_perc_14.flac | Perc shot 1 | perc | Perc_shot_2026-12-08_224249 | 0 | 0.232 s |
| kit_perc_15.flac | Perc shot 2 | perc | Perc_shot_2026-12-08_224249 | 1 | 0.224 s |
| kit_perc_16.flac | Perc shot 3 | perc | Perc_shot_2026-12-08_224249 | 2 | 0.234 s |
| kit_perc_17.flac | Perc shot 4 | perc | Perc_shot_2026-12-08_224249 | 3 | 0.227 s |

Tri du 2026-12-09 (retours de yoy) : plus de categorie cymbale. Les identifiants restent (`kit_hat_1` est une
caisse claire, `kit_cymbale_*` un hat et une caisse claire) pour ne pas casser les projets. `kit_hat_9` (Hat live 6)
etait un doublon de Hat live 5 : retire, les projets qui l'utilisaient prennent `kit_hat_8`.
