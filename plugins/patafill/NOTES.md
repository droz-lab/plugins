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
- 2026-12-08, suite : kit d'usine = 18 one-shots des boucles de yoy ; habillage Patafora ; decoupe et tags revus
  sur des boucles enregistrees.
- 2026-12-08, suite : interface allegee a la demande de yoy. Page Effets pour toute la chaine master ; page Fill
  avec un tableau des sons facon boite a rythmes (une ligne par son, reglages en colonnes), qui remplace le pool
  et le panneau "Son choisi". Plage de hasard = clic droit glisse (ou Alt), en anneau autour du potard.

## Organisation du code

- `src/moteur/` : sans interface, testable.
  - `Generateur` (fill deterministe sans allocation), `Analyse` (attaques, tags), `KitUsine` (liste du kit ; sons synthetises pour les tests).
  - `Lecteur` (48 voix), `Master` + `Dynamique` (chaine), `Rendu` (hors ligne).
- `src/Pool.*` : pool cote interface. Chaque changement publie une photo immuable (`DonneesPool`) sous SpinLock.
  Le fil audio garde l'ancienne photo tant que des voix la lisent ; elles sont liberees sur le fil message.
- `src/ui/` : VuePool (tableau des sons : MiniPotard base + hasard, VueEnveloppe, VueOnde pour les coupes), VueGrille.
  `PluginEditor` : contenu 1400x880 mis a l'echelle (ratio fixe), deux pages (Fill, Effets) et la barre commune.

## Decisions et lecons

- Detection d'attaque : le retour en arriere depuis le pic s'arrete au-dessus de 2,5 x le RMS d'avant, sinon une
  queue de caisse qui precede fait partir la coupe 10 ms trop tot.
- Tags : la fondamentale (FFT 8192) separe kick et tom bas, le centroide seul ne suffit pas.
- Accents ranges avec 9 decimales dans l'etat (3 decimales cassaient l'aller-retour exact du fill).
- Frequences affichees "120 Hz" / "4.0 kHz" (texte du parametre), sinon "20000.00 Hz" deborde du potard.
- Habillage Patafora (`src/ui/Patafora.h`), demande expresse de yoy : meme interface que `droz::ui` (colours, caps,
  body, drawPanel, Knob, Visual...), les vues n'ont pas change. Fond etoile dessine une fois dans une image.
  Federo est plus large que Lexend : libelles raccourcis (Graves / Aigus pour l'EQ, Force pour l'OTT).
- Kit d'usine : tranches des boucles de yoy, choisies sur les caracteristiques (crete, longueur, tag) et le
  spectrogramme, pas a l'oreille. Script d'extraction non garde (une fois) ; origine de chaque son dans kit/LISEZMOI.md.
- Decoupe revue sur ces boucles : elle ratait des coups (caisse sous une cymbale, coups faibles).
  Montee mesuree sur 12 ms dans trois bandes (tout, aigus, graves), seuil sur la mediane locale, niveau pris sur
  les 16 ms apres la detection. Tags : grosse caisse avec clic (graves > 85 %), caisse claire acoustique (corps
  120-300 Hz + claquement), tom court (graves > 60 %).

## A faire / idees

- Ecoute de yoy sur ses propres samples : regler les seuils de tags si besoin.
- Avant 1.0.0 : faire admettre l'exception d'habillage (PR `commun:`), ou faire de Patafora un theme commun.
- Ecoute du kit par yoy : remplacer les tranches qui sonnent mal (le choix n'a pas ete fait a l'oreille).
