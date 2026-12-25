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
        float force = 0.0f;
        uint8_t note = 0;
        bool fin = false, neuf = false, libre = true;
    };

    /** Rend vrai si l'annonce annule un coup (force 0) : un elan deja parti pour lui doit s'arreter. */
    bool noter (int note, float force, bool fin, double date) noexcept
    {
        Coup* place = nullptr;
        for (auto& c : coups)
            if (! c.libre && c.note == note && std::abs (c.date - date) < 0.02)
                place = &c;
        if (force <= 0.0f)
        {
            if (place != nullptr)
                place->libre = true;
            return true;
        }
        if (place == nullptr)
        {
            place = &coups[0];
            for (auto& c : coups)
            {
                if (c.libre)
                {
                    place = &c;
                    break;
                }
                if (c.date < place->date)
                    place = &c;
            }
        }
        *place = { date, force, (uint8_t) note, fin, true, false };
        return false;
    }

    /** Debut de bloc. Le transport a saute : seules restent les annonces arrivees avec ce bloc. */
    void avancer (double ppq, bool saut) noexcept
    {
        for (auto& c : coups)
        {
            if (c.date < ppq - 0.05 || (saut && ! c.neuf) || c.date > ppq + 16.0)
                c.libre = true;
            c.neuf = false;
        }
    }
    void oublier() noexcept { coups = {}; }

    std::array<Coup, 64> coups {};
};

/** La place d'un coup annonce dans la phrase, comme Devin::rang : fin de phrase d'abord, toujours la meme reponse. */
inline float rangAnnonce (double date, bool fin, double mesure, double barre) noexcept
{
    if (fin)
        return 0.04f;
    const double t = date + 0.02 - barre, plein = std::floor (t / mesure), dedans = t - plein * mesure;
    const auto m = (int64_t) (std::floor (barre / mesure + 0.1) + plein);
    const int huit = (int) (((m % 8) + 8) % 8);
    static constexpr float fins[] = { 0.52f, 0.36f, 0.44f, 0.28f, 0.48f, 0.4f, 0.56f, 0.32f };
    return dedans >= 0.5 * mesure ? fins[huit] : 0.6f + 0.6f * (fins[huit] - 0.28f) + (float) (dedans / mesure) * 0.2f;
}
} // namespace ddm
