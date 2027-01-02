// Biocycles suit l'energie de Cosmogony (Boson) : au-dessus de 50 % les courbes s'ouvrent, en dessous elles se referment.
//   cmake --build build-tests --target cosmogony && ./build-tests/cosmogony
#include "PluginProcessor.h"
#include <cstdio>

struct Tete final : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i; i.setBpm (120.0); i.setTimeSignature (TimeSignature { 4, 4 }); i.setPpqPosition (ppq); i.setIsPlaying (true);
        return i;
    }
    double ppq = 0.0;
};

/** Amplitude moyenne autour du potard (0.19 : l'energie ouvre la courbe autour de lui). */
static float moyenne (droz::boson::Lien& lien, float energie, int suit)
{
    droz::boson::Etat e; e.energie = energie;
    lien.devenirMeneur (0xB10C, (uint64_t) juce::Time::getMillisecondCounter() + 1);
    lien.publier (e);
    PluginProcessor p; Tete t; p.setPlayHead (&t); p.prepareToPlay (48000.0, 512); p.suitEnergie = suit;
    juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
    double somme = 0; int n = 0;
    for (int k = 0; k < 400; ++k)
    {
        m.clear(); p.processBlock (b, m); t.ppq += 512.0 / 24000.0;
        if (k > 40) { somme += std::abs (p.valeurAffichee[0].load() - p.valeurPotard (0)); ++n; }
    }
    return (float) (somme / n);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    droz::boson::Lien lien;
    const float sans = moyenne (lien, 0.5f, 0), milieu = moyenne (lien, 0.5f, 1), haut = moyenne (lien, 1.0f, 1), bas = moyenne (lien, 0.0f, 1);
    lien.quitterMeneur (0xB10C);
    std::printf ("sans %.3f  milieu %.3f  haut %.3f  bas %.3f\n", sans, milieu, haut, bas);
    const bool ok = std::abs (sans - milieu) < 0.01f && haut > milieu + 0.02f && bas < milieu - 0.02f;
    std::printf ("%s\n", ok ? "Biocycles suit l'energie de Cosmogony : ok" : "ECHEC");
    return ok ? 0 : 1;
}
