# CCB Rack : cahier des charges (valide)

Un seul plugin, **CCB Rack**, qui assemble toutes les briques. Les 8 plugins separes restent
disponibles a cote. Inspirations d'ergonomie : console Lifeline, RC-20, Ozone.

## Fenetre

- 1400 x 800 de base, redimensionnable (meme principe que les modules : tout est mis a l'echelle d'un bloc).

## Barre du haut (reglages globaux)

- Input, Output, Mix general (dry compense en latence), Bypass general.
- RND global + Amount.
- Navigateur de presets (categories, precedent / suivant, sauvegarde).

## Vue d'ensemble (la console)

- **8 tranches verticales**, chaque module une seule fois. Ordre par defaut :
  Filter -> Distortion -> Tape -> Comp -> Crush -> Noise -> Delay -> Reverb.
- Chaque tranche : ON / OFF, cadenas, 3-4 potards principaux, un seul reglage de dosage, petit afficheur vivant.
- Dosage (le meme dans la console et dans la vue detaillee) :
  - **Filter, Tape : Amount**. Pas de melange sec / traite (leurs filtres et le wow phaseraient) :
    l'Amount dose l'intensite des reglages, leur Mix est fige a 100 % dans le rack (ni affiche, ni tire
    par le RND, ni modulable).
  - **Distortion, Comp, Crush, Delay, Reverb : Mix**.
  - **Noise : Mix** = quantite de bruit ajoutee ; le son d'origine garde son niveau.
- **Tranches larges** (ecran reglable a la souris) : Filter, Comp, Crush, Delay, Reverb.
- **Tranches etroites** (potards + afficheur) : Distortion, Tape, Noise.
- Reorganisation par glisser-deposer : tous les modules sont deplacables.
- Clic sur le nom d'une tranche = vue detaillee.

### Utilitaires (pas des modules)

- **EQ 1, EQ 2, Multiband** : petites pastilles entre deux tranches, repliees par defaut,
  qui se deplient quand on s'en sert. Deplacables. Ne prennent pas la place d'une tranche.
- Position par defaut : EQ 1 apres le Filter, EQ 2 apres le Crush, Multiband en fin de chaine (desactive).
- **EQ 4 bandes**, couleur console legere : coupe-bas (frequence + pente 12 / 24 dB), deux cloches
  (frequence, gain, Q), coupe-haut (frequence + pente 12 / 24 dB).
- **Multiband** : 3 bandes (coupures fixes), compression vers le bas et vers le haut.
  Amount (dosage), **Style** (compression multibande classique <-> OTT), Time, Input, Output.

### Pad XY

- Couche finale, apres toute la chaine, avec son propre traitement.
- Quatre coins : **Warm** (saturation bande, aigus adoucis, compression opto legere),
  **Vintage** (wow / flutter, vinyle, crush leger, reverb Vintage), **Thin** (passe-haut,
  mediums creuses, serre), **Clean** (aucun effet).
- Pas d'Amount : la distance au coin Clean sert de dosage.
- Miniaturise en permanence, se deplie avec une petite fleche.

## Vue detaillee

- Le panneau complet du module (ecran, tiroir, RND propre au module).
- Barre fine en haut : la chaine en miniature, clic = autre module, "Overview" = retour.

## RND global et cadenas

- Tire de nouveaux reglages pour les modules non verrouilles, et melange leur ordre.
- Un module verrouille ne change ni de reglages ni de place.
- Ne touche jamais aux EQ, au Multiband ni au pad XY.

## Presets

- Sauvegarde / chargement : reglages, ordre, ON / OFF, cadenas, utilitaires, position du pad.
- 50 presets d'usine : 10 par categorie (Pad, Keys, Drums, Percussion, Basse).

## Reglages par defaut

- Tous les modules allumes, environ 20 % de coloration : une ambiance des l'insertion.
- Multiband desactive, pad XY au coin Clean.

## LFO (CCB Shaper)

- Trois LFO dans la colonne de droite, construits sur CCB Shaper (`shared/shaper/`, repris de
  `standalone/CCBShaper` derriere l'interface `ShaperHost`) : grille a pas, formes dessinees,
  ratchets, swing, smooth, generateur par styles (Chaos, Densite), verrous par pas et par
  dimension, annuler / retablir, 8 slots. Ils sortent une valeur 0..1 calee sur la position de
  lecture de l'hote (a l'arret : horloge interne au tempo).
- Formes de depart : LFO 1 = un Pluck, LFO 2 = un Euclide, LFO 3 = un sinus d'une mesure.
- Un **de** sur chaque LFO (et dans son editeur) : une forme au hasard sans ouvrir l'editeur, tiree
  surtout parmi les pas (Gate, Pluck, Euclide ~70 %), un peu de Stutter, rarement Broken, Glitch,
  Pompe. Annulable (Ctrl+Z dans l'editeur).
- L'editeur d'un LFO est a sa couleur (vert acide, bleu, corail).
- Affectation : glisser la "main" d'un LFO sur n'importe quel potard du rack (console, pastilles,
  vue detaillee). Pendant le survol, l'affectation joue deja (on l'entend, le point bouge sur
  l'anneau), sans etre enregistree ; molette = plage et direction. Lacher = unipolaire, Maj en
  lachant = bipolaire. Un LFO peut viser plusieurs potards.
- Le potard vise montre un anneau de la couleur du LFO (plage + valeur du moment).
- Un petit anneau par affectation, au-dessus du potard module et sous le LFO : glisser haut / bas
  ou molette = plage et direction (Maj = fin), double-clic = supprimer. Double-clic sur le potard
  vise = valeur par defaut (l'affectation reste).
- La modulation n'ecrit rien dans l'automation : les briques lisent des valeurs relais
  (`util/ParamSource.h`) que le rack met a jour par blocs de 64 echantillons.
- LFO et affectations sont sauvegardes avec le projet et dans les presets utilisateur
  (les presets d'usine n'en ont pas).
