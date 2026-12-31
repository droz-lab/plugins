// Briques des effets de Canopee : ligne a retard qui dort, passage sans clic d'un etat a l'autre, saturation sans
// repliement. C++ pur, sans JUCE. Memoire reservee dans `preparer`, rien d'alloue ensuite.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace canopee
{
constexpr double pi = 3.14159265358979323846;
constexpr float audible = 1.0e-5f; // -100 dB : en dessous, une queue est finie

/** De `bas` a `haut` en echelle logarithmique, x de 0 a 1. */
inline float expo (float bas, float haut, float x) noexcept { return bas * std::pow (haut / bas, x); }

/** Ligne a retard, un canal. `oublier` la rend muette sans effacer la memoire (l'effacer couterait trop sur le fil
    audio) : ce qui a ete ecrit avant ne se lit plus. */
class Ligne
{
public:
    /** Hors du fil audio. */
    void preparer (int retardMax)
    {
        int taille = 16;
        while (taille < retardMax + 4)
            taille <<= 1;
        tampon.assign (static_cast<size_t> (taille), 0.0f);
        masque = taille - 1;
        pos = ecrits = 0;
    }
    void oublier() noexcept { ecrits = 0; }

    void ecrire (float x) noexcept
    {
        tampon[static_cast<size_t> (pos)] = x;
        pos = (pos + 1) & masque;
        ecrits = std::min (ecrits + 1, masque);
    }

    /** L'echantillon ecrit il y a `retard` echantillons (1 = le dernier), interpole. */
    float lire (double retard) const noexcept
    {
        const int r = static_cast<int> (retard);
        const float f = static_cast<float> (retard - r);
        const float a = ancien (r);
        return f > 0.0f ? a + f * (ancien (r + 1) - a) : a;
    }

    /** Les `n` derniers echantillons, du plus vieux au plus recent. D'un bloc : assez vite pour le fil audio. */
    void copier (float* vers, int n) const noexcept
    {
        const int muets = std::max (0, n - ecrits), lus = n - muets, depart = (pos - lus) & masque, avant = std::min (lus, masque + 1 - depart);
        std::fill (vers, vers + muets, 0.0f);
        std::copy_n (tampon.data() + depart, avant, vers + muets);
        std::copy_n (tampon.data(), lus - avant, vers + muets + avant);
    }

private:
    float ancien (int r) const noexcept { return r > ecrits || r < 1 ? 0.0f : tampon[static_cast<size_t> ((pos - r) & masque)]; }

    std::vector<float> tampon { std::vector<float> (16, 0.0f) };
    int masque = 15, pos = 0, ecrits = 0;
};

/** Allume, eteint ou change la sorte d'un effet sans clic : `part` va de 0 (l'effet n'est pas la) a 1. On ne change de
    sorte qu'une fois l'effet efface. */
class Bascule
{
public:
    void preparer (double sr) noexcept { pas = static_cast<float> (1.0 / (0.015 * sr)); }
    void poser (bool allume, int voulue) noexcept { part = allume ? 1.0f : 0.0f; sorte = voulue; }

    /** Vrai quand l'effet vient de changer de sorte ou de s'allumer : il repart alors d'une memoire vide. */
    bool avancer (bool allume, int voulue) noexcept
    {
        const bool reste = allume && voulue == sorte;
        if (part <= 0.0f)
        {
            if (! allume)
                return false;
            sorte = voulue;
            part = pas;
            reste_ = attente;
            return true;
        }
        if (reste && reste_ > 0)
        {
            --reste_;
            return false;
        }
        part = std::clamp (part + (reste ? pas : -pas), 0.0f, 1.0f);
        return false;
    }

    float part = 0.0f;
    int sorte = 0;
    int attente = 0; // echantillons avant de monter : le temps qu'une ligne a retard se remplisse

private:
    float pas = 0.001f;
    int reste_ = 0;
};

/** Double la frequence, puis la ramene : deux branches de passe-tout (memes coefficients que le demi-bande de Humus,
    src/moteur/Briques.h, qui ne fait que la descente). Pas de retard a annoncer. */
class DoubleFrequence
{
public:
    void vider() noexcept { *this = {}; }
    void monter (float x, float& ancien, float& recent) noexcept
    {
        ancien = montee[0].traiter (x, coefA);
        recent = montee[1].traiter (x, coefB);
    }
    float descendre (float ancien, float recent) noexcept
    {
        return 0.5f * (descente[0].traiter (recent, coefA) + descente[1].traiter (ancien, coefB));
    }

private:
    struct Branche
    {
        float x[6] {}, y[6] {};
        float traiter (float e, const float* c) noexcept
        {
            for (int i = 0; i < 6; ++i)
            {
                const float s = c[i] * (e - y[i]) + x[i];
                x[i] = e;
                y[i] = s;
                e = s;
            }
            return e;
        }
    };
    static constexpr float coefA[6] = { 0.036681502163648017f, 0.2746317593794541f, 0.56109896978791948f,
                                        0.769741833862266f, 0.8922608180038789f, 0.962094548378084f };
    static constexpr float coefB[6] = { 0.13654762463195771f, 0.42313861743656667f, 0.6775400499741616f,
                                        0.839889624849638f, 0.9315419599631839f, 0.9878163707328971f };
    Branche montee[2], descente[2];
};

/** Les trois ecorces du chene. `f` deforme, `F` est sa primitive : la moyenne de `f` entre deux echantillons se calcule
    avec elle, ce qui retire l'essentiel du repliement (docs/METHODE.md, 5.6). */
namespace ecorce
{
enum Sorte : int { chaude, dure, repliee, nombre };
constexpr double biais = 0.3, plafond = 0.5;

inline double f (int sorte, double u) noexcept
{
    switch (sorte)
    {
        case dure:    return std::clamp (u, -plafond, plafond);
        case repliee: return std::sin (0.5 * pi * u);
        default:      return std::tanh (u + biais) - std::tanh (biais); // pas symetrique : ajoute l'octave
    }
}
inline double F (int sorte, double u) noexcept
{
    switch (sorte)
    {
        case dure:    return std::abs (u) <= plafond ? 0.5 * u * u : plafond * std::abs (u) - 0.5 * plafond * plafond;
        case repliee: return -std::cos (0.5 * pi * u) * 2.0 / pi;
        default:
        {
            static const double penteBiais = std::tanh (biais);
            const double z = std::abs (u + biais);
            return z + std::log1p (std::exp (-2.0 * z)) - u * penteBiais;
        }
    }
}
} // namespace ecorce
} // namespace canopee
