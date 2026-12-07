// Tests DSP de CCB Granular (projet a part dans l'ecosysteme CCB).
//
//   CCBGranularTests                 lance les tests (code de retour 0 = tout passe)
//   CCBGranularTests --render <dir>  ecrit des rendus WAV pour l'ecoute

#include "TestCommon.h"

int runGranularTests();
int renderGranular (const juce::File& dir, const juce::AudioBuffer<float>& dry, double fs);

int main (int argc, char** argv)
{
    if (argc >= 3 && juce::String (argv[1]) == "--render")
    {
        const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]);
        dir.createDirectory();
        const double fs = 48000.0;
        return renderGranular (dir, ccbtest::makeCleanSynth (fs, 16.0), fs);
    }
    const int failures = runGranularTests();
    std::printf ("\n%s (%d echec%s)\n", failures == 0 ? "TOUT PASSE" : "DES TESTS ECHOUENT", failures, failures > 1 ? "s" : "");
    return failures == 0 ? 0 : 1;
}
