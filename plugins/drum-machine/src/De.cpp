#include "De.h"

#include "moteur/Timbre.h"

#include <algorithm>

namespace ddm::de
{
std::vector<const usine::Son*> proches (const std::array<uint8_t, 128>& e, Machine machine)
{
    std::vector<std::pair<float, const usine::Son*>> v;
    for (const auto& p : timbre::carte())
        if (machine == Machine::nb || p.son->machine == machine)
            v.push_back ({ timbre::distance (e, p.e), p.son });
    std::stable_sort (v.begin(), v.end(), [] (const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<const usine::Son*> r;
    for (const auto& p : v)
        r.push_back (p.second);
    return r;
}

std::vector<int> varier (Modele& k, std::array<Macros, nbPistes>& macros, std::vector<int> lesquelles, float ecart, juce::Random& hasard)
{
    const juce::ScopedNoDenormals sansDenormaux;
    ecart = juce::jlimit (0.05f, 1.0f, ecart); // a zero, une retouche a peine sensible plutot que rien
    std::erase_if (lesquelles, [&k] (int i) { return i < 0 || i >= nbPistes || ! libre (k, i); });
    // Les sons d'origine avant leurs fantomes : le poids d'un fantome se mesure sur eux
    std::stable_sort (lesquelles.begin(), lesquelles.end(), [&k] (int a, int b) { return (k.mere (a) == nullptr) > (k.mere (b) == nullptr); });
    for (int i : lesquelles)
    {
        const auto n = (size_t) i;
        auto& p = k.r.pistes[n];
        auto& e = k.extra[n];
        auto& m = macros[n];
        const auto* mere = k.mere (i);
        const auto* mMere = mere != nullptr ? &macros[(size_t) p.varianteDe] : nullptr;

        const float autreSon = e.sample.isEmpty() ? juce::jlimit (0.0f, 1.0f, (ecart - 0.25f) / 0.4f) : 0.0f; // un sample ajoute reste
        bool change = false;
        if (hasard.nextFloat() < autreSon)
        {
            const auto* connu = timbre::trouver (e.son.toRawUTF8());
            auto v = proches (connu != nullptr ? connu->e : timbre::mesurer (p, m, mere, mMere), p.machine);
            std::erase_if (v, [&e] (const usine::Son* s) { return e.son == s->id; });
            if (! v.empty())
            {
                const float u = (ecart - 0.25f) / 0.75f;
                const int parmi = juce::jlimit (1, (int) v.size(), 3 + juce::roundToInt (u * u * (float) v.size()));
                const auto* s = v[(size_t) hasard.nextInt (parmi)];
                const auto tonalite = p.kick.suitTonalite;
                m = usine::poserSon (p, *s, true);
                p.kick.suitTonalite = tonalite; // un choix de jeu, pas de son
                e.son = s->id;
                e.macros = m;
                change = true;
            }
        }
        // Les macros : la plupart bougent, une au moins. Apres un changement de son, a peine.
        const float ampleur = change ? 0.08f + 0.1f * ecart : 0.06f + 0.5f * ecart;
        const int surtout = hasard.nextInt (nbBase);
        for (int j = 0; j < nbMacros; ++j)
        {
            if (j >= nbBase && std::abs (m[(size_t) j] - neutreMacro (j)) < 0.004f)
                continue; // un effet qui ne sert pas : le de ne l'allume pas
            const float tire = hasard.nextFloat(), pas = hasard.nextFloat() - hasard.nextFloat();
            if (j == surtout)
                m[(size_t) j] += ampleur * (pas < 0.0f ? pas - 0.3f : pas + 0.3f);
            else if (tire < 0.7f)
                m[(size_t) j] += ampleur * pas;
            else
                continue;
            float& x = m[(size_t) j];
            x = x < 0.0f ? -x : x > 1.0f ? 2.0f - x : x; // rebondit au bord : la retouche s'entend toujours
            x = (float) juce::roundToInt (juce::jlimit (0.0f, 1.0f, x) * 100.0f) * 0.01f;
        }
        if (e.sample.isEmpty()) // la mesure n'entend que la synthese : un sample garde son niveau
            usine::peser (p, m, mere, mMere);
    }
    // Un fantome suit son origine : il garde sa place dans le kit meme s'il n'a pas ete tire
    for (int i = 0; i < nbPistes; ++i)
        if (const auto* mere = k.mere (i); mere != nullptr && k.r.pistes[(size_t) i].active != 0)
        {
            const int de = k.r.pistes[(size_t) i].varianteDe;
            auto a = [&lesquelles] (int q) { return std::find (lesquelles.begin(), lesquelles.end(), q) != lesquelles.end(); };
            if (a (de) && ! a (i) && k.extra[(size_t) i].sample.isEmpty())
                usine::peser (k.r.pistes[(size_t) i], macros[(size_t) i], mere, &macros[(size_t) de]);
        }
    return lesquelles;
}
} // namespace ddm::de
