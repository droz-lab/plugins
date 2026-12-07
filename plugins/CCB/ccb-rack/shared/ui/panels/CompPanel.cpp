#include "CompPanel.h"

namespace ccb
{

namespace
{
    using IDs = CompProcessor::IDs;
    namespace col = colours;
    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    const juce::Colour accent = col::amber;

    /** Opto : une ampoule et sa cellule. VCA : une puce. FET : un transistor. */
    void drawModelIcon (juce::Graphics& g, int i, juce::Rectangle<float> r, juce::Colour c, bool)
    {
        juce::Path p;
        const float cx = r.getCentreX(), cy = r.getCentreY(), h = r.getHeight();
        if (i == 0)
        {
            p.addEllipse (juce::Rectangle<float> (h * 0.7f, h * 0.7f).withCentre ({ r.getX() + h * 0.4f, cy - h * 0.05f }));
            p.addRectangle (r.getRight() - h * 0.5f, cy - h * 0.3f, h * 0.45f, h * 0.6f);
            for (int k = -1; k <= 1; ++k)
            {
                p.startNewSubPath (r.getX() + h * 0.85f, cy + (float) k * h * 0.18f);
                p.lineTo (r.getRight() - h * 0.6f, cy + (float) k * h * 0.18f);
            }
        }
        else if (i == 1)
        {
            auto b = juce::Rectangle<float> (h * 1.1f, h * 0.8f).withCentre ({ cx, cy });
            p.addRoundedRectangle (b, 2.0f);
            for (int k = 0; k < 3; ++k)
            {
                const float x = b.getX() + b.getWidth() * (0.25f + 0.25f * (float) k);
                p.startNewSubPath (x, b.getY()); p.lineTo (x, b.getY() - h * 0.15f);
                p.startNewSubPath (x, b.getBottom()); p.lineTo (x, b.getBottom() + h * 0.15f);
            }
        }
        else
        {
            p.addEllipse (juce::Rectangle<float> (h * 0.9f, h * 0.9f).withCentre ({ cx, cy }));
            p.startNewSubPath (cx - h * 0.15f, cy - h * 0.3f); p.lineTo (cx - h * 0.15f, cy + h * 0.3f);
            p.startNewSubPath (cx - h * 0.15f, cy - h * 0.15f); p.lineTo (cx + h * 0.25f, cy - h * 0.35f);
            p.startNewSubPath (cx - h * 0.15f, cy + h * 0.15f); p.lineTo (cx + h * 0.25f, cy + h * 0.35f);
        }
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

CompPanel::CompPanel (const Context& ctx, const CompProcessor& c, const juce::String& meterSourceID, const juce::String& version)
    : CCBModuleLayout ({ "COMP", "glue & breath unit", accent, version }, ctx,
                       fr ("Ampleur du RND : faible = petites variations, 100 % = tirage complet. All Buttons seulement au-delà de 70 %."),
                       fr ("Tire de nouveaux réglages dans des plages musicales (le modèle peut changer). "
                           "Output, Bypass, Auto Makeup, Makeup et Link ne bougent jamais.")),
      screen (ctx.state, c, meterSourceID, accent),
      model (ctx.state, IDs::mode,
             { { "OPTO", fr ("OPTO : cellule optique, feedback. Genou très doux, ~4:1 max. Release en 2 temps + mémoire. "
                             "Couleur : tube, harmoniques paires.") },
               { "VCA",  fr ("VCA : feedforward, ratio exact. Peak <-> RMS, genou, auto release. Couleur : transfo, punch.") },
               { "FET",  fr ("FET : feedback, attaque éclair. Ratio 4 / 8 / 12 / 20 + All Buttons. "
                             "Couleur : grain, harmoniques impaires, présence médium.") } },
             drawModelIcon, accent, CCBModeIcons::Style::inlineLabel),
      allButtons (ctx.state, IDs::allButtons, "ALL BUTTONS",
                  fr ("Mode « tous les boutons enfoncés » du FET : ratio extrême, genou bizarre, distorsion et pompage agressifs."),
                  col::magenta),
      thresholdValue (ctx.state, IDs::threshold, {}, accent),
      ratioValue (ctx.state, IDs::ratio, {}, accent),
      attack  (ctx.state, IDs::attack,  "Attack",
               fr ("Vitesse de réaction. VCA : 0.1 à 100 ms. FET : 20 µs à 1 ms (courbe 1176). "
                   "Opto : échelle autour de ~10 ms, plus lent <-> plus rapide."), accent),
      release (ctx.state, IDs::release, "Release",
               fr ("Vitesse de relâchement. VCA : 10 ms à 2 s. FET : 50 ms à 1.1 s. "
                   "Opto : 1re phase affichée (~60 ms), puis phase lente de 0.5 à 5 s selon l'historique."), accent),
      color   (ctx.state, IDs::color,   "Color",  fr ("Dose la saturation propre au modèle. 0 = quasi propre, 100 % = bien coloré."), accent),
      makeup  (ctx.state, IDs::makeup,  "Makeup", fr ("Gain de compensation manuel (0 à +24 dB)."), accent),
      mix     (ctx.state, IDs::mix,     "Mix",    fr ("Compression parallèle : dosage entre le son d'origine et le son compressé."), accent),
      knee    (ctx.state, IDs::knee,    "Knee",   fr ("Douceur de l'entrée en compression (VCA). Fixe en Opto et FET."), accent),
      detect  (ctx.state, IDs::detect,  "Detect", fr ("Détection Peak (nerveuse) <-> RMS (plus musicale). VCA uniquement."), accent),
      scHpf   (ctx.state, IDs::scHpf,   "SC HPF", fr ("Filtre passe-haut sur la détection : le grave ne fait plus tout pomper."), accent),
      link    (ctx.state, IDs::stereoLink, "Link", fr ("0 % : gauche et droite compressés séparément. 100 % : détection liée, image stable."), accent),
      autoRelease (ctx.state, IDs::autoRelease, "AUTO REL",
                   fr ("Release automatique dépendant du programme : rapide sur les transitoires, lent sur les sons tenus (VCA)."), accent),
      autoMakeup (ctx.state, IDs::autoMakeup, "AUTO MAKEUP",
                  fr ("Compensation automatique estimée d'après Threshold et Ratio. S'ajoute au Makeup."), accent)
{
    thresholdValue.caption = "Threshold";
    ratioValue.caption = "Ratio";
    thresholdValue.setTooltip (fr ("Seuil (-60 à 0 dB) : cliquer pour le taper, glisser pour le régler. Aussi : point de seuil de la courbe."));
    ratioValue.setTooltip (fr ("Force de la compression : cliquer pour la taper, glisser pour la régler. En FET, crans 4 / 8 / 12 / 20."));
    allButtons.setName ("All Buttons");

    setScreen (screen);
    setModeIcons (model, 300);
    addHeaderItem (allButtons, 120);
    addReadout (thresholdValue, 260);
    addReadout (ratioValue, 260);

    for (auto* k : { &attack, &release, &color, &makeup, &mix })
        knobRow.addCell (*k);

    drawer.preferredWidth = 380;
    drawer.addRow ({ &knee, &detect, &scHpf, &link }, 98);
    drawer.addRow ({ &autoRelease, &autoMakeup }, 32);

    CompProcessor::addRandomRanges (randomizer);
    finishLayout();
    tick();
}

void CompPanel::updateForMode (int m)
{
    mode = juce::jlimit (0, 2, m);
    const bool isVca = mode == 1, isFet = mode == 2;
    // Inactifs : grises mais gardent leur valeur
    knee.setEnabled (isVca);
    detect.setEnabled (isVca);
    autoRelease.setEnabled (isVca);
    allButtons.setVisible (isFet);
    // Les textes d'Attack / Release / Ratio dependent du modele
    for (auto* k : { &attack, &release })
        k->repaint();
    ratioValue.repaint();
}

void CompPanel::tick()
{
    const int m = juce::roundToInt (context.state.getRawParameterValue (IDs::mode)->load());
    if (m != mode)
        updateForMode (m);
    CCBModuleLayout::tick();
}

} // namespace ccb
