#pragma once

#include "Pattern.h"
#include <juce_core/juce_core.h>

namespace shaper
{

/** Generateur de patterns musicaux (pas de hasard brut).

    Chaque style a son vocabulaire (rythmes, formes, ratchets) et le hasard reste
    dans ses regles. Le resultat respecte :
      - la grille du pattern (nombre de pas, resolution, mode) : jamais de ratchet
        en triolet quand la grille est binaire ;
      - Chaos (0..1) : proportion des pas remplaces (faible = legere variation du
        pattern actuel, 100 % = pattern tout neuf) ;
      - Densite (0..1) : pattern aere -> pattern hache ;
      - les verrous : pas verrouilles (jamais touches) et dimensions verrouillees
        (Rythme / Niveaux / Formes / Ratchets gardes tels quels). */
class Generator
{
public:
    enum class Style { pump = 0, gate, pluck, broken, stutter, glitch, euclid };
    static constexpr int numStyles = 7;
    static juce::StringArray styleNames();
    static juce::String styleDescription (Style);

    struct Settings
    {
        Style style = Style::pump;
        float chaos = 1.0f;
        float density = 0.5f;
        bool lockRhythm = false, lockLevel = false, lockShape = false, lockRatchet = false;
    };

    /** Proposition pour un pas, decomposee en dimensions. */
    struct Cell
    {
        bool on = true;
        float level = 1.0f;     // 0..1
        Step shape;             // normalisee (point le plus haut = 1)
        int ratchet = 1;
    };

    static Pattern generate (const Pattern& current, const Settings&, juce::Random&);

    /** Proposition brute d'un style (tous les pas, avant Chaos et verrous). Pour les tests. */
    static std::vector<Cell> propose (const Pattern& grid, Style, float density, juce::Random&);

    /** Ratchets permis pour une grille (pas de 3 en binaire, ...). */
    static std::vector<int> allowedRatchets (GridMode);

    /** Decompose un pas existant en dimensions. */
    static Cell decompose (const Step&);
    static Step compose (const Cell&);
};

} // namespace shaper
