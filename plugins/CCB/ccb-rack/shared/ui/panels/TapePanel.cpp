#include "TapePanel.h"

namespace ccb
{

namespace
{
    using IDs = TapeProcessor::IDs;
    namespace col = colours;
    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    constexpr float W = (float) CCBModuleLayout::baseWidth;
    constexpr float H = (float) CCBModuleLayout::baseHeight;
}

TapePanel::TapePanel (const Context& ctx, const TapeProcessor& tape, ScopeTap&, const juce::String& version)
    : CCBModuleLayout ({ "TAPE", "magnetic memory unit", col::magenta, version }, ctx,
                       fr ("Ampleur du RND : faible = petites variations autour du réglage, 100 % = tirage complet."),
                       fr ("Tire de nouveaux réglages dans des plages musicales. Output, Bypass, Auto Gain "
                           "et Oversampling ne bougent jamais.")),
      reels ({ [st = &ctx.state] { const int s = (int) st->getRawParameterValue (IDs::speed)->load();
                                   return s == 0 ? 7.5f : (s == 2 ? 30.0f : 15.0f); },
               [st = &ctx.state] { return st->getRawParameterValue (IDs::wow)->load() * 0.01f; },
               [&tape] { return tape.getWowDisplay(); },
               [st = &ctx.state] { return st->getRawParameterValue (IDs::bypass)->load() < 0.5f; } }),
      drive    (ctx.state, IDs::drive,   "Drive", fr ("Saturation de la bande. Les aigus saturent avant les graves.")),
      tone     (ctx.state, IDs::tone,    "Tone",  fr ("Plus sombre <-> plus brillant (pivot 1 kHz)."), col::cyan, true),
      speed    (ctx.state, IDs::speed,   "Speed", { "7.5", "15", "30" },
                fr ("Vitesse de bande (ips) : 7.5 sombre et gras, 15 neutre, 30 ouvert et précis.")),
      autoGain (ctx.state, IDs::autoGain, "AUTO GAIN",
                fr ("Compense le volume : monter le Drive colore sans juste faire monter le niveau.")),
      wow      (ctx.state, IDs::wow,     "Wow",     fr ("Ondulation lente de la hauteur, irrégulière comme une vieille platine."), col::magenta),
      flutter  (ctx.state, IDs::flutter, "Flutter", fr ("Tremblement rapide de la hauteur (6 à 12 Hz)."), col::magenta),
      wowRate  (ctx.state, IDs::wowRate, "Rate",    fr ("Vitesse du wow (0.3 à 2 Hz)."), col::magenta),
      drift    (ctx.state, IDs::stereoDrift, "Drift", fr ("Décale le wow et le flutter entre gauche et droite : élargit et rend flou."), col::magenta),
      hiss     (ctx.state, IDs::hiss,    "Hiss",   fr ("Souffle de bande, filtré selon la vitesse. 0 = coupé.")),
      mix     (ctx.state, ctx.mixID.isNotEmpty() ? ctx.mixID : juce::String (IDs::mix), ctx.mixID.isNotEmpty() ? ctx.mixName : juce::String ("Mix"),
               ctx.mixID.isNotEmpty() ? ctx.mixTooltip : fr ("Dosage entre le son d'origine et le son bande.")),
      output   (ctx.state, IDs::output,  "Output", fr ("Volume de sortie (-24 à +12 dB).")),
      oversampling (ctx.state, IDs::oversampling, "Oversampling", { "1x", "2x", "4x" },
                fr ("Suréchantillonnage de la saturation : moins de repliement, plus de calcul. "
                    "1x : aucun délai. 2x et 4x : environ 1 ms de délai, compensé par le DAW.")),
      bypass   (ctx.state, IDs::bypass,  "BYPASS", fr ("Contourne l'effet, sans clic."), col::magenta),
      amount   (ctx.state, ctx.rndAmountID, "Amount",
                fr ("Ampleur du RND : faible = petites variations autour du réglage, 100 % = tirage complet."),
                col::magenta, false, CCBKnob::Style::linear)
{
    // Tout est en facade : ni tiroir, ni rangee de potards du gabarit commun.
    setDrawerEnabled (false);
    knobRow.setVisible (false);

    for (auto* c : std::initializer_list<juce::Component*> { &reels, &drive, &tone, &speed, &autoGain, &wow, &flutter,
                                                             &wowRate, &drift, &hiss, &mix, &output, &oversampling,
                                                             &bypass, &rnd, &amount })
        addAndMakeVisible (c);

    TapeProcessor::addRandomRanges (randomizer);
    rnd.setColour (juce::TextButton::buttonOnColourId, col::magenta);
    rnd.setTooltip (fr ("Tire de nouveaux réglages dans des plages musicales. Output, Bypass, Auto Gain "
                        "et Oversampling ne bougent jamais."));
    rnd.onClick = [this] { randomize(); };
    addRndLink (rnd, amount);

    resized();
    tick();
}

juce::String TapePanel::footerHints() const
{
    return fr ("double-clic = valeur par défaut");
}

void TapePanel::paint (juce::Graphics& g)
{
    using L = CCBLookAndFeel;
    L::drawBackground (g, getLocalBounds().toFloat());

    // En-tete
    g.setFont (L::titleFont (30.0f));
    g.setColour (col::magenta);
    g.drawText ("CCB", juce::Rectangle<float> (24.0f, 14.0f, 80.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::text);
    g.drawText ("// TAPE", juce::Rectangle<float> (92.0f, 14.0f, 200.0f, 40.0f), juce::Justification::centredLeft);
    g.setColour (col::dim);
    g.setFont (L::monoFont (14.0f));
    g.drawText ("magnetic memory unit", juce::Rectangle<float> (232.0f, 22.0f, 240.0f, 28.0f), juce::Justification::centredLeft);
    g.drawText ("v" + info.version, juce::Rectangle<float> (W - 124.0f, 22.0f, 100.0f, 28.0f), juce::Justification::centredRight);

    L::drawPanel (g, satPanel, "Saturation", col::cyan);
    L::drawPanel (g, modPanel, "Modulation", col::magenta);
    L::drawPanel (g, outPanel, "Sortie", col::cyan);

    g.setColour (col::dim);
    g.setFont (L::monoFont (13.0f));
    g.drawText (getFooter(), juce::Rectangle<float> (24.0f, H - 24.0f, W - 48.0f, 20.0f), juce::Justification::centredLeft);
}

void TapePanel::resized()
{
    reels.setBounds (16, 68, (int) W - 32, 178);

    const float top = 258.0f, height = H - top - 30.0f, gap = 12.0f;
    const float pw = (W - 32.0f - 2.0f * gap) / 3.0f;
    satPanel = { 16.0f, top, pw, height };
    modPanel = { 16.0f + pw + gap, top, pw, height };
    outPanel = { 16.0f + 2.0f * (pw + gap), top, pw, height };

    auto inner = [] (juce::Rectangle<float> r) { return r.withTrimmedTop (36.0f).reduced (14.0f, 6.0f).toNearestInt(); };

    // Saturation : 2 potards, puis vitesse et auto gain
    {
        auto a = inner (satPanel);
        auto row = a.removeFromTop (128);
        const int w = row.getWidth() / 2;
        drive.setBounds (row.removeFromLeft (w).reduced (8, 0));
        tone.setBounds (row.reduced (8, 0));
        a.removeFromTop (10);
        speed.setBounds (a.removeFromTop (52));
        a.removeFromTop (12);
        autoGain.setBounds (a.removeFromTop (32).withSizeKeepingCentre (150, 32));
    }

    // Modulation : grille 2 x 2
    {
        auto a = inner (modPanel);
        const int rh = a.getHeight() / 2, w = a.getWidth() / 2;
        auto r1 = a.removeFromTop (rh), r2 = a;
        wow.setBounds (r1.removeFromLeft (w).reduced (12, 4));
        flutter.setBounds (r1.reduced (12, 4));
        wowRate.setBounds (r2.removeFromLeft (w).reduced (12, 4));
        drift.setBounds (r2.reduced (12, 4));
    }

    // Sortie : 3 potards, oversampling + bypass, RND + amount
    {
        auto a = inner (outPanel);
        auto row = a.removeFromTop (112);
        const int w = row.getWidth() / 3;
        hiss.setBounds (row.removeFromLeft (w).reduced (4, 0));
        mix.setBounds (row.removeFromLeft (w).reduced (4, 0));
        output.setBounds (row.reduced (4, 0));
        a.removeFromTop (8);
        auto r2 = a.removeFromTop (52);
        bypass.setBounds (r2.removeFromRight (86).withTrimmedTop (20).reduced (2, 0));
        r2.removeFromRight (10);
        oversampling.setBounds (r2);
        a.removeFromTop (14);
        auto r3 = a.removeFromTop (44);
        rnd.setBounds (r3.removeFromLeft (86).withTrimmedTop (8).reduced (2, 0));
        r3.removeFromLeft (14);
        amount.setBounds (r3);
    }
}

} // namespace ccb
