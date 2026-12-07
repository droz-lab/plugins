#pragma once

#include "Pattern.h"

namespace shaper
{

/** Banque de patterns fournie d'office, rangee par categorie. */
struct FactoryBank
{
    struct Entry
    {
        juce::String category;
        juce::String name;
        Pattern pattern;
    };

    static const std::vector<Entry>& entries();
    /** Zone d'edition d'une nouvelle instance (une pompe : le plugin agit tout de suite). */
    static Pattern defaultEdit();
    /** Pattern neutre (100 % partout) : slot vide. */
    static Pattern empty();
};

} // namespace shaper
