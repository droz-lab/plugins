// La liste des presets de Compost, plus Acid : noms, familles, tempos. Sans aucun son : Canopee (le plugin seul) s'en sert aussi.
#pragma once

#include <algorithm>

namespace humus
{
constexpr int nombreDePresetsCompost = 61;
constexpr int nombreDePresets = nombreDePresetsCompost + 1; // et Acid, toujours en dernier : Compost ne le connait pas

struct Preset
{
    const char* id;      // celui de plugins/compost/recettes/banque/repertoire.json, sans « banque- »
    const char* nom;     // le nom montre (UTF-8), le meme que dans Compost
    int famille;         // colonne de la grille
    int tempo;           // conseille par Compost
    int esthetique;      // 1 a 15 : le numero qu'envoie Compost 0.1.52 pour ce preset (16 : Acid)
};

constexpr int nombreDeFamilles = 5;
inline const char* nomDeFamille (int famille) noexcept
{
    static const char* const noms[nombreDeFamilles] = { "Savant", "Chanson et guitares", "Blues, jazz, soul, hip-hop",
                                                        "Caraïbes et Amérique latine", "Électronique" };
    return noms[std::clamp (famille, 0, nombreDeFamilles - 1)];
}

/** Le preset numero 1 a 62. Les numeros sont ceux de Compost (champ `numero` de son repertoire.json) : figes, les plus recents a la fin. */
inline const Preset& preset (int numero) noexcept
{
    static const Preset presets[nombreDePresets] = {
        { "blues-lent", "Blues lent (12/8)", 2, 60, 6 },
        { "jazz-ballade", "Ballade jazz", 2, 66, 7 },
        { "soul-ballade", "Soul (6/8)", 2, 66, 8 },
        { "classique-prelude", "Prélude (arpèges)", 0, 70, 1 },
        { "metal-lent", "Metal lent (doom)", 1, 70, 4 },
        { "ambient", "Ambient", 4, 70, 12 },
        { "pop-ballade", "Ballade pop", 1, 72, 2 },
        { "reggae", "Reggae (one drop)", 3, 75, 10 },
        { "lofi", "Lo-fi hip-hop", 2, 80, 9 },
        { "dub", "Dub (steppers)", 3, 80, 10 },
        { "trip-hop", "Trip-hop", 4, 85, 12 },
        { "blues", "Blues", 2, 90, 6 },
        { "hip-hop", "Hip-hop (boom bap)", 2, 90, 9 },
        { "chillout", "Chillout et downtempo", 4, 90, 12 },
        { "reggaeton", "Reggaeton", 3, 95, 11 },
        { "classique", "Classique", 0, 100, 1 },
        { "folk", "Folk", 1, 100, 3 },
        { "metal-six-huit", "Metal (6/8)", 1, 100, 4 },
        { "soul-funk", "Soul et funk", 2, 100, 8 },
        { "country-boom-chicka", "Country (boom-chicka)", 1, 110, 3 },
        { "pop-rock", "Pop rock", 1, 110, 2 },
        { "afrobeat", "Afrobeat", 2, 110, 8 },
        { "pop-synthe", "Pop synthé", 1, 118, 2 },
        { "country", "Country (train)", 1, 120, 3 },
        { "blues-rock", "Blues rock", 2, 120, 6 },
        { "deep-house", "Deep house", 4, 122, 13 },
        { "dub-techno", "Dub techno", 4, 122, 14 },
        { "house", "Electro (house)", 4, 125, 13 },
        { "bossa", "Bossa nova", 3, 130, 11 },
        { "techno", "Techno", 4, 140, 14 },
        { "techno-roulante", "Techno roulante", 4, 134, 14 },
        { "goa", "Goa", 4, 145, 15 },
        { "metal", "Metal", 1, 140, 4 },
        { "jazz", "Jazz", 2, 140, 7 },
        { "trap", "Trap", 2, 140, 9 },
        { "ska", "Ska", 3, 140, 10 },
        { "psytrance", "Psytrance", 4, 148, 15 },
        { "jazz-valse", "Jazz valse", 2, 150, 7 },
        { "dark-psy", "Dark psy", 4, 158, 15 },
        { "classique-valse", "Valse", 0, 160, 1 },
        { "drum-and-bass", "Drum and bass", 4, 174, 13 },
        { "punk", "Punk", 1, 175, 5 },
        { "pop-punk", "Pop punk", 1, 180, 5 },
        { "salsa", "Son et salsa (montuno)", 3, 180, 11 },
        { "punk-hardcore", "Hardcore", 1, 200, 5 },
        { "psychill", "Psychill", 4, 115, 12 },
        { "psybient", "Psybient", 4, 102, 12 },
        { "chillgressive", "Chillgressive", 4, 115, 12 },
        { "psy-progressive", "Psy progressive", 4, 140, 15 },
        { "psy-groovy", "Psy groovy (offbeat)", 4, 138, 15 },
        { "full-on", "Full-on", 4, 145, 15 },
        { "forest", "Forest", 4, 160, 15 },
        { "hitech", "Hitech", 4, 183, 15 },
        { "mentalcore", "Mentalcore", 4, 160, 14 },
        { "acidcore", "Acidcore", 4, 170, 14 },
        { "tribe", "Tribe", 4, 167, 14 },
        { "disco", "Disco", 2, 115, 8 },
        { "synthwave", "Synthwave", 4, 140, 13 },
        { "cloud", "Cloud rap", 2, 75, 9 },
        { "post-rock", "Post-rock", 1, 105, 2 },
        { "rock-psyche", "Rock psyché", 1, 95, 2 },
        { "acid", "Acid", 4, 138, 16 }
    };
    return presets[std::clamp (numero, 1, nombreDePresets) - 1];
}
} // namespace humus
