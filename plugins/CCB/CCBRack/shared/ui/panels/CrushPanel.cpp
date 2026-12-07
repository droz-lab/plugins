#include "CrushPanel.h"

namespace ccb
{

namespace
{
    using Crush = CrushProcessor;
    using IDs = Crush::IDs;
    namespace col = colours;

    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    const juce::Colour accent = col::electric;

    juce::String rateText (float hz, float host)
    {
        if (host > 0.0f && hz >= host * 0.999f)
            return "MAX " + juce::String (host / 1000.0f, 1) + " kHz";
        return hz >= 1000.0f ? juce::String (hz / 1000.0f, 1) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz";
    }

    void drawModeIcon (juce::Graphics& g, int i, juce::Rectangle<float> r, juce::Colour c, bool on)
    {
        // Le mode actif tremble en franges RVB, comme le reste de l'ecran de Crush
        if (on)
        {
            g.saveState();
            g.setOrigin ({ -1, 0 });
            drawCrushModeIcon (g, i, r, col::fringeRed.withAlpha (0.5f));
            g.setOrigin ({ 2, 0 });
            drawCrushModeIcon (g, i, r, col::fringeBlue.withAlpha (0.5f));
            g.restoreState();
        }
        drawCrushModeIcon (g, i, r, c);
    }
}

CrushPanel::CrushPanel (const Context& ctx, CrushProcessor& c, const juce::String& version)
    : CCBModuleLayout ({ "CRUSH", "broken converter unit", accent, version }, ctx,
                       fr ("Ampleur du RND : faible = petites variations, élevé = tirage complet (jusqu'à 2 bits et 500 Hz)."),
                       fr ("Tire de nouveaux réglages dans des plages musicales. Output, Bypass et Gate ne bougent jamais.")),
      pad ({ [&c] { return c.getEffectiveBits(); },
             [&c] { return c.getEffectiveRateHz(); },
             [&c] { return c.getHostRate(); },
             [&c] (float* in, float* out, int n) { return c.readScope (in, out, n); },
             [st = &ctx.state] { return st->getRawParameterValue (IDs::jitter)->load() * 0.01f; },
             [st = &ctx.state] { return st->getRawParameterValue (IDs::wander)->load() * 0.01f; },
             [st = &ctx.state] { return st->getRawParameterValue (IDs::bypass)->load() > 0.5f; } },
           ctx.state, IDs::bits, IDs::rate),
      crush (c),
      modes (ctx.state, IDs::mode,
             { { "LINEAR",  fr ("Linear : quantification classique, pas réguliers. Le crush numérique franc.") },
               { fr ("\xc2\xb5-LAW"), fr ("\xc2\xb5-law : quantification logarithmique (téléphone, vieux numérique). Les détails faibles "
                                          "sont conservés, les crêtes deviennent granuleuses.") },
               { "SAMPLER", fr ("Sampler : couleur des vieux samplers 12 bits. Entrée plus chaude, reconstruction légèrement "
                                "résonante. Le pad continue de fonctionner normalement.") } },
             drawModeIcon, accent, CCBModeIcons::Style::inlineLabel),
      bitsValue (ctx.state, IDs::bits, [] (float v) { return juce::String (v, 1) + " BIT"; }, accent),
      rateValue (ctx.state, IDs::rate, [&c] (float v) { return rateText (v, c.getHostRate()); }, accent),
      drive  (ctx.state, IDs::drive,  "Drive",  fr ("Gain d'entrée (0 à +24 dB) avec soft-clip doux : on attaque le crush plus fort, "
                                                    "comme on pousse l'entrée d'un vieux sampler."), accent),
      alias  (ctx.state, IDs::alias,  "Alias",  fr ("0 % : crush lisse, filtré comme un vieux convertisseur. "
                                                    "100 % : crush brut, escaliers et repliement métallique."), accent),
      jitter (ctx.state, IDs::jitter, "Jitter", fr ("Instabilité de l'horloge et de la quantification : le numérique devient sale et organique."), accent),
      wander (ctx.state, IDs::wander, "Wander", fr ("Le point Bits / Rate dérive lentement tout seul autour du réglage : le crush respire."), accent),
      mix    (ctx.state, IDs::mix,    "Mix",    fr ("Dosage entre le son d'origine et le son crushé."), col::cyan),
      spread (ctx.state, IDs::spread, "Spread", fr ("Décalage du rate et de l'horloge entre gauche et droite : crush stéréo large."), accent),
      gate   (ctx.state, IDs::gate,   "Gate",   fr ("Coupe doucement le signal crushé dans les silences (évite le grésillement de fond aux bits très bas)."), accent),
      dither (ctx.state, IDs::dither, "DITHER", fr ("Ajoute un dither TPDF avant la quantification : grain plus « bruit » que « distorsion »."), accent)
{
    pad.setTooltip (fr ("Glisser : Rate (horizontal) et Bits (vertical). Maj + glisser = réglage fin. "
                        "Double-clic = valeurs par défaut. Ligne pâle : entrée, ligne néon : sortie."));
    bitsValue.setTooltip (fr ("Résolution (1 à 24 bits, continu). Cliquer pour taper une valeur, glisser pour régler."));
    rateValue.setTooltip (fr ("Fréquence d'échantillonnage du crush (200 Hz à celle d'Ableton, continu). "
                              "Cliquer pour taper une valeur (ex. 8k ou 8000), glisser pour régler."));
    for (auto* v : { &bitsValue, &rateValue })
        v->rgbFringe = true;
    bitsValue.justification = juce::Justification::centredRight;
    rateValue.justification = juce::Justification::centredLeft;

    setScreen (pad);
    setModeIcons (modes, 330);
    addReadout (bitsValue, 320);
    addReadout (rateValue, 320);

    for (auto* k : { &drive, &alias, &jitter, &wander, &mix })
        knobRow.addCell (*k);

    drawer.addRow ({ &spread, &gate }, 104);
    drawer.addRow ({ &dither }, 30);

    Crush::addRandomRanges (randomizer);
    finishLayout();
    tick();
}

void CrushPanel::paintTitle (juce::Graphics& g, juce::Rectangle<float> ccbArea, juce::Rectangle<float> nameArea)
{
    // Titre avec franges RVB
    g.setFont (CCBLookAndFeel::titleFont (30.0f));
    g.setColour (col::fringeRed.withAlpha (0.5f));  g.drawText ("CCB", ccbArea.translated (-1.5f, 0.0f), juce::Justification::centredLeft);
    g.setColour (col::fringeBlue.withAlpha (0.5f)); g.drawText ("CCB", ccbArea.translated (1.5f, 0.0f), juce::Justification::centredLeft);
    g.setColour (accent);                            g.drawText ("CCB", ccbArea, juce::Justification::centredLeft);
    g.setColour (col::text);
    g.drawText ("// CRUSH", nameArea, juce::Justification::centredLeft);
}

void CrushPanel::paint (juce::Graphics& g)
{
    CCBModuleLayout::paint (g);

    // Separateur entre les deux valeurs neon
    const float cy = (float) bitsValue.getBounds().getCentreY();
    const float cx = (float) baseWidth * 0.5f;
    g.setColour (col::fringeRed.withAlpha (0.6f));
    g.fillEllipse (cx - 4.5f - 1.5f, cy - 4.5f, 9.0f, 9.0f);
    g.setColour (col::fringeBlue.withAlpha (0.6f));
    g.fillEllipse (cx - 4.5f + 1.5f, cy - 4.5f, 9.0f, 9.0f);
    g.setColour (accent);
    g.fillEllipse (cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);
}

juce::String CrushPanel::footerHints() const
{
    juce::String f;
    // Position effective (Wander)
    if (context.state.getRawParameterValue (IDs::wander)->load() > 0.05f)
        f << fr ("dérive : ") << juce::String (crush.getEffectiveBits(), 1) << " bit " << fr ("\xc2\xb7") << " "
          << rateText (crush.getEffectiveRateHz(), crush.getHostRate()) << "  //  ";
    f << fr ("pad : Maj = réglage fin, double-clic = défaut  //  clic sur une valeur = la taper");
    return f;
}

void CrushPanel::advanceScreen (float)
{
    pad.refreshNow();
    rateValue.repaint();   // le texte "MAX" depend de la frequence de l'hote
}

} // namespace ccb
