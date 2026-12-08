#pragma once

// v0.8 : ecosystemes. Toutes les courbes ouvertes vivent ensemble : un petit systeme inspire de la biologie ou de la
// physique fixe, pour chaque courbe, une energie (son ampleur : 1 = toute la courbe, 0 = elle se retire en bas) et un
// decalage de phase. Tout est une fonction de la position musicale (en tours d'ecosysteme) : meme position = meme
// etat, a l'ecoute comme a l'export, et un saut dans le morceau retombe juste. Sans allocation, sans verrou.

#include <algorithm>
#include <array>
#include <cmath>

namespace courbes::ecosysteme
{
enum Type : int
{
    aucun = 0,
    proiePredateur, // Lotka-Volterra : la proie monte, la predatrice la suit avec du retard, puis tout s'effondre
    ronde,          // May-Leonard (pierre-feuille-ciseaux) : chaque courbe domine a son tour, longtemps
    synchronisation, // Kuramoto : les courbes derivent, se cherchent, jouent a l'unisson, puis se detachent
    nombre
};

inline const char* nom (int type) noexcept
{
    static const char* noms[nombre] = { "Aucun", "Proie-prédateur", "Ronde", "Synchronisation" };
    return noms[std::clamp (type, 0, nombre - 1)];
}

inline const char* aide (int type) noexcept
{
    static const char* aides[nombre] = {
        "Chaque courbe vit sa vie.",
        "Courbes par paires : la proie (1, 3, 5, 7) prend de l'ampleur, la prédatrice (2, 4, 6, 8) grandit en la « mangeant » avec du retard, "
        "puis la proie s'effondre, la prédatrice aussi, et tout repart (équations de Lotka-Volterra).",
        "Chaque courbe ouverte domine à son tour, longtemps, puis cède la place à la suivante (pierre-feuille-ciseaux, May-Leonard).",
        "Les courbes se décalent dans le temps, se cherchent, finissent à l'unisson, puis se détachent (lucioles, oscillateurs de Kuramoto).",
    };
    return aides[std::clamp (type, 0, nombre - 1)];
}

struct Etat
{
    float energie = 1.0f;  // 0..1
    float decalage = 0.0f; // en fraction de cycle de la courbe
};

/** Un tour de Lotka-Volterra (orbite fermee), echantillonne et normalise en 0..1. Calcule une fois. */
struct TableLotkaVolterra
{
    static constexpr int taille = 256;
    std::array<float, taille> proie {}, predatrice {};

    TableLotkaVolterra() noexcept
    {
        // dx = a x - b x y ; dy = d x y - g y, avec a = b = d = g = 1. Depart hors equilibre : x = 3, y = 1.
        const auto derivee = [] (double x, double y, double& dx, double& dy)
        {
            dx = x - x * y;
            dy = x * y - y;
        };
        constexpr double dt = 1.0e-3;
        constexpr int maxPas = 200000;
        static std::array<double, maxPas> xs {}, ys {};
        double x = 3.0, y = 1.0;
        int n = 0;
        bool parti = false;
        for (; n < maxPas; ++n)
        {
            xs[static_cast<size_t> (n)] = x;
            ys[static_cast<size_t> (n)] = y;
            double k1x, k1y, k2x, k2y, k3x, k3y, k4x, k4y;
            derivee (x, y, k1x, k1y);
            derivee (x + 0.5 * dt * k1x, y + 0.5 * dt * k1y, k2x, k2y);
            derivee (x + 0.5 * dt * k2x, y + 0.5 * dt * k2y, k3x, k3y);
            derivee (x + dt * k3x, y + dt * k3y, k4x, k4y);
            const double nx = x + dt / 6.0 * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
            const double ny = y + dt / 6.0 * (k1y + 2.0 * k2y + 2.0 * k3y + k4y);
            // Un tour : y repasse a sa valeur de depart en montant, apres s'en etre eloigne.
            if (std::abs (ny - 1.0) > 0.2)
                parti = true;
            if (parti && y < 1.0 && ny >= 1.0 && nx > 1.0)
            {
                ++n;
                break;
            }
            x = nx;
            y = ny;
        }
        double maxX = 1.0e-9, maxY = 1.0e-9;
        for (int i = 0; i < n; ++i)
        {
            maxX = std::max (maxX, xs[static_cast<size_t> (i)]);
            maxY = std::max (maxY, ys[static_cast<size_t> (i)]);
        }
        for (int k = 0; k < taille; ++k)
        {
            const int i = std::min (n - 1, static_cast<int> (static_cast<double> (k) / taille * n));
            proie[static_cast<size_t> (k)] = static_cast<float> (xs[static_cast<size_t> (i)] / maxX);
            predatrice[static_cast<size_t> (k)] = static_cast<float> (ys[static_cast<size_t> (i)] / maxY);
        }
    }

    static const TableLotkaVolterra& get() noexcept
    {
        static const TableLotkaVolterra t;
        return t;
    }

    static float lire (const std::array<float, taille>& tab, double u) noexcept
    {
        u -= std::floor (u);
        const double pos = u * taille;
        const int i = static_cast<int> (pos) % taille;
        const float f = static_cast<float> (pos - std::floor (pos));
        return tab[static_cast<size_t> (i)] + (tab[static_cast<size_t> ((i + 1) % taille)] - tab[static_cast<size_t> (i)]) * f;
    }
};

inline float lisse (float a, float b, float x) noexcept
{
    const float t = std::clamp ((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

/** Etat de la courbe `t` parmi `nb` courbes ouvertes, a la position `tours` (en tours d'ecosysteme).
    `vie` (0..1) : a quel point l'ecosysteme agit. */
inline Etat etat (int type, double tours, int t, int nb, float vie) noexcept
{
    Etat e;
    vie = std::clamp (vie, 0.0f, 1.0f);
    nb = std::max (1, nb);
    switch (type)
    {
        case proiePredateur:
        {
            const auto& lv = TableLotkaVolterra::get();
            const int paire = t / 2;
            const double u = tours + 0.37 * paire; // chaque paire a son propre moment dans le cycle
            const float brut = (t % 2 == 0) ? TableLotkaVolterra::lire (lv.proie, u) : TableLotkaVolterra::lire (lv.predatrice, u);
            const float energie = 0.08f + 0.92f * brut;
            e.energie = 1.0f - vie * (1.0f - energie);
            break;
        }
        case ronde:
        {
            if (nb < 2)
                break;
            // La place de meneur tourne : chaque courbe tient la tete un long moment, puis passe vite la main.
            double pos = (tours - std::floor (tours)) * nb;
            double d = std::abs (pos - (t + 0.5));
            d = std::min (d, nb - d); // distance circulaire, en places
            const float energie = 0.1f + 0.9f * (1.0f - lisse (0.3f, 0.7f, static_cast<float> (d)));
            e.energie = 1.0f - vie * (1.0f - energie);
            break;
        }
        case synchronisation:
        {
            // Ecart entre les courbes : grand au debut du tour, nul a mi-tour (unisson un moment), puis elles se detachent.
            const double u = tours - std::floor (tours);
            const float ecart = std::pow (static_cast<float> (0.5 + 0.5 * std::cos (2.0 * 3.14159265358979 * u)), 0.6f);
            const float place = nb > 1 ? static_cast<float> (t) / static_cast<float> (nb) : 0.0f;
            e.decalage = vie * ecart * place;
            break;
        }
        default:
            break;
    }
    return e;
}
} // namespace courbes::ecosysteme
