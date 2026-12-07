#include "ShaperPanel.h"
#include "PluginProcessor.h"

namespace shaper
{

namespace
{
    namespace col = ccb::colours;
    using IDs = CCBShaperProcessor::IDs;
    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
    const juce::Colour accent = col::magenta;
}

ShaperPanel::ShaperPanel (const Context& ctx, CCBShaperProcessor& p, const juce::String& version)
    : ccb::CCBModuleLayout ({ "SHAPER", "rhythmic volume unit", accent, version }, ctx,
                            fr ("Chaos du générateur : faible = légère variation du pattern actuel, 100 % = pattern tout neuf."),
                            fr ("Génère un pattern musical dans la zone d'édition (annulable avec Ctrl+Z).")),
      screen (p, ctx.state),
      slots (p),
      proc (p),
      mix    (ctx.state, IDs::mix,    "Mix",    fr ("Dosage de l'effet. 100 % : un creux à 0 descend jusqu'au silence total. "
                                                    "0 % : son d'origine."), accent),
      smooth (ctx.state, IDs::smooth, "Smooth", fr ("Lissage du volume (anti-clic) : petit = découpe sèche, grand = découpe moelleuse."), accent),
      swing  (ctx.state, IDs::swing,  "Swing",  fr ("Retarde un pas sur deux : 0 % = droit, 100 % = swing maximal (75 / 25)."), accent),
      chaos  (ctx.state, IDs::chaos,  "Chaos",  fr ("Générateur : faible = légère variation du pattern actuel, 100 % = pattern tout neuf."), col::cyan),
      density (ctx.state, IDs::density, "Density", fr ("Générateur : pattern aéré (peu de coups, longues formes) à haché (beaucoup de coups)."), col::cyan),
      trim   (ctx.state, IDs::output, "Trim",   fr ("Gain de sortie (-12 à +24 dB) : remonte le volume quand le pattern en enlève trop."), col::amber)
{
    setScreen (screen);
    addHeaderItem (slots, SlotBar::preferredWidth);

    for (auto* k : { &mix, &smooth, &swing, &chaos, &density, &trim })
        knobRow.addCell (*k);

    screenRnd.setButtonText (fr ("GÉNÉRER"));
    drawer.rnd.setButtonText ("GEN");
    drawer.title = fr ("Réglages");

    finishLayout();
    tick();
}

void ShaperPanel::resized()
{
    ccb::CCBModuleLayout::resized();
    // Le bouton GENERER du gabarit prend sa case dans la barre du generateur
    screenRnd.setBounds (screen.generateArea().translated (screen.getX(), screen.getY()));
}

void ShaperPanel::tick()
{
    ccb::CCBModuleLayout::tick();
    slots.update();
}

void ShaperPanel::randomize()
{
    proc.generate();
    screen.grid.clearSelection();
    screen.refresh();
}

juce::String ShaperPanel::footerHints() const
{
    return fr ("Maj marches  /  Ctrl triangles  /  Ctrl+Maj rampes  /  Alt courber  /  double-clic suppr.  /  clic droit menu");
}

} // namespace shaper
