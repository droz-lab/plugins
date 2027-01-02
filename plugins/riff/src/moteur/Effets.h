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
    float convTaille = 0.5f, convTon = 0.5f, convMix = 0.6f, convDecay = 1, convAvance = 0, convBas = 20, convLargeur = 1; // avance en ms, bas en Hz
    Sur convSur = Sur::deux;
    bool large = false;
    int largeType = 0; // Double, Chorus, Haas, Cross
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
    float aigu = 12000, diffusion = 0.75f, grave = 1, premieres = -12, nageVite = 0.5f, duckFin = 320; // Hz, fois, dB, Hz, ms
    std::array<float, 2> reverbSend { 0.2f, 0.2f };
    bool limiter = false, ott = false;
    float pousse = 0.3f, rendu = 0, limiterMix = 1; // rendu en dB
    float ottTemps = 0.35f, ottStyle = 1, ottEntree = 0;
    std::array<float, 3> ottBandes {}; // grave, medium, aigu, en dB
    float dosage = 1;
    bool bypass = false, delta = false; // delta : ce que les effets changent, sans le son sec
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
    /** chute : 1 la reponse entiere, 0 presque rien qu'un coup. */
    void regler (int type, float grandeur, float chute) noexcept { voulu = type; viseTaille = grandeur; viseDecay = chute; }
    /** Remplace le contenu de L et R par la convolution seule. */
    void traiter (float* L, float* R, int n) noexcept;

private:
    void bloquer() noexcept;
    void melanger() noexcept;
    const Reponses* r = nullptr;
    std::unique_ptr<juce::dsp::FFT> fft;
    int pos = 0, tete = 0, voulu = 0, actif = 0;
    float viseTaille = 0.5f, taille = -1, viseDecay = 1, decay = 1, porte = 0, pasPorte = 0.002f, duree = 0.0027f; // duree : d'un morceau, en secondes
    std::array<std::vector<float>, 2> entree, sortie, histRe, histIm, direct;
    std::vector<float> poids; // de chaque morceau de la reponse
    std::vector<float> travail, sommeRe, sommeIm;
};

/** Elargit au-dessus de 220 Hz : le grave reste au centre. */
class Largeur
{
public:
    void preparer (double sr);
    void vider() noexcept;
    /** son : 0 ou 1. Cross les envoie en sens inverse ; `croise` est leur place commune, de -1 a 1. */
    void traiter (float* L, float* R, int n, int type, float largeur, float vitesse, int son, double croiseDe, double croiseA) noexcept;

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
    /** Ce son ne va plus dans L et R, sauf ses envois : il sort a part, avec ses trois effets a lui. Dry/Wet, Bypass et Delta valent aussi pour lui. */
    void separer (int son, bool oui) noexcept { apart[(size_t) son] = oui; }
    const float* part (int son, int canal) const noexcept { return p[(size_t) (2 * son + canal)].data(); }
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
        std::array<double, 4> coupe {};
        std::array<std::vector<float>, 2> attente; // Pre-delay de la Convolution
        int ia = 0;
        double largeur = 1;
        double avance = 0;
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
    bool neuf = true, dort = false; // dort : contourne, tout est vide
    int calmeD = 1 << 30, calmeR = 1 << 30;
    float dLim = 0, gLim = 1, gRendu = 1, env = 0, red = 1, dose = 1, dDelta = 0, dOtt = 0;
    std::array<double, 4> bandes {};           // les separations de l'OTT
    std::array<float, 3> gBandes { 1, 1, 1 };
    double phaseCroise = 0.25, croise = 1, croiseAvant = 1;
    std::array<std::vector<float>, 8> t;
    std::array<bool, 2> apart {};
    std::array<float, 2> dApart {};          // sa part dans la sortie separee, en fondu
    std::array<std::vector<float>, 2> gApart;
    bool frais = true;                        // premier bloc apres `preparer` : pas de fondu
    std::array<std::vector<float>, 4> p; // les sons qui sortent a part
};
} // namespace riff
