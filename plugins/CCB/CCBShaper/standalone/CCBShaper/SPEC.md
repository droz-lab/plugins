# CCB Shaper - cahier des charges v1

Shaper de volume a pas, synchronise au tempo, pense pour composer des mouvements
(chill / cyberpunk beat). Son grand interet : un generateur de patterns musicaux.

## 1. Organisation

- Vit dans le depot CCB, dossier `standalone/CCBShaper/`, sur sa propre branche de travail.
- Projet CMake autonome : n'est PAS dans le `CMakeLists.txt` racine, ni dans `build.yml`,
  ni dans le zip de la suite. Il peut reutiliser le look de `shared/ui` (meme apparence que CCB).
- Son propre workflow CI et son propre telechargement : `CCB-Shaper-Windows.zip` et
  `CCB-Shaper-macOS.zip`, qui ne contiennent que lui.
- Format : VST3 uniquement.
- Inclusion eventuelle dans CCB Rack : decidee plus tard.

## 2. Son

- Stereo, meme courbe a gauche et a droite.
- Toujours synchronise au tempo de l'hote. La phase est calee sur la position de lecture
  (ppq) de l'hote, pas sur un compteur interne : lecture au milieu du morceau ou boucle = juste.
- Agit uniquement sur le volume.
- Reglages globaux :
  - **Profondeur** : 0 % = aucun effet, 100 % = le creux descend jusqu'au silence total.
  - **Mix** dry / wet.
  - **Smooth** : lissage global anti-clic (du decoupe sec au moelleux).
  - **Swing**.

## 3. La grille

- Nombre de pas : 1 a 32. Resolution : 1/32, 1/16, 1/8, 1/4 (+ pointe).
- Binaire par defaut. Clic droit dans la grille -> "Triolet" pour passer la grille en triolet.
- Chaque pas : niveau 0-100 % + forme dessinee par points ; les segments entre points
  se courbent (facon Shaperbox).
- Ratchets par pas (x1, x2, x3, x4). Pas de probabilite.
- Snap actif par defaut, desactivable pour placer des points librement.
- Raccourcis de dessin :
  - **Shift** + glisser : peint des marches (niveau plat par pas).
  - **Ctrl** + glisser : peint des triangles / rampes, sens selon le geste.
  - **Alt** + glisser vertical : courbe les segments survoles.
- Selection a la souris (rectangle) puis actions sur la selection, facon automations
  Ableton : decaler d'un pas a gauche / droite, inverser, symetriser, copier / coller.
- Dupliquer la premiere moitie sur la seconde.
- Audio entrant affiche en fond derriere la courbe.

## 4. Generateur (pas de hasard brut)

- Patterns musicaux : rythmes euclidiens + styles (Pompe, Trance gate, Glitch, Stutter,
  Respiration lente, Broken beat). Le hasard reste dans les regles du style.
- **Chaos** : de "legere variation du pattern actuel" a "pattern tout neuf".
- **Densite** : pattern aere -> pattern hache.
- Respecte le mode de la grille : aucun triolet si la grille est binaire.
- Verrous :
  - par pas (cadenas sur un pas : il n'est jamais regenere) ;
  - par dimension : Rythme / Niveaux / Formes / Ratchets.
- Undo / Redo des generations.
- Pas de mutation automatique dans le temps, pas de seed, pas de MIDI.

## 5. Patterns et presets

- 8 slots de pattern par instance (facon Shaperbox). Le slot actif est un parametre
  automatisable : on change de pattern pendant le morceau (couplet / refrain / break).
- Banque de presets fournie d'office.
- Tout est sauvegarde avec le projet Ableton.

## 6. Interface

- Meme look que le reste de CCB (gabarit commun `shared/ui`).
- Grille cliquable et dessinable, courbe de volume avec tete de lecture en temps reel.

## v0.2 (retours d'ecoute)

- Depth supprime : Mix est le seul dosage (100 % = silence total dans un creux).
- Trim en facade (-12 a +24 dB) pour remonter le volume.
- Style et presets "Souffle" supprimes ; Tremolo / Rampes / Decays dans la categorie "Formes".
- Ctrl + Maj : rampes toujours descendantes.
- Swing : la courbe affichee ne bouge pas (la grille reste droite pour dessiner).
- Fleches du nombre de pas : clics rapides acceptes (plus de retour a 16).
- Store : la grille est une zone d'edition ; STORE puis 1..8 range (ecrase, annulable) ;
  clic sur un slot = rechargement ; miniatures ; parametre "Pattern" = Edition, 1..8.
- Double-clic : tous les points se suppriment, bords compris.
- x2 / ÷2 : la resolution change (1/16 <-> 1/32 / 1/8), le dessin non.
