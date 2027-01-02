// Droz Riff : les courbes. Huit courbes au plus (moteur de Biocycles), chacune reliee a autant de reglages qu'on veut, chaque
// lien avec sa propre course autour du potard. Une courbe peut aussi en piloter une autre. C++ pur, sans allocation : une courbe peut changer de forme sur le fil audio.
#pragma once

#include "Motif.h"

#include <droz/courbes/courbe.h>

#include <cmath>
#include <utility>

namespace riff
{
constexpr int nbCourbes = 8, maxLiens = 32;

/** Les reglages d'une courbe qu'une autre courbe peut piloter, puis ceux de sa famille. */
enum ReglageCourbe { cAmount = 0, cVitesse, cFamille, nbReglagesCourbe = cFamille + droz::courbes::nombreReglages };
/** Une cible au-dela des parametres de l'hote : le reglage `k` de la courbe `c`. */
constexpr int baseCourbes = 10000;
constexpr int cibleCourbe (int c, int k) noexcept { return baseCourbes + c * nbReglagesCourbe + k; }
constexpr bool estCourbe (int cible) noexcept { return cible >= baseCourbes && cible < baseCourbes + nbCourbes * nbReglagesCourbe; }
constexpr int courbeDe (int cible) noexcept { return (cible - baseCourbes) / nbReglagesCourbe; }
constexpr int reglageDe (int cible) noexcept { return (cible - baseCourbes) % nbReglagesCourbe; }

struct CourbeRiff
{
    bool on = false, muette = false;
    bool dessinee = false; // a la main : l'evolution ne change pas sa forme
    bool evolue = false;
    uint8_t fam = 1;
    uint8_t pas = 32; // longueur du cycle, en doubles croches
    float amount = 1, vitesse = 0.5f; // vitesse : x1 au centre, de x1/4 a x4
    droz::courbes::Reglage reg;
    droz::courbes::Courbe c;

    float lire (int k) const noexcept { return k == cAmount ? amount : k == cVitesse ? vitesse : reg.v[(size_t) (k - cFamille)]; }
    void poser (int k, float x) noexcept { (k == cAmount ? amount : k == cVitesse ? vitesse : reg.v[(size_t) (k - cFamille)]) = x; }
};
inline double foisVitesse (float v) noexcept { return std::exp2 (4.0 * (v - 0.5)); }

/** Une cible suit une courbe autour de son potard : de `moins` (courbe a 0) a `plus` (courbe a 1), en part de sa course. */
struct Lien
{
    int16_t param = -1; // un parametre, ou cibleCourbe()
    uint8_t courbe = 0;
    float moins = -0.5f, plus = 0.5f;
};
struct Mouvements
{
    std::array<CourbeRiff, (size_t) nbCourbes> c {};
    Liste<Lien, maxLiens> liens;

    int lienDe (int param) const noexcept
    {
        for (int i = 0; i < liens.n; ++i)
            if (liens[i].param == param)
                return i;
        return -1;
    }
    int libre() const noexcept
    {
        for (int i = 0; i < nbCourbes; ++i)
            if (! c[(size_t) i].on)
                return i;
        return -1;
    }
    int combien (int courbe) const noexcept
    {
        int n = 0;
        for (const auto& l : liens)
            n += l.courbe == courbe;
        return n;
    }
    /** Vrai si `source` depend deja de `courbe` : la faire piloter par elle tournerait en rond. */
    bool boucle (int source, int courbe) const noexcept
    {
        uint32_t vues = 1u << courbe;
        for (int tour = 0; tour < nbCourbes; ++tour)
            for (const auto& l : liens)
                if (estCourbe (l.param) && (vues >> l.courbe & 1) != 0)
                    vues |= 1u << courbeDe (l.param);
        return (vues >> source & 1) != 0;
    }
    /** Une courbe qui ne pilote plus rien libere sa place. */
    void retirerLien (int k) noexcept
    {
        const int x = liens[k].courbe;
        liens.retirer (k);
        if (combien (x) == 0)
            retirerCourbe (x);
    }
    void retirerCourbe (int x) noexcept
    {
        c[(size_t) x] = {};
        for (int i = liens.n; --i >= 0;)
            if (liens[i].courbe == x)
                liens.retirer (i);
        for (bool encore = true; std::exchange (encore, false);)
            for (int i = 0; i < liens.n && ! encore; ++i)
                if (estCourbe (liens[i].param) && courbeDe (liens[i].param) == x)
                {
                    retirerLien (i);
                    encore = true;
                }
    }
};
static_assert (std::is_trivially_copyable_v<Mouvements>);

/** Ce que les courbes donnent a chaque instant. Une courbe peut en piloter une autre : elles se calculent dans l'ordre. Fil audio. */
class JeuCourbes
{
public:
    /** L'ecart que ce lien ajoute a sa cible, en part de course. */
    float ecart (const Mouvements& m, const Lien& l) const noexcept
    {
        const auto& x = m.c[l.courbe];
        return x.on && ! x.muette ? ampli[l.courbe] * (l.moins + y[l.courbe] * (l.plus - l.moins)) : 0.0f;
    }
    /** Ou en est la lecture d'une courbe, de 0 a 1. */
    float tete (int i) const noexcept { return tetes[(size_t) i]; }

    /** position en doubles croches. `dose` : la macro Mouvement, sur toutes les courbes. */
    void avancer (const Mouvements& m, double position, float dose) noexcept
    {
        const double d = position - ou;
        const bool saut = d < 0 || d > 2;
        ou = position;
        uint32_t faites = 0;
        for (int i = 0; i < nbCourbes; ++i)
            if (! m.c[(size_t) i].on)
                faites |= 1u << i;
        for (int tour = 0; tour < nbCourbes && faites != (1u << nbCourbes) - 1; ++tour)
            for (int i = 0; i < nbCourbes; ++i)
            {
                if ((faites >> i & 1) != 0)
                    continue;
                bool prete = true;
                for (const auto& l : m.liens)
                    prete &= ! (estCourbe (l.param) && courbeDe (l.param) == i && (faites >> l.courbe & 1) == 0);
                if (! prete)
                    continue;
                une (m, i, saut ? 0 : d, saut, dose);
                faites |= 1u << i;
            }
    }

private:
    void une (const Mouvements& m, int i, double d, bool saut, float dose) noexcept
    {
        const auto n = (size_t) i;
        const auto& x = m.c[n];
        std::array<float, nbReglagesCourbe> r {};
        for (int k = 0; k < nbReglagesCourbe; ++k)
            r[(size_t) k] = x.lire (k);
        bool forme = false, retour = saut, pilotee = false;
        for (const auto& l : m.liens)
            if (estCourbe (l.param) && courbeDe (l.param) == i)
            {
                const int k = reglageDe (l.param);
                r[(size_t) k] = std::clamp (r[(size_t) k] + ecart (m, l), 0.0f, 1.0f);
                forme |= k >= cFamille;
                if (k == cVitesse)
                {
                    pilotee = true;
                    retour |= tours[l.courbe]; // a chaque tour de celle qui la pilote, elle retombe sur la grille
                }
            }
        ampli[n] = r[cAmount] * dose;
        const double base = foisVitesse (x.vitesse);
        avance[n] = ! pilotee || retour ? 0 : avance[n] + d * (foisVitesse (r[cVitesse]) - base);
        const double q = (ou * base + avance[n]) / (x.pas > 0 ? x.pas : 16), t = std::floor (q);
        tours[n] = std::abs (t - dernier[n]) > 0.5;
        dernier[n] = t;
        tetes[n] = (float) (q - t);
        const auto* c = &x.c;
        if (forme && ! x.dessinee)
        {
            auto g = x.reg;
            for (size_t k = 0; k < g.v.size(); ++k)
                g.v[k] = r[k + cFamille];
            auto& f = faite[n];
            bool change = fam[n] != x.fam || f.graine != g.graine;
            for (size_t k = 0; k < g.v.size(); ++k)
                change |= std::abs (f.v[k] - g.v[k]) > 0.008f;
            if (change)
            {
                fam[n] = x.fam;
                f = g;
                droz::courbes::generer (x.fam, g, formes[n]);
            }
            c = &formes[n];
        }
        y[n] = c->valeur (tetes[n]);
    }

    double ou = -1.0e9;
    std::array<float, nbCourbes> y {}, ampli {}, tetes {};
    std::array<double, nbCourbes> avance {}, dernier {};
    std::array<bool, nbCourbes> tours {};
    std::array<int, nbCourbes> fam { -1, -1, -1, -1, -1, -1, -1, -1 };
    std::array<droz::courbes::Reglage, nbCourbes> faite {};
    std::array<droz::courbes::Courbe, nbCourbes> formes {};
};

inline void refaire (CourbeRiff& x) noexcept
{
    droz::courbes::generer (x.fam, x.reg, x.c);
    x.dessinee = false;
}
inline void naitre (CourbeRiff& x, int fam, int membre, int pas) noexcept
{
    x = {};
    x.on = true;
    x.fam = (uint8_t) fam;
    x.pas = (uint8_t) pas;
    x.reg = droz::courbes::membre (fam, membre);
    refaire (x);
}
/** La meme famille, un peu (ou beaucoup) plus loin. */
inline void varier (CourbeRiff& x, float force, uint32_t graine) noexcept
{
    droz::courbes::Hasard h (graine);
    x.reg = droz::courbes::perturber (x.reg, force, h);
    refaire (x);
}
} // namespace riff
