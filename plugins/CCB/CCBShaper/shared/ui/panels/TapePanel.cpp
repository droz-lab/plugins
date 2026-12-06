#include "TapePanel.h"

namespace ccb
{

namespace
{
    using IDs = TapeProcessor::IDs;
    namespace col = colours;
    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    const juce::Colour accent = col::cyan;

    /** Icone de vitesse : une bobine et 1, 2 ou 3 traits de mouvement. */
    void drawSpeedIcon (juce::Graphics& g, int i, juce::Rectangle<float> r, juce::Colour c, bool)
    {
        const float rad = juce::jmin (r.getHeight(), r.getWidth()) * 0.42f;
        const auto ctr = juce::Point<float> (r.getX() + rad + 1.0f, r.getCentreY());
        juce::Path p;
        p.addEllipse (juce::Rectangle<float> (rad * 2.0f, rad * 2.0f).withCentre (ctr));
        p.addEllipse (juce::Rectangle<float> (rad * 0.6f, rad * 0.6f).withCentre (ctr));
        for (int k = 0; k <= i; ++k)
        {
            const float y = ctr.y - rad * 0.6f + (float) k * rad * 0.6f;
            p.startNewSubPath (ctr.x + rad + 3.0f, y);
            p.lineTo (r.getRight(), y);
        }
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    float speedIps (juce::AudioProcessorValueTreeState& st)
    {
        const int s = (int) st.getRawParameterValue (IDs::speed)->load();
        return s == 0 ? 7.5f : (s == 2 ? 30.0f : 15.0f);
    }
}

TapePanel::TapePanel (const Context& ctx, const TapeProcessor& tape, ScopeTap& tap, const juce::String& version)
    : CCBModuleLayout ({ "TAPE", "magnetic memory unit", accent, version }, ctx,
                       fr ("Ampleur du RND : faible = petites variations autour du réglage, 100 % = tirage complet."),
                       fr ("Tire de nouveaux réglages dans des plages musicales. Output, Bypass, Auto Gain "
                           "et Oversampling ne bougent jamais.")),
      screen ({ [st = &ctx.state] { return speedIps (*st); },
                [&tape] { return tape.getWowDisplay(); },
                [st = &ctx.state] { return st->getRawParameterValue (IDs::wow)->load() * 0.01f; },
                [st = &ctx.state] { return st->getRawParameterValue (IDs::flutter)->load() * 0.01f; },
                [st = &ctx.state] { return st->getRawParameterValue (IDs::drive)->load() * 0.01f; },
                [st = &ctx.state] { return st->getRawParameterValue (IDs::bypass)->load() < 0.5f; },
                [&tap] (float* d, int n) { return tap.read (d, n); },
                ctx.hostRate },
              ctx.state, IDs::drive, IDs::wow, accent),
      speed (ctx.state, IDs::speed,
             { { "7.5 IPS", fr ("7.5 ips : sombre et gras, grave gonflé, plus de wow.") },
               { "15 IPS",  fr ("15 ips : la vitesse neutre du studio.") },
               { "30 IPS",  fr ("30 ips : ouvert et précis, très peu de wow.") } },
             drawSpeedIcon, accent, CCBModeIcons::Style::inlineLabel),
      driveValue (ctx.state, IDs::drive, {}, accent),
      wowValue   (ctx.state, IDs::wow, {}, col::magenta),
      drive   (ctx.state, IDs::drive,   "Drive",   fr ("Saturation de la bande. Les aigus saturent avant les graves."), accent),
      tone    (ctx.state, IDs::tone,    "Tone",    fr ("Plus sombre <-> plus brillant (pivot 1 kHz)."), accent, true),
      wow     (ctx.state, IDs::wow,     "Wow",     fr ("Ondulation lente de la hauteur, irrégulière comme une vieille platine."), col::magenta),
      flutter (ctx.state, IDs::flutter, "Flutter", fr ("Tremblement rapide de la hauteur (6 à 12 Hz)."), col::magenta),
      hiss    (ctx.state, IDs::hiss,    "Hiss",    fr ("Souffle de bande, filtré selon la vitesse. 0 = coupé."), accent),
      mix     (ctx.state, IDs::mix,     "Mix",     fr ("Dosage entre le son d'origine et le son bande."), accent),
      wowRate (ctx.state, IDs::wowRate, "Wow Rate", fr ("Vitesse du wow (0.3 à 2 Hz)."), col::magenta),
      drift   (ctx.state, IDs::stereoDrift, "Drift", fr ("Décale le wow et le flutter entre gauche et droite : élargit et rend flou."), col::magenta),
      autoGain (ctx.state, IDs::autoGain, "AUTO GAIN",
                fr ("Compense le volume : monter le Drive colore sans juste faire monter le niveau."), accent),
      oversampling (ctx.state, IDs::oversampling, "Oversampling", { "1x", "2x", "4x" },
                    fr ("Suréchantillonnage de la saturation : moins de repliement, plus de calcul. "
                        "1x : aucun délai. 2x et 4x : environ 1 ms de délai, compensé par le DAW."), accent)
{
    screen.setTooltip (fr ("Glisser : Drive (horizontal) et Wow (vertical). Maj + glisser = réglage fin. "
                           "Double-clic = valeurs par défaut."));
    driveValue.caption = "Drive";
    wowValue.caption = "Wow";
    driveValue.setTooltip (fr ("Drive : cliquer pour taper une valeur, glisser pour régler."));
    wowValue.setTooltip (fr ("Wow : cliquer pour taper une valeur, glisser pour régler."));

    setScreen (screen);
    setModeIcons (speed, 330);
    addReadout (driveValue, 260);
    addReadout (wowValue, 260);

    for (auto* k : { &drive, &tone, &wow, &flutter, &hiss, &mix })
        knobRow.addCell (*k);

    drawer.addRow ({ &wowRate, &drift }, 98);
    drawer.addRow ({ &autoGain }, 32);
    drawer.addRow ({ &oversampling }, 46);

    TapeProcessor::addRandomRanges (randomizer);
    finishLayout();
    tick();
}

} // namespace ccb
