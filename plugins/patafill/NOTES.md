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
- 2026-12-08, refonte graphique (demande yoy) : trois pages Pool / Fill / Effets. Break en forme d'onde rendue
  (fil a part, chaine master comprise) et editable a la souris (deplacer, intervertir, ratchets Shift/Ctrl+clic).
  Lanes = sons du fill seulement, 8 au plus (le generateur se limite a 8 sons). Par son : filtre graphique
  coupe-bas / coupe-haut, plus de transient shaper ni d'enveloppe de pitch. Effets en ecrans facon CCB Rack
  (comp, EQ avec spectre, OTT, sat, reverb, clipper soft/hard, limiteur en vue-metre, fader de sortie). Mix retire.
  Tests communs : 0 echec, 0 alerte ; `Patafill_tests` : 0 echec.

- 2026-12-08, suite : kit d'usine a 40 sons : 6 one-shots enregistres par yoy (3 toms, kick, snare, hat),
  6 snares industrielles faites par yoy, 10 glitchs tires de ses glitch fills. Nouveau tag Glitch : choisi a la main, entre dans
  le kit d'un fill avec une probabilite egale a la complexite, poids 0,6 x complexite^2 (hors temps forts).

## Organisation du code

- `src/moteur/` : sans interface, testable.
  - `Generateur` (fill deterministe sans allocation), `Analyse` (attaques, tags), `KitUsine` (liste du kit ; sons synthetises pour les tests).
  - `Lecteur` (48 voix), `Master` + `Dynamique` (chaine), `Rendu` (hors ligne).
- `src/Pool.*` : pool cote interface. Chaque changement publie une photo immuable (`DonneesPool`) sous SpinLock.
  Le fil audio garde l'ancienne photo tant que des voix la lisent ; elles sont liberees sur le fil message.
- `src/ui/` : `VuePool` (cartes du pool, VueOnde pour les coupes), `VueBreak` (break en forme d'onde, rendu dans un
  fil a part, edition a la souris), `VueLanes` (sons du fill), `Controles` (MiniPotard, VueEnveloppe, FiltreMini),
  `Widgets` (Arc, Rail, PadXY, Segments), `Ecrans` (ecrans des modules, portes du RackScreen du CCB Rack).
  `PluginEditor` : contenu 1400x880 mis a l'echelle (ratio fixe), trois pages et la barre commune.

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
- Anciens etats : filtre multimode converti (passe-bas -> coupe-haut, passe-haut -> coupe-bas, passe-bande ->
  les deux a une octave de part et d'autre).
- Spectre de l'EQ : `ccb::ScopeTap` (FIFO sans verrou) rempli dans le fil audio, `RackSpectrum` du CCB.

## A faire / idees

- Retours de yoy du 2026-12-08, a faire (fiche d'abord) :
  - Break : Ctrl + glisser = copier ; pad XY qui agit tout de suite (un fill plein prepare une fois, la densite
    choisit les coups entendus, la complexite leur ordre) ; lane de pitch par pas (-12..+12, fine autour de 0,
    un pas par ratchet) ; lane de tightness par pas (transient shaping par coup, plate a 0 par defaut, un pas
    par ratchet) ; un de pour chaque courbe (accents, pitch, tightness).
  - Lanes : fleches gauche / droite = autre son du meme tag ; de = autre son au hasard dans le pool ; glisser une
    lane dans le break pour poser le son. Volume par son garde (decide yoy).
  - Generation : reglage du nombre de sons max ; mode par defaut "rejouer le fill courant" ; poids par defaut 50 %.
  - Pool : bords (debut / fin) et fondus d'entree / sortie a glisser sur la carte.
  - Effets : tout allume par defaut mais neutre (reverb mix 0, sat drive 0 mix 50 %, comp ratio 1, OTT amount 0) ;
    gain d'entree ; reverb 1 s max + largeur, amortissement ; clipper = drive (entree) + seuil + knee (plus de
    SOFT / HARD) ; niveau dans l'ecran de la saturation ; module Haas (retard G ou D en ms) ; modules deplacables
    (ordre actuel par defaut).
  - Kit d'usine : navigateur par categories (Kick, Snare, Tom, Perc, Little Perc...) ; sons d'usine ranges par
    nom dans l'etat (hors des 60 s). Basses : plus tard, a decider.

- Ecoute de yoy : cout du rendu du break en fond sur un gros projet (rendu complet a chaque reglage, apres 100 ms).
- Ecoute de yoy sur ses propres samples : regler les seuils de tags si besoin.
- Avant 1.0.0 : faire admettre l'exception d'habillage (PR `commun:`), ou faire de Patafora un theme commun.
- Ecoute du kit par yoy : remplacer les tranches qui sonnent mal (le choix n'a pas ete fait a l'oreille).
