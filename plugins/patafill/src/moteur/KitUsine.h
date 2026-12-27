// Kit d'usine : one-shots tires des boucles de yoy (faites maison, droits cedes au projet), ranges en FLAC dans
// kit/ et compiles dans le plugin. L'audio se lit cote Pool (JUCE) ; ici, seulement la liste.
// Sons synthetises : servent aux tests (positions et tags connus d'avance), plus au kit.
#pragma once

#include "Types.h"

#include <vector>

namespace pf
{
struct SonUsine
{
    const char* id;  // identifiant stable, garde dans l'etat
    const char* nom;
    Tag tag;
};

inline constexpr int nbSonsUsine = 100;
const SonUsine& sonUsine (int index) noexcept;
int indexUsine (const char* id) noexcept; // -1 si inconnu

/** Sons synthetises pour les tests : grosse caisse, caisse claire, tom haut, tom bas, charleston, cymbale, rim. */
inline constexpr int nbSonsSynth = 7;
Tag tagSynth (int index) noexcept;
/** Synthese deterministe d'un son de test, mono. */
std::vector<float> synthetiserSon (int index, double sr = 48000.0);
} // namespace pf
