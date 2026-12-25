# Fiche : Droz Oreille

## Intention

Oreille se pose sur la piste d'un musicien du live (voix, handpan, clavier, guitare, violon, batterie électronique). Elle
écoute sans toucher au son et dit à Cosmogony ce qu'elle entend : énergie, attaques, placement, note, couleur
harmonique, brillance. Cosmogony le montre dans la grille vivante et propose des changements que Zomban valide (0.2).
Pour le live seulement.

## References d'ecoute

- Le musicien lui-même, arrivé par l'aux pré-fader de la MR18 vers l'ASP800 (ou la Discrete 4 seule) : on prend sa
  dynamique et sa couleur, on ne le mixe pas dans Bitwig.
- Détecteurs d'accord et de tonalité des DAW (Bitwig, Ableton « Convert Harmony ») : on prend l'idée du chroma cumulé
  sur quelques mesures, pas la conversion en MIDI.

## Signal

- Entrée audio mono ou stéréo -> sortie identique (le son passe tel quel, latence 0).
- Analyse (fil audio, tampons préparés dans prepareToPlay, aucune allocation) :
  - énergie : RMS lissé 300 ms, en dB, seuil de silence réglable ;
  - attaques : flux d'énergie par bandes (blocs de 256 échantillons), seuil adaptatif, 60 ms minimum entre deux ;
  - placement : écart de chaque attaque à la double-croche la plus proche de l'hôte (quand il joue), moyenne glissante ;
  - note : hauteur monophonique YIN sur le signal ramené vers 24 kHz, 50 Hz à 1,5 kHz, avec sa confiance ;
  - chroma : FFT 4096 toutes les 2048 échantillons, énergie par note (55 Hz à 2 kHz), cumul glissant de ~8 s ;
  - brillance : centre spectral.
- Sortie Boson (20 fois par seconde) : zone commune « écoute » (droz/ecoute.h, DrozBosonEcoute1), une case par
  musicien ; inscription aussi dans les pistes du live (Boson v2, rôle Musicien, nom de la piste de l'hôte).
- Pas de MIDI, pas de sidechain, pas calé au tempo (le placement lit seulement la position de l'hôte).

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| ecoute | Écoute | oui / non | oui | Rien : coupe seulement l'envoi à Cosmogony |
| seuil | Seuil de silence | -70 à -20 dB | -50 dB | Rien : en dessous, le musicien est vu comme silencieux (pas de note, pas d'attaque) |
| jeu | Type de jeu | Auto, Mélodique, Harmonique, Percussif | Auto | Rien : dit à Cosmogony quelles mesures croire (note pour une voix, chroma pour un clavier, attaques pour un handpan) |

L'interface montre : niveau, attaques qui défilent, placement (en avance, en retard), note et sa justesse, les 12
notes du chroma, brillance, état de la liaison avec Cosmogony. En haut à droite : « ? » (à quoi sert Oreille et comment
la régler, aussi touche ?) et engrenage (taille de la fenêtre). Un « i » explique le visuel.

Telecommande : tous les reglages se pilotent aussi depuis TouchOSC, par Cosmogony (`plugins/cosmogony/touchosc/`).

## Cas limites

- Silence en entrée, puis reprise du son : énergie à 0, note et attaques suspendues ; le chroma garde son cumul et
  s'efface lentement (8 s).
- Niveau d'entrée a 0 dBFS, reglages au maximum : le son ressort identique ; l'analyse ne déborde pas.
- Transport arrêté, boucle, saut de position, changement de tempo : le placement n'est mesuré que pendant la lecture ;
  un saut remet sa moyenne à zéro.
- Automation rapide d'un réglage : aucun effet sur le son ; les seuils changent au bloc suivant.
- 44,1 a 192 kHz, blocs de 16 a 2048 échantillons, mono : l'analyse accumule ses propres fenêtres, la décimation suit
  la fréquence (facteur 1 à 8 pour rester vers 24 kHz).

## Qualite attendue

Transparence totale : la sortie est l'entrée, à l'échantillon près. Latence 0. Charge visée : moins de 1 % d'un cœur
à 48 kHz / 512. Pas de non-linéarité, pas de repliement.

## Comment on verifie

- Tests : sortie identique à l'entrée ; sinus 220 Hz -> note La2 ; accord do-mi-sol -> chroma do, mi, sol en tête ;
  clics à la noire -> attaques comptées, placement 0 ; clics en retard de 30 ms -> placement positif ; silence ->
  énergie 0.
- Rendu : une boucle de `boucles/` sèche et « traitée » (identique) ; une capture de l'interface sur un sinus.

## Hors perimetre

Looper audio (Oreille 0.3) ; analyse polyphonique note à note ; tempo détecté (Zomban tient le tempo) ; mix du
musicien dans Bitwig.

## Questions ouvertes

- SUPPOSE (validé par Zomban le 21/12, « tout ok ») : un seul plugin Oreille qui écoute puis bouclera ; une instance par
  musicien ; mix subtil sur l'énergie seulement (±10 %), éteint par défaut, réglé dans Cosmogony ; 4 couches et
  16 mesures pour le looper ; on commence par l'écoute (0.1 et 0.2 d'un coup).
