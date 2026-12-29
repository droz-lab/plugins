#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <droz/ui.h>
#include "../Common.h"

namespace breath::ui
{
    // Palette de l'habillage Droz (docs/HABILLAGE.md) : l'orange est la seule couleur vive des réglages.
    namespace colours
    {
        const juce::Colour bg      = droz::ui::colours::background;
        const juce::Colour panel   = droz::ui::colours::panel;
        const juce::Colour panel2  = droz::ui::colours::panel.interpolatedWith (droz::ui::colours::line, 0.45f);   // cases et boutons
        const juce::Colour raised  = droz::ui::colours::line;
        const juce::Colour line    = droz::ui::colours::line;
        const juce::Colour line2   = droz::ui::colours::line;
        const juce::Colour text    = droz::ui::colours::text;
        const juce::Colour text2   = droz::ui::colours::dim.interpolatedWith (droz::ui::colours::text, 0.35f);
        const juce::Colour text3   = droz::ui::colours::dim;
        const juce::Colour accent  = droz::ui::colours::accent;
        const juce::Colour onAccent = droz::ui::colours::surAccent;   // texte posé sur une couleur vive
        const juce::Colour clash   = droz::ui::colours::enregistre;    // rouge : conflit de fréquences (View masking)
        const juce::Colour warning = droz::ui::colours::evolution;
    }
    // « View masking » : zone rouge sous les deux spectres, d'autant plus vive que les pistes se gênent.
    // xOf / yOf donnent la position d'une bande et d'un niveau (dB) dans `area`.
    void drawClash (juce::Graphics& g, juce::Rectangle<float> area, const std::array<float, kNumBands>& own,
                    const std::array<float, kNumBands>& other,
                    const std::function<float (int)>& xOf, const std::function<float (float)>& yOf);

    constexpr float corner = droz::ui::metrics::corner;

    enum class Weight { regular, medium, semibold };

    // Version affichée : « 0.1 » (majeur.mineur).
    inline juce::String breathVersion()
    {
        const auto v = juce::StringArray::fromTokens (JucePlugin_VersionString, ".", "");
        return v.size() >= 2 ? v[0] + "." + v[1] : juce::String (JucePlugin_VersionString);
    }

    juce::Font font (float height, Weight w = Weight::regular);

    // Largeur d'un texte dans une police.
    float textWidth (const juce::Font& f, const juce::String& text);

    // Couleur de la heatmap pour une réduction (dB positifs).
    juce::Colour heat (float reductionDb);

    // Dessine une carte (fond + bord arrondis).
    void drawCard (juce::Graphics& g, juce::Rectangle<float> r);

    // Petit titre en capitales (« DRY / WET », « HIÉRARCHIE »…).
    void drawCaption (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r,
                      juce::Justification j = juce::Justification::centredLeft);

    // Habillage Droz, avec les noms de piste un peu plus grands et les étiquettes de Breath.
    class LookAndFeel final : public droz::ui::LookAndFeel
    {
    public:
        LookAndFeel();
        juce::Font getLabelFont (juce::Label&) override { return font (14.0f, Weight::semibold); }
    };
}
