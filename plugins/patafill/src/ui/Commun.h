// Petites briques d'interface communes aux vues de Patafill. Habillage : ui/Patafora.h (exception voulue par yoy).
#pragma once

#include "../moteur/Types.h"

#include "Patafora.h"

#include <functional>

namespace pf::ui
{
inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

/** Pastille de tag : une couleur de piste Patafora par tag. */
inline juce::Colour couleurTag (Tag t) { return pf::look::colours::track (static_cast<int> (t)); }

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

/** Potard compact (libelle, valeur, info-bulle) : le pf::look::Knob a une taille reduite. */
inline constexpr int petitLarge = 58, petitHaut = 74;

inline void reglerPotard (pf::look::Knob& k, double mini, double maxi, double pas, double defaut, const juce::String& suffixe, double centre = 0.0)
{
    k.slider.setRange (mini, maxi, pas);
    if (centre > 0.0)
        k.slider.setSkewFactorFromMidPoint (centre);
    k.slider.setDoubleClickReturnValue (true, defaut);
    k.slider.setTextValueSuffix (suffixe);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, petitLarge, 16);
}
} // namespace pf::ui
