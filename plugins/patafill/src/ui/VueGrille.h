// Grille du fill (visuel anime) : une ligne par tag, les coups a leur place, la tete de lecture en orange,
// et la courbe d'accents dessous, redessinable a la souris.
#pragma once

#include "../PluginProcessor.h"
#include "Commun.h"

namespace pf::ui
{
class VueGrille final : public droz::ui::Visual, public juce::SettableTooltipClient
{
public:
    VueGrille (PluginProcessor& p, Selection& s);

    void draw (juce::Graphics& g, juce::Rectangle<float> zone, double secondes) override;

    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;

    std::function<void()> fillModifie;

private:
    juce::Rectangle<float> zoneCoups() const;
    juce::Rectangle<float> zoneAccents() const;
    juce::Rectangle<float> rectCoup (const Fill& f, int i) const;
    int ligneDe (const Fill& f, int i) const;
    int coupSous (juce::Point<float> p) const;
    bool editable() const;
    void dessinerAccents (const juce::MouseEvent& e);
    void menuCoup (int i);

    PluginProcessor& proc;
    Selection& selection;
    std::unique_ptr<Fill> edition; // copie en cours d'edition (velocite, accents)
    int coupGlisse = -1;
    float yDepart = 0.0f, velDepart = 0.0f;
    bool enAccents = false;
    static constexpr float largeurEtiquettes = 72.0f, hauteurAccents = 54.0f;
};
} // namespace pf::ui
