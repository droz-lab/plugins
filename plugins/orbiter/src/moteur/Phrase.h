// 0.21 (Zomban 25/12 : « les motifs sont pensés sur 1 mesure ; un pattern sur 3 mesures avec une variation sur la 4,
// puis la mesure 8, différente car l'accord est différent ; des notes tenues qui glissent sur la mesure suivante »).
// Le plan de phrase : la cellule de la mesure 1 posee sur la grille (A A A B), la variation reecrite sur l'accord qui
// tombe dessous, et des liaisons au passage de barre quand la note tenue est juste sur l'accord suivant.
// Tout se fait en fonctions (pas de gamme au-dessus de la fondamentale de l'accord sous la note) : la cellule recopiee
// se re-realise d'elle-meme sur chaque accord. Pur, sans etat, deterministe (graine).
#pragma once

#include "Harmonie.h"
#include "Types.h"

#include <droz/gen/hasard.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace gen
{
enum class PlanPhrase { aucun = 0, aaab = 1, aaabaaac = 2, abac = 3 };
inline constexpr int nbPlansPhrase = 4;

/** Ce que joue chaque mesure : la cellule (mesure 0) telle quelle (variation 0), ou reecrite (1 = B, 2 = C). */
struct MesurePlan
{
    int variation = 0;
};

/** Le plan sur `mesures` mesures. Rien en dessous de 4 mesures (la grille est deja courte). */
inline std::vector<MesurePlan> planDePhrase (int mesures, PlanPhrase p)
{
    std::vector<MesurePlan> v ((size_t) std::max (0, mesures));
    if (p == PlanPhrase::aucun || mesures < 4)
        return v;
    for (int m = 0; m < mesures; ++m)
    {
        const int dans = m % 4, groupe = m / 4;
        auto& x = v[(size_t) m];
        switch (p)
        {
            case PlanPhrase::aaab: x.variation = dans == 3 ? 1 : 0; break;
            case PlanPhrase::aaabaaac: x.variation = dans == 3 ? (groupe % 2 == 0 ? 1 : 2) : 0; break;
            case PlanPhrase::abac: x.variation = dans == 1 ? 1 : (dans == 3 ? 2 : 0); break;
            case PlanPhrase::aucun: break;
        }
    }
    return v;
}

namespace detail
{
inline double tirer (uint64_t g, uint64_t a) noexcept
{
    return (double) (droz::gen::hacher (g ^ (a * 0x9E3779B97F4A7C15ull)) >> 11) * (1.0 / 9007199254740992.0);
}

/** La classe (0-11) de la fondamentale de l'accord a t. */
inline int racineA (const Harmonie& h, double t) noexcept
{
    const int c = h.caseA (t + 1.0e-6);
    return h.fondamentale (h.cases[(size_t) std::max (0, c)].accord);
}

/** Le pas (au-dessus de la fondamentale de l'accord a t, dans l'octave de `pres`) qui donne la hauteur la plus proche
    de la classe `cible`. */
inline int pasVers (const Harmonie& h, double t, int cible, int pres) noexcept
{
    const int r = racineA (h, t);
    int hauteur = pres - ((((pres - cible) % 12) + 12) % 12);
    if (pres - hauteur > 6)
        hauteur += 12;
    int pas = 0, reste = 0;
    h.distance (r, hauteur, pas, reste);
    return pas;
}

/** Hauteur realisee d'une note en fonction (fondamentale prise pres de son registre d'origine). */
inline int realiser (const Harmonie& h, const NoteFonction& n) noexcept
{
    if (n.fixe)
        return n.hauteurOrigine;
    int r = racineA (h, n.debut);
    const int centre = n.hauteurOrigine;
    const int haut = h.hauteur (r, n.pas, n.reste);
    // meme octave que l'origine
    int x = haut;
    while (x < centre - 6) x += 12;
    while (x > centre + 6) x -= 12;
    return x;
}

inline bool noteDeLAccord (const Harmonie& h, double t, int hauteur) noexcept
{
    const int r = racineA (h, t);
    for (int pas : { 0, 2, 4 })
        if (((h.hauteur (r, pas, 0) - hauteur) % 12 + 12) % 12 == 0)
            return true;
    return false;
}
} // namespace detail

/** Applique le plan : la mesure 0 de l'idee est la cellule ; les mesures A la recopient, B et C la reecrivent.
    `poly` : accords, pad (variations de voicing et de rythme plutot que de ligne). `liaisons` : 0 a 1. */
inline void appliquerPhrase (std::vector<NoteFonction>& notes, const Harmonie& h, int mesures, PlanPhrase p, float liaisons,
                             bool poly, uint64_t graine, bool frappesCourtes = false)
{
    using detail::tirer;
    if (mesures < 4 || notes.empty())
        return;
    const auto plan = planDePhrase (mesures, p);
    const bool avecPlan = p != PlanPhrase::aucun;
    std::vector<NoteFonction> cellule;
    for (const auto& n : notes)
        if (n.debut < 4.0 - 1.0e-9)
            cellule.push_back (n);
    if (cellule.empty())
        return;
    std::vector<NoteFonction> sortie;
    if (avecPlan)
    {
        sortie.reserve (cellule.size() * (size_t) mesures + 8);
        int sorteB = -1; // la facon vraiment jouee par B, que C ne reprend pas
        for (int m = 0; m < mesures; ++m)
        {
            const double base = 4.0 * m;
            std::vector<NoteFonction> mesure;
            for (auto n : cellule)
            {
                n.debut += base;
                n.fin = std::min (n.fin + base, base + 4.0); // chaque copie tient dans sa mesure (les liaisons prolongent)
                mesure.push_back (n);
            }
            const int var = plan[(size_t) m].variation;
            if (var > 0)
            {
                // la variation depend de l'accord sous la mesure : sur un autre accord, une autre variation
                const auto& acc = h.cases[(size_t) std::max (0, h.caseA (base + 1.0e-6))].accord;
                const uint64_t g = droz::gen::hacher (graine ^ (0xB0B0ull + 131ull * (uint64_t) var + 7919ull * (uint64_t) acc.degre
                                                                + 104729ull * (uint64_t) (acc.alteration + 8)));
                // B et C ne prennent jamais la meme sorte
                int sorte = (int) (tirer (g, 1) * 4.0) % 4;
                if (var == 2 && sorte == sorteB)
                    sorte = (sorte + 1 + (int) (tirer (g, 2) * 3.0)) % 4;
                if (poly && frappesCourtes && sorte == 1) // Frappe : jamais d'accord tenu
                    sorte = sorte == sorteB ? 2 : 0;
                if (var == 1)
                    sorteB = sorte;
                std::sort (mesure.begin(), mesure.end(), [] (const NoteFonction& a, const NoteFonction& b) { return a.debut < b.debut; });
                const double milieu = base + 2.0;
                if (! poly)
                {
                    switch (sorte)
                    {
                        case 0: // relance : les dernieres notes approchent la fondamentale de l'accord suivant
                        {
                            const double tSuivant = std::fmod (base + 4.0, std::max (4.0, h.cycle));
                            const int cible = detail::racineA (h, tSuivant);
                            int touchees = 0;
                            for (auto it = mesure.rbegin(); it != mesure.rend() && touchees < 2; ++it)
                            {
                                if (it->fixe || it->debut < milieu)
                                    break;
                                const int pres = detail::realiser (h, *it);
                                const int dir = touchees == 0 ? (tirer (g, 3) < 0.5 ? -1 : 1) : (tirer (g, 4) < 0.5 ? -2 : 2);
                                it->pas = (int16_t) (detail::pasVers (h, it->debut, cible, pres) + dir);
                                it->reste = 0;
                                ++touchees;
                            }
                            break;
                        }
                        case 1: // depouillee : la seconde moitie perd ses ornements, la derniere note tient
                        {
                            mesure.erase (std::remove_if (mesure.begin(), mesure.end(),
                                                          [milieu] (const NoteFonction& n) { return n.debut >= milieu && n.poids >= 2; }),
                                          mesure.end());
                            if (! mesure.empty())
                                mesure.back().fin = std::max (mesure.back().fin, base + 4.0);
                            break;
                        }
                        case 2: // contour : la seconde moitie monte (ou descend) d'une octave ou d'une tierce
                        {
                            const int n7 = h.nbNotesGamme();
                            const int saut = tirer (g, 5) < 0.5 ? n7 : 2;
                            for (auto& n : mesure)
                                if (n.debut >= milieu && ! n.fixe)
                                    n.pas = (int16_t) (n.pas + saut);
                            break;
                        }
                        default: // elan : une double croche ajoutee juste avant la barre, sur la note de l'accord suivant
                        {
                            if (! mesure.empty())
                            {
                                auto x = mesure.back();
                                if (! x.fixe)
                                {
                                    x.debut = base + 3.75;
                                    x.fin = base + 4.0;
                                    x.poids = 3;
                                    const double tSuivant = std::fmod (base + 4.0, std::max (4.0, h.cycle));
                                    x.pas = (int16_t) detail::pasVers (h, x.debut, detail::racineA (h, tSuivant), detail::realiser (h, mesure.back()));
                                    x.reste = 0;
                                    mesure.erase (std::remove_if (mesure.begin(), mesure.end(), [&] (const NoteFonction& n) { return n.debut >= base + 3.75 - 1.0e-9; }),
                                                  mesure.end());
                                    for (auto& n : mesure)
                                        n.fin = std::min (n.fin, base + 3.75);
                                    mesure.push_back (x);
                                }
                            }
                            break;
                        }
                    }
                }
                else
                {
                    switch (sorte)
                    {
                        case 0: // renversement : le voicing monte d'une tierce
                            for (auto& n : mesure)
                                if (! n.fixe)
                                    n.pas = (int16_t) (n.pas + 2);
                            break;
                        case 1: // une seule frappe : la premiere, tenue jusqu'a la barre
                        {
                            const double premier = mesure.front().debut;
                            mesure.erase (std::remove_if (mesure.begin(), mesure.end(), [premier] (const NoteFonction& n) { return n.debut > premier + 1.0e-6; }),
                                          mesure.end());
                            for (auto& n : mesure)
                                n.fin = base + 4.0;
                            break;
                        }
                        case 2: // poussee : la derniere frappe avancee d'une croche (anticipation)
                        {
                            const double dernier = mesure.back().debut;
                            if (dernier - base >= 1.0)
                                for (auto& n : mesure)
                                    if (std::abs (n.debut - dernier) < 1.0e-6)
                                    {
                                        n.debut -= 0.5;
                                        n.fin = std::max (n.fin - 0.5, n.debut + 0.25);
                                    }
                            break;
                        }
                        default: // respiration : la seconde moitie se tait
                            mesure.erase (std::remove_if (mesure.begin(), mesure.end(), [milieu] (const NoteFonction& n) { return n.debut >= milieu; }),
                                          mesure.end());
                            for (auto& n : mesure)
                                n.fin = std::min (n.fin, milieu);
                            break;
                    }
                }
            }
            for (auto& n : mesure)
                sortie.push_back (n);
        }
    }
    else
        sortie = notes;
    // pad, accords : une note recopiee qui finit a la barre et reprend a l'identique sur le meme accord reste tenue
    if (avecPlan && poly)
    {
        std::sort (sortie.begin(), sortie.end(), [] (const NoteFonction& a, const NoteFonction& b) { return a.debut < b.debut; });
        for (size_t i = 0; i < sortie.size(); ++i)
        {
            auto& a = sortie[i];
            const double barre = std::round (a.fin / 4.0) * 4.0;
            if (std::abs (a.fin - barre) > 1.0e-6 || barre >= 4.0 * mesures - 1.0e-6
                || h.caseA (barre - 1.0e-6) != h.caseA (barre + 1.0e-6))
                continue;
            for (size_t k = i + 1; k < sortie.size() && sortie[k].debut < barre + 1.0e-6; ++k)
            {
                const auto& b = sortie[k];
                if (std::abs (b.debut - barre) < 1.0e-6 && b.pas == a.pas && b.reste == a.reste && b.fixe == a.fixe
                    && b.hauteurOrigine == a.hauteurOrigine)
                {
                    a.fin = b.fin;
                    sortie.erase (sortie.begin() + (std::ptrdiff_t) k);
                    break;
                }
            }
        }
    }

    // Liaisons : la derniere note d'une mesure, tenue jusqu'a la barre, se prolonge sur la premiere note de la mesure
    // suivante quand elle est juste sur son accord (dose = part des barres)
    if (! poly && liaisons > 0.0f)
    {
        std::sort (sortie.begin(), sortie.end(), [] (const NoteFonction& a, const NoteFonction& b) { return a.debut < b.debut; });
        for (int m = 0; m + 1 < mesures; ++m)
        {
            const double barre = 4.0 * (m + 1);
            if (tirer (graine ^ 0x71E5ull, (uint64_t) m) >= liaisons)
                continue;
            int avant = -1, apres = -1;
            for (int i = 0; i < (int) sortie.size(); ++i)
            {
                const auto& n = sortie[(size_t) i];
                if (n.debut < barre - 1.0e-9 && n.fin >= barre - 0.26)
                    avant = i;
                if (apres < 0 && std::abs (n.debut - barre) < 1.0e-6)
                    apres = i;
            }
            if (avant < 0 || apres < 0 || sortie[(size_t) avant].fixe || sortie[(size_t) apres].fixe)
                continue;
            const int hauteur = detail::realiser (h, sortie[(size_t) avant]);
            if (! detail::noteDeLAccord (h, barre, hauteur))
                continue;
            sortie[(size_t) avant].fin = std::max (sortie[(size_t) avant].fin, sortie[(size_t) apres].fin);
            sortie[(size_t) avant].liee = 1; // l'interprete ne la coupe pas a la case
            sortie.erase (sortie.begin() + apres);
        }
    }
    std::sort (sortie.begin(), sortie.end(), [] (const NoteFonction& a, const NoteFonction& b) { return a.debut < b.debut; });
    notes = std::move (sortie);
}
} // namespace gen
