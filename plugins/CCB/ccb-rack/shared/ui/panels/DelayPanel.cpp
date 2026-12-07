#include "DelayPanel.h"

namespace ccb
{

namespace
{
    using Dly = DelayProcessor;
    using IDs = Dly::IDs;
    namespace col = colours;

    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    const juce::Colour accent = col::coral;

    void drawModeIcon (juce::Graphics& g, int i, juce::Rectangle<float> icon, juce::Colour c, bool)
    {
        juce::Path p;
        const float cx = icon.getCentreX(), cy = icon.getCentreY(), iw = icon.getWidth(), ih = icon.getHeight();
        if (i == 0)
        {
            // Deux pistes paralleles
            p.startNewSubPath (icon.getX(), cy - ih * 0.22f); p.lineTo (icon.getRight(), cy - ih * 0.22f);
            p.startNewSubPath (icon.getX(), cy + ih * 0.22f); p.lineTo (icon.getRight(), cy + ih * 0.22f);
            for (int k = 0; k < 3; ++k)
            {
                const float x = icon.getX() + iw * (0.2f + 0.3f * (float) k);
                p.addEllipse (x - 1.5f, cy - ih * 0.22f - 1.5f, 3.0f, 3.0f);
                p.addEllipse (x - 1.5f, cy + ih * 0.22f - 1.5f, 3.0f, 3.0f);
            }
        }
        else if (i == 1)
        {
            // Zigzag gauche / droite
            p.startNewSubPath (icon.getX(), cy - ih * 0.4f);
            p.lineTo (icon.getX() + iw * 0.33f, cy + ih * 0.4f);
            p.lineTo (icon.getX() + iw * 0.66f, cy - ih * 0.4f);
            p.lineTo (icon.getRight(), cy + ih * 0.4f);
        }
        else
        {
            // Un point au centre, deux arcs sur les cotes
            p.addEllipse (cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
            p.addCentredArc (cx, cy, iw * 0.32f, ih * 0.45f, 0.0f, -2.4f, -0.75f, true);
            p.addCentredArc (cx, cy, iw * 0.32f, ih * 0.45f, 0.0f, 0.75f, 2.4f, true);
            p.addCentredArc (cx, cy, iw * 0.5f, ih * 0.6f, 0.0f, -2.5f, -0.65f, true);
            p.addCentredArc (cx, cy, iw * 0.5f, ih * 0.6f, 0.0f, 0.65f, 2.5f, true);
        }
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

DelayPanel::DelayPanel (const Context& ctx, const DelayProcessor& d, std::function<bool()> hostTempo, const juce::String& version)
    : CCBModuleLayout ({ "DELAY", "worn tape echo", accent, version }, ctx,
                       fr ("Ampleur du RND : faible = petites variations, élevé = tirage complet (feedback plus fort possible)."),
                       fr ("Tire de nouveaux réglages dans des plages musicales. En Sync, seules des divisions "
                           "musicales sont tirées. Output et Bypass ne bougent jamais.")),
      display (ctx.state, d, hostTempo, accent),
      delay (d), hasHostTempo (std::move (hostTempo)),
      modes (ctx.state, IDs::mode,
             { { "STEREO",    fr ("STEREO : gauche et droite répètent ensemble.") },
               { "PING-PONG", fr ("PING-PONG : les répétitions alternent entre gauche et droite.") },
               { "M-S",       fr ("MID-SIDE : le centre (Mid) et les côtés (Side) ont chacun leurs échos. "
                                  "Le potard Width devient M/S Focus.") } },
             drawModeIcon, accent, CCBModeIcons::Style::inlineLabel),
      timeMs   (ctx.state, IDs::time,     "Time",     fr ("Temps de retard libre (1 ms à 2 s). Clic sur l'étiquette de l'écran : passer en Sync."), accent),
      timeDiv  (ctx.state, IDs::division, "Time",     fr ("Temps synchronisé au tempo (1/64 à 2 mesures ; D = pointé, T = triolet). "
                                                         "Clic sur l'étiquette de l'écran : passer en ms."), accent),
      feedback (ctx.state, IDs::feedback, "Feedback", fr ("Quantité de répétitions (0 à 110 %). Au-delà de 100 % : auto-oscillation, "
                                                         "toujours contenue par une saturation douce."), accent),
      tone     (ctx.state, IDs::tone,     "Tone",     fr ("À gauche, les répétitions s'assombrissent ; à droite, elles s'amincissent "
                                                         "(jusqu'au téléphone). L'effet se cumule à chaque répétition."), accent, true),
      age      (ctx.state, IDs::age,      "Age",      fr ("Usure : wow & flutter, saturation de bande, perte d'aigus et léger souffle. "
                                                         "Chaque répétition est un peu plus usée que la précédente."), accent),
      width    (ctx.state, IDs::width,    "Width",    fr ("Largeur des répétitions : 0 % = mono, 100 % = normal, 150 % = plus large."), accent),
      msFocus  (ctx.state, IDs::msFocus,  "M/S Focus",fr ("-100 : seuls les échos du centre (Mid). +100 : seuls les échos des côtés "
                                                         "(Side, larges, disparaissent en mono). 0 : les deux."), accent, true),
      mix      (ctx.state, IDs::mix,      "Mix",      fr ("Dosage sec / répétitions. Jusqu'à 50 % le son sec reste à plein niveau."), accent),
      offset (ctx.state, IDs::offset, "Offset",
              fr ("Décale le temps de droite par rapport à la gauche (Stereo), ou du Side par rapport au Mid (Mid-Side) : "
                  "élargit et fait swinguer les échos. Aussi réglable avec la petite poignée de l'écran."), accent, true),
      duck (ctx.state, IDs::duck, "Ducking",
            fr ("Les répétitions s'effacent quand le son entrant joue et remontent dans les silences."), accent),
      timeChange (ctx.state, IDs::timeChange, "Time change", { "Tape", "Jump" },
                  fr ("Changement de temps. Tape : la bande glisse vers le nouveau temps (le pitch varie). "
                      "Jump : fondu propre vers le nouveau temps, sans variation de pitch."), accent),
      pingPongStart (ctx.state, IDs::pingPongStart, "Ping-pong start", { "L", "R" },
                     fr ("Côté de la première répétition en mode Ping-Pong."), accent)
{
    display.setTooltip (fr ("Poignée : glisser à l'horizontale = temps, à la verticale = feedback. "
                            "Maj + glisser = réglage fin. Double-clic = valeurs par défaut. "
                            "Clic sur l'étiquette en haut à gauche : Sync / ms."));
    setScreen (display);
    setModeIcons (modes, 330);

    knobRow.addCell ({ &timeMs, &timeDiv });
    knobRow.addCell (feedback);
    knobRow.addCell (tone);
    knobRow.addCell (age);
    knobRow.addCell ({ &width, &msFocus });
    knobRow.addCell (mix);

    drawer.addRow ({ &offset, &duck }, 98);
    drawer.addRow ({ &timeChange }, 46);
    drawer.addRow ({ &pingPongStart }, 46);

    finishLayout();
    tick();
}

void DelayPanel::tick()
{
    // Un seul potard visible a la fois : Time (ms ou division), Width ou M/S Focus
    auto& st = context.state;
    const bool sync = st.getRawParameterValue (IDs::sync)->load() > 0.5f;
    const bool ms = juce::roundToInt (st.getRawParameterValue (IDs::mode)->load()) == (int) Dly::Mode::midSide;
    timeDiv.setVisible (sync);
    timeMs.setVisible (! sync);
    msFocus.setVisible (ms);
    width.setVisible (! ms);
    CCBModuleLayout::tick();
}

juce::String DelayPanel::footerHints() const
{
    juce::String f;
    f << "tempo " << juce::String (delay.getTempo(), 1)
      << (hasHostTempo && hasHostTempo() ? fr (" BPM (hôte)") : fr (" BPM (défaut)"));
    f << fr ("  //  double-clic = défaut  //  Maj + glisser = réglage fin");
    return f;
}

void DelayPanel::randomize()
{
    auto& st = context.state;
    Randomizer r;
    Dly::addRandomRanges (r, st.getRawParameterValue (IDs::sync)->load() > 0.5f);
    r.randomize (st, st.getRawParameterValue (context.rndAmountID)->load() * 0.01f, rng);
}

} // namespace ccb
