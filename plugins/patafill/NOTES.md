# Patafill

Responsable : yoy

## But

Generateur de fills de batterie a partir d'un pool de samples : une note MIDI declenche un fill cale au tempo,
avec chaine master. Detail : `FICHE.md`. Mode d'emploi et choix : `README.md`.

Attention : l'EQ, l'OTT et la reverb sont compiles depuis `plugins/CCB/ccb-rack/shared`. Les modifier pour Patafill change
aussi le son de CCB Rack : suivre d'abord la regle en tete de `plugins/CCB/ccb-rack/NOTES.md` (accord de yoy avant de pousser).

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

- 2026-12-08, retours de yoy faits :
  - Break : trois courbes par pas (accents, pitch -12..+12 plus fin autour de 0, tightness = transient shaping
    par coup), un sous-pas par repetition de ratchet, un de par courbe, double-clic = remise a zero ;
    Ctrl+glisser copie un coup ; une lane lachee sur le break pose un coup.
  - Pad XY et Sons max : le break suit en direct (meme seed, tirages par case : les coups d'une densite basse
    restent a densite haute, mesure 100 %).
  - Lanes : fleches = son voisin du meme tag, de = autre son du pool ; volume garde.
  - Generation : Sons max (2..8), mode "Rejouer" et poids 50 % par defaut.
  - Pool : bords et fondus a glisser sur les cartes.
  - Effets : tout allume mais neutre ; gain d'entree ; reverb 0,2-1 s avec largeur et amorti ; clipper
    entree / seuil / genou (ADAA) ; niveaux dans la saturation ; Haas ; modules deplacables (poignee), limiteur
    toujours dernier, ordre garde dans l'etat.
  - Tests : `Patafill_tests` 0 echec (nouveaux : pad imbrique, des, courbes dans l'etat, sons max, clipper,
    Haas, ordre) ; tests communs 0 echec, 0 alerte.

- 2026-12-08, vague 2 des retours de yoy :
  - Kit d'usine a 101 sons (61 nouveaux, samples de yoy) ; snares indus raccourcies (fondu exponentiel) ; pool
    128 sons / 120 s.
  - Moteur : Haas par son et par pas (une voie lue plus tot dans le fichier, sans ligne a retard) ; niveau de
    maintien de l'enveloppe ; un seul coup par pas (generation, mutation, edition) ; options gen_pitch /
    gen_serre / gen_haas ; module Pitch global (frequency shifter Hilbert, pitch shifter a deux lectures, 40 ms),
    ordre des effets sur 64 bits (9 modules, anciens ordres convertis) ; Random (gaussien, largeur = chaos) et Reset.
  - Interface : gestes du break (Ctrl+D, Ctrl en cours de glisser, ratchets au glisser vertical, Alt = velocite),
    tightness affichee a l'envers, courbe Haas en escalier ; cases Courbes ; lanes : Haas, filtre plus etroit,
    maintien, de sans doublon, "+" par categorie ; pool : cases par type, explorateur du kit avec ecoute ; effets :
    module qui suit la souris, Pitch, Chaos / Random / Reset ; onglets Fill / Pool / Effets ; ratio fixe au
    redimensionnement ; logo Droz ; polices : Federo seulement pour grands boutons et titres ; animations
    (confettis, Generate magique, break vivant) avec interrupteur garde dans l'etat.
  - Tests : `Patafill_tests` 0 echec ; tests communs 0 echec, 0 alerte.
  - Poids d'un projet : les sons du kit sont gardes par leur identifiant (quelques octets) ; seul l'audio ajoute
    par l'utilisateur compte : au pire 120 s en FLAC 24 bits stereo, environ 25 a 30 Mo dans le projet.

- 2026-12-09, vague 3 des retours de yoy :
  - Kit (100 sons) : plus de categorie cymbale (valeur gardee, lue comme hat, cachee) ; Hat 1, Perc 2 et Crash
    final deviennent des caisses claires (Snare tight 1 / 2, Snare crash, raccourcie) ; Cymbale = un seul hat
    (Hat tight) ; Hat 2 -10 %, Snare 3 coupee avant le hat, Tom 2 fondu ; Hat live 6 (doublon) retire, ses
    projets prennent Hat live 5. Identifiants gardes. Classement auto retouche (caisse claire courte dont le
    centroide remonte) : 70 / 90.
  - Moteur : cases de type de la page Pool = masque de generation (`types_gen`, garde avec le pool) ; grille
    Mix (binaire) et Mix T (ternaire) ; velocite MIDI ignoree (`velo_sens` garde, sans effet) ; pitch shifter
    retire (`pitch_mode`, `pitch_demi` gardes, sans effet) ; module Tilt (10 modules, pivot 800 Hz comme CCB
    Rack, place apres la reverb ; anciens ordres a 8 et 9 modules convertis) ; Random OTT large ; Generate /
    Mutate locaux (`fusionnerPlage`) ; decoupe sans doublons (empreinte enveloppe + spectre, > 95 %) ; apercu des
    coupes (`coupesPour`) ; export d'un son en WAV (`exporterSon`).
  - Interface : onglets Fill / Pool / FX a gauche (Fill en Cinzel) ; Knee ; courbes en marches, Alt = 0,
    Maj = fin, plus hautes ; break agrandi (lanes de 34 px) ; selection rectangle (Suppr, Ctrl+D/C/V qui
    ecrasent, Echap), Generate / Mutate bleus qui scintillent ; Ctrl+glisser et Ctrl+D ecrasent ; Grille et
    Longueur en menus, arc Velocite retire ; lanes : Suppr retire le son du fill, fleches sans son du fill,
    onde a glisser en WAV ; pool : cartes a glisser en WAV, explorateur avec selection Maj / Ctrl, sensibilite
    en direct ; confettis derriere l'interface, vers les cotes, ceux qui tombent meurent vite ; titre qui pulse ;
    Random avec halo, etincelle et onde de choc.
  - Tests : `Patafill_tests` 0 echec (nouveaux : tilt, Mix / Mix T, masque de types, generation locale,
    doublons de decoupe, ordres a 10 modules) ; tests communs 0 echec, 0 alerte.
- 2026-12-09, vague 4 des retours de yoy :
  - Moteur : `pitch_kit` (pitch de tout le kit a la source, -12..12 demi-tons, pris a chaque coup) remplace le
    frequency shifter (module `hauteur` garde dans l'ordre pour les anciens projets, jamais actif, cache ; ids
    `pitch_on pitch_freq pitch_mix` gardes, sans effet) ; `gate` (allume : note relachee = fill arrete, voix
    eteintes en 5 ms ; notes tenues suivies dans le fil audio) ; `mono` (un coup eteint les voix en cours,
    fondu en cosinus de 3 a 12 ms selon la hauteur du son) ; longueur 4 mesures (maxTics 32 noires, 384 coups,
    256 pas) ; `Lecteur::mettreAJour` : le fill modifie pendant la lecture est entendu tout de suite (evenements
    recalcules, tete de lecture gardee) ; pad XY sur la selection (`regenererEnDirect (debut, fin)`) ; reset
    des courbes ; Fade All (`fondusPourTous`, garde dans le pool) ; tilt et pitch hors de Random.
  - Presets : gestionnaire en haut a droite (< nom > de) ; un preset rappelle tout (pool compris, sons d'usine
    par reference : fichier leger) ; dossier utilisateur Droz/Patafill/Presets ; presets d'usine = fichiers de
    `presets/` compiles (aucun pour l'instant, « Init » toujours en tete) ; nom du preset garde dans le projet.
  - Interface : visite guidee (10 bulles, premiere ouverture, bouton ? ; vue = reglages utilisateur
    `Droz/Patafill/patafill.settings`) ; Fill en gras ; spirale qui pulse avec le titre ; etoiles plus visibles ;
    fleches dorees du pad ; potard Pitch ; Ratchet max et Sons max en menus ; molette de l'EQ x4 ; copies du
    break avec les courbes ; boutons reset des courbes ; pool : gros boutons, Mono, Fade All, solo d'un type
    (Ctrl / Shift / Alt + clic) ; « GENOU » restant de l'ecran du clipper -> KNEE.
  - Tests : `Patafill_tests` 0 echec (nouveaux : 4 mesures, Gate, Mono, edition pendant la lecture, pitch du
    kit) ; tests communs 0 echec, 0 alerte.
- 2026-12-09, vague 5 des retours de yoy :
  - Moteur : accents par repetition de ratchet (`Coup::accentRatchet`, -1 = suit le pas, pour les fills
    d'avant ; `Fill::accentDe` ; etat `accent_r`) ; le de des accents tire aussi ces accents (crescendo,
    decrescendo ou hasard) ; de d'une courbe limite a la selection (`aleaCourbe (k, debut, fin)` : tire tout,
    puis remet les pas et les coups hors plage) ; sons max 1 (parametre 1..8, la plage normalisee change :
    acceptable en 0.x) ; tag `Misc` ajoute en dernier (valeurs des autres tags inchangees), case cochee pour
    les anciens etats (`types_misc` absent) ; le generateur ne voit jamais Misc (`roleMoteur` : perc), tables
    a 7 tags gardees (`nbTagsMoteur`) pour que les mutations restent identiques ; analyse : tonal (platitude
    < 0,02) et tenu (decay > 0,9 s), ou tonal aigu (> 300 Hz) qui dure (decay > 0,6 s) = Misc ; une premiere
    regle a 0,35 s rangeait Snare addi 5 en Misc, resserree.
  - Lanes : fleches et de ne tirent que les sons tirables (`sonTirable` : type coche, non exclu, poids > 0) ;
    le « Au hasard » du + aussi.
  - Presets : 11 presets d'usine de yoy (Drum Fill x9, Top Drum : Hat loop 2t, Perc Loop : Perc Loop 1m),
    dans `presets/<categorie>/` ; cmake ecrit `index_presets.txt` (dossier/fichier) compile avec eux ; menu
    en sous-menus (usine par categorie, puis les dossiers de l'utilisateur, recursifs, vides compris) ;
    « Nouveau dossier… » ; disquette (ecrase le preset de l'utilisateur, sinon Enregistrer sous) ;
    `fichierPreset` garde dans l'etat du projet, jamais dans un preset (le depot est public : pas de chemin
    perso dans un fichier partage) ; precedent / suivant compare le fichier, plus le nom.
  - Interface : ? et disquette dans l'en-tete, a droite du de ; explorateur du kit sans colonne Misc.
  - Piege Windows : un `PluginProcessor` pese plusieurs centaines de Ko (4 fills, lecteur) ; six sur la pile des
    tests (fonctions inlinees dans main) depassaient le 1 Mo de pile de Windows (SegFault seulement la-bas). Les
    tests les creent sur le tas ; verifie en local avec `ulimit -s 1024`.
  - Pieges : sous Linux, `PropertiesFile` range `Droz/Patafill/patafill.settings` dans `~/Droz/...`, pas dans
    `~/.config` (captures : la visite s'affichait). La capture du menu des presets ne marche pas hors ecran.
  - Tests : `Patafill_tests` 0 echec (nouveaux : accents des ratchets, Misc, sons max 1, de sur selection,
    presets d'usine) ; tests communs 0 echec, 0 alerte. Rendus : chaque preset d'usine, ratchets avec et sans
    decrescendo.
- 2026-12-15 : yoy declare Patafill termine. Sortie dans `main` en 0.1.0, il quitte les chantiers du Droz Software Center.

## Organisation du code

- `src/moteur/` : sans interface, testable.
  - `Generateur` (fill deterministe sans allocation), `Analyse` (attaques, tags), `KitUsine` (liste du kit ; sons synthetises pour les tests).
  - `Lecteur` (48 voix), `Master` + `Dynamique` (chaine), `Rendu` (hors ligne).
- `src/Pool.*` : pool cote interface. Chaque changement publie une photo immuable (`DonneesPool`) sous SpinLock.
  Le fil audio garde l'ancienne photo tant que des voix la lisent ; elles sont liberees sur le fil message.
- `src/ui/` : `VuePool` (cartes du pool, VueOnde pour les coupes), `VueBreak` (break en forme d'onde, rendu dans un
  fil a part, edition a la souris), `VueLanes` (sons du fill), `Controles` (MiniPotard, VueEnveloppe, FiltreMini),
  `Widgets` (Arc, Rail, PadXY, Segments), `Ecrans` (ecrans des modules, portes du RackScreen du CCB Rack),
  `Animations` (confettis, Generate magique ; calque par-dessus la fenetre, ne prend pas la souris).
  `PluginEditor` : contenu 1400x880 mis a l'echelle (ratio fixe), trois pages et la barre commune.

## Decisions et lecons

- Detection d'attaque : le retour en arriere depuis le pic s'arrete au-dessus de 2,5 x le RMS d'avant, sinon une
  queue de caisse qui precede fait partir la coupe 10 ms trop tot.
- Tags : la fondamentale (FFT 8192) separe kick et tom bas, le centroide seul ne suffit pas.
- Accents ranges avec 9 decimales dans l'etat (3 decimales cassaient l'aller-retour exact du fill).
- Frequences affichees "120 Hz" / "4.0 kHz" (texte du parametre), sinon "20000.00 Hz" deborde du potard.
- Habillage Patafora (`src/ui/Patafora.h`), demande expresse de yoy : meme interface que `droz::ui` (colours, caps,
  body, drawPanel, Knob, Visual...), les vues n'ont pas change. Fond etoile dessine une fois dans une image.
  Vague 2 : caps() et body() passent aux polices de la charte (Lexend Exa a 86 %, Hanken Grotesk) ; grand() =
  Federo, seulement pour les boutons de 24 px et plus, les titres de panneaux et de modules (propriete "titre").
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

- Kit d'usine : basses plus tard, a decider. (Bibliotheque perso abandonnee, decision yoy.) Explorateur fait (vague 2).
- Ecoute de yoy : module Pitch (frequency shifter / pitch shifter), Random des effets (regles a ajuster a l'oreille).
- Taille de fenetre : ratio fixe au redimensionnement, mais une taille sauvee hors ratio est rendue telle quelle
  (test commun) ; bandes possibles jusqu'au premier redimensionnement.

- Ecoute de yoy : cout du rendu du break en fond sur un gros projet (rendu complet a chaque reglage, apres 100 ms).
- Ecoute de yoy sur ses propres samples : regler les seuils de tags si besoin.
- Avant 1.0.0 : faire admettre l'exception d'habillage (PR `commun:`), ou faire de Patafora un theme commun.
- Ecoute du kit par yoy : remplacer les tranches qui sonnent mal (le choix n'a pas ete fait a l'oreille).
