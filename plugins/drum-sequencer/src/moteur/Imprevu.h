// Complexite et Asymetrie (Drum Machine 0.9, Zomban). Complexite = a quel point le rythme est imprevisible : du tout droit
// au tres tordu. Asymetrie = a quel point la deuxieme moitie de la mesure s'ecarte de la premiere.
// La passe retouche un motif deja ecrit. Au reglage de depart elle ne fait rien ; chaque retouche a son seuil, donc
// tourner le bouton en ajoute ou en retire sans rebattre le reste. Le 1 du kick, le backbeat, les claves et les crashs ne
// bougent jamais, et le nombre de coups reste proche. C++ pur, sans allocation, rendu deterministe.
#pragma once

#include "Types.h"

#include <cmath>
#include <cstdint>
#include <initializer_list>

namespace dds::imprevu
{
enum class Sorte : uint8_t { fixe = 0, kick, snare, fantome, hat, percu };

struct Demande
{
    Pas* piste[maxPistes] {};
    Sorte sorte[maxPistes] {};
    int longueur[maxPistes] {};
    uint32_t libre[maxPistes] {}; // un bit par pas que la passe a le droit de changer
    int nb = 0, N = 16, bt = 4;
    int64_t graine = 1;
    int partie = 0;
    double complexite = 0.0, asymetrie = 0.0; // -1 (a fond a gauche) a 1, 0 = reglage de depart
    double (*tirer) (int64_t, int64_t, int64_t, int64_t) = nullptr; // 0..1
};

class Passe
{
public:
    explicit Passe (const Demande& demande) noexcept : q (demande) {}

    void appliquer() noexcept
    {
        for (int v = 0; v < q.nb; ++v)
            if (q.sorte[v] != Sorte::fixe && q.sorte[v] != Sorte::snare && q.longueur[v] == q.N && q.N % 2 == 0)
                q.asymetrie < 0.0 ? repeter (v, -q.asymetrie) : ecarter (v, q.asymetrie);
        for (int v = 0; v < q.nb; ++v)
            q.complexite < 0.0 ? redresser (v, -q.complexite) : tordre (v, q.complexite);
        if (q.complexite > 0.0)
            fantomes (q.complexite);
    }

private:
    const Demande& q;

    double H (int v, int s, int k) const noexcept { return q.tirer (q.graine, v, s, 3100 + k); }
    bool peut (int v, int s) const noexcept { return s >= 0 && s < q.longueur[v] && (q.libre[v] >> s & 1u) != 0; }
    bool on (int v, int s) const noexcept { return s >= 0 && s < q.longueur[v] && q.piste[v][s].on; }
    /** Hors des temps et des croches : la ou un coup surprend. */
    bool entre (int s) const noexcept { return q.bt >= 4 ? s % (q.bt / 2) != 0 : s % q.bt != 0; }
    int coups (int v) const noexcept
    {
        int n = 0;
        for (int s = 0; s < q.longueur[v]; ++s)
            n += q.piste[v][s].on ? 1 : 0;
        return n;
    }
    /** Un tapis (doubles croches presque partout) : ses coups n'ont pas de place ou aller, il se creuse et s'accentue. */
    bool tapis (int v) const noexcept { return coups (v) * 4 >= q.longueur[v] * 3; }
    static uint8_t force (double x) noexcept { return static_cast<uint8_t> (x < 1.0 ? 1.0 : x > 127.0 ? 127.0 : x); }
    bool snareLa (int s) const noexcept
    {
        for (int v = 0; v < q.nb; ++v)
            if (q.sorte[v] == Sorte::snare && on (v, s) && q.piste[v][s].vel >= 70)
                return true;
        return false;
    }
    bool deplacer (int v, int de, int vers) noexcept
    {
        if (! on (v, de) || on (v, vers) || ! peut (v, de) || ! peut (v, vers) || (q.sorte[v] == Sorte::kick && (de == 0 || snareLa (vers))))
            return false;
        q.piste[v][vers] = q.piste[v][de];
        q.piste[v][vers].span = 1;
        q.piste[v][de] = Pas {};
        return true;
    }
    void creuser (int v, int s) noexcept
    {
        if (peut (v, s))
            q.piste[v][s] = Pas {};
    }

    // Complexite vers la droite ---------------------------------------------------------------------------------------
    void tordre (int v, double x) noexcept
    {
        const auto z = q.sorte[v];
        if (z == Sorte::fixe || z == Sorte::snare || z == Sorte::fantome)
            return;
        Pas* const l = q.piste[v];
        const int n = q.longueur[v];
        const bool plein = tapis (v);
        // Des coups quittent les temps et les croches pour la double croche d'a cote. Le kick : trois au plus
        if (! plein)
        {
            const int plafond = z == Sorte::kick ? 1 + static_cast<int> (2.0 * x) : n;
            uint32_t poses = 0;
            for (int s = 0, faits = 0; s < n && faits < plafond; ++s)
            {
                if (! on (v, s) || (poses >> s & 1u) != 0 || entre (s) || H (v, s, 0) * 0.85 + 0.04 >= x)
                    continue;
                const int sens = H (v, s, 1) < 0.6 ? -1 : 1;
                for (const int t : { s + sens, s - sens })
                    if (deplacer (v, s, t))
                    {
                        poses |= 1u << t;
                        ++faits;
                        break;
                    }
            }
        }
        else if (z != Sorte::kick)
            for (int s = 1; s < n; ++s) // le tapis respire a des endroits inattendus, l'accent passe tous les trois pas
            {
                if (! peut (v, s) || ! l[s].on)
                    continue;
                const double t = H (v, s, 2);
                if (t * 2.4 + 0.05 < x && on (v, s - 1))
                    l[s] = Pas {};
                else if (x > 0.3)
                    l[s].vel = force (l[s].vel * ((s + static_cast<int> (H (v, 0, 3) * 3.0)) % 3 == 0 ? 1.0 + 0.2 * x : 1.0 - 0.3 * x));
            }
        if (z == Sorte::kick)
            return;
        // Puis des rolls et des triolets sur les coups faibles
        if (x > 0.3)
            for (int s = 1; s < n; ++s)
                if (l[s].on && peut (v, s) && s % q.bt != 0 && l[s].roll <= 1 && 0.3 + H (v, s, 4) * (z == Sorte::hat ? 1.6 : 2.6) < x)
                {
                    l[s].roll = H (v, s, 5) < 0.5 ? 2 : 3;
                    l[s].vel = force (l[s].vel * 0.85);
                }
        // A la fin, une piste de hats et une de percus tournent tous les trois ou cinq pas contre le reste
        if (x > 0.7 && v == tournante (z) && n >= 8)
        {
            const int cycle = H (v, 0, 6) < 0.6 ? 3 : 5, debut = static_cast<int> (H (v, 0, 7) * cycle);
            Pas modele;
            int nb = 0;
            for (int s = 0; s < n; ++s)
                if (l[s].on)
                {
                    if (nb++ == 0 || l[s].vel > modele.vel)
                        modele = l[s];
                }
            if (nb == 0)
                return;
            modele.roll = modele.span = 1;
            for (int s = 0; s < n; ++s)
            {
                if (! peut (v, s) || H (v, s, 8) > (x - 0.7) / 0.25)
                    continue;
                const int k = (s + cycle - debut) % cycle;
                if (k == 0 || (nb > n / 3 && k == 2))
                {
                    if (! l[s].on)
                        l[s] = modele;
                    l[s].vel = force (modele.vel * (k == 0 ? 1.0 : 0.7));
                }
                else
                    l[s] = Pas {};
            }
        }
    }
    /** La piste de cette sorte qui tournera : la premiere qui joue, sans etre un tapis. */
    int tournante (Sorte z) const noexcept
    {
        int secours = -1;
        for (int v = 0; v < q.nb; ++v)
            if (q.sorte[v] == z && coups (v) > 0)
            {
                if (! tapis (v))
                    return v;
                secours = secours < 0 ? v : secours;
            }
        return secours;
    }
    /** Des coups fantomes de caisse autour du backbeat, dans les trous. */
    void fantomes (double x) noexcept
    {
        int v = -1;
        for (int k = 0; k < q.nb && v < 0; ++k)
            if (q.sorte[k] == Sorte::fantome)
                v = k;
        for (int k = 0; k < q.nb && v < 0; ++k)
            if (q.sorte[k] == Sorte::snare && coups (k) > 0)
                v = k;
        bool caisse = false; // une grille vide, ou sans caisse, le reste
        for (int k = 0; k < q.nb; ++k)
            caisse = caisse || ((q.sorte[k] == Sorte::snare || q.sorte[k] == Sorte::fantome) && coups (k) > 0);
        if (v < 0 || ! caisse)
            return;
        for (int s = 1, faits = 0; s < q.longueur[v] && faits < 3; ++s)
            if (entre (s) && ! on (v, s) && peut (v, s) && ! snareLa (s) && 0.1 + H (v, s, 9) * 3.2 < x)
            {
                Pas g;
                g.on = true;
                g.vel = force (34.0 + 16.0 * H (v, s, 10));
                g.ecart = 6;
                q.piste[v][s] = g;
                ++faits;
            }
    }

    // Complexite vers la gauche ---------------------------------------------------------------------------------------
    void redresser (int v, double x) noexcept
    {
        const auto z = q.sorte[v];
        if (z == Sorte::fixe)
            return;
        Pas* const l = q.piste[v];
        const int n = q.longueur[v];
        const bool plein = tapis (v);
        for (int s = 0; s < n; ++s)
        {
            if (! l[s].on || ! peut (v, s))
                continue;
            if (l[s].roll > 1 && H (v, s, 11) * 0.6 < x)
            {
                l[s].roll = l[s].span = 1;
                l[s].gl = 0;
            }
            const bool doux = z == Sorte::fantome || (z == Sorte::snare && l[s].vel < 70);
            if (doux && H (v, s, 12) * 0.7 < x)
            {
                l[s] = Pas {};
                continue;
            }
            if (z == Sorte::snare || ! entre (s) || H (v, s, 13) * H (v, s, 13) * 0.9 >= x)
                continue;
            if (plein) // un tapis passe en croches, dans la seconde moitie de la course
            {
                if (x > 0.5)
                    l[s] = Pas {};
                continue;
            }
            bool pose = false; // la croche libre la plus proche ; plus aucune : ce coup ne faisait que troubler les autres
            for (int k = 1; k <= 3 && ! pose; ++k)
                pose = (! entre (s + k) && deplacer (v, s, s + k)) || (! entre (s - k) && deplacer (v, s, s - k));
            if (! pose)
                creuser (v, s);
        }
        // Dans la seconde moitie de la course, les coups sur les croches rejoignent les temps, et les accents s'egalisent
        if (x <= 0.4 || z == Sorte::snare)
            return;
        const double y = (x - 0.4) / 0.6;
        if (coups (v) * 2 < n)
            for (int s = q.bt / 2; s < n; s += q.bt)
                if (H (v, s, 24) * 0.9 < y && ! deplacer (v, s, s - q.bt / 2))
                    deplacer (v, s, s + q.bt / 2);
        if (z != Sorte::kick)
            for (int s = 0; s < n; ++s)
                if (l[s].on && peut (v, s))
                    l[s].vel = force (l[s].vel + ((s % q.bt == 0 ? 100.0 : 82.0) - l[s].vel) * 0.7 * y);
    }

    // Asymetrie -------------------------------------------------------------------------------------------------------
    /** La seconde moitie rejoue la premiere, un pas apres l'autre. */
    void repeter (int v, double x) noexcept
    {
        const int h = q.N / 2, t = h / 2;
        // D'abord a l'interieur de la premiere moitie, pour les pistes qui se repetent deja d'une moitie a l'autre
        if (x > 0.42 && t % q.bt == 0 && (q.sorte[v] == Sorte::hat || q.sorte[v] == Sorte::percu))
            for (int s = t; s < h; ++s)
                if (peut (v, s) && 0.42 + H (v, s % t, 25) * 0.53 < x)
                    q.piste[v][s] = q.piste[v][s - t];
        for (int s = h; s < q.N; ++s)
            if (peut (v, s) && H (v, s, 14) * H (v, s, 14) * 0.9 < x && ! (q.sorte[v] == Sorte::kick && q.piste[v][s - h].on && snareLa (s)))
                q.piste[v][s] = q.piste[v][s - h];
    }
    /** La seconde moitie repond autrement : ses coups glissent, un tapis s'y troue. B glisse ailleurs que A. */
    void ecarter (int v, double x) noexcept
    {
        if (x <= 0.0)
            return;
        const int h = q.N / 2;
        Pas* const l = q.piste[v];
        if (tapis (v))
        {
            if (q.sorte[v] == Sorte::kick)
                return;
            for (int s = h; s < q.N; ++s)
            {
                const double t = H (v, s, 15 + q.partie);
                if (! peut (v, s) || ! l[s].on || t * 1.5 >= x)
                    continue;
                if (s % q.bt != 0 && t * 2.5 < x)
                    l[s] = Pas {};
                else if (l[s].roll <= 1)
                    l[s].roll = H (v, s, 17) < 0.6 ? 2 : 3;
            }
            return;
        }
        const int plafond = q.sorte[v] == Sorte::kick ? 2 : h;
        uint32_t poses = 0;
        for (int s = h, faits = 0; s < q.N && faits < plafond; ++s)
        {
            if (! on (v, s) || (poses >> s & 1u) != 0 || H (v, s, 18) * 0.85 + 0.03 >= x)
                continue;
            static constexpr int pas[] = { 2, -2, 3, -1, 1, -3 };
            const int k = static_cast<int> (H (v, s, 19 + q.partie) * 6.0);
            for (int essai = 0; essai < 6; ++essai)
                if (const int t = s + pas[(k + essai) % 6]; t >= h && deplacer (v, s, t))
                {
                    poses |= 1u << t;
                    ++faits;
                    break;
                }
        }
        // Un silence de la premiere moitie se remplit, pour que la phrase aille quelque part
        if (x > 0.5 && q.sorte[v] != Sorte::kick && H (v, 0, 21 + q.partie) < x - 0.3)
        {
            const int s = q.N - 1 - static_cast<int> (H (v, 0, 23) * 3.0);
            int modele = -1;
            for (int k = 0; k < q.N; ++k)
                modele = l[k].on ? k : modele;
            if (modele >= 0 && peut (v, s) && ! l[s].on)
            {
                l[s] = l[modele];
                l[s].roll = l[s].span = 1;
                l[s].vel = force (l[s].vel * 0.8);
            }
        }
    }
};
} // namespace dds::imprevu
