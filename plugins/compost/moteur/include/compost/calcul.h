#pragma once

// Calcul reproductible (regle calcul-reproductible).
// Meme recette, meme graine : meme resultat sur toutes les machines. Les quatre operations et la
// racine sont fixees par la norme IEEE 754 ; le logarithme et l'exponentielle des bibliotheques
// mathematiques ne le sont pas, et different d'un systeme a l'autre sur le dernier chiffre. Tout
// calcul qui decide d'une note passe donc par les fonctions ci-dessous, qui n'utilisent que les
// quatre operations, dans un ordre fixe. Le moteur se compile sans fusion multiplication-addition
// (CMakeLists.txt), faute de quoi l'ordre fixe ne suffirait pas.
namespace compost
{
// Logarithme naturel. x <= 0 ou non fini : moins l'infini.
double logarithme (double x);
// Exponentielle. Rend 0 quand le resultat est sous le plus petit double, l'infini au-dessus du plus grand.
double exponentielle (double x);
// Logarithme en base 2 : logarithme (x) / ln 2.
double logarithme2 (double x);

inline constexpr double ln2 = 0.693147180559945309417232121458;
}
