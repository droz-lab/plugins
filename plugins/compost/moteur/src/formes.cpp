#include "compost/formes.h"

#include <algorithm>

namespace compost
{
std::vector<const Forme*> formesClassees (const Base& base, const std::vector<std::pair<std::string, double>>& poids)
{
    const auto allume = [&] (const std::string& style) {
        for (const auto& [id, w] : poids)
            if (id == style && w > 0.0)
                return true;
        return false;
    };
    const bool filtre = std::any_of (poids.begin(), poids.end(), [] (const auto& p) { return p.second > 0.0; });
    std::vector<const Forme*> tete, reste;
    for (const auto& f : base.formes)
    {
        const bool boucle = f.parties.size() == 1 && f.parties[0] == "boucle";
        const bool sienne = f.styles.empty() || std::any_of (f.styles.begin(), f.styles.end(), allume); // sans styles : tous
        (! filtre || boucle || sienne ? tete : reste).push_back (&f);
    }
    // La boucle reste premiere meme si le fichier la range plus loin.
    std::stable_partition (tete.begin(), tete.end(),
                           [] (const Forme* f) { return f->parties.size() == 1 && f->parties[0] == "boucle"; });
    tete.insert (tete.end(), reste.begin(), reste.end());
    return tete;
}

const Forme* formeDeNumero (const Base& base, int numero)
{
    for (const auto& f : base.formes)
        if (f.numero == numero)
            return &f;
    return nullptr;
}

std::string nomPartie (const std::string& partie)
{
    for (const auto& [id, nom] : partiesConnues())
        if (id == partie)
            return nom;
    return partie;
}

PlanForme planForme (const Forme& f)
{
    PlanForme p;
    if (f.parties.size() == 1 && f.parties[0] == "boucle")
    {
        for (int i = 0; i < emplacementsMax; ++i)
        {
            p.emplacements.push_back ("Partie " + std::to_string (i + 1));
            p.parties.push_back ("boucle");
        }
        p.suite.push_back (0);
        return p;
    }
    for (const auto& partie : f.parties)
    {
        auto it = std::find (p.parties.begin(), p.parties.end(), partie);
        if (it == p.parties.end())
        {
            if (static_cast<int> (p.parties.size()) >= emplacementsMax)
                continue; // la lecture de la base refuse deja plus de 8 parties distinctes
            p.parties.push_back (partie);
            p.emplacements.push_back (nomPartie (partie));
            it = p.parties.end() - 1;
        }
        p.suite.push_back (static_cast<int> (it - p.parties.begin()));
    }
    return p;
}
}
