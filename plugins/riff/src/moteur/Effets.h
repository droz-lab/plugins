// Droz Riff : les effets communs aux deux sequences. Corps (convolution), ecrasement, reverb, puis limite de securite.
// preparer() alloue et calcule les reponses ; tout le reste est temps reel. Aucun enregistrement : chaque reponse est calculee.
#pragma once

#include <juce_dsp/juce_dsp.h>

#include <array>
#include <memory>
#include <vector>

namespace riff
{
enum class TypeCorps : int { aucun = 0, ampli, radio, tole, tube, cymbale, nb };
enum class Salle : int { piece = 0, plaque, hall, tunnel, nb };

struct ReglagesEffets
{
    TypeCorps corps = TypeCorps::aucun;
    float corpsDose = 0.6f;
    bool corpsApres = false; // apres l'ecrasement
    float ecrase = 0, ecraseSortie = 0.4f;
    Salle salle = Salle::piece;
    float reverb = 0, duree = 1.2f, avance = 0; // avance : pre-delai en ms
    float graves = 240;   // coupe-bas de la reverb, Hz
    float aigus = 0.5f;   // 0 sombre, 1 clair
    float largeur = 1;    // de la reverb
};

/** Convolution stereo sans latence : les premiers echantillons en direct, la suite par blocs de frequences. */
class Convolution
{
public:
    void preparer (double sr);
    void vider() noexcept;
    void choisir (TypeCorps t) noexcept { voulu = t; }
    /** Remplace le contenu de L et R par le corps seul. */
    void traiter (float* L, float* R, int n) noexcept;

private:
    struct Reponse
    {
        std::array<std::vector<float>, 2> tete; // premiers `bloc` coefficients
        std::array<std::vector<float>, 2> re, im; // parts x (bloc + 1)
        int parts = 0;
    };
    void bloquer() noexcept;
    std::array<Reponse, (size_t) TypeCorps::nb> reponses;
    std::unique_ptr<juce::dsp::FFT> fft;
    int bloc = 64, bins = 65, maxParts = 0, pos = 0, tete = 0;
    std::array<std::vector<float>, 2> entree, sortie, histRe, histIm;
    std::vector<float> travail, sommeRe, sommeIm;
    TypeCorps voulu = TypeCorps::aucun, actif = TypeCorps::aucun;
    float porte = 0, pasPorte = 0.002f;
};

/** Reverb a huit lignes de retard, quatre lieux. Tout se tourne sans clic : duree, couleur, pre-delai. */
class Reverb
{
public:
    void preparer (double sr);
    void vider() noexcept;
    void regler (const ReglagesEffets& r) noexcept { cible = r; }
    /** Ajoute la reverb de L, R a L, R. */
    void traiter (float* L, float* R, int n) noexcept;

private:
    struct Ligne
    {
        std::vector<float> b;
        int i = 0;
        double lp = 0;
    };
    double sr = 48000;
    ReglagesEffets cible;
    Salle lieu = Salle::piece;
    std::array<Ligne, 8> lignes;
    std::array<Ligne, 8> diffuseurs; // quatre par cote
    std::array<Ligne, 2> avance;
    std::array<double, 8> gains {};
    std::array<double, 2> hp {};
    double dose = 0, largeur = 1, retard = 0, phase = 0, norme = 1;
    float porte = 1;
    int silence = 0;
    bool repos = true;
};

class Effets
{
public:
    void preparer (double sr, int bloc);
    void vider() noexcept;
    void traiter (float* L, float* R, int n, const ReglagesEffets& r) noexcept;
    float reduction() const noexcept { return red; }

private:
    void corps (float* L, float* R, int n, const ReglagesEffets& r) noexcept;
    void ecraser (float* L, float* R, int n, const ReglagesEffets& r) noexcept;
    double sr = 48000;
    Convolution conv;
    Reverb rev;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    std::vector<float> tL, tR;
    float doseCorps = 0, gainCorps = 0, melange = 0, entree = 0.25f, sortie = 0.2f, prof = 0, env = 0, red = 1;
    bool apres = false;
    float bascule = 1; // ferme puis rouvre quand l'ordre change
};
} // namespace riff
