# Droz Derive

Responsable : yoy

## But

Pad XY geant de glitch : on se balade entre des zones d'effets qui se fondent (stretch, gate, crush, smear, formant, stutter, pitch/ring, filtre+disto)

## Etat

- v0.1.0 : le plugin JUCE est encore la copie du modele (gain). Le son se cherche dans le prototype HTML.
- 2026-12-09 : prototype 0.1 (`prototype/`). Page jouable publiee en page Claude privee (lien dans la conversation de YoY),
  moteur `prototype/derive-dsp.js`, rendus WAV par `prototype/rendu.js` (node, meme moteur).
- 0.2.0 / 0.2.1 : plugin JUCE (`src/Moteur.h`, traduction du prototype), publie Windows + Linux. 0.2.1 : Gate 3 a 100 %.
- 0.3.0 : quartiers sur mesure (ordre, doubles, suppressions) et potard Fondu. Voir "Decisions et lecons".

## Methode : prototype HTML d'abord

- Le son se regle dans la page (allers-retours rapides), puis on traduit `derive-dsp.js` en C++ classe par classe.
  Le fichier est ecrit pour ca : une classe par effet, aucune allocation dans process, aleatoire seme, memes identifiants
  de reglages que le futur plugin.
- Tester en local : `cd plugins/derive/prototype && python3 -m http.server`, puis http://localhost:8000.
- Le rendu WAV du prototype servira de reference pour comparer le plugin.

## Decisions et lecons

- 2026-12-14 (0.3.0) : quartiers sur mesure et Fondu, demandes par YoY ("du controle dans le plugin"). Ce qui a ete fait :
  la carte (ordre, doubles, suppressions, ajout, Usine) se regle dans la liste ; un potard `fondu` (0 bords nets, 50
  l'ancien fondu, 100 tres large). Choix : carte gardee dans l'etat (`quartiers` = ids separes par des virgules,
  `version_etat` 2), pas automatisable ; un changement passe par un fondu de 4 ms. Reserve fixe de 16 postes et de
  4 Stretch + 4 Stutter, preparee d'avance : rien n'est alloue au changement. Lecon : vider la memoire des Stutter au
  changement coutait 5 ms a 192 kHz (plus qu'un bloc de 512) ; desormais un Stretch/Stutter hors service continue
  d'ecrire le son dans sa memoire et "relance" sans la vider. Le pad est refait a chaque changement (la brique
  commune `PadDerive` prend ses zones a la construction : pas besoin de toucher a `libs/`).
  Verifie : carte d'usine + Fondu 50 % = 0.2.1 au bit pres ; tests communs 0/0 ; pluginval 5 et 10 (sous Xvfb : sans
  ecran, pluginval plante au test de l'editeur, ce n'est pas le plugin) ; `Derive_quartiers` 0 echec.
  Le prototype HTML n'a pas les quartiers : depuis la 0.3.0, le plugin fait foi pour la carte.

- 2026-12-09 : carte polaire. L'angle choisit l'effet (8 zones a 45 degres), la distance au centre dose
  (0 sous 0,06, plein a 0,40). Poids d'une zone = (1 - ecart angulaire / 45 degres)^0,6 : a mi-chemin de deux zones,
  chacune joue a 66 %. Centre neutre au bit pres (verifie).
- 2026-12-09 : Smear et Formant partagent une seule FFT (1024, pas de 256) : une seule latence a annoncer.
- 2026-12-09 : chaque effet a un dosage k, neutre exact a k = 0. Stretch et Stutter : fondu sec/traite par k.
  Pitch : la transposition glisse avec k, l'anneau arrive en k^2. Crush : de 16 bits / frequence de l'hote vers les
  reglages de la zone. Disto : drive et coupure suivent k. Gate : profondeur = k.
- Code repris : IDGems Stretch (StretchEngine, port direct sans les filtres), IDGems Gate, Stutter, PitchShift (mode
  sans latence), Formant (enveloppe etiree), RingMod, CCB Crush (CrushProcessor, sans Wander/Mode/Gate/compensation).
- 2026-12-09, prototype 0.2 : demande de YoY, "un pad XY ultime qui contient tout". Les 16 reglages de zones
  disparaissent : la profondeur (distance au centre) pousse l'effet vers l'extreme, le balayage (angle dans la zone)
  regle son second parametre. Table dans `REGLAGES` de `derive-dsp.js`. Les choix discrets (division, motif) changent
  par crans : on les entend au pas suivant, pas de clic.
- 2026-12-09, prototype 0.3 : visuel qui subit les effets (`derive-visuel.js`), a la demande de YoY. A porter dans
  le plugin comme `droz::ui::Visual`. Il utilise des degrades et des filtres : a proposer en PR `commun:`.
- 2026-12-09, prototype 0.4 : YoY retire Pitch / Ring, Formant et Smear ("marchent pas tres bien"). Abandonnes :
  le code est dans l'historique git (commit 9480626). Plus de FFT, donc plus de latence. A la place : Stretch 2,
  Gate 2, Stutter 2 (meme effet, reglages a l'autre axe ou autre caractere, autres voisins), Filtre seul
  (passe-bas/bande/haut fondus) et Disto seule (douce, asymetrique, repli). Filtre + Disto garde. 10 zones de 36 degres.
  Les doubles partagent la teinte de leur famille.
- 2026-12-09, prototype 0.5 : Delai court a feedback (filtre en peigne), demande de YoY. 11 zones. Frequence 40 Hz a
  2 kHz en tournant, feedback 30 a 97 % en profondeur. Temps lisse en log (15 ms), tanh et coupe-haut dans la boucle,
  droite decalee de 0,6 %. Mesure : 283 Hz demandes, 281 Hz entendus (autocorrelation sur bruit). Place entre Filtre
  (resonances qui se croisent) et Stutter (roulements qui sonnent comme des notes).
- 2026-12-09, prototype 0.5.1 : retour de YoY, "il garde la meme note". Cause : le balayage couvrait tout l'angle de
  la zone, donc les notes extremes tombaient sur ses bords, la ou le dosage est faible. Corrige : le temps parcourt
  toute sa plage entre -50 % et +50 % de la zone (dosage >= 66 %), plage etendue a 0,4 - 60 ms (resonance puis echo),
  lissage du temps passe de 15 a 60 ms pour entendre la note glisser. Lecon : un reglage balaye par l'angle doit
  faire sa course dans le coeur de la zone, pas jusqu'aux bords.
- 2026-12-09 : Stretch 2 juge "moche, trop aigu" par YoY. Grain ramene de 25-500 Hz a 8-140 Hz.
- 2026-12-09, prototype 0.6 : YoY rejette le degrade arc-en-ciel ("bisounours"). Pad noir, une geometrie par zone
  (`peindreFond`, `MOTIFS` dans `derive-visuel.js`), fractale de polygones au centre (`matiere`) : cotes selon la
  zone dominante, torsion selon X, souffle selon le niveau. Plus de teintes de pistes : gris + orange. Ca rapproche
  le pad de la charte Droz (fond sombre, orange seule couleur vive) ; restent hors charte les degrades et filtres
  des effets visuels. Piege rencontre : une boucle "r += p, p *= 0,93" ne finit jamais (la somme converge) : borner p.
- 2026-12-09, prototype 0.7 : YoY entendait le Delai phaser avec le sec. Verifie : la sortie etait "entree + retour"
  (peigne a feedback classique), donc contenait le son direct meme a 100 % wet. Corrige : la boucle recoit
  entree + retour, la sortie n'est que le signal retarde ; wet a 100 % des 17 % de dosage. Verifie au clic : 0 en sortie
  a l'instant du clic, premiere repetition au temps du delai.
- 2026-12-09 : Gate 3, libre (classe `GateLibre`), demande de YoY apres avoir aime la Gate 1. Vitesse en Hz qui glisse
  en 0,4 s, derive par bruit lisse seme, phase continue. Son ouverture est envoyee au visuel (pas devinable cote page).
- 2026-12-09 : Gate 3 trop etroite pour YoY. Vitesse elargie de 1,2-24 Hz a 0,3-90 Hz ; fronts raccourcis aux vitesses hautes (0,15 periode, 3 ms max).
- 2026-12-09, prototype 0.7.3 : clics du Stutter signales par YoY. Mesure (`clics.js`) : 16 clics a point fixe,
  jusqu'a 30x le pas d'un sinus. Trois causes : passage direct -> 1re repetition sans fondu (l'enveloppe repartait de 0),
  relance qui coupait net la boucle, tranche changee au milieu d'une repetition. Corrige : reglages figes a la capture,
  chaque repetition entre en fondu (5 ms) pendant que la precedente continue, relance en fondu croise, relance au moins
  2 tranches. Apres : 0 clic a point fixe partout. Les sauts mesures au Stretch et au Delai venaient du Stutter voisin.
- 2026-12-09 : "trop de saturation, filtre trop resonant passe la moitie" (YoY). Filtre : Q max 8 -> 2,8 et en b^2
  (Q 1 a mi-course). Filtre + Disto : Q 5 -> 2,5, drive 36 -> 22 dB. Disto : 40 -> 26 dB. Limiteur : genou 0,8 -> 0,92.
  Le Filtre ressort maintenant a -6 dB sur la boucle de test : a surveiller.
- 2026-12-09, prototype 0.8 : volumes egalises (demande YoY, "essentiel"). Compensation automatique plutot que gains
  fixes par zone : le niveau change beaucoup avec la profondeur (drive, resonance, gates), un gain fixe ne tient pas.
  Moyenne lente du son d'origine et du son traite, la difference corrige le son traite (+-12 dB). Gates a moitie.
  Avant : -6,3 a +3,1 dB selon la zone ; apres : -1,9 a 0 dB. Le limiteur ne touche que 55 echantillons sur 8 s au Filtre.
  YoY ne veut pas des autres idees proposees (deux doigts, trajets enregistres, instantanes...) : garder tel quel.
  Seule exigence : X et Y automatisables separement dans le DAW (deja le cas : deux parametres).
- 2026-12-10 : decision YoY pour le VST3 : le pad garde exactement le design du prototype (noir, motifs, fractale,
  visuels qui suivent le son). Seul le haut (bandeau, titre, logo Droz) suit la charte. Pour rester dans les regles,
  le pad sera ajoute a droz::ui par une PR `commun:` dont la PR derive dependra.
- 2026-12-10 : nom choisi par YoY : "Derive" (plus "Droz Derive"). Cible renommee Derive (pas encore sorti, donc permis).
- 2026-12-10, plugin 0.2.0 : premier VST3, traduction du prototype 0.8 (`src/Moteur.h`, C++ pur, sans JUCE).
  - Meme son : a point fixe, ecart au prototype 30 a 70 dB sous le signal (Crush et Gate 3 vers -30 dB, ils sont
    chaotiques : un ecart d'arrondi y grandit). Attention en comparant : sur une frontiere de cran (profondeur 0,5
    pile), un arrondi du parametre en float fait changer de cran ; tester a cote (r 0,31 au lieu de 0,30).
  - Travail par sous-blocs de 32 echantillons cales sur le temps absolu (le prototype les calait sur chaque appel) :
    le rendu ne depend plus de la taille des blocs de l'hote. Compensation de volume mesuree echantillon par echantillon.
  - Position de l'hote lue a chaque bloc quand il joue (recale Stutter, Stretch, Gate) ; arret : horloge interne.
  - Maintien / Retour : le retour au centre est anime par la fenetre (comme le prototype). Fenetre fermee : pas de retour.
  - Interface : en-tete et cadres a la charte, pad identique au prototype via `droz::ui::PadDerive` (PR `commun:`).
    Image de travail plafonnee a 640 px : a 2x (Retina) le dessin passait 45 a 65 ms par image (mesure logicielle).
  - Tests communs : 0 echec, 0 alerte. pluginval niveau 5 et 10 : OK (Linux). Charge : 2 a 3 % d'un coeur.
  - Outil : `Derive_apercu` (option `DERIVE_APERCU`) capture la fenetre avec du son et chronometre une image.
- 2026-12-10, 0.2.1 : Gate 3 "pas assez marquee" (YoY). Elle hachait en proportion du dosage : hors du coeur de la
  zone, ou en entrant, les trous n'etaient pas des silences. Maintenant 100 % d'effet des 17 % de dosage, comme le
  Delai (meme courbe smooth01(k*6)). Le visuel s'eteint aussi fort. Prototype et plugin changes ensemble. Clics : 0.
