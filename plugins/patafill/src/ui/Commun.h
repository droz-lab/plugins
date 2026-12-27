// Petites briques d'interface communes aux vues de Patafill. Habillage : ui/Patafora.h (exception voulue par yoy).
#pragma once

#include "../moteur/Types.h"

#include "Patafora.h"

#include <algorithm>
#include <functional>
#include <vector>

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

/** Sons joues par un fill (une lane par son), ranges par tag puis par ordre du pool. Au plus maxLanes. */
inline constexpr int maxLanes = 8;
inline std::vector<int> lanesDuFill (const Fill& f, int nbSons, const std::function<Tag (int)>& tagDe)
{
    std::vector<int> l;
    for (int i = 0; i < f.nbCoups; ++i)
    {
        const int s = f.coups[i].son;
        if (s < nbSons && std::find (l.begin(), l.end(), s) == l.end())
            l.push_back (s);
    }
    std::stable_sort (l.begin(), l.end(), [&tagDe] (int a, int b) {
        const int ta = static_cast<int> (tagDe (a)), tb = static_cast<int> (tagDe (b));
        return ta != tb ? ta < tb : a < b;
    });
    return l;
}

/** Couleur d'une lane : une couleur Patafora par lane (deux caisses claires ne se confondent pas). */
inline juce::Colour couleurLane (int lane) { return pf::look::colours::track (lane); }

/** Un de (contour et trois points en diagonale) : le bouton « au hasard » des lanes et des courbes. */
inline void dessinerDe (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour couleur)
{
    r = r.withSizeKeepingCentre (std::min (r.getWidth(), r.getHeight()), std::min (r.getWidth(), r.getHeight()));
    g.setColour (couleur);
    g.drawRoundedRectangle (r.reduced (0.5f), r.getWidth() * 0.22f, 1.1f);
    const float p = std::max (1.6f, r.getWidth() * 0.16f);
    for (float t : { 0.28f, 0.5f, 0.72f })
        g.fillEllipse (r.getX() + r.getWidth() * t - p * 0.5f, r.getY() + r.getHeight() * t - p * 0.5f, p, p);
}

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
