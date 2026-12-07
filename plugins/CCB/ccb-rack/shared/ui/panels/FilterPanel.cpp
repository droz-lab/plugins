#include "FilterPanel.h"

namespace ccb
{

namespace
{
    using IDs = FilterProcessor::IDs;
    namespace col = colours;
    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    const juce::Colour accent = col::violet;

    FilterScreen::Source screenSource (FilterProcessor& f, const juce::String& analyzerID, std::function<float()> intensity)
    {
        FilterScreen::Source s;
        s.intensity      = std::move (intensity);
        s.readAnalyzer   = [&f] (float* d, int n) { return f.readAnalyzer (d, n); };
        s.drift          = [&f] (int fi, int c) { return f.getDriftOctaves (fi, c); };
        s.hostRate       = [&f] { return f.getHostRate(); };
        s.processingRate = [&f] { return f.getProcessingRate(); };
        s.analyzerParamID = analyzerID;
        return s;
    }

    /** Ladder : quatre poles en escalier. Diode : courbe asymetrique. Clean : pente nette. */
    void drawModeIcon (juce::Graphics& g, int i, juce::Rectangle<float> r, juce::Colour c, bool)
    {
        juce::Path p;
        if (i == 0)
        {
            for (int k = 0; k < 4; ++k)
            {
                const float x = r.getX() + r.getWidth() * (0.1f + 0.24f * (float) k);
                p.addRoundedRectangle (x, r.getY() + r.getHeight() * (0.15f + 0.17f * (float) k),
                                       r.getWidth() * 0.16f, r.getHeight() * (0.7f - 0.17f * (float) k), 1.5f);
            }
        }
        else if (i == 1)
        {
            p.startNewSubPath (r.getX(), r.getCentreY() + r.getHeight() * 0.1f);
            p.quadraticTo (r.getX() + r.getWidth() * 0.45f, r.getY(), r.getX() + r.getWidth() * 0.6f, r.getY() + r.getHeight() * 0.2f);
            p.lineTo (r.getRight(), r.getBottom());
        }
        else
        {
            p.startNewSubPath (r.getX(), r.getY() + r.getHeight() * 0.3f);
            p.lineTo (r.getX() + r.getWidth() * 0.55f, r.getY() + r.getHeight() * 0.3f);
            p.lineTo (r.getRight(), r.getBottom());
        }
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

FilterPanel::FilterPanel (const Context& ctx, FilterProcessor& f, const juce::String& analyzerID, const juce::String& version)
    : CCBModuleLayout ({ "FILTER", "frequency erosion unit", accent, version }, ctx,
                       fr ("Ampleur du RND : faible = petites variations, 100 % = tirage complet "
                           "(seul cas où le HP peut dépasser 1 kHz et le LP descendre sous 800 Hz)."),
                       fr ("Tire de nouveaux réglages dans des plages musicales. Output, Bypass, Auto Gain "
                           "et Oversampling ne bougent jamais.")),
      screen (ctx.state, screenSource (f, analyzerID, ctx.intensity)),
      modes (ctx.state, IDs::mode,
             { { "LADDER", fr ("Ladder : rond et chaud, la résonance chante.") },
               { "DIODE",  fr ("Diode : acide, nasillard, mordant.") },
               { "CLEAN",  fr ("Clean : découpe propre, sans saturation. Passage d'un mode à l'autre en fondu de 20 ms.") } },
             drawModeIcon, accent, CCBModeIcons::Style::inlineLabel),
      drive   (ctx.state, IDs::drive,   "Drive",  fr ("Pousse le signal dans les filtres (jusqu'à +24 dB) : plus de grain et de vie. Sans effet en Clean."), accent),
      drift   (ctx.state, IDs::drift,   "Drift",  fr ("Instabilité analogique : les coupures dérivent lentement, différemment à gauche et à droite."), accent),
      spread  (ctx.state, IDs::spread,  "Spread", fr ("Écarte les coupures gauche / droite (jusqu'à une demi-octave chacune) : élargit l'image."), accent, true),
      mix     (ctx.state, ctx.mixID.isNotEmpty() ? ctx.mixID : juce::String (IDs::mix), ctx.mixID.isNotEmpty() ? ctx.mixName : juce::String ("Mix"),
               ctx.mixID.isNotEmpty() ? ctx.mixTooltip : fr ("Dosage entre le son d'origine et le son filtré."), accent),
      resComp (ctx.state, IDs::resComp, "Res Comp", fr ("Garde le grave quand la résonance monte. 0 % = ladder brut : le reste du son s'efface sous le pic."), accent),
      autoGain (ctx.state, IDs::autoGain, "AUTO GAIN", fr ("Compense le volume : monter le Drive colore sans juste faire monter le niveau."), accent),
      analyzer (ctx.state, analyzerID, "ANALYSEUR", fr ("Analyseur de spectre de la sortie, derrière la courbe."), col::acid),
      oversampling (ctx.state, IDs::oversampling, "Oversampling", { "1x", "2x", "4x" },
                    fr ("Suréchantillonnage des filtres saturés : moins de repliement, plus de calcul. "
                        "1x : aucun délai. 2x et 4x : environ 1 ms de délai, compensé par le DAW."), accent)
{
    setScreen (screen);
    setModeIcons (modes, 330);

    for (auto* k : { &drive, &drift, &spread, &mix })
        knobRow.addCell (*k);

    drawer.addRow ({ &resComp }, 98);
    drawer.addRow ({ &autoGain, &analyzer }, 32);
    drawer.addRow ({ &oversampling }, 46);

    FilterProcessor::addRandomRanges (randomizer);
    finishLayout();
    tick();
}

} // namespace ccb
