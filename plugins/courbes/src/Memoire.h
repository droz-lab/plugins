// Memoire et roles de Courbes (v0.6) : faire varier une courbe sans dependre de sa famille (courbe dessinee
// a la main comprise), et la rapprocher d'une autre courbe selon un role. C++ pur, sans JUCE, sans allocation :
// utilisable tel quel dans le fil audio.
#pragma once

#include "Courbe.h"

namespace droz::courbes
{
constexpr int tailleMemoire = 32;  // generations gardees par courbe
constexpr int maxEpingles = 4;     // motifs epingles par courbe

/** Comment une courbe ecoute sa courbe de reference. L'ordre est celui du parametre "Role" : ne change plus. */
enum class Role : int
{
    libre = 0,
    unisson,
    suiveuse,
    reponse,
    contraire,
    canon,
    echo,
    nombre
};

inline const char* nomRole (int r) noexcept
{
    static const char* noms[] = { "Libre", "Unisson", "Suiveuse", "Réponse", "Contraire", "Canon", "Écho" };
    return noms[std::clamp (r, 0, static_cast<int> (Role::nombre) - 1)];
}

/** Nom du role en capitales (accents compris), pour les legendes. */
inline const char* nomRoleCapitales (int r) noexcept
{
    static const char* noms[] = { "LIBRE", "UNISSON", "SUIVEUSE", "RÉPONSE", "CONTRAIRE", "CANON", "ÉCHO" };
    return noms[std::clamp (r, 0, static_cast<int> (Role::nombre) - 1)];
}

/** Valeur moyenne de la courbe (64 echantillons). */
inline float moyenne (const Courbe& c) noexcept
{
    if (c.taille() == 0)
        return 0.0f;
    float s = 0.0f;
    for (int i = 0; i < 64; ++i)
        s += c.valeur ((static_cast<float> (i) + 0.5f) / 64.0f);
    return s / 64.0f;
}

/** Rapproche les valeurs de leur moyenne : k = 1 ne change rien, k = 0 aplatit. */
inline void comprimer (Courbe& c, float k) noexcept
{
    const float m = moyenne (c);
    for (int i = 0; i < c.taille(); ++i)
        c.point (i).y = borne (m + (c.point (i).y - m) * k, 0.0f, 1.0f);
}

/** Decale la courbe dans le temps de dx (fraction du cycle). */
inline void decaler (Courbe& c, float dx) noexcept
{
    for (int i = 0; i < c.taille(); ++i)
    {
        float x = c.point (i).x + dx;
        x -= std::floor (x);
        c.point (i).x = std::min (x, 0.9999f);
    }
    c.trier();
}

/** Plus douce : tensions reduites, marches changees en courbes. */
inline void adoucir (Courbe& c) noexcept
{
    for (int i = 0; i < c.taille(); ++i)
    {
        auto& p = c.point (i);
        p.tension *= 0.3f;
        if (p.type == Segment::marche)
            p.type = Segment::courbe;
    }
}

/** Melange a (k = 0) et b (k = 1). Les points des deux courbes sont gardes (chacun avec sa forme de segment),
    leur valeur est le melange des deux courbes a cet endroit. */
inline void melanger (const Courbe& a, const Courbe& b, float k, Courbe& sortie) noexcept
{
    k = borne (k, 0.0f, 1.0f);
    if (a.taille() == 0 || k >= 0.999f)
    {
        sortie = b;
        return;
    }
    if (b.taille() == 0 || k <= 0.001f)
    {
        sortie = a;
        return;
    }
    Courbe r;
    // Trop de points en tout : on prend un point sur deux dans la courbe qui pese le moins.
    const int pasA = a.taille() + b.taille() > maxPoints && k > 0.5f ? 2 : 1;
    const int pasB = a.taille() + b.taille() > maxPoints && k <= 0.5f ? 2 : 1;
    const auto ajoute = [&] (const Point& p)
    {
        const float y = a.valeur (p.x) * (1.0f - k) + b.valeur (p.x) * k;
        // Deux points au meme endroit : on garde le premier (pas de saut vertical invente).
        for (int i = 0; i < r.taille(); ++i)
            if (std::abs (r.point (i).x - p.x) < 1.0e-4f)
                return;
        r.ajouter (p.x, y, p.tension, p.type);
    };
    for (int i = 0; i < a.taille(); i += pasA)
        ajoute (a.point (i));
    for (int i = 0; i < b.taille(); i += pasB)
        ajoute (b.point (i));
    r.trier();
    sortie = r;
}

/** Deforme doucement la courbe : un champ de deplacement fait de quelques cosinus (forme d'ensemble quand
    `grain` est bas, detail quand il est haut) ajoute aux valeurs des points. `force` dans [0, 1]. */
inline void muter (Courbe& c, float force, float grain, Hasard& h) noexcept
{
    if (c.taille() == 0)
        return;
    force = borne (force, 0.0f, 1.0f);
    grain = borne (grain, 0.0f, 1.0f);
    constexpr int maxHarmoniques = 8;
    const int premier = 1 + static_cast<int> (grain * 3.0f);              // 1 a 4
    const int dernier = std::min (maxHarmoniques, premier + 1 + static_cast<int> (grain * 4.0f));
    std::array<float, maxHarmoniques + 1> amp {}, ph {};
    for (int k = premier; k <= dernier; ++k)
    {
        amp[static_cast<size_t> (k)] = (h.suivant() * 2.0f - 1.0f) * force * 0.45f / std::sqrt (static_cast<float> (dernier - premier + 1));
        ph[static_cast<size_t> (k)] = h.suivant() * 6.2831853f;
    }
    for (int i = 0; i < c.taille(); ++i)
    {
        auto& p = c.point (i);
        float d = 0.0f;
        for (int k = premier; k <= dernier; ++k)
            d += amp[static_cast<size_t> (k)] * std::cos (6.2831853f * static_cast<float> (k) * p.x + ph[static_cast<size_t> (k)]);
        p.y = borne (p.y + d, 0.0f, 1.0f);
        if (grain > 0.5f && p.type != Segment::marche)
            p.tension = borne (p.tension + (h.suivant() * 2.0f - 1.0f) * force * (grain - 0.5f), -1.0f, 1.0f);
    }
}

/** La courbe que vise un role, a partir de la courbe de reference (en cours, ou a venir) et de celle qu'elle
    jouait juste avant (pour le canon). Faux si le role ne vise rien (libre). */
inline bool cibleRole (Role r, const Courbe& reference, const Courbe& referencePrecedente, Courbe& cible) noexcept
{
    switch (r)
    {
        case Role::unisson: cible = reference; return true;
        case Role::suiveuse: cible = reference; comprimer (cible, 0.6f); return true;
        case Role::reponse: cible = reference; decaler (cible, 0.5f); return true;
        case Role::contraire: cible = reference; inverser (cible); return true;
        case Role::canon: cible = referencePrecedente.taille() > 0 ? referencePrecedente : reference; return true;
        case Role::echo: cible = reference; comprimer (cible, 0.4f); adoucir (cible); return true;
        case Role::libre:
        case Role::nombre: break;
    }
    return false;
}

/** Applique le role : la courbe tiree s'approche de la cible du role, d'autant plus que `couplage` est haut. */
inline void appliquerRole (Courbe& c, Role r, const Courbe& reference, const Courbe& referencePrecedente, float couplage) noexcept
{
    if (couplage <= 0.001f || reference.taille() == 0)
        return;
    Courbe cible, m;
    if (! cibleRole (r, reference, referencePrecedente, cible))
        return;
    melanger (c, cible, couplage, m);
    c = m;
}

/** Une courbe gardee en memoire, avec sa famille (pour rester dans la famille) et ce qui permet de la refaire. */
struct Souvenir
{
    Courbe courbe;
    int famille = -1;
    Reglage reglage;
    bool dessinee = false; // dessinee ou retouchee a la main : "Varier" la deforme au lieu de la refaire
};

/** Les generations passees d'une courbe, la plus recente en tete. */
struct Memoire
{
    std::array<Souvenir, tailleMemoire> passees {};
    int nb = 0, tete = 0; // tete : prochaine case a ecrire

    void vider() noexcept { nb = tete = 0; }

    void ajouter (const Courbe& c, int famille, const Reglage& r, bool dessinee) noexcept
    {
        if (c.taille() == 0)
            return;
        auto& s = passees[static_cast<size_t> (tete)];
        s.courbe = c;
        s.famille = famille;
        s.reglage = r;
        s.dessinee = dessinee;
        tete = (tete + 1) % tailleMemoire;
        nb = std::min (tailleMemoire, nb + 1);
    }

    /** La generation d'il y a `age` changements (0 = la derniere ajoutee). */
    const Souvenir& il_y_a (int age) const noexcept
    {
        age = std::clamp (age, 0, std::max (0, nb - 1));
        return passees[static_cast<size_t> ((tete - 1 - age + 2 * tailleMemoire) % tailleMemoire)];
    }
};

/** Ce que "Revenir" rejoue, toujours dans la famille `famille` : un motif epingle de cette famille (6 fois sur 10
    s'il y en a), sinon une ancienne generation de cette famille (les recentes plus souvent, jamais la derniere, qui
    joue deja), sinon la courbe de depart. */
inline const Souvenir& souvenir (const Memoire& m, const std::array<Souvenir, maxEpingles>& epingles, int nbEpingles,
                                 const Souvenir& depart, int famille, Hasard& h) noexcept
{
    std::array<int, maxEpingles> pins {};
    int nbPins = 0;
    for (int i = 0; i < std::min (nbEpingles, maxEpingles); ++i)
        if (epingles[static_cast<size_t> (i)].famille == famille)
            pins[static_cast<size_t> (nbPins++)] = i;
    if (nbPins > 0 && h.suivant() < 0.6f)
        return epingles[static_cast<size_t> (pins[static_cast<size_t> (choix (h.suivant(), nbPins))])];
    std::array<int, tailleMemoire> ages {};
    int nbAges = 0;
    for (int age = 1; age < m.nb; ++age)
        if (m.il_y_a (age).famille == famille)
            ages[static_cast<size_t> (nbAges++)] = age;
    if (nbAges > 1 && h.suivant() < 0.5f)
    {
        const float u = h.suivant();
        return m.il_y_a (ages[static_cast<size_t> (std::min (nbAges - 1, static_cast<int> (u * u * static_cast<float> (nbAges))))]);
    }
    return depart;
}

/** Variations seulement sur la fin : la courbe garde `fixe` jusqu'a `debut` (fraction du cycle), puis joue `c`. */
inline void varierSurLaFin (const Courbe& fixe, Courbe& c, float debut) noexcept
{
    if (debut <= 0.001f || fixe.taille() == 0 || c.taille() == 0)
        return;
    debut = borne (debut, 0.05f, 0.99f);
    const float coupe = debut - 1.0e-4f;
    const int n = fixe.taille();
    Courbe r;
    // Un segment coupe garde exactement sa forme : une courbe exponentielle coupee reste une courbe de meme famille
    // (tension x fraction gardee) ; une marche reste une marche ; un "S" est echantillonne finement.
    const auto echantillonner = [&] (float x0, float x1)
    {
        constexpr int pas = 24;
        for (int k = 0; k < pas && r.taille() < maxPoints / 2; ++k)
        {
            const float x = x0 + (x1 - x0) * static_cast<float> (k) / static_cast<float> (pas);
            r.ajouter (x, fixe.valeur (x));
        }
    };
    const auto ajouterCoupe = [&] (const Point& p, float x, float fraction, float x1)
    {
        if (p.type == Segment::s)
            echantillonner (x, x1);
        else
            r.ajouter (x, fixe.valeur (x), p.type == Segment::courbe ? p.tension * fraction : p.tension, p.type);
    };
    // Debut du cycle : le segment qui boucle (du dernier point au premier) est coupe en 0.
    const auto& premier = fixe.point (0);
    if (premier.x > 1.0e-5f)
    {
        const auto& dernier = fixe.point (n - 1);
        const float ax = dernier.x - 1.0f, longueur = premier.x - ax;
        ajouterCoupe (dernier, 0.0f, longueur > 1.0e-6f ? (premier.x - 0.0f) / longueur : 1.0f, std::min (premier.x, coupe));
    }
    for (int i = 0; i < n && r.taille() < maxPoints / 2; ++i)
    {
        const auto& p = fixe.point (i);
        if (p.x >= coupe)
            break;
        const float suivant = i + 1 < n ? fixe.point (i + 1).x : fixe.point (0).x + 1.0f;
        if (suivant <= coupe)
            r.ajouter (p.x, p.y, p.tension, p.type);
        else
        {
            const float longueur = suivant - p.x;
            if (p.type == Segment::s)
                echantillonner (p.x, coupe);
            else
                r.ajouter (p.x, p.y, p.type == Segment::courbe && longueur > 1.0e-6f ? p.tension * (coupe - p.x) / longueur : p.tension, p.type);
        }
    }
    // La partie fixe finit sur sa propre valeur, puis saute a la partie variee.
    r.ajouter (coupe, fixe.valeur (coupe), 0.0f, Segment::marche);
    r.ajouter (debut, c.valeur (debut));
    for (int i = 0; i < c.taille() && r.taille() < maxPoints; ++i)
        if (c.point (i).x > debut + 1.0e-4f)
            r.ajouter (c.point (i).x, c.point (i).y, c.point (i).tension, c.point (i).type);
    r.trier();
    c = r;
}

/** Tilt : -1 = plus souvent en bas, 0 = rien, 1 = plus souvent en haut. Continu, garde 0 et 1. */
inline float tilter (float y, float tilt) noexcept
{
    y = borne (y, 0.0f, 1.0f);
    if (std::abs (tilt) < 1.0e-4f)
        return y;
    const float k = 1.0f + 3.0f * std::abs (tilt);
    return tilt > 0.0f ? 1.0f - std::pow (1.0f - y, k) : std::pow (y, k);
}
} // namespace droz::courbes
