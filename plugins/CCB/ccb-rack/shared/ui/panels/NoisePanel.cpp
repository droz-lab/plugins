#include "NoisePanel.h"

namespace ccb
{

namespace
{
    using Noise = NoiseProcessor;
    using IDs = Noise::IDs;
    namespace col = colours;
    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    const juce::Colour accent = col::phosphor;
}

NoisePanel::NoisePanel (const Context& ctx, const NoiseProcessor& n, const juce::String& version)
    : CCBModuleLayout ({ "NOISE", "organic static unit", accent, version }, ctx,
                       fr ("Ampleur du RND : faible = petites variations, élevé = tirage complet (niveaux plus extrêmes possibles)."),
                       fr ("Tire de nouveaux réglages dans des plages musicales. Output, Dry, Bypass, Noise Only "
                           "et Stop w/ Transport ne bougent jamais.")),
      screen (ctx.state, n, accent),
      envAmount   (ctx.state, IDs::envAmount,   "Env Amount", fr ("+100 % : le bruit suit le synthé. 0 % : bruit constant. "
                                                                  "-100 % : le bruit remplit les silences et s'efface quand le synthé joue."), accent, true),
      attack      (ctx.state, IDs::attack,      "Attack",     fr ("Vitesse à laquelle l'enveloppe monte (0.1 à 200 ms)."), accent),
      release     (ctx.state, IDs::release,     "Release",    fr ("Temps que met le bruit à s'éteindre quand le synthé s'arrête (10 ms à 3 s)."), accent),
      floor       (ctx.state, IDs::floor,       "Floor",      fr ("Niveau minimal du bruit modulé (relatif). -inf = il peut disparaître complètement."), accent),
      mix         (ctx.state, IDs::mix,         "Mix",        fr ("Quantité de couche de bruit ajoutée. Le son d'origine garde son niveau."), col::cyan),
      detectHpf   (ctx.state, IDs::detectHpf,   "Det. HPF",   fr ("Passe-haut de détection (20 Hz à 1 kHz) : évite que la basse pilote seule l'enveloppe."), accent),
      sensitivity (ctx.state, IDs::sensitivity, "Sensitivity",fr ("Gain de détection : à monter si le synthé est faible."), accent, true),
      envToTone   (ctx.state, IDs::envToTone,   "Env > Tone", fr ("L'enveloppe ouvre (+) ou ferme (-) le passe-bas des slots qui suivent l'enveloppe."), accent, true),
      dry         (ctx.state, IDs::dry,         "Dry",        fr ("Niveau du son d'origine. À baisser pour écouter le bruit seul."), col::cyan),
      detectSource (ctx.state, IDs::detectSource, "Detect", { "Sum", "Max" },
                    fr ("Détection sur la somme L+R (Sum) ou sur le plus fort des deux canaux (Max)."), accent),
      humFreq     (ctx.state, IDs::humFreq, "Hum", { "50 Hz", "60 Hz" },
                   fr ("Fréquence du secteur pour le type Hum : 50 Hz (Europe) ou 60 Hz (Amérique du Nord, Japon...)."), col::cyan),
      noiseOnly   (ctx.state, IDs::noiseOnly, "NOISE ONLY", fr ("Écoute le bruit seul (solo), pour le régler."), col::cyan),
      stopWithTransport (ctx.state, IDs::stopWithTransport, "STOP W/ TRANSPORT",
                         fr ("Le bruit s'éteint en fondu quand Ableton est à l'arrêt, et revient à la lecture."), col::cyan)
{
    setScreen (screen);

    for (auto* k : { &envAmount, &attack, &release, &floor, &mix })
        knobRow.addCell (*k);
    knobRow.setHighlight (0, accent);

    drawer.preferredWidth = 360;
    drawer.addRow ({ &detectHpf, &sensitivity, &envToTone, &dry }, 98);
    drawer.addRow ({ &detectSource, &humFreq }, 46);
    drawer.addRow ({ &noiseOnly, &stopWithTransport }, { 2, 3 }, 30);

    Noise::addRandomRanges (randomizer);
    finishLayout();
    tick();
}

} // namespace ccb
