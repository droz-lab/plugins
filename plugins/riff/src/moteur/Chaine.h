// Droz Riff : ce qui suit la source et le filtre d'une sequence. EQ 1, saturation, EQ 2, compression.
// Les quatre modules sont ceux du CCB Rack, sans retouche ; ce qui est a nous les entoure : graves gardes, attaque gardee,
// chaleur, et la compression qui s'efface sous le kick ou sous l'autre son.
#pragma once

#include <dsp/CompProcessor.h>
#include <dsp/DistortionProcessor.h>
#include <dsp/EqProcessor.h>

#include <array>
#include <atomic>

namespace riff
{
struct ReglagesEq
{
    bool on = false;
    float bas = 20, f1 = 250, g1 = 0, f2 = 2500, g2 = 0, haut = 20000;
};
enum class Pompe : int { soi = 0, kick, autre, nb };
struct ReglagesChaine
{
    ReglagesEq eq1, eq2;
    bool satOn = true, compOn = true;
    int sat = 0; // Tube, Diode, Fuzz, Fold
    float drive = 0.3f, chaud = 0.4f, graves = 0.5f, attaque = 0.3f;
    int comp = 1; // Opto, VCA, FET
    float force = 0.4f, pompe = 0.2f, make = 0.0f, niveau = -12; // make et niveau en dB
    Pompe source = Pompe::soi;
};
ccb::EqProcessor::Settings versEq (const ReglagesEq& r) noexcept;
ccb::DistortionProcessor::Settings versSat (const ReglagesChaine& r) noexcept;
ccb::CompProcessor::Settings versComp (const ReglagesChaine& r) noexcept;

class Chaine
{
public:
    void preparer (double sr, int bloc);
    void vider() noexcept;
    /** n <= bloc. Le son entre et sort dans L et R. */
    void traiter (float* L, float* R, int n, const ReglagesChaine& r) noexcept;
    /** Un coup a suivre (kick, ou note de l'autre son) : la compression plonge. */
    void plonger() noexcept { creux = 1; }
    void dormir() noexcept { neuf = true; } // au reveil, les reglages sont deja en place
    int latence() const noexcept { return sat.getLatencySamples(); }
    float reduction() const noexcept { return red; } // en dB, negative
    /** Le dernier son apres la saturation, pour le spectre des EQ (fil de l'interface, lecture approximative). */
    static constexpr int tailleEcoute = 2048;
    void ecouter (std::array<float, tailleEcoute>& s) const noexcept;

private:
    double sr = 48000;
    ccb::EqProcessor eq1, eq2;
    ccb::DistortionProcessor sat;
    ccb::CompProcessor comp;
    std::array<double, 2> gr {}, gr2 {}, lo {}, hi {};
    std::array<std::array<float, 64>, 2> retard {};
    std::array<std::array<float, 64>, 2> retardG {};
    std::array<std::array<float, 256>, 2> sec {};
    int ir = 0;
    bool neuf = true;
    double satG = 1, compG = 1;
    double rapide = 0, lent = 0, graves = 0.5, attaque = 0.3, chaud = 0.4, niveau = 0.25, creux = 0, gainCreux = 1, pompe = 0;
    float red = 0;
    std::array<std::atomic<float>, tailleEcoute> ecoute {};
    std::atomic<int> ie { 0 };
};
} // namespace riff
