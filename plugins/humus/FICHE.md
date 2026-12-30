# Fiche : Humus

<!--
La fiche se remplit AVANT le code et fait foi : si le plugin change, la fiche change dans la meme PR.
Regles et exemples : docs/METHODE.md. Le controle Verdict refuse une fiche absente ou incomplete.
Une ligne "A REMPLIR" encore presente = fiche incomplete. Ce que l'assistant a du supposer se note "SUPPOSE : ...".
-->

## Intention

Un synthé qui tient chaque rôle de Compost (basse, accords, arpège, mélodie, nappe, contrechant, FX, plus tard
batterie), aussi complet que les grands mais léger, et dont chaque réglage porte un nom qui dit ce qu'on va entendre.
Pour composer et jouer en live, par quelqu'un qui ne connaît pas le vocabulaire du sound design. Cette version 0.1.0
n'en est que le squelette : huit voix, une dent de scie, un volume. Elle sert à poser l'instrument dans la chaîne.

Plan complet, décisions de Fx et paliers 0 à 8 : `NOTES.md`.

## References d'ecoute

- Hive (u-he) : on prend la légèreté, un son large pour peu de calcul. On ne prend pas sa façade en jargon.
- Serum 2 et Vital : on prend l'ampleur (plusieurs moteurs, deux filtres, modulation glissée avec retour visuel).
  On ne prend pas le patch vide comme seul départ ni le nombre de réglages visibles à la fois.
- Plaits (Mutable Instruments) : on prend le principe du macro-oscillateur, des moteurs différents derrière les mêmes
  réglages. On ne prend pas ses trois noms abstraits.
- Acid V (Arturia) : la cible du palier 1 pour le filtre qui sature, le glissé et l'accent.
- Esthétiques visées par Fx : acid / 303, tekno (mentalcore, acidcore, pumping tribe), psytrance, trance, funk,
  disco, synthwave.

## Signal

- Entrée : notes MIDI (note on, note off, CC 120 et 123). Pas d'entrée audio.
- Huit voix. Chaque voix : une dent de scie à bande limitée (PolyBLEP), enveloppe attaque 2 ms, relâchement 60 ms,
  niveau selon la vélocité. Une voix au repos repart de la phase zéro : chaque note a la même attaque.
- Attribution : la même note rejouée reprend sa voix, même pendant son relâchement ; sinon une voix libre ; sinon la plus ancienne en relâchement,
  puis la plus ancienne.
- Somme des voix -> volume lissé (20 ms) -> écrêtage de sécurité à 0 dBFS -> sortie.
- Sortie mono copiée sur les deux canaux (la stéréo arrive avec les couches). Sortie mono ou stéréo acceptée.
- Les notes partent à l'échantillon près, quelle que soit la taille du bloc. Latence nulle. Pas de lien au tempo.

## Reglages en facade

| id | Nom | Plage | Defaut | Ce qu'on entend en le tournant |
|---|---|---|---|---|
| volume | Volume | -60 à 0 dB | -6 dB | Le niveau de sortie. Tout en bas : silence. |

## Cas limites

- Aucune note : silence exact. Après la dernière note relâchée : silence exact au bout de 60 ms.
- Huit notes tenues à vélocité maximale, volume à 0 dB : reste sous 0 dBFS (0,11 par voix), l'écrêtage ne sert que
  de filet.
- Neuvième note : elle prend la voix la plus ancienne. Une voix reprise pendant qu'elle sonne (vol de voix, ou note
  rejouée sans note off) change de niveau et de hauteur d'un coup, sans nouvelle attaque : un petit clic est possible
  (connu, réglé au palier 1 avec un fondu).
- Transport arrêté, boucle, saut de position, changement de tempo : sans effet, le plugin ne lit pas la position de
  l'hôte. Une note tenue quand l'hôte s'arrête sonne jusqu'à son note off, ou jusqu'à un CC 123 ou 120.
- Automation rapide du volume : lissée sur 20 ms, pas de clic.
- 44,1 à 192 kHz, blocs de 16 à 2048, mono : même son. Le pas de phase est borné à 0,45 : une note très aiguë à basse
  fréquence d'échantillonnage est ramenée sous la moitié de celle-ci.

## Qualite attendue

- Repliement : la dent de scie est corrigée par PolyBLEP. Un repliement léger reste audible dans le suraigu
  (au-dessus de do 7 à 44,1 kHz). Suffisant pour un squelette, à remesurer au palier 1 face à Hive.
- Charge : négligeable, très en dessous du seuil d'alerte de 25 % d'un cœur. Cible du projet : huit instances d'un Set
  Compost sans craquement sur un portable modeste.
- Latence nulle. Rendu déterministe.

## Comment on verifie

- Tests communs et pluginval (Verdict).
- Rendu : `Humus_outil rendu - out.wav --notes 33,45,57 --duree 4`. On doit entendre trois dents de scie franches,
  une attaque nette sans clic, une fin sans bruit de fond.
- Pas encore d'écoute dans Live à ce palier : il n'y a rien à juger musicalement avant le palier 1.

## Hors perimetre

Tout le reste du plan, dans l'ordre des paliers : filtres, saturation, unisson, glissé et accent (1), wavetable, FM et
couches (2), modulation glissée (3), effets (4), façade à thème et presets (5), atelier complet (6), autres rôles,
samples et batterie (7), moteur embarqué dans Compost (8). Pas de pitch bend, pas de pédale, pas de MPE pour
l'instant. L'habillage est celui du modèle : la façade à thème vient au palier 5, après une maquette.

## Questions ouvertes

- SUPPOSE : « Humus » est un nom de travail. Le nom affiché peut changer plus tard ; le dossier, la cible et le code
  (`Hum1`) restent.
- SUPPOSE : huit voix suffisent pour tous les rôles au départ ; la polyphonie par rôle se règle au palier 2.
- SUPPOSE : le volume ne dépasse pas 0 dB. Il deviendra la macro Volume (CC 7) que Compost pilote.
