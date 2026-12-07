// Tests DSP de la suite CCB.
//
//   CCBTests                 lance tous les tests (code de retour 0 = tout passe)
//   CCBTests --render <dir>  ecrit des rendus WAV sec / traite pour l'ecoute
//   CCBTests --bench         mesure le cout CPU de CCB Noise
//   CCBTests --bench-reverb  mesure le cout CPU de CCB Reverb (44.1 a 192 kHz)
//   CCBTests --reverb        ne lance que les tests de CCB Reverb

#include "TestCommon.h"

int main (int argc, char** argv)
{
    using namespace ccbtest;

    if (argc >= 2 && juce::String (argv[1]) == "--bench")
        return benchNoise();
    if (argc >= 2 && juce::String (argv[1]) == "--bench-reverb")
        return benchReverb();
    if (argc >= 2 && juce::String (argv[1]) == "--delay")
        return measureDelay();
    if (argc >= 2 && juce::String (argv[1]) == "--mb")
        return measureMultiband();
    if (argc >= 2 && juce::String (argv[1]) == "--params")
        return dumpRackParams();
    if (argc >= 2 && juce::String (argv[1]) == "--rack")
        return runRackTests() == 0 ? 0 : 1;
    if (argc >= 2 && juce::String (argv[1]) == "--reverb")
        return runReverbTests() == 0 ? 0 : 1;

    if (argc >= 3 && juce::String (argv[1]) == "--render")
    {
        const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]);
        dir.createDirectory();
        const double fs = 48000.0;
        const auto dry = makeCleanSynth (fs, 16.0);
        writeWav (dir.getChildFile ("00_sec.wav"), dry, fs);
        renderTape (dir, dry, fs);
        renderDistortion (dir, dry, fs);
        renderComp (dir, dry, fs);
        renderNoise (dir);
        renderDelay (dir, dry, fs);
        renderCrush (dir, dry, fs);
        renderFilter (dir, dry, fs);
        renderReverb (dir, dry, fs);
        return 0;
    }

    runTapeTests();
    std::printf ("\n");
    runDistortionTests();
    std::printf ("\n");
    failures += runCompTests();
    std::printf ("\n");
    failures += runNoiseTests();
    std::printf ("\n");
    runDelayTests();
    runCrushTests();
    std::printf ("\n");
    failures += runFilterTests();
    std::printf ("\n");
    failures += runReverbTests();
    std::printf ("\n");
    failures += runRackTests();

    std::printf ("\n%s (%d echec%s)\n", failures == 0 ? "TOUT PASSE" : "DES TESTS ECHOUENT",
                 failures, failures > 1 ? "s" : "");
    return failures == 0 ? 0 : 1;
}
