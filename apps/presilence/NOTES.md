# Droz Pre-Silence

Responsable : yoy. Fiche : `FICHE.md`.

## But

Une petite appli Windows : on glisse des WAV, elle ecrit a cote une copie avec un silence numerique en tete
(200 ms par defaut), et convertit au passage la resolution et la frequence si on le demande. Annexe : pas dans le
Droz Software Center.

Telecharger : Actions > Compilation > le dernier run vert de la branche > Artifacts > `Droz-Pre-Silence-Windows`
(un zip qui contient `DrozPreSilence.exe`, rien a installer). Windows peut afficher un avertissement SmartScreen au
premier lancement (appli non signee) : "Informations complementaires" > "Executer quand meme".

## Etat

- v0.2.0 (22/12/2026, demande de yoy apres essai de la 0.1.0 : "ca marche nickel") : glisser ou Choisir range les
  fichiers dans une liste d'attente (panneau Fichiers, "en attente"), rien n'est ecrit. Bouton **Print** (plein
  orange quand la liste n'est pas vide, ou touche Entree) : ecrit toute la liste avec les reglages du moment.
  Bouton Vider. Fichiers glisses sur l'icone de l'exe : dans la liste aussi. La capture verifie que glisser
  n'ecrit rien et que Print ecrit (`presilence-attente.png` en plus).
- v0.1.0 (21/12/2026, demande de yoy) : silence 0-2000 ms, resolution (original, 16, 24, 32 flottant), frequence
  (original, 44,1, 48, 88,2, 96 kHz, r8brain 6.5), dither TPDF on/off, glisser-deposer ou bouton Choisir,
  plusieurs fichiers a la suite en tache de fond, apercu du debut du fichier ecrit, reglages et taille gardes
  (`%APPDATA%\Droz\DrozPreSilence.settings`). On peut aussi glisser des WAV sur l'icone de l'exe.

## Comment ca marche

| Morceau | Ou | Role |
|---|---|---|
| Moteur | `src/Moteur.cpp` | lecture par blocs (fichiers longs sans tout charger), recopie exacte ou conversion, silence, ecriture |
| Fenetre | `src/Interface.h` | `droz::ui` seulement, file d'attente sur un fil a part |
| Entree | `src/Main.cpp` | la fenetre, `--capture <dossier>` pour les images |
| Essai | `essai/Essai.cpp` | ctest `presilence_essai` ; `presilence_essai --fichier x.wav [frequence] [resolution]` traite un vrai fichier et donne la duree |

Sans conversion, les echantillons sont recopies en entiers alignes a gauche (convention JUCE) : identite bit a bit,
verifiee par l'essai en 16, 24 et 32 bits flottant. Avec conversion : calcul en 64 bits flottants, r8brain
(phase lineaire, retard compense), puis dither TPDF et ecretage compte pour une sortie entiere.

## Verifier

```
cmake -S . -B build -DDROZ_PRESILENCE=ON -DDROZ_PLUGINS=_modele
cmake --build build --target DrozPreSilence presilence_essai
ctest --test-dir build -R presilence --output-on-failure
xvfb-run -a build/apps/presilence/DrozPreSilence_artefacts/Release/DrozPreSilence --capture apercu
```

CI : job "Droz Pre-Silence" (Windows) du workflow Compilation, lance quand `apps/presilence/`, `libs/droz_ui/`,
`CMakeLists.txt` ou `compilation.yml` changent (`tools/droz.py presilence-touche`).

Mesure (Linux, 21/12/2026) : 10 min stereo 96 kHz 24 bits en 0,3 s sans conversion, 2,8 s vers 44,1 kHz 16 bits.

## Decisions et lecons

- 2026-12-21, yoy. Habillage Droz (pas d'exception), dither en interrupteur, silence en champ libre, copie a cote de
  l'original, pas de Software Center.
- 2026-12-21. Le silence reste a zero exact meme avec le dither allume. Sortie 32 bits flottant : ni dither ni
  ecretage (les pics au-dessus de 0 dBFS sont gardes).
- A faire si besoin : decaler les marqueurs (`cue`) et la reference temporelle BWF de la duree du silence. Pour
  l'instant ils sont recopies tels quels.
