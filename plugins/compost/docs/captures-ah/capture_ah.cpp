// Outil local de l'etape AH (05/12/2026, repris de docs/captures-ag/capture_ag.cpp) : Groove dans le bandeau superieur
// (MPC 58 %), Accents des Accords (Batterie) dans la rangee de plus de "Plus", Accents de la Melodie (Batterie) en
// facade ; chef a 75, 100 et 150 % (Accords, "Plus" ouvert), chef Melodie a 100 %, pupitre Melodie a 100 %. Pas compile par le depot. Pour le refaire : ajouter a un plugin.cmake local
//   add_executable(compost_capture_ah "${dir}/docs/captures-ah/capture_ah.cpp")
//   target_link_libraries(compost_capture_ah PRIVATE ${cible} droz::dsp compost::moteur)
//   target_compile_definitions(compost_capture_ah PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
//   target_include_directories(compost_capture_ah PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
// puis, dans un dossier vide : xvfb-run ./compost_capture_ah <prefixe> (avant- ou apres-). Avec -DCOMPOST_AB2, il
// capture aussi "Plus" ouvert (n'existe qu'apres AB2).
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "EditeurCommun.h"
#include <cstdio>
#include <memory>

namespace
{
struct Tete final : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 120.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setBpm (bpm);
        i.setPpqPosition (ppq);
        i.setIsPlaying (true);
        i.setTimeSignature (juce::AudioPlayHead::TimeSignature { 4, 4 });
        return i;
    }
};

void regler (PluginProcessor& p, const char* id, float v)
{
    if (auto* x = p.apvts.getParameter (id))
        x->setValueNotifyingHost (x->convertTo0to1 (v));
}

void pomper (PluginProcessor& p, Tete& t, int blocs)
{
    juce::AudioBuffer<float> audio (2, 512);
    juce::MidiBuffer midi;
    for (int b = 0; b < blocs; ++b)
    {
        midi.clear();
        t.ppq += 512.0 / 48000.0 * t.bpm / 60.0;
        p.processBlock (audio, midi);
    }
}

juce::String prefixe;

void prise (PluginProcessor& p, float echelle, const juce::String& nom, int affiche, bool plus = false)
{
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    if (ed == nullptr)
        return;
    p.afficherRole (affiche);
    ed->setSize (juce::roundToInt (1100 * echelle), juce::roundToInt (880 * echelle));
    p.synchroniserPartie();
    if (auto* e = dynamic_cast<PluginEditor*> (ed.get()))
    {
#ifdef COMPOST_AB2
        if (plus)
            p.ouvrirPlus (p.roleAfficheVu(), true);
#else
        juce::ignoreUnused (plus);
#endif
        e->adapter();
    }
    ed->resized();
    const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (prefixe + nom);
    f.deleteFile();
    juce::FileOutputStream out (f);
    juce::PNGImageFormat().writeImageToStream (img, out);
    std::printf ("%s %d x %d\n", (prefixe + nom).toRawUTF8(), img.getWidth(), img.getHeight());
#ifdef COMPOST_AB2
    if (plus)
        p.ouvrirPlus (p.roleAfficheVu(), false);
#endif
    p.afficherRole (-1);
    p.editorBeingDeleted (ed.get());
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    prefixe = argc > 1 ? juce::String (argv[1]) : juce::String();
    Tete tc, tp;
    PluginProcessor chef;
    chef.setPlayHead (&tc);
    chef.setRateAndBufferSizeDetails (48000.0, 512);
    chef.prepareToPlay (48000.0, 512);
    for (int r = 0; r < 5; ++r)
        chef.poserPortee (r, true);
    chef.choisirRole (compost_plugin::partieAccords);
    chef.synchroniserPartie();
    regler (chef, "basse_jeu", 14.0f);  // funk
    regler (chef, "duree_accord", 1.0f);
    regler (chef, "motif", 3.0f);
    regler (chef, "groove", 2.0f);           // MPC 58 %
    regler (chef, "accords_accents", 1.0f);  // Batterie
    regler (chef, "melodie_accents", 1.0f);  // Batterie
    chef.chef().attendre (20000);
    pomper (chef, tc, 200);
    chef.chef().attendre (20000);
    pomper (chef, tc, 40);

    prise (chef, 0.75f, "chef-75.png", compost_plugin::partieAccords, true);
    prise (chef, 1.0f, "chef-100.png", compost_plugin::partieAccords, true);
    prise (chef, 1.5f, "chef-150.png", compost_plugin::partieAccords, true);
    prise (chef, 1.0f, "chef-melodie-100.png", compost_plugin::partieMelodie, false);

    PluginProcessor pupitre;
    pupitre.setPlayHead (&tp);
    pupitre.setRateAndBufferSizeDetails (48000.0, 512);
    pupitre.prepareToPlay (48000.0, 512);
    regler (pupitre, "mode", 1.0f);
    pupitre.choisirRole (compost_plugin::partieMelodie);
    pupitre.synchroniserPartie();
    pomper (pupitre, tp, 200);
    prise (pupitre, 1.0f, "pupitre-100.png", compost_plugin::partieMelodie, false);
    return 0;
}
