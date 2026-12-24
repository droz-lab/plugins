# Droz Drum Machine

Responsable : zomban

## But

La boite a rythme du live : 16 pistes de synthese (kick, snare, hats, cymbales, percussions) rangees en groupes, jouees par le Drum Sequencer ou par des pads, avec des kits mixes et prets a jouer. Signe Zomban & Opus.

## Etat

- v0.1.0 (24/12/2026) : premiere version. Moteur, 149 sons d'usine, 26 kits, quatre pages (Kit, Son, Mix, Bibliotheque), sorties separees, etat, presets dans la bibliotheque commune.
- Pas encore la, et l'interface ne le montre pas : de, sons proches, carte, moteur de snare de YoY (0.2, attend sa PR 258) ; effets par groupe, memoires Cosmogony (0.3).

## Ou est quoi

- `src/moteur/` : sans JUCE d'interface. `Voix` (synthese d'un coup), `Usine` (sons et kits), `Moteur` (pistes, notes, macros du kit, sorties), `Espace.h` (delai, reverb).
- `src/Modele` : ce qui n'est pas un parametre (son, groupe, couches, courbes, sample) et son XML. `PluginProcessor::modifier(f)` change le modele et previent l'interface par `revision`.
- `src/ui/` : une classe par page, `Outils.h` pour le commun.
- `DrozDrumMachine_tests` : sans argument, les tests ; `rendus <dossier> [kit]` ecrit un WAV par kit et mesure l'equilibre ; `captures <dossier> [kit]` ecrit une image de chaque page.

## Reperes de reglage (mesures d'un pack de 1 153 coups, medianes)

- Kick : 212 ms utiles, 355 Hz a l'attaque, 101 a 30 ms, 57 a 80 ms, queue vers 46 Hz, stable a 94 ms, mono. Lourd : 527 ms. Trap : 612 ms.
- Snare : corps 312 Hz, 251 ms, centroide 1850 Hz. Clap : 158 ms, centroide 2400 Hz.
- Hats : 51 ms, centroide 8300 Hz, tres larges. Shaker : 375 ms, attaque 13 ms. Crash : 3,3 s, centroide 4650 Hz.
- Kits d'usine : -13 a -20 LUFS, crete sous -0,2 dB, 1,5 a 3,6 % d'un coeur.

## Decisions et lecons

- 24/12 Zomban : 16 pistes au plus, groupes variables (clap dans Snare, shaker dans Hats, crash dans Cymbales) ; macros propres a chaque son ; fantomes lies a leur son d'origine ; seule la queue du kick suit la tonalite.
- Modele pistes / sons / groupes commun avec le Drum Sequencer : `droz/kit.h`.
- Les six macros d'un son sont lues a chaque coup, pas en continu : un coup qui sonne ne bouge pas, et rien a lisser.
- Etat : ne jamais donner la meme cle XML a une couche et a son type (`click` et `type_click`) : le decalage du click se perdait au rechargement.
- Aucun sample dans le depot. Un sample ajoute reste sur le disque : le projet garde son chemin.
- Relecture du 24/12 par un second agent : douze points, tous corriges. A retenir : les attaches de parametres se declarent APRES les potards ; un `nan` dans un projet passe a travers `jlimit` et reste dans un lisseur ; un menu JUCE ne reprend pas l'habillage tout seul (`setLookAndFeel` avant `showMenuAsync`).
- Le delai ne vide pas son tampon en s'endormant : il retient combien d'echantillons comptent depuis le reveil.
