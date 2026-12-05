#pragma once

#include "Chef.h"

#include "compost/messages.h"
#include "compost/tension.h"

#include <algorithm>
#include <cmath>

// Etape AK (regles messages-courbes, messages-ducking, messages-sortie) : ce que les messages de controle lisent dans une
// table, en taille fixe (le fil audio le remplit a chaque table adoptee, sans allocation ; le clip aussi).
namespace compost_plugin
{
constexpr int rolesMessages = 4;           // basse, accords, arpege, melodie (canal = role + 1) ; la batterie n'en a pas
constexpr int kicksMax = 4096;             // au plus un kick par point de grille d'un cycle de 64 cases de 4/4... et plus
constexpr int numerosMessages[] = { 1, 11, 74, 7, 71 }; // ordre du reglage "<role>_cc_numero" (compost::numerosProposes)
static_assert (std::size (numerosMessages) == compost::nbNumerosProposes);

struct ContexteTable
{
    ContexteTable() = default;
    ContexteTable (const ContexteTable&) = delete; // "contexte" pointe vers les tableaux de l'objet : jamais copie
    ContexteTable& operator= (const ContexteTable&) = delete;

    double kicks[kicksMax] {};
    double tension[casesMax] {};
    compost::ContexteMessages contexte;

    // "noiresCase" : la duree d'une case a la lecture ; "mesure" : la mesure de l'hote, en noires.
    void remplir (const Table& t, double noiresCase, double mesure) noexcept
    {
        contexte = {};
        const int cases = t.cases > 0 && t.cases <= casesMax ? t.cases : 0;
        if (cases == 0 || ! (noiresCase > 1.0e-6) || ! std::isfinite (noiresCase))
            return;
        contexte.cases = cases;
        contexte.noiresParCase = noiresCase;
        contexte.cycle = cases * noiresCase;
        contexte.mesure = mesure > 1.0e-6 && std::isfinite (mesure) ? mesure : 4.0;
        // Phrases comme celles des progressions (regle progression-cadence) : 4 accords dans un cycle d'au moins 8 multiple
        // de 4, sinon le cycle ; en cases de la table (un accord peut en couvrir plusieurs).
        const int accords = t.accords > 0 ? std::min (t.accords, cases) : cases;
        const int parPhrase = compost::casesParPhrase (accords);
        contexte.casesParPhrase = cases % accords == 0 && parPhrase < accords ? parPhrase * (cases / accords) : cases;
        // La tension de chaque case, relue dans sa nuance (etape AE : facteur 0,7 + 0,6 t, en centiemes ; 0 : sans tension).
        bool avecTension = false;
        for (int k = 0; k < cases; ++k)
        {
            avecTension = avecTension || t.nuance[k] > 0;
            const double f = t.nuance[k] > 0 ? t.nuance[k] / 100.0 : 1.0;
            tension[k] = std::clamp ((f - 0.7) / 0.6, 0.0, 1.0);
        }
        contexte.tension = avecTension ? tension : nullptr;
        // Les kicks de la ligne de batterie (deja swinguee et groovee), en noires dans le cycle, croissants, sans doublon.
        int n = 0;
        const int nb = std::clamp (t.nbBatterie, 0, notesBatterieMax);
        for (int i = 0; i < nb && n < kicksMax; ++i)
        {
            const auto& note = t.batterie[i];
            if (note.hauteur != 35 && note.hauteur != 36)
                continue;
            const double d = static_cast<double> (note.debut) * noiresCase;
            if (! std::isfinite (d) || d < 0.0 || d >= contexte.cycle - 1.0e-9)
                continue;
            if (n > 0 && d - kicks[n - 1] < compost::pasMessages - 1.0e-9)
                continue;
            if (n > 0 && d < kicks[n - 1]) // la ligne est triee ; par prudence, rien qui recule
                continue;
            kicks[n++] = d;
        }
        contexte.kicks = n > 0 ? kicks : nullptr;
        contexte.nbKicks = n;
    }
};
}
