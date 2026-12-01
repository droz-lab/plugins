#include "compost/calcul.h"

#include <cmath>
#include <limits>

// std::frexp, std::ldexp et std::floor sont exacts : ils ne font que lire ou deplacer l'exposant,
// ou arrondir a l'entier. Aucun autre appel a la bibliotheque mathematique ici.
namespace compost
{
namespace
{
// ln 2 coupe en deux (reduction de Cody et Waite) : "haut" a ses 21 derniers bits a zero, donc
// k * haut est exact pour tout k utile, et "bas" porte le reste.
constexpr double ln2Haut = 0x1.62e42fee00000p-1;
constexpr double ln2Bas = 0x1.a39ef35793c76p-33;

// 1 / n! pour n de 0 a 18.
constexpr double inverseFactorielle[] = {
    1.0, 1.0, 1.0 / 2.0, 1.0 / 6.0, 1.0 / 24.0, 1.0 / 120.0, 1.0 / 720.0, 1.0 / 5040.0, 1.0 / 40320.0,
    1.0 / 362880.0, 1.0 / 3628800.0, 1.0 / 39916800.0, 1.0 / 479001600.0, 1.0 / 6227020800.0,
    1.0 / 87178291200.0, 1.0 / 1307674368000.0, 1.0 / 20922789888000.0, 1.0 / 355687428096000.0,
    1.0 / 6402373705728000.0
};
}

double logarithme (double x)
{
    if (! (x > 0.0) || ! std::isfinite (x))
        return -std::numeric_limits<double>::infinity();

    // x = m * 2^e, m ramene dans [racine de 1/2, racine de 2[ pour que z reste petit.
    int e = 0;
    double m = std::frexp (x, &e);
    if (m < 0.70710678118654752440)
    {
        m *= 2.0;
        --e;
    }
    // ln m = 2 atanh z = 2 (z + z^3 / 3 + z^5 / 5 + ...), avec z = (m - 1) / (m + 1), |z| < 0,1716.
    // Treize termes : le suivant pese moins de 2e-20.
    const double z = (m - 1.0) / (m + 1.0);
    const double z2 = z * z;
    double somme = 0.0;
    for (int k = 12; k >= 0; --k)
        somme = somme * z2 + 1.0 / static_cast<double> (2 * k + 1);
    const double exposant = static_cast<double> (e);
    return (2.0 * z * somme + exposant * ln2Bas) + exposant * ln2Haut;
}

double exponentielle (double x)
{
    if (x != x)
        return x;
    if (x > 709.782712893384) // ln du plus grand double
        return std::numeric_limits<double>::infinity();
    if (x < -745.14)
        return 0.0;

    // x = k ln 2 + r, |r| <= ln 2 / 2 ; e^x = 2^k e^r. Serie de Taylor de e^r, dix-neuf termes :
    // le suivant pese moins de 2e-26.
    const double k = std::floor (x / ln2 + 0.5);
    const double r = (x - k * ln2Haut) - k * ln2Bas;
    double somme = inverseFactorielle[18];
    for (int n = 17; n >= 0; --n)
        somme = somme * r + inverseFactorielle[n];
    return std::ldexp (somme, static_cast<int> (k));
}

double logarithme2 (double x)
{
    return logarithme (x) / ln2;
}
}
