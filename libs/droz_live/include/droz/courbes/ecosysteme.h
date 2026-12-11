#pragma once

// v0.8 : ecosystemes. Toutes les courbes ouvertes vivent ensemble : un petit systeme inspire de la biologie ou de la
// physique fixe, pour chaque courbe, une energie (son ampleur : 1 = toute la courbe, 0 = elle se retire en bas) et un
// decalage de phase. Tout est une fonction de la position musicale (en tours d'ecosysteme) : meme position = meme
// etat, a l'ecoute comme a l'export, et un saut dans le morceau retombe juste. Sans allocation, sans verrou.

#include <algorithm>
#include <array>
#include <cmath>

namespace droz::courbes::ecosysteme
{
enum Type : int
{
    aucun = 0,
    proiePredateur, // Lotka-Volterra : la proie monte, la predatrice la suit avec du retard, puis tout s'effondre
    ronde,          // May-Leonard (pierre-feuille-ciseaux) : chaque courbe domine a son tour, longtemps
    synchronisation, // Kuramoto : les courbes derivent, se cherchent, jouent a l'unisson, puis se detachent
    nuee,           // v1 : Reynolds (boids) : un mouvement d'ensemble, chacune avec ses petits ecarts
    chaosDoux,      // v1 : Lorenz : imprevisible mais coherent, jamais la meme boucle
    ressort,        // v1 : Hooke, Huygens : la courbe 1 saute, les autres suivent avec retard et rebond
    contagion,      // v1 : Kermack et McKendrick (SIR) : un sursaut passe de courbe en courbe en s'attenuant
    tension,        // v1 : Thom : la tension monte sur tout le tour, puis lache d'un coup
    nombre
};

inline const char* nom (int type) noexcept
{
    static const char* noms[nombre] = { "Aucun", "Proie-prédateur", "Ronde", "Synchronisation",
                                        "Nuée", "Chaos doux", "Ressort", "Contagion", "Tension" };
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
        "Mouvement de masse : toutes les courbes vont dans le même sens, chacune avec ses petits écarts (étourneaux, boids de Reynolds).",
        "Imprévisible mais cohérent : jamais deux fois la même chose, toujours la même forme (météo, attracteur de Lorenz).",
        "La courbe 1 saute, les autres encaissent avec un retard, rebondissent et se posent (ressorts, Hooke et Huygens).",
        "Un sursaut de la courbe 1 contamine les autres une à une, de plus en plus faible, puis tout se calme (modèle SIR).",
        "La tension monte sur tout le tour, amplitude et densité ensemble, puis tout lâche d'un coup (catastrophes de Thom).",
    };
    return aides[std::clamp (type, 0, nombre - 1)];
}

/** Fiche de terrain : inspire par, imite, signal, specimens, usage (une ligne chacun, separees par \\n). */
inline const char* fiche (int type) noexcept
{
    static const char* fiches[nombre] = {
        "Aucun écosystème : chaque courbe vit sa vie.",
        "// inspiré par : Alfred Lotka (1925) et Vito Volterra (1926)\n// imite : lièvres et lynx. Les proies pullulent, les prédateurs suivent, les proies s'effondrent. Boucle.\n"
        "// signal : deux vagues en quinconce, l'une monte quand l'autre plonge. Courbes 1, 3, 5, 7 = proies ; 2, 4, 6, 8 = prédatrices.\n// spécimens : les prédatrices traquent les proies.\n// usage : proie sur le cutoff, prédatrice sur la résonance.",
        "// inspiré par : Robert May et Warren Leonard (1975)\n// imite : pierre-feuille-ciseaux à l'échelle d'un écosystème. Personne ne gagne durablement.\n"
        "// signal : une courbe prend le lead, le tient, le perd. Rotation lente.\n// spécimens : orbite circulaire, le dominant au centre.\n// usage : 3 ou 4 courbes, cycle long, pour des sections qui se relaient.",
        "// inspiré par : Yoshiki Kuramoto (1975), d'après Arthur Winfree (1967)\n// imite : les lucioles d'Asie, chaos lumineux puis flash collectif.\n"
        "// signal : phases décalées qui se verrouillent, puis décrochent.\n// spécimens : clignotement en désordre, puis pulsation commune.\n// usage : gates sur plusieurs sons, un groove qui se resserre.",
        "// inspiré par : Craig Reynolds, « boids » (1987)\n// imite : les étourneaux. Règles locales, forme globale.\n"
        "// signal : mouvement de masse, micro-écarts individuels.\n// spécimens : essaim, frôlements.\n// usage : panoramique, filtre, volume en bloc.",
        "// inspiré par : Edward Lorenz (1963), l'effet papillon\n// imite : la météo. Jamais deux fois pareil, toujours la même forme.\n"
        "// signal : imprévisible mais cohérent, zéro boucle exacte.\n// spécimens : spirale en huit qui ne se referme jamais.\n// usage : nappes et textures longues, anti-répétition.",
        "// inspiré par : Robert Hooke (1676) et Christiaan Huygens (1665)\n// imite : des masses reliées par des ressorts. Une bouge, tout le réseau réagit.\n"
        "// signal : la courbe 1 saute, les voisines encaissent, rebondissent, se posent.\n// spécimens : reliés par un fil élastique.\n// usage : courbe 1 dessinée à la main, le reste suit avec du rebond.",
        "// inspiré par : William Kermack et Anderson McKendrick, modèle SIR (1927)\n// imite : rumeur, virus. Propagation de proche en proche, puis extinction.\n"
        "// signal : un spasme de la courbe 1 contamine les autres en s'atténuant.\n// spécimens : une lueur saute de spécimen en spécimen.\n// usage : breaks, transitions, un geste qui traverse le morceau.",
        "// inspiré par : René Thom, théorie des catastrophes (1972)\n// imite : un arc bandé lentement, puis relâché.\n"
        "// signal : amplitude et densité montent sur tout le cycle. Release brutal.\n// spécimens : agitation croissante, puis immobilité.\n// usage : build-up avant un drop, Cycle = longueur de la montée.",
    };
    return fiches[std::clamp (type, 0, nombre - 1)];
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
        if (! std::isfinite (u))
            u = 0.0; // garde-fou : jamais d'index hors du tableau
        u -= std::floor (u);
        const double pos = u * taille;
        const int i = static_cast<int> (pos) % taille;
        const float f = static_cast<float> (pos - std::floor (pos));
        return tab[static_cast<size_t> (i)] + (tab[static_cast<size_t> ((i + 1) % taille)] - tab[static_cast<size_t> (i)]) * f;
    }
};

/** Attracteur de Lorenz echantillonne sur 64 tours (x, y, z normalises en 0..1). Calcule une fois. */
struct TableLorenz
{
    static constexpr int taille = 4096, tours = 64;
    std::array<float, taille> x {}, y {}, z {};

    TableLorenz() noexcept
    {
        constexpr double s = 10.0, r = 28.0, b = 8.0 / 3.0, dt = 0.002;
        constexpr int sousPas = 20; // 4096 x 20 x 0,002 = 164 unites de temps : environ 2,5 tours de l'attracteur par tour
        double px = 1.0, py = 1.0, pz = 1.0;
        const auto d = [&] (double a, double bb, double c, double& da, double& db, double& dc)
        {
            da = s * (bb - a);
            db = a * (r - c) - bb;
            dc = a * bb - b * c;
        };
        for (int i = 0; i < 4000; ++i) // on laisse tomber le transitoire
        {
            double ax, ay, az;
            d (px, py, pz, ax, ay, az);
            px += dt * ax; py += dt * ay; pz += dt * az;
        }
        for (int k = 0; k < taille; ++k)
        {
            for (int i = 0; i < sousPas; ++i)
            {
                double k1x, k1y, k1z, k2x, k2y, k2z, k3x, k3y, k3z, k4x, k4y, k4z;
                d (px, py, pz, k1x, k1y, k1z);
                d (px + 0.5 * dt * k1x, py + 0.5 * dt * k1y, pz + 0.5 * dt * k1z, k2x, k2y, k2z);
                d (px + 0.5 * dt * k2x, py + 0.5 * dt * k2y, pz + 0.5 * dt * k2z, k3x, k3y, k3z);
                d (px + dt * k3x, py + dt * k3y, pz + dt * k3z, k4x, k4y, k4z);
                px += dt / 6.0 * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
                py += dt / 6.0 * (k1y + 2.0 * k2y + 2.0 * k3y + k4y);
                pz += dt / 6.0 * (k1z + 2.0 * k2z + 2.0 * k3z + k4z);
            }
            x[static_cast<size_t> (k)] = static_cast<float> (std::clamp ((px + 20.0) / 40.0, 0.0, 1.0));
            y[static_cast<size_t> (k)] = static_cast<float> (std::clamp ((py + 27.0) / 54.0, 0.0, 1.0));
            z[static_cast<size_t> (k)] = static_cast<float> (std::clamp ((pz - 5.0) / 45.0, 0.0, 1.0));
        }
    }

    static const TableLorenz& get() noexcept
    {
        static const TableLorenz t;
        return t;
    }

    /** Lecture a la position `t` en tours (boucle tous les 64 tours, sans saut audible : lissage aux bords). */
    static float lire (const std::array<float, taille>& tab, double t) noexcept
    {
        double u = t / tours;
        if (! std::isfinite (u))
            u = 0.0; // garde-fou : jamais d'index hors du tableau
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
    constexpr double pi = 3.14159265358979323846;
    Etat e;
    if (! std::isfinite (tours) || ! std::isfinite (vie))
        return e; // garde-fou : position illisible, l'ecosysteme ne fait rien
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
        case nuee:
        {
            // Un meme souffle pour toutes, plus un petit ecart propre a chacune.
            const double u = tours;
            const double groupe = 0.55 + 0.4 * std::sin (2.0 * pi * u);
            const double ecart = 0.12 * std::sin (2.0 * pi * (3.0 * u + 0.23 * t)) + 0.06 * std::sin (2.0 * pi * (7.0 * u + 0.61 * t));
            const float energie = static_cast<float> (std::clamp (groupe + ecart, 0.05, 1.0));
            e.energie = 1.0f - vie * (1.0f - energie);
            e.decalage = vie * static_cast<float> (0.03 * std::sin (2.0 * pi * (2.0 * u + 0.37 * t)));
            break;
        }
        case chaosDoux:
        {
            const auto& lz = TableLorenz::get();
            const double u = tours + 0.21 * t; // chaque courbe lit l'attracteur un peu plus loin
            const float brut = (t % 3 == 0) ? TableLorenz::lire (lz.x, u) : (t % 3 == 1) ? TableLorenz::lire (lz.y, u) : TableLorenz::lire (lz.z, u);
            const float energie = 0.1f + 0.9f * brut;
            e.energie = 1.0f - vie * (1.0f - energie);
            break;
        }
        case ressort:
        {
            // La courbe 1 alterne haut / bas a chaque demi-tour ; les autres suivent avec retard, rebond, amorti.
            const auto meneuse = [] (double u) { return (u - std::floor (u)) < 0.5 ? 1.0 : 0.2; };
            const double retard = 0.035 * t;
            const double u = tours - retard;
            double energie = meneuse (u);
            if (t > 0)
            {
                const double demi = std::floor (u * 2.0) / 2.0; // dernier saut de la meneuse
                const double tau = (u - demi) * 2.0;            // temps depuis le saut, en demi-tours
                const double avant = meneuse (demi - 0.25), apres = meneuse (demi + 0.25);
                const double raideur = 6.0 + t, rebond = 2.5 + 0.3 * t;
                energie = apres + (avant - apres) * std::exp (-raideur * tau) * std::cos (2.0 * pi * rebond * tau);
            }
            e.energie = 1.0f - vie * (1.0f - static_cast<float> (std::clamp (energie, 0.05, 1.0)));
            break;
        }
        case contagion:
        {
            // Un sursaut part de la courbe 1 en debut de tour et passe aux suivantes, de plus en plus faible.
            const double u = tours - std::floor (tours);
            const double arrivee = 0.04 + 0.11 * t, largeur = 0.06 + 0.01 * t;
            const double force = std::pow (0.82, t);
            const double sursaut = force * std::exp (-std::pow ((u - arrivee) / largeur, 2.0));
            const float energie = static_cast<float> (std::clamp (0.3 + 0.7 * sursaut, 0.0, 1.0));
            e.energie = 1.0f - vie * (1.0f - energie);
            break;
        }
        case tension:
        {
            // Montee lente sur tout le tour, puis lacher d'un coup. Toutes ensemble, a peine decalees.
            double u = tours + 0.015 * t;
            u -= std::floor (u);
            const float energie = static_cast<float> (0.12 + 0.88 * std::pow (u, 2.2));
            e.energie = 1.0f - vie * (1.0f - energie);
            break;
        }
        default:
            break;
    }
    return e;
}
} // namespace droz::courbes::ecosysteme
