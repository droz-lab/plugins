# Police de notation

`Leland.otf` : police SMuFL Leland 0.77 de MuseScore, sous licence SIL Open Font License 1.1 avec le nom de police
reserve "Leland" (texte complet dans `Leland-OFL.txt`). Embarquee telle quelle dans le plugin par
`juce_add_binary_data` (`plugin.cmake`), jamais modifiee ni renommee : c'est ce que la licence demande pour garder
le nom. Elle sert a dessiner la portee du cycle (cles, rondes, alterations) dans `src/Portee.cpp`.

- Provenance : paquet npm `@vexflow-fonts/leland` 1.0.1 (licence `OFL-1.1`), qui reprend le fichier de
  https://github.com/MuseScoreFonts/Leland .
- sha256 : `cacca69cb750d851023d52a8e41d3373904aa82afc7247085f37d4ee6823506c`
- Glyphes utilises (codes SMuFL) : gClef U+E050, fClef U+E062, noteheadWhole U+E0A2, accidentalFlat U+E260,
  accidentalNatural U+E261, accidentalSharp U+E262, accidentalDoubleSharp U+E263, accidentalDoubleFlat U+E264. Leurs
  boites (en interlignes) viennent du `metadata.json` du meme paquet et sont recopiees dans `src/Portee.cpp`.
