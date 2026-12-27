#pragma once
// Courbe de phrase (22/12, Zomban : « les courbes peuvent aussi etre pensees et integrees aux generateurs »).
// Une courbe CC ecrite par le generateur EN MEME TEMPS que ses notes : elle nait des evenements de la phrase (attaques,
// hauteurs, longueurs, fills), se repete avec elle, se developpe en fin de phrase (le tour B du A A B A), suit l'energie
// et le drop (fermee pendant la respiration, ouverte a l'impact). Commune a Orbiter et au Drum Sequencer.
//
// Sans etat, sans allocation, deterministe : on peut l'appeler du fil audio. Chaque plugin choisit sa forme par role.
// Valeurs de 0 a 1 ; le plugin les traduit en CC (base +/- dose).

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace droz::phrase
{
/** Ce que la courbe fait des evenements. */
enum class Forme : int
{
    plate = 0,  // aucune forme : seulement energie, developpement et drop
    accents,    // s'ouvre sur chaque attaque (selon son poids) puis retombe sur la duree de la note : filtre de basse, acid
    contour,    // suit la hauteur de la note qui sonne (glisse vers la suivante) : brillance d'un lead, d'un arpege
    ouverture,  // monte lentement sur la phrase et redescend : pads, drones, accords
    paliers,    // garde le poids du dernier coup jusqu'au suivant : longueur des percs
    creux       // se creuse sur chaque coup et remonte : sidechain sur le kick
};

/** Un evenement de la phrase, en noires depuis le debut de la phrase. poids et hauteur de 0 a 1. */
struct Evenement
{
    double debut = 0.0, fin = 0.0;
    float poids = 1.0f;
    float hauteur = 0.5f;
};

/** Ou en est le morceau. Toutes les dates dans le meme repere que `position` (noires de l'hote). */
struct Contexte
{
    double position = 0.0;     // maintenant
    double periode = 16.0;     // longueur de la phrase (en noires) : la courbe se repete avec elle
    int tour = 0;              // numero du tour de la phrase (cycle)
    int tailleGroupe = 4;      // A A B A sur 4 tours ; 0 : pas de developpement
    float energie = 0.5f;      // 0 a 1 (0.5 = neutre)
    double respirationDebut = -1.0, respirationFin = -1.0; // silence avant l'impact d'un drop (-1 : aucun)
    double impact = -1.0;      // date de l'impact du dernier drop (-1 : aucun)
};

struct Reglages
{
    Forme forme = Forme::accents;
    float profondeur = 1.0f;     // 0 a 1 : combien la forme bouge autour du repos
    float developpement = 0.5f;  // 0 a 1 : combien le tour B (fin de groupe) s'ecarte
    float repos = 0.35f;         // valeur sans evenement
};

namespace detail
{
inline float borne (float v) noexcept { return std::isfinite (v) ? std::clamp (v, 0.0f, 1.0f) : 0.5f; }
inline double dansPhrase (const Contexte& c) noexcept
{
    const double p = c.periode > 0.0 ? c.periode : 16.0;
    const double x = std::fmod (c.position, p);
    return x < 0.0 ? x + p : x;
}
} // namespace detail

/** La forme seule (0 a 1), avant energie, developpement et drop. `ev` trie par debut, `nb` evenements. */
inline float forme (const Reglages& r, const Contexte& c, const Evenement* ev, int nb) noexcept
{
    const double t = detail::dansPhrase (c);
    const double p = c.periode > 0.0 ? c.periode : 16.0;
    const float repos = detail::borne (r.repos), prof = detail::borne (r.profondeur);
    switch (r.forme)
    {
        case Forme::plate:
            return repos;
        case Forme::ouverture:
        {
            constexpr double deuxPi = 6.283185307179586;
            const float s = (float) (0.5 - 0.5 * std::cos (deuxPi * t / p));
            return detail::borne (repos + prof * (1.0f - repos) * s);
        }
        case Forme::accents:
        case Forme::creux:
        {
            // l'attaque la plus forte encore audible : saut, puis retombee exponentielle sur la duree de la note
            float m = 0.0f;
            for (int i = 0; i < nb; ++i)
            {
                const auto& e = ev[i];
                double dt = t - e.debut;
                if (dt < 0.0)
                    dt += p; // une note de la fin de phrase sonne encore au debut du tour suivant
                const double duree = std::max (0.2, std::min (0.5, e.fin - e.debut) * 0.6);
                if (dt < 0.0 || dt > duree * 3.0)
                    continue;
                m = std::max (m, std::clamp (e.poids, 0.0f, 1.0f) * (float) std::exp (-dt / duree));
            }
            if (r.forme == Forme::creux)
                return detail::borne (1.0f - prof * m);
            return detail::borne (repos + prof * (1.0f - repos) * m);
        }
        case Forme::contour:
        case Forme::paliers:
        {
            // la note qui sonne, ou la derniere commencee ; contour glisse vers la suivante sur la derniere croche
            int derniere = -1;
            for (int i = 0; i < nb; ++i)
                if (ev[i].debut <= t)
                    derniere = i;
            if (nb <= 0)
                return repos;
            if (derniere < 0)
                derniere = nb - 1; // avant la premiere note : la fin du tour precedent
            const auto& e = ev[derniere];
            float v = r.forme == Forme::paliers ? e.poids : e.hauteur;
            if (r.forme == Forme::contour && derniere + 1 < nb)
            {
                const auto& s = ev[derniere + 1];
                const double glisse = 0.5;
                if (s.debut - t < glisse && s.debut > t)
                    v += (s.hauteur - v) * (float) (1.0 - (s.debut - t) / glisse);
            }
            return detail::borne (repos + prof * (std::clamp (v, 0.0f, 1.0f) - repos));
        }
    }
    return repos;
}

/** Energie, developpement de fin de groupe et drop appliques a une valeur de forme (aussi a une courbe dessinee). */
inline float moduler (float v, const Reglages& r, const Contexte& c) noexcept
{
    v = detail::borne (v);
    // energie : 0.5 neutre ; haute = plus ouvert, basse = plus ferme
    const float e = detail::borne (c.energie);
    v = detail::borne (v + 0.3f * (e - 0.5f) * (0.5f + v));
    // developpement : le tour B (avant-dernier du groupe) s'ecarte, surtout sur sa seconde moitie
    if (c.tailleGroupe >= 2 && c.tour >= 0 && (c.tour % c.tailleGroupe) == c.tailleGroupe - 2)
    {
        const double p = c.periode > 0.0 ? c.periode : 16.0;
        const float x = (float) (detail::dansPhrase (c) / p);
        const float d = detail::borne (r.developpement) * std::clamp ((x - 0.4f) / 0.6f, 0.0f, 1.0f);
        v = detail::borne (v + d * 0.5f * (1.0f - v));
    }
    // drop : la courbe se ferme pendant la respiration, puis s'ouvre en grand a l'impact et retombe sur une mesure
    if (c.respirationDebut >= 0.0 && c.respirationFin > c.respirationDebut && c.position >= c.respirationDebut
        && c.position < c.respirationFin)
    {
        const float x = (float) ((c.position - c.respirationDebut) / (c.respirationFin - c.respirationDebut));
        v *= 1.0f - 0.8f * std::clamp (x * 2.0f, 0.0f, 1.0f);
    }
    if (c.impact >= 0.0 && c.position >= c.impact && c.position < c.impact + 4.0)
    {
        const float x = (float) ((c.position - c.impact) / 4.0);
        v = detail::borne (v + (1.0f - v) * (1.0f - x) * (1.0f - x));
    }
    return detail::borne (v);
}

/** La courbe complete : forme puis moduler. */
inline float valeur (const Reglages& r, const Contexte& c, const Evenement* ev, int nb) noexcept
{
    return moduler (forme (r, c, ev, nb), r, c);
}

/** Valeur (0 a 1) vers un CC : base 0-127, dose 0-1 autour de la base. */
inline int versCc (float v, int base, float dose) noexcept
{
    const float x = (float) base + std::clamp (dose, 0.0f, 1.0f) * 127.0f * (detail::borne (v) - 0.5f);
    return std::clamp ((int) std::lround (x), 0, 127);
}
} // namespace droz::phrase
