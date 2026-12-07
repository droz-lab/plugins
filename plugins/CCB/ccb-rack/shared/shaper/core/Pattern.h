#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <array>
#include <functional>
#include <vector>

namespace shaper
{

constexpr int maxSteps = 32;
constexpr int maxPointsPerStep = 32;
constexpr int numSlots = 8;
/** Patterns d'une instance : 0 = zone d'edition, 1..8 = slots de stockage. */
constexpr int numBanks = numSlots + 1;
constexpr int editIndex = 0;

/** Mode de la grille : binaire (par defaut), triolet ou pointe. */
enum class GridMode { binary = 0, triplet, dotted };

/** Resolution d'un pas (valeur de note de base, avant triolet / pointe). */
enum class Rate { r1_32 = 0, r1_16, r1_8, r1_4, r1_2, r1_1 };
constexpr int numRates = 6;

juce::String rateName (Rate);
juce::String gridName (GridMode);

/** Un point de la forme d'un pas.
    x : position dans le pas (0..1), y : niveau (0..1),
    curve : courbure du segment qui part de ce point vers le suivant (-1..1). */
struct ShapePoint
{
    float x = 0.0f, y = 1.0f, curve = 0.0f;
    bool operator== (const ShapePoint& o) const noexcept
    {
        return juce::exactlyEqual (x, o.x) && juce::exactlyEqual (y, o.y) && juce::exactlyEqual (curve, o.curve);
    }
};

/** Courbure d'un segment : t (0..1) -> t' (0..1). curve = 0 : droite. */
float applyCurve (float t, float curve) noexcept;

/** Un pas : une forme dessinee par points (toujours un point en x = 0 et un en x = 1),
    repetee "ratchet" fois dans la duree du pas. Le niveau du pas est son point le plus haut. */
struct Step
{
    std::vector<ShapePoint> points { { 0.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 0.0f } };
    int ratchet = 1;        // 1..4
    bool locked = false;    // verrou : jamais touche par le generateur

    /** Valeur de la forme de base (sans ratchet) en x (0..1). */
    float evaluateBase (float x) const noexcept;
    /** Valeur dans le pas, ratchet compris. */
    float evaluate (float x) const noexcept;

    float peak() const noexcept;
    bool isOn() const noexcept { return peak() > 0.001f; }

    /** Remet les points dans un etat valide (tries, bornes, extremites en 0 et 1). */
    void sanitise();
    /** Multiplie tous les niveaux pour que le point le plus haut vaille newPeak. */
    void setPeak (float newPeak);

    bool operator== (const Step& o) const noexcept { return points == o.points && ratchet == o.ratchet && locked == o.locked; }
    bool operator!= (const Step& o) const noexcept { return ! (*this == o); }
};

/** Un pattern complet (un slot). Les 32 pas sont toujours conserves : reduire le
    nombre de pas puis l'augmenter retrouve les pas d'avant. */
struct Pattern
{
    int numSteps = 16;
    Rate rate = Rate::r1_16;
    GridMode grid = GridMode::binary;
    juce::String name;      // nom du preset d'origine (affichage)
    std::array<Step, maxSteps> steps;

    /** Duree d'un pas en noires (beats). */
    double stepBeats() const noexcept;
    double lengthBeats() const noexcept { return stepBeats() * numSteps; }
    /** Nombre de pas par noire (peut etre fractionnaire). */
    double stepsPerBeat() const noexcept { return 1.0 / stepBeats(); }

    /** Valeur du pattern a une position (0..1 de la longueur totale, sans swing). */
    float evaluate (double phase) const noexcept;

    juce::ValueTree toTree() const;
    static Pattern fromTree (const juce::ValueTree&);

    bool operator== (const Pattern& o) const noexcept
    {
        return numSteps == o.numSteps && rate == o.rate && grid == o.grid && steps == o.steps;
    }
    bool operator!= (const Pattern& o) const noexcept { return ! (*this == o); }
};

/** Formes de base, normalisees (point le plus haut = 1). */
namespace shapes
{
    Step flat (float level = 1.0f);
    Step off();
    /** Plein puis coupe a "length" (0..1) : gate carre. */
    Step gate (float length, float level = 1.0f);
    /** Descente 1 -> 0 (pluck / decay). curve < 0 : chute rapide puis queue douce. */
    Step decay (float curve = -0.55f, float level = 1.0f, float tail = 0.0f);
    /** Montee 0 -> 1. */
    Step rise (float curve = -0.4f, float level = 1.0f);
    /** Triangle 0 -> 1 -> 0, sommet en "apex". */
    Step triangle (float apex = 0.5f, float level = 1.0f);
    /** Pompe facon sidechain : creux au debut puis remontee courbe. */
    Step pump (float dip = 0.0f, float recover = 0.75f, float level = 1.0f);
    /** Forme qui suit une fonction f(t) (t 0..1 sur [from, to] du pas), echantillonnee. */
    Step sampled (const std::function<float (float)>& f, int numPoints);
    /** Morceau [t0, t1] d'une pompe qui dure tout l'intervalle 0..1 (plusieurs pas) :
        creux "dip", remontee exponentielle jusqu'a "recover", puis plein. Segments
        exacts (la courbure reproduit l'exponentielle) : peu de points a editer. */
    Step pumpSlice (float t0, float t1, float dip, float recover);
}

} // namespace shaper
