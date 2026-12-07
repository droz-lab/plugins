# CCB : copie pour le collectif Droz

Copie de trois plugins de la suite CCB (yoy), pour que la team Droz ait acces au code.
Le depot d'origine reste la reference : les changements se font la-bas, puis se recopient ici.

| Dossier | Plugin | Copie depuis | Commit | Date |
|---|---|---|---|---|
| `CCBRack/` | CCB Rack (avec les 3 LFO du Shaper) | branche `claude/sharp-cerf-0wawb0` | `0cb989b` | 2026-12-02 |
| `CCBGranular/` | CCB Granular (instrument) | branche `claude/sleepy-lovelace-vpavou` | `3e3b4f6` | 2026-11-30 |
| `CCBShaper/` | CCB Shaper v0.2 | tag `shaper-derniere-version` | `c892e69` | 2026-12-01 |

## Ce qui differe de l'original

- Chaque dossier est un projet complet et autonome, avec sa propre copie de `shared/` (le code commun CCB).
  Les trois versions de `shared/` ne sont pas identiques : elles viennent de branches differentes et ne se fusionnent pas sans conflit.
- Les autres plugins CCB (Tape, Distortion, Comp, Noise, Delay, Crush, Filter, Reverb) ne sont pas copies.
  Leurs lignes `add_subdirectory(...)` et `ccb_add_snapshot(...)` ont ete retirees des `CMakeLists.txt`.
  Leur traitement reste disponible pour le Rack, il vit dans `shared/`.
- Les workflows GitHub (`.github/`) de CCB ne sont pas copies.

## Hors de la chaine Droz

Pas de `plugin.json` ici : la compilation, les tests et les sorties Droz ignorent ce dossier,
et le Droz Software Center ne le propose pas. Les plugins gardent l'habillage CCB, pas l'habillage Droz.

## Compiler

JUCE 8.0.15 est telecharge automatiquement par CMake.

```bash
cmake -S plugins/CCB/CCBRack -B build-rack -DCMAKE_BUILD_TYPE=Release
cmake --build build-rack --config Release
```

Meme chose avec `plugins/CCB/CCBGranular`, et pour le Shaper avec `plugins/CCB/CCBShaper/standalone/CCBShaper`
(ajouter `-DCCB_SHAPER_TESTS=ON` pour ses tests).
