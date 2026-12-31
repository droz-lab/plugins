# Breath One

Plugin VST3 de **priorisation fréquentielle multi-instance**, par yoy. On place Breath One sur plusieurs pistes, on
choisit qui creuse qui (ex. le kick creuse la basse) : chaque piste ne « creuse » les autres que là où elles se gênent.

- Fiche : [FICHE.md](FICHE.md) · mémoire du plugin : [NOTES.md](NOTES.md)
- Architecture technique : [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) · idées : [docs/BACKLOG.md](docs/BACKLOG.md)

## 1. Télécharger et installer

Par le **Droz Software Center** (Windows), comme les autres plugins Droz. L'ancien **Breath** (V0.1 à V0.3) peut rester
installé à côté pour les anciens projets, mais les deux ne se voient pas : un seul des deux par projet.

---

## 2. Utiliser Breath One

### Mise en place
1. Mettez Breath sur chaque piste concernée (jusqu'à 16). Les instances se trouvent toutes seules.
2. Chaque nouvelle instance arrive en **Self** seul, sans aucune relation avec les autres : c'est vous qui les ajoutez.
   Une piste **dupliquée** garde les affectations de l'originale, avec ses propres réglages. La nouvelle instance se
   place en bas de la hiérarchie. Son nom et sa couleur viennent de la piste
   du DAW quand celui-ci les fournit (double-clic sur le nom en haut à gauche pour renommer).

### Vue Instance (tout se règle ici)
- Spectre de la piste (gris), spectres des pistes qui la creusent (à leur couleur), courbe de réduction (orange).
- **Pastilles de couleur** en haut : une par piste qui creuse celle-ci (+ **Self**). Clic = régler cette relation ;
  croix = retirer ; clic droit = bypass ; **« + »** = ajouter une piste ou **Self** (une nouvelle instance démarre en Self).
- **Directement sur le graphique** (relation sélectionnée) :
  - bords de la zone : glisser **↔ = fréquence**, **↕ = pente** (vers le haut = plus raide), comme sur Pro-MB ;
  - ligne / courbe pointillée de couleur = seuil (en « Seuil auto », elle suit le spectre moyen de la source),
    façonnable par points comme la courbe max ; petite poignée = **knee** (seuil soft) ;
  - **courbe orange = réduction max**, façonnable comme un EQ : double-clic dessus = ajouter un point,
    glisser = fréquence / profondeur, molette = largeur, double-clic ou clic droit sur un point = supprimer ;
  - double-clic sur un bord ou sur la poignée du seuil = valeur par défaut, **Shift** = réglage fin,
    **Ctrl + glisser** sur un point = largeur.
- **Panneau de droite** : interrupteur de **bypass** de la relation (elle reste en place), Quantité, Attaque (jusqu'à
  300 ms), Release, Résolution, **tilt bas | haut** pour Détail, Attaque et Release (glisser ↕), **64 | 128 bandes**,
  **Soft / Hard** (Hard : réduction franche jusqu'à 70 dB), **Work on masking** (ne creuser que là où
  les deux pistes ont de l'énergie), **View masking** (montre en rouge les fréquences où les pistes se gênent, sans
  changer le son), **Seuil auto**, **Softmax** (la réduction s'adoucit en approchant du max, sans jamais le dépasser).
- **Self** : avec un seuil fixe = compresseur multibande sans latence ; avec **Seuil auto** = suppresseur de
  résonances (seuls les pics au-dessus du spectre lissé de la piste sont creusés).
- **Kick Bass** (en haut du panneau) : pour un kick sur une basse. Il utilise l'**entrée sidechain** du plugin : sur la basse, cocher la case, puis choisir la piste
  du kick dans le menu Sidechain du DAW. Pas besoin de Breath One sur le kick. Tout ce qui est sous la limite haute baisse d'un bloc dès que le kick
  dépasse le seuil, et remonte quand il se tait. Même son à tous les buffers, à l'heure sans Lookahead ;
  12 ms de Lookahead rendent la remontée plus nette.
- **En bas** : Dry/Wet, **Make-up** (+ Auto), Lookahead (0 à 30 ms, avec la latence annoncée au DAW),
  Stéréo (**L/R ou M/S**, **Link**, **Focus**), Delta, Bypass. En bypass (ou Bypass all), l'affichage se grise.

### Onglet Ensemble
Toutes les instances de la famille en direct (spectre + réduction). Clic sur une piste = l'ouvrir en grand et régler
ses relations comme dans la vue Instance ; ‹ › pour passer à la piste précédente / suivante.

### Vue Matrice (vue d'ensemble)
- **Hiérarchie** (à gauche) : glissez-déposez pour changer l'ordre. ★ = instance maîtresse (porte la macro
  **Breath** et **Bypass all** ; c'est sur *sa* piste qu'on les automatise).
- **Grille libre** : colonne = piste qui creuse, ligne = piste creusée. Toutes les combinaisons sont possibles.
  - sous la diagonale : relations « hiérarchiques » (la piste du dessus creuse celle du dessous) ;
  - au-dessus de la diagonale : relations **libres** (point blanc), actives quel que soit l'ordre
    (ex. la piste 5 creuse un peu la piste 2) ;
  - clic = sélectionner, double-clic = activer / désactiver ; la couleur montre ce qui est retiré en direct.
- Une relation ajoutée sous la diagonale suit l'ordre : si vous inversez les deux pistes, elle se met en veille
  (l'automation de Priorité la fait basculer aussi). Une relation ajoutée au-dessus reste toujours active.

### Automation
Chaque piste expose des emplacements « Self » + 8 sources, nommés d'après la piste qui creuse
(ex. « Kick – Quantité », « Kick – Seuil ») : la Quantité et le seuil global de chaque relation s'automatisent
dans Ableton, comme Breath, Dry/Wet, Make-up, Link, Focus, Bypass, Priorité…

### Barre du haut (partout)
**Famille** (α Alpha, β Bêta, γ Gamma, σ Sigma, ω Oméga — clic sur la lettre) : seules les instances d'une même
famille se voient et se creusent ; chaque famille a sa macro, son Bypass all et son instance maîtresse ·
Undo / Redo · Snapshots **A / B** (+ **A→B** pour copier A dans B ; les modifications vont dans le snapshot actif) ·
macro **Breath** (0–100 %) · **Bypass all**.

---

## 3. Comment ça marche (choix importants)

- **Zéro latence par défaut.** Le son n'est jamais traité par FFT : la FFT ne sert qu'à mesurer les pistes du
  dessus ; l'atténuation est faite par 64 filtres en cloche à phase minimale.
- **Export identique à l'écoute.** Chaque analyse est datée par sa position dans la timeline. Pour que
  l'export (souvent plus rapide que le temps réel, piste par piste) sonne exactement comme la lecture,
  une piste lit l'analyse des pistes du dessus avec un **petit délai de synchro = 1 buffer audio**
  (affiché sous « Lookahead », ex. 5,3 ms à 256 échantillons / 48 kHz).
  Avec le **Lookahead ≥ ce délai**, le retard est entièrement compensé (« À l'heure »). Self et Kick Bass n'ont pas ce retard.
- **Pas de boucle de rétroaction** : chaque piste est analysée *avant* son propre traitement, donc deux pistes
  peuvent se creuser mutuellement sans emballement.
- **Plusieurs pistes sources** : on garde, bande par bande, la **réduction la plus forte** (pas la somme) :
  la réduction ne s'emballe jamais et chaque « Réduction max » reste un vrai garde-fou.
- **Égalité de rang** (paramètre Priorité automatisé) : à rang égal, l'instance **créée en premier** passe
  au-dessus. Les changements de hiérarchie se font en fondu (~150 ms).

## 4. Limites connues

- VST3 uniquement : pas de Logic Pro / GarageBand (AU) ni de Pro Tools (AAX).
- Les instances doivent être chargées dans le même processus. Si le DAW isole les plugins (ex. Bitwig en mode
  sandbox, Reaper « processus séparé »), un avertissement s'affiche.
- **Freeze / Flatten / export d'une piste seule** : les autres pistes ne tournent pas, la piste est rendue sans
  leur influence (un avertissement « Export : … » s'affiche).
- L'automation de Priorité / Breath est lue une fois par buffer (précision ≈ 1 buffer).

## 5. Pour les développeurs

Depuis la racine du dépôt :

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDROZ_PLUGINS=breath-one
cmake --build build --target BreathOne_VST3 BreathOne_outil BreathOne_tests_breath
ctest --test-dir build --output-on-failure -R breath-one
```
