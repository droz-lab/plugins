// Les effets de Canopee poses avec chaque son d'usine : canopee/Dosages.h, dans les roles de Humus.
#pragma once

#include "Sons.h"
#include "canopee/Dosages.h"

namespace humus
{
/** Les roles de Humus sont ranges dans l'ordre de leur arrivee, ceux de Canopee dans celui de Compost. */
constexpr canopee::Role roleDeCanopee (Role role) noexcept
{
    using R = canopee::Role;
    switch (role)
    {
        case Role::basse:       return R::basse;
        case Role::melodie:     return R::melodie;
        case Role::nappe:       return R::nappe;
        case Role::accords:     return R::accords;
        case Role::arpege:      return R::arpege;
        case Role::contrechant: return R::contrechant;
        case Role::batterie:    return R::batterie;
        case Role::fx:          return R::fx;
        case Role::libre:       break;
    }
    return R::libre;
}

inline canopee::Reglages effetsDuPreset (std::string_view style, Role role) { return canopee::dosage (style, roleDeCanopee (role)); }

/** Les effets d'un son d'usine. Un son vide (preset 0) : aucun. */
inline canopee::Reglages effetsDuSon (const SonUsine& son)
{
    if (son.preset <= 0 || son.role == Role::libre)
        return {};
    return effetsDuPreset (preset (son.preset).id, son.role);
}
} // namespace humus
