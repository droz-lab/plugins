#pragma once

#include <algorithm>
#include <array>
#include <cmath>

/** 0.19 (demande Zomban) : les courbes bougent autour du potard, comme la modulation de Vital, et une courbe peut
    piloter les reglages d'une autre. Meme regle dans Droz Riff :
        valeur = potard + amount * (minimum + y * (maximum - minimum)), bornee a 0..1.
    Ici, seulement les calculs (sans JUCE) : le fil audio, l'apercu et les tests s'en servent tous. */
namespace relatif
{
inline float borne (float v, float lo, float hi) noexcept { return std::min (hi, std::max (lo, v)); }

/** Ecart de la courbe par rapport au potard. y : hauteur (0..1) ; moins, plus : -1..1 ; amount : 0..1.
    gain : energie (ecosysteme, Cosmogony) : en dessous de 1 la courbe se retire vers le potard, au-dessus elle s'ouvre
    sans depasser sa plage. */
inline float ecart (float y, float moins, float plus, float amount, float gain = 1.0f) noexcept
{
    const float lo = std::min (0.0f, std::min (moins, plus)), hi = std::max (0.0f, std::max (moins, plus));
    return amount * borne ((moins + y * (plus - moins)) * gain, lo, hi);
}

/** Les reglages d'une courbe qu'une autre courbe peut piloter. L'ordre est garde dans les projets (reglage oN_vers_reglage). */
enum Reglage : int { rAmount = 0, rVitesse, rPotard, rMinimum, rMaximum, rDecalage, rTilt, rSwing, rLissage, rFondu, rCouplage,
                     rGrain, rCoherence, rMacro1, rMacro2, rMacro3, rMacro4, nombreReglages };

inline const char* nomReglage (int r) noexcept
{
    static const char* noms[nombreReglages] = { "Amount", "Vitesse", "Potard", "Minimum", "Maximum", "Décalage", "Tilt", "Swing", "Lissage",
                                                "Fondu", "Couplage", "Grain", "Cohérence", "Macro 1", "Macro 2", "Macro 3", "Macro 4" };
    return noms[std::clamp (r, 0, (int) nombreReglages - 1)];
}

/** Vitesse : ecart +-0,5 = de 4 fois moins vite a 4 fois plus vite. */
inline float vitesse (float ecart) noexcept { return std::exp2 (borne (4.0f * ecart, -2.0f, 2.0f)); }

/** Qui pilote qui : vers[t] = courbe pilotee par t, -1 : aucune. */
template <size_t N>
bool ferme (const std::array<int, N>& vers, int t) noexcept
{
    int k = vers[(size_t) t];
    for (size_t pas = 0; pas < N && k >= 0; ++pas)
    {
        if (k == t)
            return true;
        k = vers[(size_t) k];
    }
    return false;
}

/** Coupe les boucles (elles sont refusees a la creation ; une automation peut quand meme en faire une), puis range les
    courbes : une courbe est calculee avant celle qu'elle pilote. Sans liaison, l'ordre est 0, 1, 2... */
template <size_t N>
void ordonner (std::array<int, N>& vers, std::array<int, N>& ordre) noexcept
{
    std::array<bool, N> boucle {}, fait {};
    for (size_t t = 0; t < N; ++t)
        boucle[t] = ferme (vers, (int) t);
    for (size_t t = 0; t < N; ++t)
        if (boucle[t])
            vers[t] = -1;
    for (size_t rang = 0; rang < N; ++rang)
        for (size_t t = 0; t < N; ++t)
        {
            bool pret = ! fait[t];
            for (size_t s = 0; pret && s < N; ++s)
                pret = fait[s] || vers[s] != (int) t;
            if (pret)
            {
                fait[t] = true;
                ordre[rang] = (int) t;
                break;
            }
        }
}
} // namespace relatif
