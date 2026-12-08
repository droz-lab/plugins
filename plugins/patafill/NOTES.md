# Patafill

Responsable : yoy

## But

Generateur de fills de batterie a partir d'un pool de samples : une note MIDI declenche un fill cale au tempo,
avec chaine master. Detail : `FICHE.md`. Mode d'emploi et choix : `README.md`.

## Etat

- v0.1.0 (2026-12-08) : premiere version complete.
  - Pool (glisser-deposer, tags auto, boucles decoupees, editeur de coupes).
  - Generation (grilles, densite, complexite, ratchets, accents, seed, lock, mutate, historique 50).
  - Grille editable.
  - Reglages par son avec plages aleatoires.
  - Chaine master 8 modules.
  - DRAG en WAV ; presets.
  - Tests communs : 0 echec, 0 alerte. `Patafill_tests` : 0 echec.
  - Mac non compile.

## Organisation du code

- `src/moteur/` : sans interface, testable.
  - `Generateur` (fill deterministe sans allocation), `Analyse` (attaques, tags), `KitUsine` (sons synthetises).
  - `Lecteur` (48 voix), `Master` + `Dynamique` (chaine), `Rendu` (hors ligne).
- `src/Pool.*` : pool cote interface. Chaque changement publie une photo immuable (`DonneesPool`) sous SpinLock.
  Le fil audio garde l'ancienne photo tant que des voix la lisent ; elles sont liberees sur le fil message.
- `src/ui/` : VuePool, VueGrille, PanneauSon. `PluginEditor` : contenu 1400x880 mis a l'echelle (ratio fixe).

## Decisions et lecons

- Detection d'attaque : le retour en arriere depuis le pic s'arrete au-dessus de 2,5 x le RMS d'avant, sinon une
  queue de caisse qui precede fait partir la coupe 10 ms trop tot.
- Tags : la fondamentale (FFT 8192) separe kick et tom bas, le centroide seul ne suffit pas.
- Accents ranges avec 9 decimales dans l'etat (3 decimales cassaient l'aller-retour exact du fill).
- Frequences affichees "120 Hz" / "4.0 kHz" (texte du parametre), sinon "20000.00 Hz" deborde du potard.
- Pataphora (fond etoile, or, spirale) non applique : `droz::ui` obligatoire. A proposer en theme `commun:`.

## A faire / idees

- Ecoute de yoy sur ses propres samples : regler les seuils de tags si besoin.
- Theme Pataphora dans `libs/droz_ui` (PR `commun:`), si l'equipe le veut.
