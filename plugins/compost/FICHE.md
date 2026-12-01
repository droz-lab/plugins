# Fiche : Compost

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Le controle Verdict refuse une fiche absente ou incomplete.
Ce que l'assistant a du supposer se note "SUPPOSE : ...".
-->

Cette fiche decrit la version 0.0.x : un plugin d'essai. Compost sera un generateur MIDI harmonique multipistes
(projet de Fx). Avant d'ecrire le moteur, on verifie dans Ableton Live la forme retenue : un chef et des pupitres.
La suite est dans `paliers/PALIER-1.md`.

## Intention

Verifier dans un vrai DAW que plusieurs instances du meme plugin, une par piste, peuvent jouer ensemble une
meme composition : un chef qui decide, des pupitres qui suivent, chacun sortant les notes de son role sur sa piste.
Aucune theorie ici : une progression fixe (i, iv, V, i) et quatre roles ecrits en dur. Pour la compo et le live
plus tard ; pour l'instant, pour un essai d'un quart d'heure.

## References d'ecoute

- Scaler 3 (synchro entre instances, une instance par instrument dans Live) : on prend la forme, pas le mini-DAW.
- Captain Plugins (etat partage entre plugins) : on prend l'idee du partage, pas les cinq plugins separes.
- PsyBass de Fx (basse sur les doubles hors du kick) : le motif du role Basse.

## Signal

- Pas d'entree audio. Entree MIDI ignoree.
- Position et tempo de l'hote -> pas de double croche -> notes du role (fonction pure du pas, du role et de la tonique).
- Sortie MIDI : note-on et note-off a l'echantillon, canal = numero du role (1 a 4).
- Sortie audio stereo : un temoin (sinus court par note), muet par defaut. Elle existe parce que Live demande
  une sortie audio a un VST3 qui envoie du MIDI.
- Etat partage : le chef publie sa tonique dans le processus du DAW, les pupitres la lisent.
- Latence nulle. Cale au tempo de l'hote, rien ne joue a l'arret.

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| mode | Mode | Chef, Pupitre | Chef | Chef : impose sa tonique a tous. Pupitre : suit la tonique du chef |
| role | Role | Basse, Accords, Arpege, Melodie | Basse | Le motif joue par cette instance |
| tonique | Tonique | Do a Si | La | Transpose tout. Sur le chef : transpose aussi les pupitres |
| sortie | Sortie | Son role, Tous les roles | Son role | Tous les roles : les quatre motifs a la fois, canaux 1 a 4 |
| temoin | Temoin | 0 a 100 % | 0 % | Niveau du petit son interne, pour entendre sans synthe |

Hors facade : la zone "Glisser le clip", qui depose 4 mesures du role en fichier MIDI sur une piste du DAW.

## Cas limites

- Silence en entree, puis reprise du son : pas d'entree. Le MIDI entrant est ignore et n'est pas renvoye.
- Niveau d'entree a 0 dBFS, reglages au maximum : le temoin plafonne a -12 dBFS par voix, 8 voix, sortie bornee a 0 dBFS.
- Transport arrete, boucle, saut de position, changement de tempo : a l'arret rien ne joue et les notes en cours
  recoivent leur note-off. Boucle ou saut : note-off de tout ce qui sonne, puis reprise au pas suivant.
  Tempo : les pas suivent la position de l'hote, pas un compteur interne. Hote sans position : silence.
- Automation rapide d'un reglage : mode, role, tonique et sortie s'appliquent au pas suivant ; les notes deja
  parties gardent leur note-off sur leur canal. Temoin lisse (20 ms).
- 44,1 a 192 kHz, blocs de 16 a 2048 echantillons, mono : memes notes quelle que soit la taille de bloc.
  Sortie mono acceptee.
- Aucun chef dans le processus : un pupitre joue avec sa propre tonique et l'affiche.
- Contournement (bypass) : note-off de tout ce qui sonne.

## Qualite attendue

Pas de non-linearite, pas de repliement a traiter (sinus sous 2 kHz). Charge negligeable (moins de 1 % d'un coeur).
Latence nulle. Aucune allocation dans `processBlock`. Meme position, memes reglages : memes notes.

## Comment on verifie

Automatique (`tests/routage_tests.cpp`) : chaque note-on a son note-off, memes notes a 32 et 512 echantillons de
bloc, note-off a l'arret et au saut, un pupitre suit la tonique d'un chef cree dans le meme processus.

Dans Live, a la main (protocole dans `ESSAI-LIVE.md`) : la sortie MIDI apparait-elle dans "MIDI From", quel canal
arrive, chef et pupitre restent-ils cales, la tonique du chef passe-t-elle aux pupitres, le clip glisse arrive-t-il
en Session et en Arrangement.

## Hors perimetre

Tout le moteur harmonique (gammes, fonctions, progressions, conduite des voix), la graine et le hasard, les presets,
l'ecriture de clips dans le Set, le repli par memoire partagee entre processus, l'interface definitive.

## Questions ouvertes

- Verifie le 2026-12-01 dans Live 12.4.16 (Windows) : les instances partagent leur etat par une variable commune.
  SUPPOSE : c'est vrai aussi sur Mac et dans les prochaines versions de Live. Un repli entre processus reste a prevoir.
- SUPPOSE : les identifiants `mode`, `role`, `tonique`, `sortie` et `temoin` resteront dans le vrai Compost.
- Le nom Compost n'est pas tranche (Compost, Conductor ou autre). `code` et `cible` sont figes a cette sortie :
  si le nom change, seul le nom affiche changera.
