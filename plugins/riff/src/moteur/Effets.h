// Droz Riff : les six effets. Par son : Convolution, Stereo, Lo-fi, dans l'ordre voulu. Ensemble : Delay et Reverb (un send par
// son), puis Limiter. Lo-fi, Delay, Reverb et OTT viennent du CCB Rack, sans retouche ; Convolution et Stereo sont a nous.
// Un effet eteint, ou qui n'a plus rien a faire sonner, ne calcule rien. Aucun enregistrement : chaque reponse est calculee.
#pragma once

#include <dsp/CrushProcessor.h>
#include <dsp/DelayProcessor.h>
#include <dsp/MultibandProcessor.h>
#include <dsp/ReverbProcessor.h>
#include <dsp/TapeProcessor.h>

#include <juce_dsp/juce_dsp.h>

#include <array>
#include <memory>
#include <vector>

namespace riff
{
constexpr int nbCorps = 4; // Amp, Cab, Plate, Tube
enum class Sur : int { son1 = 0, son2, deux };

struct ReglagesEffets
{
    int ordre = 0; // des trois effets de matiere, voir `ordres`
    bool conv = false;
    int convType = 0;
    float convTaille = 0.5f, convTon = 0.5f, convMix = 0.6f;
    Sur convSur = Sur::deux;
    bool large = false;
    int largeType = 0; // Double, Chorus, Haas
    float largeur = 0.5f, vitesse = 0.3f, largeMix = 0.6f;
    Sur largeSur = Sur::deux;
    bool lofi = false;
    int lofiType = 0; // Tape, Crush
    float usure = 0.35f, pleure = 0.3f, lofiMix = 1;
    Sur lofiSur = Sur::deux;
    bool delay = false;
    int delayMode = 0, delayTemps = 12; // ST, P-P, M/S ; division du CCB
    float feedback = 0.35f, delayTon = -0.2f, delayAge = 0.3f, delayDuck = 0.4f;
    std::array<float, 2> delaySend { 0.15f, 0.15f };
    bool reverb = false, vintage = false;
    float duree = 1.8f, amorti = 6000, taille = 0.5f, avance = 15, basse = 180, revLargeur = 1, nage = 0.3f, revDuck = 0.3f;
    std::array<float, 2> reverbSend { 0.2f, 0.2f };
    bool limiter = false, ott = false;
    float pousse = 0.3f, rendu = 0, limiterMix = 1; // rendu en dB
    float dosage = 1;
};
/** 0 : Convolution, 1 : Stereo, 2 : Lo-fi. */
constexpr int ordres[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };

/** Les reponses, calculees une fois pour les deux sons : une petite et une grande par type. */
struct Reponses
{
    void preparer (double sr);
    struct Une
    {
        std::array<std::vector<float>, 2> tete, re, im; // premiers `bloc` coefficients, puis parts x (bloc + 1)
    };
    std::array<Une, (size_t) nbCorps * 2> r;
    int bloc = 64, bins = 65, parts = 0;
};
/** Le debut de la reponse, pour le dessin. */
std::vector<float> dessinerReponse (int type, float taille, int points);

/** Convolution stereo sans latence : les premiers echantillons en direct, la suite par blocs de frequences. */
class Convolution
{
public:
    void preparer (const Reponses& r, double sr);
    void vider() noexcept;
    void regler (int type, float grandeur) noexcept { voulu = type; viseTaille = grandeur; }
    /** Remplace le contenu de L et R par la convolution seule. */
    void traiter (float* L, float* R, int n) noexcept;

private:
    void bloquer() noexcept;
    void melanger() noexcept;
    const Reponses* r = nullptr;
    std::unique_ptr<juce::dsp::FFT> fft;
    int pos = 0, tete = 0, voulu = 0, actif = 0;
    float viseTaille = 0.5f, taille = -1, porte = 0, pasPorte = 0.002f;
    std::array<std::vector<float>, 2> entree, sortie, histRe, histIm, direct;
    std::vector<float> travail, sommeRe, sommeIm;
};

/** Elargit au-dessus de 220 Hz : le grave reste au centre. */
class Largeur
{
public:
    void preparer (double sr);
    void vider() noexcept;
    void traiter (float* L, float* R, int n, int type, float largeur, float vitesse) noexcept;

private:
    double sr = 48000, phase = 0, l = 0.5, v = 0.3;
    std::array<std::vector<float>, 2> b;
    std::array<double, 2> lp {};
    int i = 0, actif = 0;
    float porte = 1;
};

class Effets
{
public:
    void preparer (double sr, int bloc);
    void vider() noexcept;
    /** Les deux sons entrent a part, tout sort dans L et R (remplace). */
    void traiter (float* const a[2], float* const b[2], float* L, float* R, int n, const ReglagesEffets& r, double bpm) noexcept;
    /** Gestes : tout part dans le Delay, ou dans la Reverb, tant que c'est vrai. */
    void lancer (bool delai, bool reverbe) noexcept { lanceD = delai; lanceR = reverbe; }
    float reduction() const noexcept { return red; } // gain du Limiter, 1 = rien

private:
    struct Matiere // un exemplaire par son
    {
        Convolution conv;
        Largeur large;
        ccb::TapeProcessor tape;
        ccb::CrushProcessor crush;
        double convEntre = 0, convSort = 0;
        float convGain = 1;
        float dConv = 0, dLarge = 0, dTape = 0, dCrush = 0;
        double tl = 0, tr = 0;
        int ordre = 0;
        float porte = 1;
        int calme = 1 << 30;
    };
    void matiere (Matiere&, int son, float* L, float* R, int n, const ReglagesEffets& r) noexcept;
    void limiter (float* L, float* R, int n, const ReglagesEffets& r) noexcept;

    double sr = 48000;
    Reponses reponses;
    std::array<Matiere, 2> m;
    ccb::DelayProcessor delay;
    ccb::ReverbProcessor reverb;
    ccb::MultibandProcessor ott;
    std::array<float, 2> sD {}, sR {};
    bool lanceD = false, lanceR = false;
    bool neuf = true;
    int calmeD = 1 << 30, calmeR = 1 << 30;
    float dLim = 0, gLim = 1, gRendu = 1, env = 0, red = 1, dose = 1, dOtt = 0;
    std::array<std::vector<float>, 8> t;
};
} // namespace riff
