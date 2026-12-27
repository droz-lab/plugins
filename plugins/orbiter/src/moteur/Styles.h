#pragma once
// 0.19 (Zomban, 25/12 : « plus de styles, aux générateurs et aux presets ») : la carte de chaque style.
// Un style colore l'écriture (profil harmonique de Compost, sous-division de la basse) et le jeu (paliers de densité,
// vélocité, Vie, swing). Les 6 premiers gardent exactement le comportement d'avant la 0.19.
#include "Types.h"

#include <algorithm>
#include <cmath>

namespace gen
{
struct ProfilStyle
{
    const char* nom;          // UTF-8, pour l'interface (fr() le convertit)
    const char* profil;       // profil harmonique de Compost (nullptr = selon Cosmogony)
    int palierMax = 4;        // densité au plus, tous rôles (0 a 4)
    int palierMelodie = 4;    // densité au plus du lead, de l'arpège et des accords
    int palierPouls = 0;      // densité au moins de la basse et de l'arpège (le pouls tient)
    double velocite = 1.0;    // facteur sur la force des notes
    double vie = 1.0;         // facteur sur la Vie
    double swing = 0.0;       // 0 a 1 : les doubles-croches de contretemps en retard, jusqu'au triolet (1/12 de noire)
    int subdivisionBasse = 0; // 0 selon le jeu, sinon comme ReglagesRole::subdivision (3 = doubles croches)
};

inline const ProfilStyle& profilStyle (Style s) noexcept
{
    // ordre = enum Style (Types.h) ; le parametre « style » garde cet ordre a vie (nouveaux styles a la fin)
    static const ProfilStyle t[nbStyles] = {
        { "Suit Cosmogony", nullptr },
        { "Ambient", "style-electro", 2, 4, 0, 0.85, 0.6 },
        { "Dub techno", "style-reggae" },
        { "Tech", "style-electro", 4, 4, 2 },
        { "Dubstep", "style-electro", 4, 3, 0 },
        { "IDM", "style-electro", 4, 4, 0, 1.0, 1.5 },
        { "Folktronica", "style-folk" },
        // 0.19
        { "Trip-hop", "style-hip-hop", 3, 2, 0, 0.9, 0.8, 0.55 },
        { "Deep dubstep", "style-reggae", 3, 2, 0, 0.9, 0.7, 0.2 },
        { "\xc3\x89lectro", "style-electro", 4, 4, 2, 1.0, 1.1, 0.0 },
        { "Downtempo", "style-jazz", 3, 4, 0, 0.9, 0.8, 0.3 },
        { "Organic house", "style-folk", 4, 3, 1, 0.9, 0.9, 0.15 },
        { "Psytrance", "style-electro", 4, 4, 3, 1.0, 0.9, 0.0, 3 },
        { "Drum & bass / halftime", "style-electro", 4, 3, 1, 1.0, 1.1, 0.1 },
        { "Acid house", "style-electro", 4, 4, 2, 1.0, 1.0, 0.2 },
        { "Lo-fi hip-hop", "style-jazz", 3, 2, 0, 0.85, 0.9, 0.6 },
        { "Afro house", "style-latin", 4, 4, 2, 1.0, 1.1, 0.25 },
        { "UK bass", "style-electro", 4, 4, 1, 1.0, 1.2, 0.35 },
        { "Riddim", "style-electro", 4, 2, 1, 1.0, 0.7, 0.0 },
        { "Glitch hop", "style-hip-hop", 4, 4, 0, 1.0, 1.4, 0.45 },
        { "Future garage", "style-soul-funk", 4, 3, 0, 0.9, 1.0, 0.5 },
    };
    const int i = (int) s;
    return t[i >= 0 && i < nbStyles ? i : 0];
}

/** Le retard de swing d'une position (en noires) : seules les doubles-croches de contretemps (2e et 4e du temps). */
inline double retardSwing (double swing, double t) noexcept
{
    if (swing <= 0.0)
        return 0.0;
    const double q = std::fmod (std::max (0.0, t), 0.5);
    return std::abs (q - 0.25) < 0.02 ? swing / 12.0 : 0.0;
}
} // namespace gen
