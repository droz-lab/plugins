# Fiche : Droz Vox

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Ce que l'assistant a du supposer se note "SUPPOSE : ...".
Le son s'est cherche dans le prototype HTML (carnet/yoy/drozvox-prototype, version 0.7.1) ; le plugin en est la traduction.
-->

## Intention

Une chaine voix complete dans un seul plugin, pour le mix : on pose Droz Vox sur une piste de voix seche et elle sort
juste, propre, compressee, doublee, harmonisee et placee dans une reverbe. Chaque etage est un module qu'on allume ou
non, dans l'ordre d'un vocal strip (facon Nectar). Le Tune vient en tete : c'est lui qui donne le caractere (de la
correction discrete a l'effet robot) et c'est lui qui fabrique les quatre voix d'harmonie.

## References d'ecoute

- Auto-Tune / Melodyne pour la correction : on prend la vitesse (robot a discret), le vibrato garde, la gamme. On ne prend pas l'edition note par note.
- iZotope Nectar pour l'enchainement des modules et le comp a trois etages. On ne prend pas l'assistant automatique.
- FabFilter Pro-Q (EQ dynamique) et Pro-MB (multibande vers le bas et vers le haut) pour l'ergonomie. CCB Reverb (YoY) pour la reverbe : le moteur "hall" repris tel quel.

## Signal

- Entree stereo ou mono, sommee en mono : une voix. Sortie stereo (doubleur, harmonies et reverbe s'y placent).
- 1. Tune : detection de hauteur (YIN sur signal decime a ~12 kHz, affinee a pleine frequence, une trame toutes les 4 ms, nettoyage des erreurs d'octave et des ilots), choix de la note dans la gamme avec hysteresis, courbe de correction (Vitesse, Vibrato, Force, Tolerance, Transpo), transposition TD-PSOLA (formants gardes, Formant pour le timbre), niveau suivi. Eteint : la voix passe seche, au meme retard.
- 2. EQ dynamique : 8 bandes (cloche, plateaux, coupes 12/24/48 dB/oct, coupe-bande), filtres SVF, bande dynamique 2:1 bornee par la Plage, detecteur sur l'entree.
- 3. De-esser spectral : STFT 21 ms, la bande Bas-Haut est baissee frequence par frequence quand elle depasse le corps de la voix + Seuil, jusqu'a Reduction. Large : une baisse unique. Delta : on entend ce qui est retire.
- 4. Comp : gain d'entree, trois etages en serie (Opto, VCA, FET de CCB Comp, ou Clipper sans repliement), gain auto (eteint par defaut), Mix parallele, Sortie.
- 5. Multibande : 3 bandes Linkwitz-Riley (somme plate), par bande compression vers le bas et vers le haut, gain, solo. Eteint par defaut.
- 6. Doubleur : deux copies desaccordees, decalees et ouvertes en stereo, derive lente semee. Eteint par defaut.
- Harmonies : 4 voix (A a D) fabriquees par le Tune sur la meme analyse, intervalle en degres de la gamme (deux octaves dessous a deux octaves dessus), Formant, Humain (retard et derive), coupe-bas / coupe-haut 24 dB/oct, EQ 4 bandes (plateau bas, deux cloches, plateau haut), Volume, Pan. Elles ne passent pas dans la chaine de la lead.
- Reverbe : moteur hall de CCB, une reverbe commune, envois de la lead et de chaque voix (apres le volume, avant le pan).
- Sortie : lead + harmonies + retour de reverbe, Sortie, puis limiteur de securite (rien au-dessus de -1 dBFS, aucune valeur non finie).
- Latence annoncee : environ 204 ms a 48 kHz (Tune ~183 ms : analyse en avance, nettoyage, anticipation de 30 ms, grains ; De-esser 21 ms). Fixe, que les modules soient allumes ou non : le DAW la compense a la lecture.
- Pas de MIDI, pas de tempo.

## Reglages en facade

La page Tune (premiere page) : jauge de correction (geometrie tournante, aiguille = ecart, arc orange = correction), frise de hauteur (voix, correction, harmonies), clavier des 12 notes, presets Invisible / Pop / Robot. Les autres modules ont chacun leur page, decrite plus bas.

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| `tune_tonique` | Tonique | Do a Si | Do | la note de base de la gamme : les notes visees changent |
| `tune_gamme` | Gamme | Chromatique, Majeur, Mineur, Mineur harm., Penta maj., Penta min., Personnalisee | Majeur | les notes autorisees |
| `tune_vitesse` | Vitesse | 0 a 400 ms | 40 ms | 0 = effet robot (marches nettes), 40 a 120 = correction pop, au-dela = discret |
| `tune_vibrato` | Vibrato | 0 a 100 % | 70 % | part du vibrato d'origine gardee : 0 = voix figee sur la note |
| `tune_force` | Force | 0 a 100 % | 100 % | quantite de correction : 50 = moitie du chemin vers la note |
| `tune_tolerance` | Tolerance | 0 a 50 ct | 0 ct | ecart laisse tel quel : une note presque juste n'est pas touchee |
| `tune_formant` | Formant | -12 a +12 dt | 0 | timbre sans changer la note : negatif = plus sombre, positif = plus petit |
| `tune_transpo` | Transpo | -12 a +12 dt | 0 | transposition de la lead apres correction (les harmonies suivent) |

## Pages de reglages

Une page par module, chacune avec son interrupteur (`tune_on`, `eq_on`, `ds_on`, `cp_on`, `mb_on`, `db_on`, `harm_on`, `rv_on`) dans la rangee des tuiles.

- Tune, clavier : `tune_n0` (Do) a `tune_n11` (Si), oui / non, defaut Do majeur. Gamme Personnalisee : les notes cochees ; un clic sur une note du clavier passe la gamme en Personnalisee.

- EQ : `eq_sortie`, et pour chaque bande `eqN_on`, `eqN_type`, `eqN_freq` (10 Hz a 20 kHz), `eqN_gain` (-30 a +30 dB), `eqN_q` (0,1 a 40), `eqN_pente` (12/24/48), `eqN_dyn`, `eqN_plage` (-24 a +24 dB), `eqN_seuil` (-80 a 0 dB), N = 1 a 8. Tout se regle dans le graphe, sur le spectre avant (gris) et apres (blanc) : double-clic dans le vide = nouvelle bande (sous 40 Hz un coupe-bas, au-dessus de 15 kHz un coupe-haut, sinon une cloche), glisser un point = frequence et gain (Maj = fin), molette = Q, anneau = Plage, double-clic sur un point / Alt + clic / Suppr = retirer.
- De-esser : `ds_bas`, `ds_haut` (1 a 20 kHz, defaut 4,5 / 12 kHz), `ds_seuil` (-40 a +10 dB, defaut -12), `ds_reduction` (0 a 24 dB, defaut 8), `ds_large`, `ds_delta`. Ecran : spectre, bande eclairee aux bords a glisser, plafond, baisse par frequence, jauge et historique des S.
- Comp : `cp_entree` (-24 a +24 dB), `cp_mix` (0 a 100 %), `cp_sortie`, `cp_auto` ; par etage `cpN_type` (Eteint, Opto, VCA, FET, Clipper), `cpN_seuil` (-60 a 0 dB), `cpN_ratio` (1 a 20 ; Clipper : durete), `cpN_vitesse` (0 a 100 %), N = 1 a 3. Defaut : Opto -18 dB 2,5:1, FET -10 dB 4:1, Clipper -3 dB. Ecran : forme d'onde entree (blanc) / sortie (orange), un seuil par etage a glisser dans la forme d'onde, reduction de chaque etage en dessous.
- Multibande : 3 bandes fixes. `mb_coup1`, `mb_coup2` (120 Hz, 2,5 kHz), `mb_entree`, `mb_sortie`, `mb_quantite` ; par bande `mbN_gain`, `mbN_seuil`, `mbN_ratio`, `mbN_seuilh`, `mbN_ratioh`, `mbN_maxh`, `mbN_vitesse`, `mbN_on`, `mbN_solo`, N = 1 a 3. Dans le graphe, sur le spectre : glisser une bande = son gain, trait plein = seuil de compression, pointille = seuil de remontee (glisser ; molette = ratio), losanges = coupures. Potards : Remontee max, Vitesse, et le global.
- Doubleur : `db_volume` (-36 a 0 dB), `db_largeur`, `db_ecart` (5 a 60 ms), `db_desaccord` (0 a 40 ct), `db_variation`. Ecran : image stereo en losange, les deux copies en points orange.
- Harmonies : bouton HARMONIES SEULES `harm_seules` (la lead se tait) ; par voix X = a, b, c, d, toujours visibles en quatre tranches : `hX_on`, `hX_degre` (-14 a +14 degres), `hX_formant`, `hX_humain`, `hX_pan`, fader `hX_volume`, et l'EQ qui s'ouvre d'un clic sur la vignette : `hX_lc`, `hX_hc` (losanges), `hX_eqB_freq`, `hX_eqB_gain` (-18 a +18 dB), `hX_eqB_q`, B = 1 a 4. Placement graphique : glisser une tete = pan (gauche / droite) et volume (haut / bas).
- Reverbe : `rv_decay` (0,2 a 20 s, defaut 1,6), `rv_taille`, `rv_predelai`, `rv_diffusion`, `rv_amorti`, `rv_graves`, `rv_largeur`, `rv_retour`, `rv_premieres`, `rv_profondeur`, `rv_vitmod` ; Focus `rv_focusbas`, `rv_focushaut` reglé a l'ecran (poignees LOW / HIGH, glisser dans la bande = la deplacer, brume de la queue derriere) ; mixeur d'envois en faders `rv_lead` et `hX_envoi`.
- Global : `sortie` (-24 a +12 dB), a droite des tuiles.

## Cas limites

- Silence en entree, puis reprise du son : le Tune ne voit pas de voix, il laisse passer ; la correction s'efface en 150 ms et repart juste des la reprise. La reverbe s'eteint seule (queue annoncee au DAW).
- Niveau d'entree a 0 dBFS, reglages au maximum : le limiteur de sortie tient -1 dBFS, aucune valeur non finie ne sort.
- Transport arrete, boucle, saut de position, changement de tempo : sans effet, le plugin ne lit pas la position.
- Automation rapide d'un reglage : tout est lisse (20 a 30 ms), les changements de type ou de pente passent par un fondu de 5 ms.
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : meme son quelle que soit la taille de bloc (tout est cale sur un compteur d'echantillons). En mono, la sortie est la somme des deux cotes.
- Entree sans voix (batterie, bruit) : le Tune ne trouve pas de hauteur, il ne corrige rien ; les harmonies restent muettes ou suivent le peu qu'il trouve.

## Qualite attendue

- Transparence : Tune a Force 0, modules neutres = la voix ressort identique, retardee de la latence.
- Repliement : seul le Clipper est non lineaire, en antiderivee (ADAA) ; le reste est lineaire ou en gain.
- Charge : moins de 25 % d'un coeur a 48 kHz / 512 avec les modules par defaut.
- Latence : fixe, ~204 ms a 48 kHz, annoncee. Utilisable au mix, pas pour chanter en direct dans le casque.

## Comment on verifie

- `DrozVox_outil test` (tests communs) et pluginval niveau 5.
- Rendus : une prise de voix seche (voix de yoy du prototype) passee avec les reglages par defaut, puis Vitesse 0 (robot), puis harmonies A + B allumees avec reverbe. On ecoute : justesse, pas de grain ni d'accroc sur les glissades, S adoucis, harmonies calees.
- Mesures : transparence a Force 0 (ecart avec l'entree retardee), latence annoncee = retard mesure.

## Hors perimetre

- Reverbe : pas de mode Post pan (une reverbe par voix), pas de caractere Vintage, pas de Freeze ni de ducking.
- Pas de detection automatique de la tonalite, pas d'edition de notes.
- Pas de mode faible latence pour chanter au casque.
- Mac et Linux : non vises pour cette version (Windows seulement, demande de yoy). Le code reste portable.

## Questions ouvertes

- SUPPOSE : Windows seulement en VST3 ; on ne lance pas la compilation Mac.
- SUPPOSE : une latence fixe d'environ 204 ms est acceptable (mix, pas d'enregistrement au casque).
- SUPPOSE : 8 bandes d'EQ (le prototype en avait 12) suffisent.
- SUPPOSE : le mode Post pan, le Vintage, le Freeze et le ducking de la reverbe attendent une version suivante.
- SUPPOSE : dans l'EQ, une bande eteinte est une place libre : double-clic sur un point la retire (pas d'etat "eteinte mais gardee").
- SUPPOSE : Clipper du comp, sa durete se regle avec `cpN_ratio` (1 = doux, 20 = dur).
