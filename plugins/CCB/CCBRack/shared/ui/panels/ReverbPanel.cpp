#include "ReverbPanel.h"

namespace ccb
{

namespace
{
    using Rev = ReverbProcessor;
    using IDs = Rev::IDs;
    namespace col = colours;
    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    const juce::Colour accent = col::fogBlue;
    constexpr int sectionsHeight = 236;
}

ReverbPanel::ReverbPanel (const Context& ctx, const ReverbProcessor& r, std::function<bool()> hostTempo, const juce::String& version)
    : CCBModuleLayout ({ "REVERB", "fog hall memory unit", accent, version }, ctx,
                       fr ("Ampleur du RND : faible = petites variations autour du réglage, élevé = tirage complet "
                           "(decay au-delà de 8 s et changement de caractère seulement à Amount élevé)."),
                       fr ("Tire de nouveaux réglages dans des plages musicales (decay 1 à 8 s, mix 15 à 50 %). "
                           "Output, Bypass et Freeze ne bougent jamais.")),
      screen (ctx.state, r, [&r] { return r.getTempo(); }),
      reverb (r), hasHostTempo (std::move (hostTempo)),
      decay      (ctx.state, IDs::decay,     "Decay",     fr ("Temps de réverbération (RT60) : 0,2 à 20 s. Le réglage est respecté à la mesure près."), accent),
      size       (ctx.state, IDs::size,      "Size",      fr ("Taille de la salle : longueur des lignes et des premières réflexions. Change sans clic (glissement doux)."), accent),
      predelayMs (ctx.state, IDs::predelay,  "Pre-delay", fr ("Silence avant la reverb (0 à 500 ms) : garde l'attaque du synthé nette."), accent),
      predelayDiv(ctx.state, IDs::predelayDiv, "Pre-delay", fr ("Pré-délai synchronisé au tempo de l'hôte (1/64 à 1/2 ; T = triolet, D = pointé)."), accent),
      diffusion  (ctx.state, IDs::diffusion, "Diffusion", fr ("Densité de l'attaque de la reverb : 0 % = échos distincts, 100 % = brume immédiate."), accent),
      erLevel    (ctx.state, IDs::erLevel,   "ER Level",  fr ("Niveau des premières réflexions de la salle (à fond à gauche : coupées)."), accent),
      sync       (ctx.state, IDs::predelaySync, "SYNC",   fr ("Pré-délai en divisions de tempo (allumé) ou en millisecondes (éteint)."), accent),
      focusLow   (ctx.state, IDs::focusLow,  "Focus Lo",  fr ("Coupe-bas sur l'entrée de la reverb (12 dB/oct) : le grave reste sec. Aussi réglable à l'écran."), accent),
      focusHigh  (ctx.state, IDs::focusHigh, "Focus Hi",  fr ("Coupe-haut sur l'entrée de la reverb (12 dB/oct). Aussi réglable à l'écran."), accent),
      damping    (ctx.state, IDs::damping,   "Damping",   fr ("Au-dessus de cette fréquence, les aigus de la queue s'éteignent plus vite : une salle plus douce."), accent),
      bassMult   (ctx.state, IDs::bassMult,  "Bass Mult", fr ("Multiplie le decay dans le grave (sous ~220 Hz) : 0,5x = grave court et propre, 2x = grave qui gronde."), accent, true),
      character  (ctx.state, IDs::character, "Character", { "Modern", "Vintage" },
                  fr ("Modern : pleine bande, lisse. Vintage : esprit des premières réverbs numériques (moteur à 24 kHz, "
                      "grain, bande limitée, modulation plus marquée). Passage en fondu, la queue repart à zéro."), accent),
      modDepth   (ctx.state, IDs::modDepth,  "Depth",     fr ("Profondeur de la modulation des lignes : la queue chorusse doucement et perd son côté métallique."), accent),
      modRate    (ctx.state, IDs::modRate,   "Rate",      fr ("Vitesse de la modulation (0,05 à 5 Hz), avec une part aléatoire."), accent),
      width      (ctx.state, IDs::width,     "Width",     fr ("Largeur de la reverb : 0 % = mono, 100 % = naturel, 150 % = élargie."), accent),
      duckAmount (ctx.state, IDs::duckAmount, "Duck",     fr ("La reverb s'efface quand le synthé joue et s'épanouit dans les silences."), accent),
      duckRelease(ctx.state, IDs::duckRelease, "Release", fr ("Vitesse à laquelle la reverb revient après le jeu (50 ms à 2 s)."), accent),
      freeze     (ctx.state, IDs::freeze,    "FREEZE",    fr ("Fige la queue (elle tient indéfiniment, l'entrée est coupée). Fondu doux à l'entrée et à la sortie."), col::frost),
      mix        (ctx.state, IDs::mix,       "Mix",       fr ("Dosage sec / reverb. Jusqu'à 50 % le son sec reste à plein niveau. 0 % = son sec exact."), accent),
      output     (ctx.state, ctx.outputID,   "Output",    fr ("Volume de sortie (-24 à +12 dB)."), col::cyan, true),
      amount     (ctx.state, ctx.rndAmountID, "Amount",   fr ("Ampleur du RND : faible = petites variations, élevé = tirage complet."), col::magenta,
                  false, CCBKnob::Style::linear),
      bypass     (ctx.state, ctx.bypassID,   "BYPASS",    fr ("Contourne l'effet, sans clic."), col::magenta)
{
    setScreen (screen);
    setDrawerEnabled (false);

    rnd.setColour (juce::TextButton::buttonOnColourId, col::magenta);
    rnd.setTooltip (fr ("Tire de nouveaux réglages dans des plages musicales (decay 1 à 8 s, mix 15 à 50 %). "
                        "Output, Bypass et Freeze ne bougent jamais."));
    rnd.onClick = [this] { randomize(); };

    using Fit = CCBSections::Fit;
    const int esp = sections.addSection (fr ("Espace"), 3, accent);
    sections.add (esp, decay, 0, 0);
    sections.add (esp, size, 1, 0);
    sections.add (esp, predelayMs, 2, 0);
    sections.add (esp, predelayDiv, 2, 0);
    sections.add (esp, diffusion, 0, 1);
    sections.add (esp, erLevel, 1, 1);
    sections.add (esp, sync, 2, 1, 1, Fit::button);

    const int ton = sections.addSection (fr ("Tonalité"), 3, accent);
    sections.add (ton, focusLow, 0, 0);
    sections.add (ton, focusHigh, 1, 0);
    sections.add (ton, damping, 2, 0);
    sections.add (ton, bassMult, 0, 1);
    sections.add (ton, character, 1, 1, 2, Fit::fill);

    const int mov = sections.addSection (fr ("Mouvement"), 2, accent);
    sections.add (mov, modDepth, 0, 0);
    sections.add (mov, modRate, 1, 0);
    sections.add (mov, width, 0, 1, 2);

    const int dyn = sections.addSection (fr ("Dynamique"), 2, accent);
    sections.add (dyn, duckAmount, 0, 0);
    sections.add (dyn, duckRelease, 1, 0);
    sections.add (dyn, freeze, 0, 1, 2, Fit::button);

    const int out = sections.addSection (fr ("Sortie"), 3, col::magenta);
    sections.add (out, mix, 0, 0);
    sections.add (out, output, 1, 0);
    sections.add (out, bypass, 2, 0, 1, Fit::button);
    sections.add (out, rnd, 0, 1, 1, Fit::button);
    sections.add (out, amount, 1, 1, 2, Fit::fill);
    addRndLink (rnd, amount);

    setControlArea (sections, sectionsHeight);

    Rev::addRandomRanges (randomizer);
    finishLayout();
    tick();
}

void ReverbPanel::tick()
{
    auto& st = context.state;
    const bool s = st.getRawParameterValue (IDs::predelaySync)->load() > 0.5f;
    predelayDiv.setVisible (s);
    predelayMs.setVisible (! s);
    CCBModuleLayout::tick();
}

juce::String ReverbPanel::footerHints() const
{
    juce::String f;
    f << "tempo " << juce::String (reverb.getTempo(), 1)
      << (hasHostTempo && hasHostTempo() ? fr (" BPM (hôte)") : fr (" BPM (défaut)"));
    f << fr ("  //  double-clic = défaut  //  Maj + glisser = réglage fin");
    return f;
}

void ReverbPanel::randomize()
{
    auto& st = context.state;
    Randomizer r;
    Rev::addRandomRanges (r, st.getRawParameterValue (IDs::predelaySync)->load() > 0.5f);
    r.randomize (st, st.getRawParameterValue (context.rndAmountID)->load() * 0.01f, rng);
}

} // namespace ccb
