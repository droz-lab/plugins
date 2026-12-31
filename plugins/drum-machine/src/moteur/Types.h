// Drum Machine : ce que porte une piste. C++ pur, sans JUCE. Tailles fixes : une piste se copie d'un bloc vers l'audio.
#pragma once

#include <droz/kit.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace ddm
{
constexpr int nbPistes = droz::kit::maxPistes;
constexpr int nbBase = 6;    // les macros qui font le son
constexpr int nbMacros = 12; // avec les six qui le transforment, neutres au depart
constexpr int nbSortiesSeparees = 8;
constexpr float pi = 3.14159265358979f;
constexpr float deuxPi = 2.0f * pi;

/** Les moteurs de son. L'ordre est fige : il est garde dans les etats et les presets. */
enum class Machine : uint8_t { kick = 0, kickFantome, snare, snareFantome, clap, hat, grains, cymbale, peau, lame, fm, tole, nb };
constexpr int nbMachines = (int) Machine::nb;

/** Ce que fait une macro de 7 a 12. Les deux premieres sont a double sens (neutre au milieu), les autres partent de zero. */
enum class Effet : uint8_t { propre = 0 /* fait par la machine */, glisse, couleur, largeur, nuance, attaque, drive, grain, tube, tremble, etouffe };

struct Pad { uint8_t x, y; }; // deux macros

struct InfoMachine
{
    const char* id;
    const char* nom;
    const char* macros[nbMacros];
    const char* aides[nbMacros];
    Effet effets[nbMacros - nbBase];
    Pad pads[2];
};
inline constexpr float neutreMacro (int i) noexcept { return i == nbBase || i == nbBase + 1 ? 0.5f : 0.0f; }

inline const InfoMachine& info (Machine m) noexcept
{
    static constexpr InfoMachine t[] = {
        { "kick", "Kick", { "Hauteur", "Chute", "Longueur", "Click", "Sub", "Drive", "Plongeon", "Couleur", "Harmoniques", "Écrasé", "Rondeur", "Grain" },
          { "Note où le kick se pose", "Temps que met la hauteur à descendre", "Durée du corps", "Attaque ajoutée au début", "Grave pur sous le corps", "Saturation du kick",
            "De quelle hauteur le kick tombe", "Plus sombre à gauche, plus clair à droite", "Le corps s'entend sur de petites enceintes", "Écrête le kick : plus dense, plus fort", "Attaque adoucie, le coup devient rond", "Grain numérique, comme un vieux sampler" },
          { Effet::propre, Effet::couleur, Effet::propre, Effet::propre, Effet::attaque, Effet::grain }, { { 1, 6 }, { 5, 9 } } },
        { "kick-fantome", "Kick fantôme", { "Douceur", "Longueur", "Filtre", "Click", "Hauteur", "Lien", "Glissé", "Nuance", "Rondeur", "Drive", "Grain", "Étouffé" },
          { "Plus doux et plus discret", "Durée, par rapport au kick", "Étouffe les aigus", "Garde plus ou moins le click du kick", "Plus haut que le kick", "À fond, il suit les retouches du kick (sauf Couleur, Rondeur et Grain)",
            "La hauteur tombe après la frappe, ou monte (à gauche)", "Différence entre coup doux et coup fort", "Attaque adoucie, le coup devient rond", "Saturation", "Grain numérique, comme un vieux sampler", "Une main posée sur le son : il s'arrête plus tôt" },
          { Effet::glisse, Effet::nuance, Effet::attaque, Effet::drive, Effet::grain, Effet::etouffe }, { { 0, 2 }, { 1, 4 } } },
        { "snare", "Snare", { "Hauteur", "Corps", "Claque", "Timbre", "Queue", "Drive", "Glissé", "Largeur", "Fils", "Pièce", "Tube", "Grain" },
          { "Hauteur de la peau", "Présence de la peau", "Attaque sèche", "Bruit sombre ou clair", "Durée du bruit", "Saturation",
            "La hauteur tombe après la frappe, ou monte (à gauche)", "Du mono au très large", "Les fils de la snare vibrent avec la peau", "La salle autour du coup", "Le son résonne dans un tuyau", "Grain numérique, comme un vieux sampler" },
          { Effet::glisse, Effet::largeur, Effet::propre, Effet::propre, Effet::tube, Effet::grain }, { { 1, 2 }, { 3, 4 } } },
        { "snare-fantome", "Rim / fantôme", { "Douceur", "Mélange", "Bois", "Timbre", "Queue", "Lien", "Glissé", "Largeur", "Pièce", "Drive", "Tube", "Grain" },
          { "Plus doux et plus discret", "Du rim à la snare effleurée", "Hauteur et dureté du bois", "Bruit sombre ou clair", "Durée", "À fond, elle suit les retouches de la snare (sauf Glissé, Largeur, Tube et Grain)",
            "La hauteur tombe après la frappe, ou monte (à gauche)", "Du mono au très large", "La salle autour de la snare effleurée (Mélange vers la droite)", "Saturation", "Le son résonne dans un tuyau", "Grain numérique, comme un vieux sampler" },
          { Effet::glisse, Effet::largeur, Effet::propre, Effet::drive, Effet::tube, Effet::grain }, { { 1, 2 }, { 3, 4 } } },
        { "clap", "Clap", { "Mains", "Écart", "Corps", "Queue", "Filtre", "Drive", "Couleur", "Largeur", "Attaque", "Tube", "Grain", "Étouffé" },
          { "Nombre de mains", "Temps entre les mains", "Épaisseur du médium", "Durée de la pièce", "Sombre ou clair", "Saturation",
            "Plus sombre à gauche, plus clair à droite", "Du mono au très large", "Le son entre plus doucement", "Le son résonne dans un tuyau", "Grain numérique, comme un vieux sampler", "Une main posée sur le son : il s'arrête plus tôt" },
          { Effet::couleur, Effet::largeur, Effet::attaque, Effet::tube, Effet::grain, Effet::etouffe }, { { 0, 1 }, { 3, 4 } } },
        { "hat", "Hat", { "Hauteur", "Longueur", "Métal", "Souffle", "Filtre", "Humain", "Glissé", "Largeur", "Attaque", "Drive", "Tremblé", "Grain" },
          { "Hauteur du métal", "Durée", "Part de métal", "Part de souffle", "Sombre ou fin et brillant", "Petites différences d'un coup à l'autre",
            "La hauteur tombe après la frappe, ou monte (à gauche)", "Du mono au très large", "Le son entre plus doucement", "Saturation", "Le volume tremble, plus vite vers la droite", "Grain numérique, comme un vieux sampler" },
          { Effet::glisse, Effet::largeur, Effet::attaque, Effet::drive, Effet::tremble, Effet::grain }, { { 2, 3 }, { 1, 4 } } },
        { "grains", "Shaker", { "Grain", "Longueur", "Souffle", "Filtre", "Humain", "Largeur", "Couleur", "Nuance", "Drive", "Tube", "Tremblé", "Grain" },
          { "Grains fins ou gros", "Durée du geste", "Part de souffle", "Sombre ou clair", "Petites différences d'un coup à l'autre", "Du mono au très large",
            "Plus sombre à gauche, plus clair à droite", "Différence entre coup doux et coup fort", "Saturation", "Le son résonne dans un tuyau", "Le volume tremble, plus vite vers la droite", "Grain numérique, comme un vieux sampler" },
          { Effet::couleur, Effet::nuance, Effet::drive, Effet::tube, Effet::tremble, Effet::grain }, { { 0, 1 }, { 2, 3 } } },
        { "cymbale", "Cymbale", { "Hauteur", "Cloche", "Brillance", "Longueur", "Frappe", "Largeur", "Glissé", "Couleur", "Attaque", "Drive", "Tremblé", "Étouffé" },
          { "Taille de la cymbale", "Part de la cloche", "Sombre ou claire", "Durée", "Attaque de la baguette", "Du mono au très large",
            "La hauteur tombe après la frappe, ou monte (à gauche)", "Plus sombre à gauche, plus clair à droite", "Le son entre plus doucement", "Saturation", "Le volume tremble, plus vite vers la droite", "Une main posée sur le son : il s'arrête plus tôt" },
          { Effet::glisse, Effet::couleur, Effet::attaque, Effet::drive, Effet::tremble, Effet::etouffe }, { { 1, 2 }, { 3, 4 } } },
        { "peau", "Peau", { "Hauteur", "Peau", "Glissé", "Longueur", "Frappe", "Drive", "Couleur", "Largeur", "Tube", "Tremblé", "Étouffé", "Grain" },
          { "Note de la peau", "Étouffée ou résonante", "La hauteur glisse après la frappe", "Durée", "Main douce ou claquée", "Saturation",
            "Plus sombre à gauche, plus clair à droite", "Du mono au très large", "Le son résonne dans un tuyau", "Le volume tremble, plus vite vers la droite", "Une main posée sur le son : il s'arrête plus tôt", "Grain numérique, comme un vieux sampler" },
          { Effet::couleur, Effet::largeur, Effet::tube, Effet::tremble, Effet::etouffe, Effet::grain }, { { 1, 3 }, { 2, 4 } } },
        { "lame", "Bois et métal", { "Hauteur", "Matière", "Résonance", "Longueur", "Frappe", "Largeur", "Glissé", "Couleur", "Drive", "Tube", "Tremblé", "Étouffé" },
          { "Note de l'objet", "Du bois au métal", "Présence des harmoniques", "Durée", "Mailloche douce ou dure", "Du mono au très large",
            "La hauteur tombe après la frappe, ou monte (à gauche)", "Plus sombre à gauche, plus clair à droite", "Saturation", "Le son résonne dans un tuyau", "Le volume tremble, plus vite vers la droite", "Une main posée sur le son : il s'arrête plus tôt" },
          { Effet::glisse, Effet::couleur, Effet::drive, Effet::tube, Effet::tremble, Effet::etouffe }, { { 1, 2 }, { 3, 4 } } },
        { "fm", "Glitch FM", { "Ratio", "Index", "Chute", "Longueur", "Bits", "Hasard", "Glissé", "Couleur", "Attaque", "Drive", "Tube", "Étouffé" },
          { "Rapport entre les deux oscillateurs", "Force de la modulation", "Vitesse de la chute", "Durée", "Grain numérique", "Change de forme à chaque coup",
            "La hauteur tombe après la frappe, ou monte (à gauche)", "Plus sombre à gauche, plus clair à droite", "Le son entre plus doucement", "Saturation", "Le son résonne dans un tuyau", "Une main posée sur le son : il s'arrête plus tôt" },
          { Effet::glisse, Effet::couleur, Effet::attaque, Effet::drive, Effet::tube, Effet::etouffe }, { { 0, 1 }, { 2, 3 } } },
        { "tole", "Tôle", { "Hauteur", "Métal", "Résonance", "Longueur", "Frappe", "Drive", "Glissé", "Largeur", "Attaque", "Tube", "Tremblé", "Grain" },
          { "Taille de la plaque", "Rouillée ou claire", "Présence des modes aigus", "Durée", "Choc plus ou moins dur", "Saturation",
            "La hauteur tombe après la frappe, ou monte (à gauche)", "Du mono au très large", "Le son entre plus doucement", "Le son résonne dans un tuyau", "Le volume tremble, plus vite vers la droite", "Grain numérique, comme un vieux sampler" },
          { Effet::glisse, Effet::largeur, Effet::attaque, Effet::tube, Effet::tremble, Effet::grain }, { { 1, 2 }, { 3, 4 } } },
    };
    static_assert (sizeof (t) / sizeof (t[0]) == (size_t) Machine::nb);
    return t[(int) m < nbMachines ? (int) m : 0];
}

//==============================================================================
/** Une courbe a points, normalisee : x et y de 0 a 1. La courbure plie le segment qui part du point. */
struct Point
{
    float x = 0.0f, y = 0.0f, courbure = 0.0f; // courbure -1 (creux) a 1 (bombe)
};

struct Courbe
{
    static constexpr int maxPoints = 8;
    std::array<Point, maxPoints> p {};
    int n = 0;

    float valeur (float x) const noexcept
    {
        if (n <= 0)
            return 0.0f;
        if (x <= p[0].x)
            return p[0].y;
        for (int i = 1; i < n; ++i)
            if (x < p[(size_t) i].x)
            {
                const auto& a = p[(size_t) i - 1];
                const auto& b = p[(size_t) i];
                const float t = (x - a.x) / std::max (1.0e-5f, b.x - a.x);
                return a.y + (b.y - a.y) * plier (t, a.courbure);
            }
        return p[(size_t) n - 1].y;
    }

    /** 0 -> 0, 1 -> 1 ; k > 0 avance vite puis se calme (chute exponentielle), k < 0 l'inverse. */
    static float plier (float t, float k) noexcept
    {
        if (std::abs (k) < 0.01f)
            return t;
        const float c = k * 7.0f;
        return (1.0f - std::exp (-c * t)) / (1.0f - std::exp (-c));
    }

    /** Remet les points dans l'ordre et dans les bornes. */
    void ranger() noexcept
    {
        n = std::clamp (n, 0, maxPoints);
        for (int i = 0; i < n; ++i)
        {
            auto& q = p[(size_t) i];
            q.x = std::isfinite (q.x) ? std::clamp (q.x, 0.0f, 1.0f) : 0.0f;
            q.y = std::isfinite (q.y) ? std::clamp (q.y, 0.0f, 1.0f) : 0.0f;
            q.courbure = std::isfinite (q.courbure) ? std::clamp (q.courbure, -1.0f, 1.0f) : 0.0f;
            if (i > 0)
                q.x = std::max (q.x, p[(size_t) i - 1].x);
        }
    }
};

enum class Couche : uint8_t { sub = 0, corps, click, matiere, nb };
constexpr int nbCouches = (int) Couche::nb;

/** Place d'une couche dans le kick. */
struct ReglageCouche
{
    float decalageMs = 0.0f; // -10 a 30
    float phase = 0.0f;      // degres ; click et matiere : 180 = inversee
    float niveauDb = 0.0f;
    uint8_t muette = 0;
};

enum class Drive : uint8_t { bande = 0, lampe, clipper, repli, nb };

/** Tout ce que la page Kick regle en plus des six macros. */
struct Kick
{
    Courbe hauteur, volume;
    float etendue = 46.0f;                 // demi-tons au-dessus de la queue au premier instant
    std::array<float, 7> harmoniques {};   // niveaux 0..1 des partiels 2 a 8
    std::array<ReglageCouche, nbCouches> couches {};
    uint8_t typeClick = 0;                 // 0 souffle, 1 mailloche, 2 tic, 3 grain
    uint8_t typeDrive = 0;                 // Drive
    float passeBas = 20000.0f, passeHaut = 20.0f, resonance = 0.0f;
    float plafondDb = 0.0f;                // clipper du kick : 0 = eteint, jusqu'a -18
    uint8_t suitTonalite = 0;

    Kick() noexcept { parDefaut(); }
    void parDefaut() noexcept
    {
        // Mesures du pack de reference (NOTES.md) : 355 Hz au depart, 101 a 30 ms, 57 a 80 ms, queue vers 46.
        hauteur.n = 3;
        hauteur.p[0] = { 0.0f, 1.0f, 0.16f };
        hauteur.p[1] = { 0.25f, 0.33f, 0.48f };
        hauteur.p[2] = { 1.0f, 0.0f, 0.0f };
        volume.n = 3;
        volume.p[0] = { 0.0f, 1.0f, 0.1f };
        volume.p[1] = { 0.3f, 0.62f, 0.55f };
        volume.p[2] = { 1.0f, 0.0f, 0.0f };
        harmoniques.fill (0.0f);
    }
};

/** La couche de sample d'une piste (le son lui-meme est a cote, voir Moteur). */
struct ReglageSample
{
    float niveauDb = -6.0f, decalageMs = 0.0f, demiTons = 0.0f, synthese = 1.0f; // synthese : niveau 0..1 du son de synthese
    uint8_t inverse = 0;
};

/** L'elan : ce qui monte avant un coup (presnare, prekick, preperc). */
enum class TypeElan : uint8_t { aucun = 0, aspire, souffle, frappes, montee, nb };
constexpr float longueursElan[] = { 0.125f, 1.0f / 6.0f, 0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 1.0f }; // noires
constexpr int nbLongueursElan = (int) (sizeof (longueursElan) / sizeof (longueursElan[0]));
struct Elan
{
    uint8_t type = 0;      // TypeElan
    uint8_t longueur = 4;  // dans longueursElan
    uint8_t coups = 2;     // type Frappes : 1 a 6
    uint8_t note = 255;    // note MIDI qui le lance, 255 = aucune
    float niveauDb = -6.0f, timbre = 0.5f, creuxMs = 10.0f; // creux : silence juste avant le coup
    float presence = 0.25f; // 0 a 1 : de rarement (les fins de phrase) a chaque coup
};

/** Une piste, hors reglages automatisables (macros, niveau, panoramique, envois). */
struct Piste
{
    uint8_t active = 0;
    droz::kit::Son son = droz::kit::Son::kick;
    Machine machine = Machine::kick;
    uint8_t variante = 0;
    uint8_t groupe = 0;
    droz::kit::Role role = droz::kit::Role::duStyle;
    uint8_t note = 36;
    int8_t varianteDe = -1;  // piste d'origine d'un fantome
    int8_t coupePar = -1;    // une seule piste, pour Humus qui joue ce moteur ; la Drum Machine se sert de coupePistes
    uint16_t coupePistes = 0;   // les pistes qui coupent celle-ci, un bit chacune (hat ferme et pedale -> hat ouvert)
    uint8_t sortie = 0;      // 0 principale, 1 a 8 separees
    float trimDb = 0.0f;     // met tous les sons d'usine au meme poids
    char nom[droz::kit::tailleNom] {};
    ReglageSample sample;
    Elan elan;
    Kick kick;
};

struct Reglages
{
    std::array<Piste, nbPistes> pistes {};
    std::array<droz::kit::Groupe, droz::kit::maxGroupes> groupes {};
};
static_assert (std::is_trivially_copyable_v<Reglages>);

using Macros = std::array<float, nbMacros>;
/** Six macros de base, les autres neutres. */
inline constexpr Macros macrosDeBase (float a, float b, float c, float d, float e, float f) noexcept
{
    Macros m { a, b, c, d, e, f };
    for (int i = nbBase; i < nbMacros; ++i)
        m[(size_t) i] = neutreMacro (i);
    return m;
}

inline float melange (float a, float b, float t) noexcept { return a + (b - a) * t; }
/** a a b en progression geometrique (hauteurs, durees). */
inline float expo (float a, float b, float t) noexcept { return a * std::pow (b / a, t); }
inline float dbGain (float db) noexcept { return std::pow (10.0f, db * 0.05f); }

// Ce que valent les macros du kick, partages par le son et l'interface.
inline float hauteurKick (float m) noexcept { return expo (28.0f, 98.0f, m); }          // Hz
inline float chuteKick (float m) noexcept { return expo (0.012f, 0.4f, m); }            // s
inline float longueurKick (float m) noexcept { return expo (0.08f, 2.5f, m); }          // s
/** Le kick tel qu'il joue : sa page, plus les macros Plongeon, Harmoniques et Ecrase. */
inline Kick kickJoue (Kick k, const Macros& m) noexcept
{
    if (std::abs (m[6] - 0.5f) > 0.004f)
        k.etendue = std::min (84.0f, k.etendue * std::pow (2.0f, (m[6] - 0.5f) * 2.0f));
    if (m[8] > 0.004f)
    {
        static constexpr float part[] = { 0.9f, 0.6f, 0.38f, 0.26f, 0.16f, 0.1f, 0.06f };
        for (size_t i = 0; i < k.harmoniques.size(); ++i)
            k.harmoniques[i] = std::min (1.0f, k.harmoniques[i] + m[8] * part[i]);
    }
    if (m[9] > 0.004f)
        k.plafondDb = std::max (-20.0f, k.plafondDb - 16.0f * m[9]);
    return k;
}
/** La tonique la plus proche de la queue d'un kick, a l'octave pres. */
inline float queueSurTonique (float hz, int tonique) noexcept
{
    const float n = 69.0f + 12.0f * std::log2 (hz / 440.0f);
    return 440.0f * std::pow (2.0f, ((float) tonique + 12.0f * std::round ((n - (float) tonique) / 12.0f) - 69.0f) / 12.0f);
}
} // namespace ddm
