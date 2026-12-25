// Les coups de fond que le Drum Sequencer annonce (boson.h, TypeEvenement::annonce). Il connait la suite : quand il
// parle, l'elan ne part que devant un coup annonce, donc jamais sur un fill ni un roll. Fil audio, taille fixe.
#pragma once

#include <array>
#include <cmath>
#include <cstdint>

namespace ddm
{
class Annonces
{
public:
    struct Coup
    {
        double date = 0.0;
        float force = 0.0f, place = 0.0f; // place : noires libres avant le coup, sur la meme note
        uint8_t note = 0;
        bool fin = false, neuf = false, libre = true;
        bool vu = false;                  // l'elan est decide : une annonce repetee ne le relance pas
        bool venu = false;                // la note est arrivee
    };

    void noter (int note, float force, bool fin, float place, double date) noexcept
    {
        Coup* ici = trouver (note, date);
        if (force <= 0.0f)
        {
            if (ici != nullptr)
                ici->libre = true;
            return;
        }
        if (ici != nullptr)
        {
            ici->neuf = true;
            if (! ici->vu)
            {
                ici->force = force;
                ici->fin = fin;
                ici->place = place;
            }
            return;
        }
        ici = &coups[0];
        for (auto& c : coups)
        {
            if (c.libre)
            {
                ici = &c;
                break;
            }
            if (c.date > ici->date)
                ici = &c; // table pleine : le plus lointain cede sa place
        }
        *ici = { date, force, place, (uint8_t) note, fin, true, false, false, false };
    }

    /** Une note est jouee : etait-elle annoncee ? */
    void arrivee (int note, double date) noexcept
    {
        if (auto* c = trouver (note, date))
            c->venu = true;
    }

    /** Debut de bloc. Le transport a saute : seules restent les annonces arrivees avec ce bloc. `passe (note, venu)`
        est appele pour chaque coup dont l'heure est passee. */
    template <typename F>
    void avancer (double ppq, bool saut, F&& passe) noexcept
    {
        for (auto& c : coups)
        {
            if (c.libre)
                continue;
            if ((saut && ! c.neuf) || c.date > ppq + 16.0)
                c.libre = true;
            else if (c.date < ppq - 0.1)
            {
                c.libre = true;
                if (! saut)
                    passe ((int) c.note, c.venu);
            }
            c.neuf = false;
        }
    }
    void oublier() noexcept { coups = {}; }

    Coup* trouver (int note, double date) noexcept
    {
        for (auto& c : coups)
            if (! c.libre && c.note == note && std::abs (c.date - date) < 0.04)
                return &c;
        return nullptr;
    }

    std::array<Coup, 64> coups {};
};
} // namespace ddm
