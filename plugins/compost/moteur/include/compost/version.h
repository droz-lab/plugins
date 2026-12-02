#pragma once

// Versions du moteur de Compost. Le moteur ne depend ni de JUCE ni du plugin.
namespace compost
{
inline constexpr const char* versionMoteur = "0.12.0";

// Format des fichiers de la base de connaissances (savoir/FORMAT.md).
// Il monte seulement quand un ancien fichier ne peut plus etre lu tel quel.
inline constexpr int formatBase = 1;
}
