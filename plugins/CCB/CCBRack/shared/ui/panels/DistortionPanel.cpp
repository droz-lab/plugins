#include "DistortionPanel.h"

namespace ccb
{

namespace
{
    using Dist = DistortionProcessor;
    using IDs = Dist::IDs;
    namespace col = colours;
    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    const juce::Colour accent = col::ember;

    /** Icone : la vraie forme de la courbe de chaque mode, en miniature. */
    void drawModeIcon (juce::Graphics& g, int i, juce::Rectangle<float> r, juce::Colour c, bool)
    {
        const auto mode = static_cast<Dist::Mode> (i);
        const float gain = Dist::driveToGain (0.55f);
        juce::Path p;
        float peak = 0.0f;
        float ys[25];
        for (int k = 0; k <= 24; ++k)
        {
            ys[k] = Dist::transfer (mode, 0.5f, gain, 0.0f, -1.0f + 2.0f * (float) k / 24.0f);
            peak = juce::jmax (peak, std::abs (ys[k]));
        }
        const float s = peak > 0.0f ? 1.0f / peak : 1.0f;
        for (int k = 0; k <= 24; ++k)
        {
            const float x = r.getX() + r.getWidth() * (float) k / 24.0f;
            const float y = r.getCentreY() - ys[k] * s * r.getHeight() * 0.48f;
            if (k == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

DistortionPanel::DistortionPanel (const Context& ctx, Dist& d, ScopeTap& tap, const juce::String& version)
    : CCBModuleLayout ({ "DISTORTION", "harmonic grain unit", accent, version }, ctx,
                       fr ("Ampleur du RND : faible = petites variations autour du réglage, "
                           "100 % = tirage complet (le drive peut alors aller à fond)."),
                       fr ("Tire de nouveaux réglages dans des plages musicales. Output, Bypass et Oversampling ne bougent jamais.")),
      screen (ctx.state, d, [&tap] (float* p, int n) { return tap.read (p, n); }, accent),
      modes (ctx.state, IDs::mode,
             { { "SOFT",  fr ("Soft : doux et rond.") },
               { "TUBE",  fr ("Tube : chaud, asymétrique.") },
               { "DIODE", fr ("Diode : overdrive de pédale.") },
               { "FUZZ",  fr ("Fuzz : écrêtage dur.") },
               { "FOLD",  fr ("Fold : le signal se replie, métallique.") } },
             drawModeIcon, accent, CCBModeIcons::Style::inlineLabel),
      driveValue     (ctx.state, IDs::drive, {}, accent),
      characterValue (ctx.state, IDs::character, {}, accent),
      drive      (ctx.state, IDs::drive,      "Drive",
                  fr ("Gain avant la saturation (0 à +36 dB). Peu = chaleur, beaucoup = crunch."), accent),
      character  (ctx.state, IDs::character,  "Character",
                  fr ("Dureté de la courbe dans le mode choisi : à gauche plus rond, à droite plus franc."), accent),
      tight      (ctx.state, IDs::tight,      "Tight",
                  fr ("Coupe le grave AVANT la saturation pour qu'il ne bave pas. Monte-le si le bas devient boueux."), accent),
      tone       (ctx.state, IDs::tone,       "Tone", fr ("Plus sombre <-> plus brillant (pivot 1 kHz)."), accent, true),
      mix        (ctx.state, IDs::mix,        "Mix",
                  fr ("Dosage entre le son d'origine et le son saturé, sans décalage de phase."), accent),
      bias       (ctx.state, IDs::bias,       "Bias",
                  fr ("Décale le signal avant la courbe : asymétrie, harmoniques paires. 0 = symétrique. "
                      "Aussi réglable dans l'écran : Alt + glisser."), accent, true),
      downsample (ctx.state, IDs::downsample, "Downsample",
                  fr ("Réduit la fréquence d'échantillonnage (jusqu'à ~4 kHz) : salit le haut du spectre. Off par défaut."), accent),
      lowpass    (ctx.state, IDs::lowpass,    "Lowpass",
                  fr ("Passe-bas doux pour adoucir le grésillement. À fond (20 kHz), il disparaît."), accent),
      autoGain   (ctx.state, IDs::autoGain,   "AUTO GAIN",
                  fr ("Compense le volume : la distorsion ajoute du grain, pas juste du niveau."), accent),
      oversampling (ctx.state, IDs::oversampling, "Oversampling", Dist::oversamplingNames(),
                    fr ("Suréchantillonnage de la saturation : moins de repliement, plus de calcul. "
                        "1x : aucun délai. 2x à 8x : environ 1 à 1,5 ms de délai, compensé par le DAW."), accent)
{
    screen.setTooltip (fr ("Courbe de transfert : comment l'entrée (horizontal) devient la sortie (vertical). "
                           "Glisser : Drive (horizontal) et Character (vertical), Alt + glisser : Bias. "
                           "Maj = réglage fin, double-clic = défaut."));
    driveValue.caption = "Drive";
    characterValue.caption = "Character";
    driveValue.setTooltip (fr ("Drive : cliquer pour taper une valeur (0 à 100 %), glisser pour régler."));
    characterValue.setTooltip (fr ("Character : cliquer pour taper une valeur, glisser pour régler."));

    setScreen (screen);
    setModeIcons (modes, 500);
    addReadout (driveValue, 260);
    addReadout (characterValue, 260);

    for (auto* k : { &drive, &character, &tight, &tone, &mix })
        knobRow.addCell (*k);

    drawer.preferredWidth = 330;
    drawer.addRow ({ &bias, &downsample, &lowpass }, 98);
    drawer.addRow ({ &autoGain }, 32);
    drawer.addRow ({ &oversampling }, 46);

    Dist::addRandomRanges (randomizer);
    finishLayout();
    tick();
}

} // namespace ccb
