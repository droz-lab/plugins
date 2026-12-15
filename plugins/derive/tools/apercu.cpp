// Apercu de Derive : capture de la fenetre avec le point dans une zone et du son qui passe, pour voir ce que
// le visuel fait au son. Compile seulement avec -DDERIVE_APERCU=ON (voir plugin.cmake).
//   Derive_apercu <entree.wav> <image.png> <x> <y> [secondes=2] [echelle=1] [quartiers=stretch,gate,...] [fondu=0.5]
#include "PluginProcessor.h"

#include <juce_audio_formats/juce_audio_formats.h>

int main (int argc, char** argv)
{
    if (argc < 5)
    {
        std::printf ("usage : Derive_apercu <entree.wav> <image.png> <x> <y> [secondes] [echelle] [quartiers] [fondu]\n");
        return 2;
    }
    juce::ScopedJuceInitialiser_GUI gui;
    const auto cwd = juce::File::getCurrentWorkingDirectory();
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (cwd.getChildFile (juce::String::fromUTF8 (argv[1]))));
    if (reader == nullptr) { std::printf ("entree illisible\n"); return 1; }
    juce::AudioBuffer<float> source (2, (int) reader->lengthInSamples);
    reader->read (&source, 0, source.getNumSamples(), 0, true, true);

    std::unique_ptr<juce::AudioProcessor> base (createPluginFilter());
    auto& p = dynamic_cast<PluginProcessor&> (*base);
    p.setPlayConfigDetails (2, 2, 48000.0, 512);
    p.apvts.getParameter ("x")->setValueNotifyingHost ((float) std::atof (argv[3]));
    p.apvts.getParameter ("y")->setValueNotifyingHost ((float) std::atof (argv[4]));
    if (argc > 7) p.setConfig (PluginProcessor::configDepuisTexte (juce::String::fromUTF8 (argv[7])));
    if (argc > 8) p.apvts.getParameter ("fondu")->setValueNotifyingHost ((float) std::atof (argv[8]));
    p.prepareToPlay (48000.0, 512);
    const double secondes = argc > 5 ? std::atof (argv[5]) : 2.0;
    const float echelle = argc > 6 ? (float) std::atof (argv[6]) : 1.0f;
    juce::AudioBuffer<float> bloc (2, 512);
    juce::MidiBuffer midi;
    const int total = (int) (secondes * 48000.0);
    for (int s = 0; s < total; s += 512)
    {
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i)
                bloc.setSample (c, i, source.getSample (c, (s + i) % source.getNumSamples()));
        p.processBlock (bloc, midi);
    }
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, echelle);
    // temps de dessin d'une image (10 images de suite) : le visuel doit tenir 30 images par seconde
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    for (int i = 0; i < 10; ++i)
        img = ed->createComponentSnapshot (ed->getLocalBounds(), true, echelle);
    std::printf ("une image : %.1f ms\n", (juce::Time::getMillisecondCounterHiRes() - t0) / 10.0);
    auto file = cwd.getChildFile (juce::String::fromUTF8 (argv[2]));
    file.deleteFile();
    juce::FileOutputStream out (file);
    juce::PNGImageFormat().writeImageToStream (img, out);
    p.editorBeingDeleted (ed.get());
    ed.reset();
    std::printf ("%s\n", file.getFullPathName().toRawUTF8());
    return 0;
}
