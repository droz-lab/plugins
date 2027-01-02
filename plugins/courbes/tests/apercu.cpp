// Capture de demonstration de Courbes : 3 courbes ouvertes, evolution allumee, quelques mesures jouees.
// Hors CI. Usage : apercu sortie.png [echelle]
#include "PluginEditor.h"
#include <cstdio>

struct Daw : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 124.0;
    juce::Optional<PositionInfo> getPosition() const override
    { PositionInfo i; i.setBpm (bpm); i.setIsPlaying (true); i.setPpqPosition (ppq); i.setTimeSignature (TimeSignature { 4, 4 }); return i; }
};

int main (int argc, char** argv)
{
    if (argc < 2) { std::printf ("usage : apercu <image.png> [echelle] [largeur hauteur]\n"); return 2; }
    juce::ScopedJuceInitialiser_GUI gui;
    PluginProcessor p; Daw daw; p.setPlayHead (&daw); p.prepareToPlay (48000, 512);
    const auto regle = [&p] (const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    p.ajouterCourbe(); p.ajouterCourbe();
    const int familles[] = { 16, 3, 19 };
    for (int t = 0; t < 3; ++t)
    {
        courbes::Courbe c; courbes::generer (familles[t], courbes::membre (familles[t], t + 1), c);
        p.setCourbe (t, c, familles[t], t + 1, courbes::membre (familles[t], t + 1));
        p.setSeed (t, { c, familles[t], courbes::membre (familles[t], t + 1), {} });
        regle (PluginProcessor::id (t, "evolution"), 1);
        regle (PluginProcessor::id (t, "longueur"), t == 0 ? 12.0f : t == 1 ? 6.0f : 10.0f);
    }
    regle ("evol_mesures", 3); // 2 mesures
    // v0.6 : la courbe 1 repond a la courbe 2 (couplage 70 %), un motif epingle.
    regle (PluginProcessor::id (0, "role"), (float) courbes::Role::reponse);
    regle (PluginProcessor::id (0, "reference"), 2);
    regle (PluginProcessor::id (0, "couplage"), 70);
    p.epingler (0);
    // v0.7 : tilt vers le haut et variations sur le dernier quart pour la courbe 3, ALL SOLO non (barre).
    regle (PluginProcessor::id (2, "tilt"), 45);
    regle (PluginProcessor::id (2, "zone"), 2);
    // v0.8 : la sortie de la courbe 1 (bornee, penchee, lissee) dessinee par-dessus.
    regle ("eco_type", getenv ("ECO") ? atoi (getenv ("ECO")) : 4); regle ("eco_cycle", getenv ("CYCLE") ? (float) atof (getenv ("CYCLE")) : 2.0f); regle ("eco_vie", 70); regle ("eco_densite", 60); // v1.0 : nuee
    // v1.0 : APERCU=tuto ou APERCU=reglages pour voir les panneaux ; sinon l'interface seule.
    const juce::String panneau (getenv ("APERCU") != nullptr ? getenv ("APERCU") : "");
    preferences::ecrire ("tuto_vu", panneau != "tuto");
    if (panneau == "forme") p.tiroirs = 1;
    if (panneau == "tous") p.tiroirs = 31;
    if (panneau == "sortie") p.tiroirs = 6;
    regle (PluginProcessor::id (0, "potard"), 40); regle (PluginProcessor::id (0, "moins"), -25); regle (PluginProcessor::id (0, "plus"), 45);
    p.piloter (0, relatif::rAmount, 1); // 0.19 : la courbe 2 pilote l'amount de la 1
    regle (PluginProcessor::id (0, "tilt"), 50); regle (PluginProcessor::id (0, "lissage"), 60);
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
    auto* ed = dynamic_cast<PluginEditor*> (p.createEditorAndMakeActive());
    ed->setSize (argc > 4 ? juce::String (argv[3]).getIntValue() : 1400, argc > 4 ? juce::String (argv[4]).getIntValue() : 1000);
    for (int bloc = 0; bloc < 48000 * 21 / 512; ++bloc)
    {
        m.clear(); p.processBlock (b, m); daw.ppq += 512.0 / 48000.0 * daw.bpm / 60.0;
        if (bloc % 8 == 0) ed->rafraichir();
        if (bloc == 48000 * 6 / 512) p.enregistrerPartie (0); // partie A au bout de 6 s, B au bout de 14 s
        if (bloc == 48000 * 14 / 512) p.enregistrerPartie (1);
    }
    ed->rafraichir();
    if (panneau == "reglages") ed->ouvrirPanneau (true);
    if (panneau == "fiches") ed->apercuFiches();
    const float echelle = argc > 2 ? juce::String (argv[2]).getFloatValue() : 1.0f;
    if (getenv ("BENCH") != nullptr)
    { const double t0 = juce::Time::getMillisecondCounterHiRes();
      for (int k = 0; k < 20; ++k) { m.clear(); p.processBlock (b, m); daw.ppq += 512.0 / 48000.0 * daw.bpm / 60.0; ed->rafraichir(); ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); }
      std::printf ("dessin : %.1f ms par image\n", (juce::Time::getMillisecondCounterHiRes() - t0) / 20.0); }
    const auto image = ed->createComponentSnapshot (ed->getLocalBounds(), true, echelle);
    juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])); f.deleteFile();
    juce::FileOutputStream flux (f);
    juce::PNGImageFormat().writeImageToStream (image, flux);
    p.editorBeingDeleted (ed); delete ed;
    p.setPlayHead (nullptr);
    std::printf ("%s\n", argv[1]);
    return 0;
}
