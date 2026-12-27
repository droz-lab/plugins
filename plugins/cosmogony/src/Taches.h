// Calculs longs hors du fil de l'interface (Compost). Le plugin les attend avant de se fermer : un fil encore en route
// apres le dechargement du VST ferait planter l'hote.
#pragma once

#include <chrono>
#include <future>
#include <list>
#include <utility>

class Taches final
{
public:
    /** Fil de l'interface. La fonction ne garde aucun acces au processeur : elle rend son resultat par callAsync. */
    template <class F>
    void lancer (F&& f)
    {
        enCours.remove_if ([] (const std::future<void>& t) { return t.wait_for (std::chrono::seconds (0)) == std::future_status::ready; });
        enCours.push_back (std::async (std::launch::async, std::forward<F> (f)));
    }

    /** Attend la fin de tout. */
    void attendre() { enCours.clear(); } // le futur d'un std::async attend sa fin en partant

    ~Taches() { attendre(); }

private:
    std::list<std::future<void>> enCours;
};
