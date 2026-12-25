// Une voix : un coup d'une piste, de la frappe au silence. Synthese seule, sans allocation. Meme graine = meme son.
#pragma once

#include "Types.h"

#include <droz/rng.h>
#include <vector>

namespace ddm
{
/** Un sample pret a jouer, a sa propre frequence. Partage entre fils : jamais modifie apres sa creation. */
struct Son2
{
    const float* g = nullptr;
    const float* d = nullptr;
    int n = 0;
    double frequence = 48000.0;
};

/** Ce qui change d'un coup a l'autre. */
struct Frappe
{
    float force = 0.8f;       // 0 a 1
    float demiTons = 0.0f;    // modulation de hauteur
    float duree = 1.0f;       // multiplie la duree (macro Court, fills du Drum Sequencer)
    float queueHz = 0.0f;     // kick : hauteur imposee a la queue (tonalite), 0 = libre
    uint32_t graine = 1;
};

//==============================================================================
/** Saturation par integrale (ADAA du premier ordre) : le repliement reste discret sans surechantillonner. */
class Satur
{
public:
    void reset() noexcept { x1 = 0.0; f1 = 0.0; }
    /** Part d'un repos decale (saturation asymetrique) : pas de saut au premier echantillon. */
    void amorcerTanh (double x) noexcept { x1 = x; f1 = logCosh (x); }

    float tanh (float entree) noexcept
    {
        const double x = entree;
        const double f = logCosh (x);
        const double dx = x - x1;
        const double y = std::abs (dx) > 1.0e-4 ? (f - f1) / dx : std::tanh (0.5 * (x + x1));
        x1 = x;
        f1 = f;
        return (float) y;
    }

    /** Clipper dur a +-1. */
    float clip (float entree) noexcept
    {
        const double x = entree;
        const double a = std::abs (x);
        const double f = a <= 1.0 ? 0.5 * x * x : a - 0.5;
        const double dx = x - x1;
        const double m = 0.5 * (x + x1);
        const double y = std::abs (dx) > 1.0e-4 ? (f - f1) / dx : std::clamp (m, -1.0, 1.0);
        x1 = x;
        f1 = f;
        return (float) y;
    }

private:
    static double logCosh (double x) noexcept
    {
        const double a = std::abs (x);
        return a + std::log1p (std::exp (-2.0 * a)) - 0.6931471805599453;
    }
    double x1 = 0.0, f1 = 0.0;
};

/** Filtre a variable d'etat, mono. */
struct Svf
{
    float a1 = 0, a2 = 0, a3 = 0, k = 1, z1 = 0, z2 = 0, bas = 0, bande = 0, haut = 0;

    void regle (float sr, float hz, float q) noexcept
    {
        const float g = std::tan (pi * std::clamp (hz, 10.0f, sr * 0.47f) / sr);
        k = 1.0f / std::max (0.1f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void reset() noexcept { z1 = z2 = 0.0f; }
    void traite (float v0) noexcept
    {
        const float v3 = v0 - z2;
        const float v1 = a1 * z1 + a2 * v3;
        const float v2 = z2 + a2 * z1 + a3 * v3;
        z1 = 2.0f * v1 - z1;
        z2 = 2.0f * v2 - z2;
        bas = v2;
        bande = k * v1; // gain 1 au centre
        haut = v0 - k * v1 - v2;
    }
};

/** Enveloppe exponentielle : 1 au depart, -60 dB au bout de `s` secondes. */
struct Chute
{
    float v = 0.0f, r = 0.0f;
    void lance (float sr, float s) noexcept { v = 1.0f; r = std::exp (-6.9078f / (std::max (0.0005f, s) * sr)); }
    float suivant() noexcept { const float x = v; v *= r; return x; }
};

/** Un mode : un sinus amorti, avec sa place dans la stereo. */
struct Mode
{
    float x = 0, y = 0, c = 1, s = 0, r = 0, g = 0, d = 0, hz = 0;
};

inline float carre (float phase, float pas) noexcept // carre polyBLEP, phase 0..1
{
    auto blep = [pas] (float t) {
        if (t < pas) { t /= pas; return t + t - t * t - 1.0f; }
        if (t > 1.0f - pas) { t = (t - 1.0f) / pas; return t * t + t + t + 1.0f; }
        return 0.0f;
    };
    float p2 = phase + 0.5f;
    if (p2 >= 1.0f)
        p2 -= 1.0f;
    return (phase < 0.5f ? 1.0f : -1.0f) + blep (phase) - blep (p2);
}

//==============================================================================
/** Recettes des instruments a modes. */
struct Matiere
{
    const char* nom;
    float hzMin, hzMax;
    float amorti;        // les modes aigus s'eteignent plus vite (exposant)
    float bruitHz;       // couleur de la frappe
    float sens;          // sens du glisse : 1 descend, -1 monte
    float jingles;       // cymbalettes (riq, tambourin)
    int nb;
    float ratios[12];
    float niveaux[12];
};

inline constexpr Matiere peaux[] = {
    { "Conga", 120, 420, 0.9f, 2200, 1, 0, 7, { 1, 1.52f, 2.02f, 2.51f, 3.05f, 3.6f, 4.2f }, { 1, .55f, .35f, .2f, .12f, .08f, .05f } },
    { "Taïko", 45, 130, 0.7f, 900, 1, 0, 8, { 1, 1.59f, 2.14f, 2.3f, 2.65f, 2.92f, 3.5f, 4.06f }, { 1, .5f, .32f, .28f, .2f, .15f, .1f, .06f } },
    { "Djembé", 60, 220, 0.8f, 2600, 1, 0, 7, { 1, 1.7f, 2.3f, 3.4f, 4.3f, 5.6f, 6.9f }, { 1, .45f, .4f, .3f, .2f, .14f, .1f } },
    { "Darbuka", 90, 420, 0.75f, 4200, 1, 0, 7, { 1, 2.05f, 3.1f, 4.3f, 5.4f, 6.6f, 8.1f }, { 1, .5f, .5f, .35f, .28f, .2f, .12f } },
    { "Tabla", 150, 480, 0.55f, 3200, 1, 0, 6, { 1, 2, 3, 4, 5, 6.02f }, { .55f, 1, .7f, .35f, .25f, .12f } },
    { "Bayan", 55, 150, 0.8f, 800, -1, 0, 5, { 1, 2, 3.01f, 4.05f, 5.1f }, { 1, .35f, .15f, .08f, .04f } },
    { "Udu", 60, 200, 1.1f, 700, -1, 0, 5, { 1, 2.9f, 4.7f, 7.1f, 9.3f }, { 1, .22f, .15f, .1f, .06f } },
    { "Cadre", 48, 160, 0.6f, 1500, 1, 0, 9, { 1, 1.59f, 2.14f, 2.3f, 2.65f, 3.16f, 3.6f, 4.15f, 4.9f }, { 1, .6f, .45f, .35f, .3f, .22f, .16f, .1f, .08f } },
    { "Riq", 180, 520, 0.8f, 5200, 1, 1, 6, { 1, 1.59f, 2.14f, 2.65f, 3.5f, 4.6f }, { 1, .5f, .35f, .25f, .18f, .1f } },
    { "Tom", 55, 240, 0.8f, 1800, 1, 0, 7, { 1, 1.5f, 1.98f, 2.44f, 2.9f, 3.5f, 4.1f }, { 1, .38f, .25f, .16f, .1f, .07f, .04f } },
    { "Surdo", 38, 95, 0.8f, 600, 1, 0, 6, { 1, 1.59f, 2.14f, 2.65f, 3.2f, 3.9f }, { 1, .4f, .22f, .14f, .08f, .05f } },
    { "Cajón", 70, 200, 1.0f, 3400, 1, 0, 7, { 1, 1.86f, 2.9f, 4.4f, 6.1f, 8.3f, 11 }, { 1, .4f, .32f, .3f, .22f, .16f, .1f } },
    { "Log drum", 40, 130, 0.9f, 900, 1, 0, 5, { 1, 2, 3, 4.02f, 6.1f }, { 1, .5f, .4f, .18f, .1f } },
};
constexpr int nbPeaux = (int) (sizeof (peaux) / sizeof (peaux[0]));

inline constexpr Matiere lames[] = {
    { "Woodblock", 420, 1700, 0.9f, 3000, 1, 0, 5, { 1, 1.52f, 2.42f, 3.6f, 5.1f }, { 1, .6f, .35f, .2f, .1f } },
    { "Clave", 1100, 3200, 0.7f, 5000, 1, 0, 3, { 1, 2.71f, 5.15f }, { 1, .22f, .08f } },
    { "Bambou", 260, 1100, 1.0f, 2400, 1, 0, 6, { 1, 1.33f, 2.05f, 3.1f, 4.4f, 6.2f }, { 1, .7f, .4f, .3f, .18f, .1f } },
    { "Cloche", 420, 1300, 0.45f, 5200, 1, 0, 7, { 1, 1.48f, 2.16f, 2.94f, 4.07f, 5.3f, 6.9f }, { 1, .85f, .5f, .4f, .28f, .18f, .1f } },
    { "Bol", 160, 700, 0.35f, 1800, 1, 0, 7, { 1, 1.006f, 2.76f, 2.79f, 5.2f, 5.24f, 8.3f }, { 1, .8f, .55f, .45f, .25f, .2f, .1f } },
    { "Kalimba", 180, 900, 1.1f, 2600, 1, 0, 5, { 1, 2.01f, 5.6f, 6.27f, 9.1f }, { 1, .15f, .3f, .22f, .1f } },
    { "Triangle", 1600, 5200, 0.25f, 9000, 1, 0, 8, { 1, 1.41f, 2.09f, 2.56f, 3.15f, 3.9f, 4.3f, 5.1f }, { .7f, .6f, 1, .7f, .5f, .4f, .3f, .2f } },
    { "Verre", 700, 3000, 0.6f, 7000, 1, 0, 6, { 1, 2.32f, 4.25f, 6.63f, 9.38f, 11.2f }, { 1, .6f, .4f, .3f, .15f, .1f } },
    { "Os", 900, 3600, 0.8f, 4500, 1, 0, 5, { 1, 1.63f, 2.41f, 3.7f, 5.3f }, { 1, .75f, .55f, .3f, .2f } },
    { "Rim", 380, 1500, 0.9f, 4200, 1, 0, 6, { 1, 1.71f, 2.63f, 3.85f, 5.6f, 7.9f }, { 1, .8f, .6f, .45f, .3f, .2f } },
    { "Sagates", 1900, 5200, 0.35f, 9000, 1, 0, 8, { 1, 1.012f, 1.63f, 2.21f, 2.24f, 2.9f, 3.6f, 4.4f }, { 1, .8f, .6f, .6f, .5f, .4f, .3f, .2f } },
};
constexpr int nbLames = (int) (sizeof (lames) / sizeof (lames[0]));

/** Recettes des snares : la peau, et la facon dont le timbre vit. */
struct TypeSnare
{
    const char* nom;
    Matiere peau;
    float corps = 1.0f, corpsDuree = 1.0f;     // niveau et duree de la peau
    float glisse = 4.0f, glisseT = 0.012f;     // demi-tons, secondes
    float timbre = 1.0f, piece = 0.0f, drive = 0.0f;
    float bande = 0.0f, bandeQ = 1.0f;         // part du bruit prise dans une bande qui descend
    float hachure = 0.0f;                      // Hz : bruit tenu, comme un vieux sampler
    float bourdon = 0.0f;                      // les fils vibrent avec la peau
    float retard = 0.0f;                       // s : le timbre arrive apres la peau
    int reprises = 0;                          // coups de plus, tres serres
};
inline constexpr Matiere peauCuir { "", 0, 0, 0.6f, 0, 1, 0, 6, { 1, 1.593f, 2.136f, 2.296f, 2.92f, 3.6f }, { 1, .55f, .3f, .26f, .14f, .09f } };
inline constexpr Matiere peauMachine { "", 0, 0, 0.35f, 0, 1, 0, 2, { 1, 1.74f }, { 1, .6f } };
inline constexpr Matiere peauAcier { "", 0, 0, 0.12f, 0, 1, 0, 8, { 1, 1.52f, 2.41f, 2.83f, 3.9f, 5.2f, 6.8f, 8.9f }, { .8f, .5f, .62f, .5f, .46f, .4f, .3f, .2f } };
inline constexpr Matiere peauBois { "", 0, 0, 1.1f, 0, 1, 0, 5, { 1, 1.41f, 2.71f, 4.1f, 6.3f }, { 1, .8f, .5f, .32f, .2f } };
inline constexpr Matiere peauTon { "", 0, 0, 0.4f, 0, 1, 0, 2, { 1, 2 }, { 1, .16f } };
inline constexpr TypeSnare snares[] = {
    { "Cuir", peauCuir },
    { "Machine", peauMachine, 1.0f, 0.8f, 9.0f },
    { "Pièce", peauCuir, 1.0f, 1.0f, 4.0f, 0.012f, 1.0f, 0.7f },
    { "Écrasée", peauCuir, 1.0f, 1.0f, 4.0f, 0.012f, 1.0f, 0.8f, 0.35f },
    { "Balais", peauCuir, 0.35f },
    { "Acier", peauAcier, 0.62f, 2.6f, 1.0f, 0.008f, 0.55f, 0.2f },
    { "Grain", peauCuir, 0.8f, 0.9f, 4.0f, 0.012f, 1.2f, 0.0f, 0.12f, 0.0f, 1.0f, 5200.0f },
    { "Ressort", peauCuir, 0.9f, 1.2f, 3.0f, 0.012f, 1.5f, 0.12f, 0.0f, 0.0f, 1.0f, 0.0f, 0.95f, 0.005f },
    { "Vapeur", peauTon, 0.4f, 0.8f, 5.0f, 0.012f, 1.2f, 0.25f, 0.0f, 0.88f, 2.6f },
    { "Ton", peauTon, 1.5f, 1.25f, 19.0f, 0.016f, 0.42f, 0.0f, 0.08f },
    { "Caverne", peauCuir, 1.0f, 1.3f, 3.0f, 0.02f, 0.4f, 2.0f, 0.0f, 0.35f, 0.9f, 0.0f, 0.0f, 0.008f },
    { "Double", peauMachine, 0.8f, 0.7f, 7.0f, 0.01f, 1.1f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 2 },
    { "Bois", peauBois, 1.5f, 0.75f, 2.0f, 0.006f, 0.3f, 0.12f },
    // 0.3 : a la fin, un numero ne change jamais
    { "Foudre", peauAcier, 0.5f, 1.4f, 7.0f, 0.02f, 1.0f, 1.2f, 0.4f, 0.0f, 1.0f, 3400.0f },
    { "Boîte", peauTon, 1.1f, 0.6f, 11.0f, 0.02f, 0.9f, 0.0f, 0.1f, 0.96f, 1.6f, 0.0f, 0.0f, 0.004f },
    { "Rafale", peauCuir, 0.7f, 0.7f, 5.0f, 0.012f, 1.0f, 0.3f, 0.05f, 0.0f, 1.0f, 0.0f, 0.3f, 0.0f, 4 },
    { "Marée", peauTon, 0.9f, 1.6f, 8.0f, 0.03f, 0.9f, 1.4f, 0.0f, 0.7f, 0.8f, 0.0f, 0.5f, 0.02f },
    { "Copeau", peauBois, 0.7f, 1.3f, 9.0f, 0.02f, 0.9f, 0.0f, 0.2f, 0.4f, 2.2f, 7400.0f },
};
constexpr int nbSnares = (int) (sizeof (snares) / sizeof (snares[0]));

/** Noms des variantes d'une machine (interface et presets). */
inline int nbVariantes (Machine m) noexcept
{
    switch ((int) m)
    {
        case (int) Machine::kick: return 3;
        case (int) Machine::snare: return nbSnares;
        case (int) Machine::clap: return 3;
        case (int) Machine::hat: return 8;
        case (int) Machine::grains: return 5;
        case (int) Machine::cymbale: return 4;
        case (int) Machine::peau: return nbPeaux;
        case (int) Machine::lame: return nbLames;
        case (int) Machine::fm: return 4;
        case (int) Machine::tole: return 3;
        default: return 1;
    }
}
inline const char* nomVariante (Machine m, int v) noexcept
{
    v = std::clamp (v, 0, nbVariantes (m) - 1);
    static constexpr const char* kick[] = { "Électronique", "Acoustique", "Rond" };
    static constexpr const char* clap[] = { "Mains", "Machine", "Doigts" };
    static constexpr const char* hat[] = { "Machine", "Fin", "Souffle", "Papier", "Anneau", "Soie", "Plume", "Givre" };
    static constexpr const char* grains[] = { "Graines", "Sable", "Coquilles", "Papier", "Cymbalettes" };
    static constexpr const char* cymbale[] = { "Ride", "Crash", "China", "Gong" };
    static constexpr const char* fm[] = { "Insecte", "Goutte", "Clic", "Fréquence" };
    static constexpr const char* tole[] = { "Tôle", "Fût", "Chaîne" };
    switch ((int) m)
    {
        case (int) Machine::kick: return kick[v];
        case (int) Machine::snare: return snares[v].nom;
        case (int) Machine::clap: return clap[v];
        case (int) Machine::hat: return hat[v];
        case (int) Machine::grains: return grains[v];
        case (int) Machine::cymbale: return cymbale[v];
        case (int) Machine::peau: return peaux[v].nom;
        case (int) Machine::lame: return lames[v].nom;
        case (int) Machine::fm: return fm[v];
        case (int) Machine::tole: return tole[v];
        default: return "Liée";
    }
}

//==============================================================================
class Voix
{
public:
    static constexpr int maxModes = 24;

    void prepare (double frequence) noexcept { sr = (float) frequence; arreter(); }
    void arreter() noexcept { vivante = false; }
    bool active() const noexcept { return vivante; }
    /** Le sample que ce coup lit, nullptr sinon (pour savoir quand le liberer). */
    const float* sample() const noexcept { return vivante ? son.g : nullptr; }
    /** Couche entendue seule (interface), -1 = toutes. */
    int coucheSeule = -1;

    /** Lance un coup. `mere` : piste d'origine d'un fantome (nullptr sinon), avec ses macros. */
    void lancer (const Piste& p, const Macros& m, const Piste* mere, const Macros* mMere, const Frappe& f, Son2 son) noexcept;

    /** Eteint le coup en `ms`, sans clic. */
    void couper (float ms) noexcept
    {
        if (! vivante || coupe)
            return;
        coupe = true;
        coupePas = 1.0f / std::max (1.0f, ms * 0.001f * sr);
    }

    /** Ajoute le coup a la sortie stereo. */
    void rendre (float* g, float* d, int n) noexcept
    {
        for (int fait = 0; vivante && fait < n;)
        {
            if (age % pasControle == 0)
                controler();
            const int bloc = std::min ({ n - fait, pasControle - age % pasControle, fin - age });
            if (bloc <= 0)
            {
                vivante = false;
                return;
            }
            for (int i = 0; i < bloc; ++i)
            {
                float l = 0.0f, r = 0.0f;
                echantillon (l, r);
                ++age;
                if (fin - age < fondu)
                    { const float q = (float) (fin - age) / (float) fondu; l *= q; r *= q; }
                if (coupe)
                {
                    coupeGain -= coupePas;
                    if (coupeGain <= 0.0f) { vivante = false; return; }
                    l *= coupeGain;
                    r *= coupeGain;
                }
                g[fait + i] += l;
                d[fait + i] += r;
            }
            fait += bloc;
        }
    }

private:
    static constexpr int pasControle = 16;

    void controler() noexcept;
    void echantillon (float& l, float& r) noexcept;
    void finirKick (float& l, float& r) noexcept;
    void lancerModes (const Matiere& mat, float f0, float duree, float amorti, float dur, float largeur) noexcept;
    void poserMode (Mode& mo, float hz) noexcept
    {
        const float w = deuxPi * std::min (hz, sr * 0.45f) / sr;
        mo.c = std::cos (w);
        mo.s = std::sin (w);
    }
    void passerModes (float& l, float& r) noexcept
    {
        for (int i = 0; i < nbModes; ++i)
        {
            auto& mo = modes[(size_t) i];
            const float x = mo.r * (mo.c * mo.x - mo.s * mo.y);
            const float y = mo.r * (mo.s * mo.x + mo.c * mo.y);
            mo.x = x;
            mo.y = y;
            l += y * mo.g;
            r += y * mo.d;
        }
    }
    void metal (float base) noexcept // six carres inharmoniques, comme la 808
    {
        static constexpr float ratios[6] = { 1.0f, 1.4827f, 1.8003f, 2.5460f, 2.6303f, 3.8967f };
        for (int i = 0; i < 6; ++i)
            pasCarre[i] = std::min (0.45f, base * ratios[i] / sr);
    }
    float passerMetal() noexcept
    {
        float x = 0.0f;
        for (int i = 0; i < 6; ++i)
        {
            phCarre[i] += std::min (0.45f, pasCarre[i] * pliageVif);
            if (phCarre[i] >= 1.0f)
                phCarre[i] -= 1.0f;
            x += carre (phCarre[i], std::min (0.45f, pasCarre[i] * pliageVif));
        }
        return x * (1.0f / 6.0f);
    }
    float saturer (Satur& s, float x) noexcept
    {
        if (driveGain <= 1.001f)
            return x;
        return s.tanh (x * driveGain) * driveComp;
    }
    void reglerDrive (float dose) noexcept
    {
        driveGain = dose <= 0.005f ? 1.0f : dbGain (dose * 30.0f);
        driveComp = std::pow (driveGain, -0.62f);
    }

    // Les macros 7 a 12 : un etage de plus en fin de voix, saute quand tout est neutre.
    void preparerEffets (float hauteur) noexcept;
    void passerEffets (float& l, float& r) noexcept;
    static constexpr int tailleTube = 2048; // assez pour 100 Hz a 192 kHz
    struct Fin
    {
        bool actif = false;
        float montee = 0.0f, drive = 1.0f, driveComp = 1.0f, norme = 1.0f;
        float grainPas = 0.0f, grainCrans = 0.0f, grainPhase = 1.0f, tenuG = 0.0f, tenuD = 0.0f;
        int tube = 0, tubePos = 0;
        float tubeRetour = 0.0f, tubeG = 0.0f /* dosage */, lisseG = 0.0f, lisseD = 0.0f;
        float tilt = 0.0f, basG = 1.0f, hautG = 1.0f, lpG = 0.0f, lpD = 0.0f;
        float largeur = 1.0f, tremble = 0.0f, trembleCos = 1.0f, trembleSin = 0.0f, trembleC = 1.0f, trembleS = 0.0f;
        float etouffe = 1.0f, etouffeR = 1.0f;
    } effets;
    // Sur le tas, prises a la construction : dans la voix, tout le plugin ne tenait plus sur la pile de Windows (1 Mo)
    std::vector<float> memoireG = std::vector<float> ((size_t) tailleTube), memoireD = memoireG;
    Satur satG3, satD3;
    float trim = 0.0f;
    float pliage = 0.0f, pliageVif = 1.0f; // Glisse : demi-tons au depart, et le rapport du moment
    static constexpr float pliageT = 0.035f;

    float sr = 48000.0f;
    bool vivante = false, coupe = false;
    int age = 0, fin = 0, fondu = 256;
    float coupeGain = 1.0f, coupePas = 0.0f;

    Machine machine = Machine::kick;
    int variante = 0;
    Macros m {};
    float force = 1.0f, gain = 1.0f, demiTons = 0.0f;
    droz::Rng rng, rngD;

    // Modes
    std::array<Mode, maxModes> modes {};
    int nbModes = 0, modesPeau = 0;
    float glisseDt = 0.0f, glisseT = 0.03f;

    // Bruit, filtres, enveloppes
    Svf f1, f2, f3, f4, f5, f6, f7, f8;
    Chute e1, e2, e3, e4;
    float larg = 0.0f, a1 = 0, a2 = 0, a3 = 0, a4 = 0;
    float phCarre[6] {}, pasCarre[6] {};
    float driveGain = 1.0f, driveComp = 1.0f;
    Satur satG, satD, satG2, satD2;

    // Snare
    float bandePart = 0.0f, bandeHz = 0.0f, bandeQ = 1.0f, bourdon = 0.0f, phBourdon = 0.0f, pasBourdon = 0.0f;
    float phHachure = 1.0f, pasHachure = 0.0f, tenuG = 0.0f, tenuD = 0.0f;
    int retardTimbre = 0, reprises = 0, ecartReprise = 1;
    float gModes = 0.0f, souffleLent = 0.0f;
    // Clap et grains
    int mains = 0;
    std::array<int, 8> dateMain {};
    std::array<float, 8> forceMain {};
    float grainEnv = 0.0f, grainProba = 0.0f, attaque = 0.0f;

    // Kick
    Kick kick;
    double phCorps = 0.0, phSub = 0.0, pasCorps = 0.0, pasSub = 0.0;
    float queue = 48.0f, tChute = 0.05f, tLong = 0.4f, volA = 1.0f, volB = 1.0f, douceur = 0.0f, gClick = 0.0f, gSub = 0.0f, gCorps = 1.0f;
    std::array<int, nbCouches> depart {};
    bool filtreBas = false, filtreHaut = false;
    float plafond = 0.0f;

    // FM
    double phFm = 0.0, phMod = 0.0, pasFm = 0.0, pasMod = 0.0;
    float index = 0.0f, tenue = 0.0f, tenueD = 0.0f, crans = 0.0f;
    int maintien = 1, compteur = 0;

    // Sample
    Son2 son;
    double posSon = 0.0, pasSon = 1.0;
    int departSon = 0;
    float gainSon = 0.0f, gainSynthe = 1.0f;
};
} // namespace ddm
