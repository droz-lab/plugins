# Images de Compost

L'imaginaire de Compost est l'etape d'avant la plante : le sol, les spores, les graines (Fx, 31/12/2026). Rien n'est dessine ni
genere : trois planches gravees du domaine public, detourees puis mises en gris. Les couleurs viennent de `droz::ui`
(`src/Sol.cpp`), une par voix.

| Fichier | Quoi | Source |
| --- | --- | --- |
| `asque.png`, `spores.png` | Une gaine de champignon et ses huit spores, une par voix | L.-R. Tulasne et C. Tulasne, Selecta fungorum carpologia, tome 2, Paris, 1863, planche II, figure 26. Biodiversity Heritage Library, scan `mobot31753000797784`, page 0344 |
| `sol.jpg` | Une coupe de sol | P. E. Muller, Studien uber die naturlichen Humusformen, Berlin, 1887, planche III, figure 6. Scan `studienberdien00mluoft`, page 0339 |
| `graines.png` | Huit graines, une devant chaque nom de voix | C. F. von Gaertner, Supplementum carpologiae, Leipzig, 1805-1807, planche 204. Scan `mobot31753000734712`, page 0284 |

Auteurs morts depuis plus de 70 ans, planches publiees avant 1890 : domaine public.

Refaire : `source/images.py` detoure les planches, `source/asque_seul.py` efface les gaines voisines, `source/sol.py` monte la
coupe, `source/fabrique.py` ecrit les quatre fichiers et efface les spores de la gaine aux trois quarts. L'ordre des spores et des graines est celui des rangees, de haut en bas
(`Cycle::ordre`).
