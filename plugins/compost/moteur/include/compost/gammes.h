#pragma once

#include <cstdint>
#include <optional>
#include <vector>

// Gammes et modes comme ensembles de classes de hauteurs (paliers/PALIER-1.md, module 2).
// Un masque de bits : le bit k dit si la classe k (pas au-dessus de la tonique) est dans la gamme.
// Les modes sont les rotations du masque ; brillance et symetries se calculent. Les modes a
// transpositions limitees en sortent sans cas particulier.
// Le masque ne dit ni l'ordre ni l'orthographe : c'est le role de Mode (savoir.h).
namespace compost
{
using Masque = std::uint64_t;
inline constexpr int periodeMax = 64;

struct Gamme
{
    int periode = 0;
    Masque masque = 0;

    bool operator== (const Gamme&) const = default;

    // Rend rien si une classe sort de [0, periode), si la periode sort de [1, 64] ou si la tonique (0) manque.
    static std::optional<Gamme> depuisClasses (int periode, const std::vector<int>& classes);

    int cardinal() const;
    bool contient (int classe) const;      // classe ramenee dans la periode
    std::vector<int> classes() const;      // croissantes, la tonique en tete

    Gamme transposee (int pas) const;      // meme ensemble, vu depuis la classe "pas" (qui devient 0)
    Gamme mode (int degre) const;          // le degre de ce rang (depuis 0) devient la tonique
    Gamme miroir() const;                  // intervalles lus vers le bas

    int brillance() const;                 // somme des classes : plus haut = degres plus hauts
    int symetrie() const;                  // nombre de transpositions qui rendent le meme ensemble (1 = aucune symetrie)
    int transpositions() const;            // transpositions distinctes : periode / symetrie
    int modesDistincts() const;            // cardinal / symetrie
    int axes() const;                      // nombre d'axes de reflexion
    bool palindrome() const;               // meme suite d'intervalles en montant et en descendant
    std::vector<int> vecteurIntervalles() const; // pour chaque intervalle de 1 a periode / 2, le nombre de paires
};
}
