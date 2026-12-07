#pragma once

#include "ui/CCBModuleLayout.h"
#include "dsp/FilterProcessor.h"
#include "FilterScreen.h"

namespace ccb
{

/** Panneau de module de CCB Filter.
    Ecran : courbe de reponse + analyseur ; HP et LP se reglent uniquement par leurs
    noeuds (horizontal = frequence, vertical = resonance, molette = pente, clic droit =
    on/off), frequences en texte neon cliquable pres de chaque noeud.
    Icones : Ladder / Diode / Clean. Facade : Drive, Drift, Spread, Mix.
    Tiroir : Res Comp, Auto Gain, Oversampling, Analyseur + Output, Bypass, RND. */
class FilterPanel : public CCBModuleLayout
{
public:
    FilterPanel (const Context&, FilterProcessor& filter, const juce::String& analyzerParamID, const juce::String& version);

    void advanceScreen (float seconds) override { screen.advance (seconds); }

    FilterScreen screen;

private:
    CCBModeIcons modes;
    CCBKnob drive, drift, spread, mix;
    CCBKnob resComp;
    CCBToggle autoGain, analyzer;
    CCBChoice oversampling;
};

} // namespace ccb
