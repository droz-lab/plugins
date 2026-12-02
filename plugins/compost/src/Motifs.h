// Motifs d'essai du palier 0 : une progression fixe (i, iv, V, i) et quatre roles ecrits en dur.
// C++ pur, sans JUCE. Aucune theorie ici : le moteur harmonique arrive au palier 1 (paliers/PALIER-1.md).
// Chaque note est une fonction pure de (role, pas, tonique) : meme position, memes notes.
#pragma once

#include <algorithm>
#include <cstdint>

namespace compost_essai
{
inline constexpr int nbRoles = 4;        // 0 basse, 1 accords, 2 arpege, 3 melodie
inline constexpr int pasParMesure = 16;  // un pas = une double croche, mesure a 4/4
inline constexpr int mesuresDuCycle = 4;

struct Note
{
    int hauteur = 60;    // note MIDI
    double duree = 1.0;  // en pas
    int velocite = 90;   // 1 a 127
};

struct Pas
{
    int n = 0;
    Note notes[3];
};

/** Ce que joue un role a un pas donne. Pas negatifs (pre-roll) : rien. tonique : 0 = do ... 11 = si. */
inline Pas motif (int role, std::int64_t pas, int tonique) noexcept
{
    Pas out;
    if (pas < 0)
        return out;

    static constexpr int fondamentales[mesuresDuCycle] = { 0, 5, 7, 0 }; // i, iv, V, i
    static constexpr int tierces[mesuresDuCycle] = { 3, 3, 4, 3 };       // mineur, mineur, majeur, mineur

    const int mesure = static_cast<int> ((pas / pasParMesure) % mesuresDuCycle);
    const int p = static_cast<int> (pas % pasParMesure);
    const int ton = std::clamp (tonique, 0, 11);
    const int fondamentale = ton + fondamentales[mesure];
    const int tierce = tierces[mesure];

    switch (role)
    {
        case 0: // basse : les trois doubles croches entre deux temps (le temps est laisse au kick)
            if (p % 4 != 0)
                out.notes[out.n++] = { 24 + fondamentale, 0.8, p % 4 == 2 ? 100 : 84 };
            break;

        case 1: // accords : une triade tenue par mesure
            if (p == 0)
            {
                out.notes[out.n++] = { 48 + fondamentale, 14.0, 80 };
                out.notes[out.n++] = { 48 + fondamentale + tierce, 14.0, 72 };
                out.notes[out.n++] = { 48 + fondamentale + 7, 14.0, 72 };
            }
            break;

        case 2: // arpege : les notes de l'accord en montant, a chaque pas
        {
            const int degres[4] = { 0, tierce, 7, 12 };
            out.notes[out.n++] = { 60 + fondamentale + degres[p % 4], 0.5, p % 4 == 0 ? 96 : 72 };
            break;
        }

        case 3: // melodie : six notes par mesure, sur un rythme 3 + 3 + 2
        {
            static constexpr int positions[6] = { 0, 3, 6, 8, 11, 14 };
            const int intervalles[6] = { 12, 12 + tierce, 19, 12, 10, 7 };
            for (int i = 0; i < 6; ++i)
                if (positions[i] == p)
                    out.notes[out.n++] = { 48 + fondamentale + intervalles[i], 2.0, i == 0 ? 104 : 92 };
            break;
        }

        default:
            break;
    }
    return out;
}

} // namespace compost_essai
