#pragma once

// v1.0 : les specimens de Courbes, un par courbe (dessins originaux, traits fins, couleur de piste de la charte).
// Dessines tete vers la droite : on lit leur chemin dans le sens de la lecture.

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace specimens
{
constexpr int nombre = 8;

inline const char* nom (int i) noexcept
{
    static const char* noms[nombre] = { "Mite", "Fourmi", "Gerris", "Luciole", "Scarabée", "Libellule", "Coccinelle", "Phasme" };
    return noms[((i % nombre) + nombre) % nombre];
}

/** Le dessin du specimen `i`, dans un carre de 48 x 48, tete en haut. */
inline const juce::Path& dessin (int i)
{
    static const auto tous = []
    {
        static const char* svg[nombre] = {
            "M21 9a3 3 0 1 0 6 0a3 3 0 1 0 -6 0M24 12C17 14 15 30 18 44L24 40L30 44C33 30 31 14 24 12M24 13V40M19 28H29M18 35H30M22 7C18 3 12 3 8 7M26 7C30 3 36 3 40 7",
            "M20 10a4 4 0 1 0 8 0a4 4 0 1 0 -8 0M20.5 20a3.5 3.5 0 1 0 7 0a3.5 3.5 0 1 0 -7 0M18 33a6 8 0 1 0 12 0a6 8 0 1 0 -12 0M21 19L12 14M21 21L11 22M21 23L13 30M27 19L36 14M27 21L37 22M27 23L35 30M22 7L17 2M26 7L31 2",
            "M21 24a3 9 0 1 0 6 0a3 9 0 1 0 -6 0M22 18L8 6M26 18L40 6M22 26L4 30M26 26L44 30M23 31L12 44M25 31L36 44",
            "M20 24a4 11 0 1 0 8 0a4 11 0 1 0 -8 0M24 14C14 10 10 18 12 26M24 14C34 10 38 18 36 26M22 13L19 7M26 13L29 7M20 38a4 4 0 1 0 8 0a4 4 0 1 0 -8 0",
            "M14 28a10 12 0 1 0 20 0a10 12 0 1 0 -20 0M24 16V40M20 13a4 3 0 1 0 8 0a4 3 0 1 0 -8 0M22 10L19 4M26 10L29 4M14 24L6 20M14 30L5 32M15 36L8 42M34 24L42 20M34 30L43 32M33 36L40 42",
            "M24 10V44M21 7a3 3 0 1 0 6 0a3 3 0 1 0 -6 0M24 16C14 8 4 10 4 14S16 18 24 18M24 16C34 8 44 10 44 14S32 18 24 18M24 22C16 22 6 26 7 29S18 26 24 24M24 22C32 22 42 26 41 29S30 26 24 24",
            "M12 27a12 12 0 1 0 24 0a12 12 0 1 0 -24 0M24 15V39M19 14a5 4 0 0 1 10 0M17 24a2 2 0 1 0 4 0a2 2 0 1 0 -4 0M27 24a2 2 0 1 0 4 0a2 2 0 1 0 -4 0M18 32a2 2 0 1 0 4 0a2 2 0 1 0 -4 0M26 32a2 2 0 1 0 4 0a2 2 0 1 0 -4 0",
            "M24 6V44M24 14L12 6M24 14L36 6M24 24L10 26M24 24L38 26M24 32L14 44M24 32L34 44M24 6L20 2M24 6L28 2",
        };
        std::array<juce::Path, nombre> p;
        for (int k = 0; k < nombre; ++k)
            p[static_cast<size_t> (k)] = juce::Drawable::parseSVGPath (svg[k]);
        return p;
    }();
    return tous[static_cast<size_t> (((i % nombre) + nombre) % nombre)];
}

/** Dessine le specimen `i` centre en `centre`, de `taille` pixels, oriente selon `angle` (radians, 0 = vers la droite). */
inline void dessiner (juce::Graphics& g, int i, juce::Point<float> centre, float taille, float angle, juce::Colour couleur, float epaisseur = 2.0f)
{
    const float echelle = taille / 48.0f;
    const auto t = juce::AffineTransform::translation (-24.0f, -24.0f)
                       .rotated (juce::MathConstants<float>::halfPi + angle) // tete en haut -> vers la droite, puis le chemin
                       .scaled (echelle)
                       .translated (centre.x, centre.y);
    g.setColour (couleur);
    g.strokePath (dessin (i), juce::PathStrokeType (epaisseur, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), t);
}
} // namespace specimens
