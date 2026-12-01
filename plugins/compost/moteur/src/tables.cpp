#include "compost/tables.h"

#include <algorithm>
#include <cstddef>

namespace compost
{
namespace
{
// Compare les "n" premiers symboles d'une ligne a un contexte de n symboles.
bool avant (const Ligne& l, const std::vector<int>& contexte)
{
    const auto n = std::min (l.suite.size(), contexte.size());
    return std::lexicographical_compare (l.suite.begin(), l.suite.begin() + static_cast<std::ptrdiff_t> (n),
                                         contexte.begin(), contexte.end());
}

bool apres (const std::vector<int>& contexte, const Ligne& l)
{
    const auto n = std::min (l.suite.size(), contexte.size());
    return std::lexicographical_compare (contexte.begin(), contexte.end(),
                                         l.suite.begin(), l.suite.begin() + static_cast<std::ptrdiff_t> (n));
}
}

int Comptage::rang (std::string_view ecrit) const
{
    for (size_t i = 0; i < ecrits.size(); ++i)
        if (ecrits[i] == ecrit)
            return static_cast<int> (i);
    return -1;
}

std::int64_t Comptage::total (int n) const
{
    if (n < 1 || n > longueur())
        return 0;
    std::int64_t somme = 0;
    for (const auto& l : suites[static_cast<size_t> (n - 1)])
        somme += l.occurrences;
    return somme;
}

const Ligne* Comptage::trouver (const std::vector<int>& suite) const
{
    if (suite.empty() || suite.size() > suites.size())
        return nullptr;
    const auto& lignes = suites[suite.size() - 1];
    const auto it = std::lower_bound (lignes.begin(), lignes.end(), suite,
                                      [] (const Ligne& l, const std::vector<int>& s) { return l.suite < s; });
    return it != lignes.end() && it->suite == suite ? &*it : nullptr;
}

std::int64_t Comptage::occurrences (const std::vector<int>& suite) const
{
    const auto* l = trouver (suite);
    return l != nullptr ? l->occurrences : 0;
}

std::span<const Ligne> Comptage::suivants (const std::vector<int>& contexte) const
{
    if (contexte.size() >= suites.size())
        return {};
    const auto& lignes = suites[contexte.size()];
    const auto debut = std::lower_bound (lignes.begin(), lignes.end(), contexte, avant);
    const auto fin = std::upper_bound (debut, lignes.end(), contexte, apres);
    return std::span<const Ligne> (lignes).subspan (static_cast<size_t> (debut - lignes.begin()),
                                                    static_cast<size_t> (fin - debut));
}

const Comptage* Table::comptage (std::string_view nom) const
{
    for (const auto& c : comptages)
        if (c.nom == nom)
            return &c;
    return nullptr;
}
}
