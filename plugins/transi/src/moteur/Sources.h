#pragma once

// Les sources d'une lane : onde (oscillateur d'IDGems, avec l'accord de yoy), sample et granulaire. Toutes ajoutent dans l'entree,
// par morceaux de K echantillons, reglages lus une fois par morceau. Memes graines au reset : meme son a chaque note.

#include "Outils.h"
#include "Wavetable.h"
#include "../modele/Banque.h"
#include <array>

namespace transi
{
/** Oscillateur a wavetable : 1 a 16 voix d'unisson, et partiels inharmoniques des que Stretch ou Shift quittent zero. */
class Onde
{
public:
    static constexpr int maxVoix = 16, maxPartiels = Wavetable::NumPartials;
    struct Reglages { float niveau, position, desaccord, blend, spread, stretch, shiftHz, note; int voix; }; // 0..1 sauf shiftHz, note, stretch -1..1

    void prepare (double sampleRate) noexcept;
    void reset (Rng& rng) noexcept;
    void rendre (const Wavetable& wt, const Reglages& q, float* l, float* r, int n) noexcept;

private:
    double sr = 44100.0;
    float coefPos = 0.1f, coefGain = 0.1f, pos = 0, niv = 0;
    bool additif = false, premier = true;
    std::array<float, maxVoix> ph {}, gL {}, gR {}, hasardPh {};
    float pph[maxVoix][maxPartiels] {};
};

/** Lecture d'un sample : la hauteur ne depend pas de la vitesse (grains de 70 ms cales sur la forme d'onde), sauf en Tape. */
class LecteurSample
{
public:
    void prepare (double sampleRate) noexcept { sr = sampleRate; }
    void reset() noexcept;
    /** vitesse : secondes de sample par seconde. pitch en demi-tons. reste : echantillons avant la fin imposee (Fit), ou grand. */
    void rendre (const Son& s, double vitesse, float pitch, bool envers, bool boucle, bool tape, double reste, float* l, float* r, int n) noexcept;
    double position() const noexcept { return x; } // en echantillons du sample, avant repli de boucle
    /** Place lue dans le sample (0..1), tours de boucle replies. */
    double part (const Son& s, bool boucle) const noexcept { return juce::jlimit (0.0, 1.0, avance (s, boucle) / s.longueur()); }
    bool fini() const noexcept { return termine; }

private:
    struct Grain { double pos = 0, inc = 0; int age = -1; };
    double avance (const Son& s, bool boucle) const noexcept;
    void naitre (const Son& s, double centre, double inc, bool envers, bool boucle) noexcept;
    double sr = 44100.0, x = 0;
    int horloge = 0, sorti = 0;
    Grain g[2];
    int cote = 0;
    bool termine = false;
};

/** Une lane de grains, memes formules que CCB Granular (fenetre de Hann, compensation du recouvrement), hasard seme. */
class Grains
{
public:
    static constexpr int maxGrains = 192;
    struct Reglages { float position, tailleMs, densite, spray, envers, largeur, pitch; }; // position, spray, envers, largeur : 0..1
    struct Naissance { float t = 0, duree = 0, x = 0, vitesse = 0, pan = 0; }; // pour l'ecran

    void prepare (double sampleRate) noexcept { sr = sampleRate; }
    void reset (uint32_t graine) noexcept;
    void rendre (const Son& s, const Reglages& q, bool naissances, float* l, float* r, int n, std::vector<Naissance>* releve, double temps) noexcept;

private:
    struct Grain { double pos = 0, inc = 0; float gl = 0, gr = 0, dw = 0; int age = 0, duree = 0, attente = 0; bool actif = false; };
    double sr = 44100.0, attente = 0;
    Rng rng;
    std::array<Grain, maxGrains> grains;
};
} // namespace transi
