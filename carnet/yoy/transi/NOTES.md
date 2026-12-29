# Droz Transi : notes

Responsable : yoy.

## Etat

- 29/12/2026 : fiche, maquettes, puis le plugin (`plugins/transi/`, ses `NOTES.md` font foi). yoy confirme que les sons sont a lui.
- Meme jour, maquette 2 apres essai de yoy ("pas mal du tout") : voir Retours.

## Decisions (yoy, 29/12/2026)

- Outil de sound design, bounce puis replace a la main. N'importe quelle note lance.
- Fenetre de 1 a 16 mesures, avant et apres separes par la ligne centrale. 3 lanes au depart, 10 au plus.
- Synthe = un wavetable d'IDGems Synth + un module Noise. yoy donne son accord pour copier ce code dans le depot Droz.
- Fit et Fit 1/2 (jusqu'a la ligne centrale). Etirer ne change pas la hauteur, bouton Tape pour l'effet bande.
- Effets de lane reordonnables, avec distorsion et multibande en plus. Master reordonnable et automatisable.
- Liens : une courbe maitresse, minimum, maximum et sens par reglage lie.
- Random du preset en cours, avec une jauge, qui garde la coherence de la transition.
- Retenu en plus : lanes repliables, formes pretes, WAV a glisser, Passage (Doppler). Le reste est refuse (voir la fiche).

## Retours de yoy sur la maquette 1, faits dans la 2

- Delai et reverb s'ouvrent en entier, comme dans CCB Rack. Unisson ajoute au wavetable. Filtres en Clean au depart.
- Lanes nommees Lane 1, 2, 3, renommables ; deplacees a la souris (plus de Monter / Descendre) ; muet, cadenas et de.
- Random des automations seules. Le random n'allume plus rien.
- Tete de lecture et zone d'ecoute independantes.
- Master : le volume devient une entree fixe en tete de chaine, pour laisser sonner la reverb.
- Alt + glisser marchait, mais la page d'apercu garde Alt pour ses commentaires : outil Courber (C) en plus. Dans le plugin, Alt.
- Demande pour le plugin : l'ecran a grains de CCB Granular et la forme d'onde du sample. La maquette en montre une version simple.

## Retours de yoy sur la maquette 2, faits dans la 3

- Cadenas par reglage, par choix et par courbe maitresse. De par module de source. Troisieme random global : Sources.
- Ctrl + clic sur le bouton d'automation : supprime. Outil Courber retire (Alt suffit dans le plugin), fleches des effets
  retirees (on les glisse).
- yoy va fournir des sons d'usine (field recording, textures) : a integrer au plugin.

## Ou sont les moteurs

- Wavetable et bruits : depot `YoY-coder/IDGems-Synth-Plugin`, branche `claude/new-session-e4hvrf` (pas sur `main`),
  `Source/Synth/Wavetable.*`, `Oscillator.h`, `NoiseGen.h`.
- Granulaire : `plugins/CCB/ccb-granular/shared/dsp/granular`. Attention, le moteur est ecrit pour 3 lanes et 16 voix.
- Effets : `plugins/CCB/ccb-rack/shared/dsp`, a utiliser par leur chemin (comme `plugins/snare/plugin.cmake`).

## Pourquoi ici et pas dans plugins/

Un dossier avec le squelette (un gain) serait compile et propose en essai sous le nom Droz Transi. On le cree quand le son
commence.

## Maquette

`maquette/index.html`, a ouvrir dans un navigateur (double-clic, Internet seulement pour les polices). Elle joue un son
d'esquisse (`transi-dsp.js`, ecrit pour la maquette) : il sert a juger les courbes, pas la qualite des modules CCB.
Controles : `node maquette/test.js` (son, random, automations, cadenas, Fit ; `PARTIE=a`, `b` ou `c` pour les lancer ensemble). L'interface a ete essayee geste par geste dans un navigateur, et
regardee en capture, telephone compris. Le son n'a ete juge que par mesures face aux references de yoy, pas a l'oreille.
Un sample charge dans la maquette est a recharger a la prochaine ouverture.

## Sons d'usine recus de yoy (29/12/2026)

Confirmes par yoy, integres au plugin. Tous lisibles, 44,1 kHz, 32 bits.

| Son | Duree | A savoir avant de l'integrer |
|---|---|---|
| Field recording voiture, velo | 24 s | sombre, vrai stereo ; retirer un petit decalage continu ; long, a couper en deux ou trois |
| Plastic texture | 5,7 s | mono, brillant, demarre net : fondu court au debut |
| Grain texture 1 | 6,8 s | mono, tres brillant, la derniere seconde est presque vide |
| Metal jingling texture 2 | 5,2 s | mono, le plus brillant, faible en moyenne avec des pointes a fond |
| Plastic noise texture | 11,3 s | tres large (gauche et droite independantes), niveau constant ; fondus aux deux bouts |
