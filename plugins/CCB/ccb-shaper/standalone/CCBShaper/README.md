# CCB Shaper

Shaper de volume rythmique (VST3), synchronisé au tempo, avec un générateur de patterns musicaux.
Module **à part** de la suite CCB : il a son propre build, sa propre CI et son propre téléchargement.
Il reprend seulement le look commun de la suite (`shared/ui`). Cahier des charges : [SPEC.md](SPEC.md).

## Télécharger (lui seul)

- Windows : https://github.com/YoY-coder/CCB/releases/download/shaper-derniere-version/CCB-Shaper-Windows.zip
- Mac : https://github.com/YoY-coder/CCB/releases/download/shaper-derniere-version/CCB-Shaper-macOS.zip

Remplacés automatiquement à chaque envoi qui compile et passe les tests (workflow `.github/workflows/shaper.yml`).
Installation et raccourcis : [LISEZMOI.txt](LISEZMOI.txt).

## En bref

| Zone | Contenu |
|---|---|
| En-tête | STORE, ÉDIT et 8 slots avec miniature de la courbe ; paramètre automatisable « Pattern » (Édition, 1..8) |
| Barre de grille | nombre de pas (1-32), résolution, ×2 / ÷2, binaire / triolet / pointé, snap, décaler, inverser, symétriser, dupliquer, presets |
| Grille | courbe par points, segments courbés, ratchets et verrous par pas, audio en fond, tête de lecture |
| Barre du générateur | style (Pompe, Gate, Pluck, Broken, Stutter, Glitch, Euclide), GÉNÉRER, annuler / rétablir, verrous Rythme / Niveaux / Formes / Ratchets |
| Potards | Mix (100 % = silence total dans les creux), Smooth (anti-clic), Swing, Chaos, Density, Trim (-12 à +24 dB) |
| Tiroir | Trim, Bypass |

## Compiler

```
cmake -S standalone/CCBShaper -B build-shaper -DCMAKE_BUILD_TYPE=Release
cmake --build build-shaper --config Release
ctest --test-dir build-shaper -C Release
```

Le plugin sort dans `build-shaper/CCBShaper_artefacts/Release/VST3/CCB Shaper.vst3`.

## Organisation

```
src/core/     Pattern (modèle, formes), ShaperEngine (audio, synchro, swing, smooth),
              Generator (styles, Chaos, Densité, verrous), FactoryBank (presets),
              PatternStore (zone d'édition + 8 slots, STORE, annuler / rétablir, presse-papiers)
src/ui/       GridView (édition), ShaperScreen (barres), SlotBar, ShaperPanel
tests/        ShaperTests (moteur, générateur, état), ShaperSnapshot (gestes souris, captures)
```

## Plus tard

Ce module servira aussi de LFO assignable dans CCB Rack (2 ou 3 instances, pas seulement le volume).
