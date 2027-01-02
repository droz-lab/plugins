// Droz Riff : les courbes. Huit courbes au plus (moteur de Biocycles), chacune reliee a autant de reglages qu'on veut, chaque
// lien avec sa propre course. C++ pur, sans allocation : une courbe peut changer de forme sur le fil audio.
#pragma once

#include "Motif.h"

#include <droz/courbes/courbe.h>

namespace riff
{
constexpr int nbCourbes = 8, maxLiens = 24;

struct CourbeRiff
{
    bool on = false, muette = false;
    bool dessinee = false; // a la main : l'evolution ne change pas sa forme
    bool evolue = false;
    uint8_t fam = 1;
    uint8_t pas = 32; // longueur du cycle, en doubles croches
    droz::courbes::Reglage reg;
    droz::courbes::Courbe c;
};
/** Un reglage suit une courbe, de `bas` (courbe a 0) a `haut` (courbe a 1), dans la course du reglage (0 a 1). */
struct Lien
{
    int16_t param = -1;
    uint8_t courbe = 0;
    float bas = 0.3f, haut = 0.7f;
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
    /** Ou en est une courbe a cette place du morceau (en doubles croches). */
    float valeur (int courbe, double position) const noexcept
    {
        const auto& x = c[(size_t) courbe];
        const double p = position / (x.pas > 0 ? x.pas : 16);
        return x.c.valeur ((float) (p - std::floor (p)));
    }
};
static_assert (std::is_trivially_copyable_v<Mouvements>);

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
