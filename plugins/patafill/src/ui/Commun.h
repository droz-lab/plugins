// Petites briques d'interface communes aux vues de Patafill. Tout passe par droz::ui (docs/HABILLAGE.md).
#pragma once

#include "../moteur/Types.h"

#include <droz/ui.h>

#include <functional>

namespace pf::ui
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

/** Pastille de tag : couleurs de pistes de droz::ui (la 0, l'orange, reste reservee a ce qui joue). */
inline juce::Colour couleurTag (Tag t) { return droz::ui::colours::track (static_cast<int> (t) + 1); }

/** Selection partagee entre le pool, la forme d'onde, la grille et le panneau du son. */
struct Selection
{
    int son = -1;
    int coup = -1;
    std::vector<std::function<void()>> ecouteurs;

    void choisirSon (int s)
    {
        if (s == son)
            return;
        son = s;
        prevenir();
    }
    void prevenir()
    {
        for (auto& e : ecouteurs)
            e();
    }
};

/** Potard compact (libelle, valeur, info-bulle) : le droz::ui::Knob a une taille reduite. */
inline constexpr int petitLarge = 58, petitHaut = 74;

inline void reglerPotard (droz::ui::Knob& k, double mini, double maxi, double pas, double defaut, const juce::String& suffixe, double centre = 0.0)
{
    k.slider.setRange (mini, maxi, pas);
    if (centre > 0.0)
        k.slider.setSkewFactorFromMidPoint (centre);
    k.slider.setDoubleClickReturnValue (true, defaut);
    k.slider.setTextValueSuffix (suffixe);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, petitLarge, 16);
}
} // namespace pf::ui
