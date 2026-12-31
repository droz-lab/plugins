// Droz Snare, moteur : types communs. C++ pur, sans JUCE, sans allocation cote audio.
// Le moteur recoit des reglages (Params, lus a chaque bloc) et un modele (Modele : samples deja decodes,
// enveloppes, defilement), et rend du son. Le plugin, l'ecran et l'export passent tous par lui.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace snare
{
inline constexpr int nbSamples = 6;      // S1 a S6
inline constexpr int nbLayers = 7;       // + SYNTH
inline constexpr int idxSynth = 6;
inline constexpr int maxPoints = 32;     // points par enveloppe
inline constexpr int maxVoix = 4;        // coups superposes (option Queues)
inline constexpr int nbHarmoniques = 4;
inline constexpr double dureeMaxCoup = 10.0; // s : un coup s'arrete au plus tard ici

enum class Role : int { libre = 0, attaque = 1, corps = 2, queue = 3 };
enum class TypeEnv : int { volume = 0, pitch = 1, filtre = 2 };

//==============================================================================
/** Un sample decode, immuable une fois cree. Le moteur ne le possede pas : le plugin le garde en vie. */
struct Echantillon
{
    std::vector<float> g, d;   // canaux (d vide = mono)
    double sr = 48000.0;
    int transitoire = 0;       // indice du debut de l'attaque
    float niveauDb = -60.0f;   // RMS des 150 ms apres le transitoire
    std::string nom;           // "Snare 01.wav"
    std::string chemin;        // fichier d'origine (peut avoir disparu)
    std::uint64_t empreinte = 0; // identifiant du contenu (meme audio = meme empreinte)

    int taille() const noexcept { return static_cast<int> (g.size()); }
    bool stereo() const noexcept { return ! d.empty(); }
};

//==============================================================================
/** Un point d'enveloppe. `courbe` regle la courbure du segment qui PART de ce point (-1 a 1, 0 = droit).
    `suit` : pour le pitch de SYNTH, ce point suit la note quand le keytrack est allume. */
struct Point
{
    float t = 0.0f;      // ms depuis le debut du layer
    float v = 0.0f;      // volume : gain 0..1 ; pitch sample : demi-tons ; pitch SYNTH : Hz ; filtre : -1..1
    float courbe = 0.0f;
    bool suit = true;
};

/** Forme d'un segment : u dans 0..1, c dans -1..1 (0 = droit). c > 0 : demarre vite (chute rapide), c < 0 : demarre
    lentement. Courbe de Bezier quadratique rationnelle : point de controle sur l'anti-diagonale, de plus en plus
    pres du coin et de plus en plus lourd quand |c| monte. Pente finie aux deux bouts (pas de cassure), symetrique :
    la courbe c < 0 est le retournement de la courbe -c. Forme exacte (une racine carree), utilisable a chaque
    echantillon. */
inline float formeSegment (float u, float c) noexcept
{
    const float t = std::min (std::abs (c), 1.0f);
    if (t < 1.0e-4f)
        return u;
    if (c < 0.0f)
        return 1.0f - formeSegment (1.0f - u, t);
    const double a = 0.5 * (1.0 - 0.95 * t);          // controle (a, 1 - a)
    const double w = 1.0 + 4.0 * t * t;                // poids du controle : 1 (parabole) a 5 (tres franc)
    const double x = std::clamp (static_cast<double> (u), 0.0, 1.0);
    // x(s) = (2 w a s (1 - s) + s^2) / D, D = (1 - s)^2 + 2 w s (1 - s) + s^2 : x(s) = u est du second degre en s
    const double A = 1.0 - 2.0 * w * a - 2.0 * x * (1.0 - w);
    const double B = 2.0 * w * a + 2.0 * x * (1.0 - w);
    const double rac = std::sqrt (std::max (0.0, B * B + 4.0 * A * x));
    double sp;
    if (B >= 0.0)
        sp = B + rac > 1.0e-12 ? 2.0 * x / (B + rac) : 0.0;
    else
        sp = std::abs (A) > 1.0e-12 ? (rac - B) / (2.0 * A) : 0.0;
    sp = std::clamp (sp, 0.0, 1.0);
    const double q = 1.0 - sp;
    const double d = q * q + 2.0 * w * sp * q + sp * sp;
    const double y = (2.0 * w * (1.0 - a) * sp * q + sp * sp) / d;
    return static_cast<float> (std::clamp (y, 0.0, 1.0));
}

struct Enveloppe
{
    int n = 0;
    Point p[maxPoints] {};

    void vider() noexcept { n = 0; }
    bool ajouter (float t, float v, float courbe = 0.0f) noexcept
    {
        if (n >= maxPoints)
            return false;
        p[n++] = { t, v, courbe, true };
        return true;
    }
    float duree() const noexcept { return n > 0 ? p[n - 1].t : 0.0f; }

    /** Valeur au temps t (ms). Avant le premier point : sa valeur ; apres le dernier : sa valeur. */
    float valeur (float t) const noexcept
    {
        int seg = 0;
        return valeur (t, seg);
    }

    /** Meme chose avec un curseur : le temps avance, la recherche reprend ou elle s'etait arretee. */
    float valeur (float t, int& seg) const noexcept
    {
        if (n <= 0)
            return 0.0f;
        if (t <= p[0].t || n == 1)
            return p[0].v;
        if (seg < 0 || seg >= n - 1 || p[seg].t > t)
            seg = 0;
        while (seg < n - 1 && p[seg + 1].t < t)
            ++seg;
        if (seg >= n - 1)
            return p[n - 1].v;
        const auto& a = p[seg];
        const auto& b = p[seg + 1];
        const float len = b.t - a.t;
        const float u = len <= 1.0e-6f ? 1.0f : (t - a.t) / len;
        return a.v + (b.v - a.v) * formeSegment (std::clamp (u, 0.0f, 1.0f), a.courbe);
    }

    /** Remet les points dans l'ordre du temps (apres un deplacement). */
    void trier() noexcept
    {
        std::stable_sort (p, p + n, [] (const Point& a, const Point& b) { return a.t < b.t; });
    }
};

//==============================================================================
/** Reglages d'un layer lus a chaque bloc (parametres de l'hote). Les continus sont lisses dans le moteur. */
struct ParamsLayer
{
    bool on = true, mute = false, solo = false, inverse = false, keytrack = false, envPitch = true;
    Role role = Role::libre;
    float volDb = 0.0f;     // -60 (silence) a +12
    float pan = 0.0f;       // -1..1
    float pitch = 0.0f;     // demi-tons, -24..24
    float filtre = 0.0f;    // -1 (passe-bas ferme) .. 0 (transparent) .. 1 (passe-haut ouvert)
    float reso = 0.0f;      // 0..1
    float sat = 0.0f;       // 0..1
    float haasMs = 0.0f;    // -30..30 ms : < 0 retarde la gauche (le son part a droite), > 0 retarde la droite
    float largeur = 1.0f;   // 0 (mono) .. 1 (tel quel) .. 2 (stereo doublee) ; sans effet sur un sample mono
    float fin = 0.0f;       // ms, fondu d'entree
    float fout = 5.0f;      // ms, fondu de sortie
    float decal = 0.0f;     // ms
    float courbeIn = 0.0f, courbeOut = 0.0f; // courbure des fondus d'entree et de sortie, -1..1 (0 = droit)
    // micro-variations, 0..1
    float varVol = 0.0f, varPitch = 0.0f, varFiltre = 0.0f, varDepart = 0.0f;
    // SYNTH seulement
    float harm = 0.0f;      // 0..1, dose des harmoniques
    float phase = 0.0f;     // degres, 0..360
    float hGain[nbHarmoniques] { 0.5f, 0.3f, 0.2f, 0.1f };
    float hRatio[nbHarmoniques] { 2.0f, 3.0f, 4.0f, 5.0f };
    float hDecay[nbHarmoniques] { 60.0f, 40.0f, 30.0f, 20.0f }; // ms
    float hPhase[nbHarmoniques] { 0.0f, 0.0f, 0.0f, 0.0f };     // degres
};

struct Params
{
    ParamsLayer l[nbLayers];
    bool parts = false;
    float frontiere[2] { 15.0f, 90.0f };  // ms
    float fondu[2] { 6.0f, 20.0f };       // ms, longueur des fondus croises
    bool autoCourbe[2] { true, true };
    float courbe[2] { 0.0f, 0.0f };       // 0 = lineaire, 1 = puissance constante (si pas auto)
    float sensibilite = 0.7f;             // velocite -> volume, 0..1
    bool expressive = false;
    float doseExpressive = 0.5f;          // 0..1
    float variation = 1.0f;               // dose globale des micro-variations, 0..1
    bool queues = false;                  // laisser les queues se superposer
    float pitchMaster = 0.0f;             // demi-tons, -24..24, ajoute au pitch de tous les layers
    bool masterEnvOn = true;              // courbe de volume du coup entier (Master env)
};

inline constexpr float haasMaxMs = 30.0f;

//==============================================================================
/** Ce qui ne passe pas par les parametres : samples, enveloppes, defilement. Taille fixe : copiable sans allocation. */
struct ModeleLayer
{
    const Echantillon* ech = nullptr; // nullptr = layer vide (SYNTH : ignore)
    int defil = 0;            // defilement du contenu, en echantillons DU SAMPLE (positif = contenu avance)
    float duree = 0.0f;       // ms, 0 = jusqu'a la fin du sample (layer Libre raccourci par son bord)
    float alignMs = 0.0f;     // reglage trouve par Aligner (separe du defilement et du decalage)
    bool alignInverse = false;
    Enveloppe env[3];         // volume, pitch, filtre
    int verrouPhase = -1;     // SYNTH : indice du point ou la phase reste fixe, -1 = au debut
};

struct Modele
{
    ModeleLayer l[nbLayers];
    Enveloppe envMaster;         // Master env : volume du coup entier (0..1), depuis le debut du coup ; vide = a plat
    float rho[2] { 1.0f, 1.0f }; // ressemblance mesuree aux deux frontieres (courbe Auto), 0..1
    std::uint64_t generation = 0;
};

/** Une enveloppe a plat (un seul point). */
inline Enveloppe enveloppePlate (float v) noexcept
{
    Enveloppe e;
    e.ajouter (0.0f, v);
    return e;
}

/** Enveloppes de depart. */
inline void enveloppesParDefaut (Enveloppe (&env)[3], bool synth)
{
    for (auto& e : env)
        e.vider();
    if (synth)
    {
        env[0].ajouter (0.0f, 1.0f, 0.0f);
        env[0].ajouter (4.0f, 1.0f, 0.55f);
        env[0].ajouter (180.0f, 0.0f, 0.0f);
        env[1].ajouter (0.0f, 400.0f, 0.6f);
        env[1].ajouter (35.0f, 180.0f, 0.0f);
        env[1].ajouter (180.0f, 170.0f, 0.0f);
        env[2].ajouter (0.0f, 0.0f);
    }
    else
    {
        env[0].ajouter (0.0f, 1.0f);
        env[1].ajouter (0.0f, 0.0f);
        env[2].ajouter (0.0f, 0.0f);
    }
}

inline float dbVersGain (float db) noexcept { return db <= -59.9f ? 0.0f : std::pow (10.0f, db * 0.05f); }
inline float gainVersDb (float g) noexcept { return g <= 1.0e-6f ? -120.0f : 20.0f * std::log10 (g); }
} // namespace snare
