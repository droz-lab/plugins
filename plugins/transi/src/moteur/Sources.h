#pragma once

// Les sources d'une lane : onde (oscillateur d'IDGems, avec l'accord de yoy), sample et granulaire. Toutes ajoutent dans l'entree,
// par morceaux de K echantillons, reglages lus une fois par morceau. Memes graines au reset : meme son a chaque note.

#include "Outils.h"
#include "Wavetable.h"
#include "../modele/Banque.h"
#include "../modele/Etat.h"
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

/** Le sample vu par un lecteur : la part a lire, dans son sens. Tout ce qui suit compte depuis `depart`. */
struct Vue
{
    Vue (const Son& s, double depart, bool sensInverse) noexcept;
    const float *l, *r, *mono;
    int N, base;
    double sr;
    bool envers;
};

/** Un bloc de lane audio. Sa place dans le temps commande la lecture : la hauteur ne le decale jamais. A sa vitesse et sa hauteur
    naturelles il est lu droit ; sinon par grains de 70 ms cales sur la forme d'onde. Quand il est deplace pendant le son,
    l'ancienne lecture fond dans la nouvelle. */
class LecteurBloc
{
public:
    void prepare (double sampleRate) noexcept;
    void reset() noexcept;
    /** e : temps ecoule (s) depuis le debut du bloc au premier echantillon, negatif s'il n'a pas commence. S'ajoute a l et r. */
    void rendre (const Son& s, const Bloc& b, bool envers, double e, float pitch, float* l, float* r, int n) noexcept;
    bool actif() const noexcept { return tetes[0].active || tetes[1].active; }

private:
    struct Grain { double pos = 0, inc = 0; int age = -1; };
    struct Tete
    {
        void rendre (const Vue& v, const Bloc& b, float pitch, double sr, float* l, float* r, int n) noexcept;
        void partir (double de) noexcept;
        double e = 0;
        float gain = 0, cible = 0, melange = 0;
        bool active = false;
        int horloge = 0, sorti = 0, cote = 0;
        Grain g[2];
    } tetes[2];
    int ici = 0;
    bool fini = false;
    double sr = 44100.0, vitesse = 0;
};

/** Un sample qui tourne en boucle sans couture : la fin fond dans le debut, a puissance egale. Son propre bruit, dans une lane Noise. */
class BruitPerso
{
public:
    void reset() noexcept { pos = 0; tours = false; }
    /** Remplit l et r. inc : echantillons du son par echantillon rendu. */
    void rendre (const Son& s, double inc, float* l, float* r, int n) noexcept;

private:
    double pos = 0;
    bool tours = false; // apres le premier tour seulement : l'attaque du fichier reste entiere
};

/** Frequency shifter : decale tout le spectre de hz (bande laterale unique, deux chaines de passe-tout). A zero, le son passe intact. */
class DecaleurHz
{
public:
    void prepare (double sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept;
    void traiter (float* l, float* r, int n, float hz, bool actif) noexcept;

private:
    struct PasseTout { float x1 = 0, x2 = 0, y1 = 0, y2 = 0; };
    PasseTout etages[2][8];
    float retard[2] {}, dose = 0, avant = 0;
    double sr = 44100.0, phase = 0;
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
