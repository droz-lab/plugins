#pragma once
// 0.17 (Zomban, 21/12) : roles des pistes et clave.
// Un groove a une hierarchie : le pouls (kick) tient le sol, le backbeat (snare) ancre le 2 et le 4 et declenche
// Cosmogony, la clave est la phrase d'accents qui donne son identite au groove (3-3-2, tresillo, son...), la reponse
// joue dans ses trous, l'accompagnement (hats, shakers, ghosts) remplit les subdivisions et se promene autour.
// Ici : les modeles de clave, le role de chaque piste, et la passe qui fait respecter la hierarchie au pattern.

#include "Types.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace dds::roles
{
enum Role : uint8_t { duStyle = 0, pouls, backbeat, clave, reponse, accompagnement, libre, nbRoles };

inline const char* nomRole (int r) noexcept
{
    static const char* const noms[] = { "Celui du style", "Pouls", "Backbeat", "Clave", "Réponse", "Accompagnement", "Libre" };
    return noms[r >= 0 && r < nbRoles ? r : 0];
}

/** Modele de clave sur 16 pas (4/4), 1 ou 2 mesures : x = accent de la clave. */
struct Modele
{
    const char* nom;
    const char* m1;
    const char* m2; // nullptr : une mesure
};

inline constexpr Modele modeles[] = {
    { "Du style", nullptr, nullptr },
    { "Quatre temps", "x...x...x...x...", nullptr },
    { "Contretemps", "..x...x...x...x.", nullptr },
    { "Backbeat", "....x.......x...", nullptr },
    { "Tresillo 3-3-2", "x..x..x.x..x..x.", nullptr },
    { "3-3-3-3-2-2", "x..x..x..x..x.x.", nullptr },
    { "Son 3-2", "x..x..x...x.x...", nullptr },
    { "Rumba 3-2", "x..x...x..x.x...", nullptr },
    { "Bossa", "x..x..x...x..x..", nullptr },
    { "Two-step", "x...x.....x.x...", nullptr },
    { "Skip garage", "x.....x...x..x..", nullptr },
    { "Trap", "x......x.x......", nullptr },
    { "Cloche afro", "x.x.x..x.x.x..x.", nullptr },
};
inline constexpr int nbModeles = static_cast<int> (sizeof (modeles) / sizeof (modeles[0]));

/** Modeles proposes par famille de style : la graine choisit parmi eux (le premier plus souvent). */
inline int modeleDuStyle (const donnees::Style& st, uint32_t graine) noexcept
{
    struct F
    {
        const char* famille;
        int m[3];
    };
    static constexpr F familles[] = {
        { "Trap / Drill", { 11, 5, 4 } },  { "Hip-hop", { 3, 4, 11 } },     { "Downtempo", { 6, 8, 3 } },
        { "House / Garage", { 2, 4, 5 } }, { "Techno", { 2, 5, 4 } },       { "Trance / Psy", { 2, 4, 1 } },
        { "Bass music", { 9, 3, 5 } },     { "Rock / Métal", { 3, 1, 3 } }, { "Funk / Soul", { 3, 6, 4 } },
        { "Syncopes", { 6, 7, 12 } },    { "Tribal", { 12, 4, 7 } },
    };
    if (std::strcmp (st.nom, "UK garage") == 0 || std::strcmp (st.nom, "UK bass") == 0)
        return 10;
    if (std::strcmp (st.nom, "Dembow") == 0)
        return 4;
    const uint32_t h = (graine * 2654435761u) >> 16;
    const int k = (h % 10) < 6 ? 0 : ((h % 10) < 8 ? 1 : 2);
    for (const auto& f : familles)
        if (std::strcmp (st.famille, f.famille) == 0)
            return f.m[k];
    return 3;
}

/** Les accents d'un modele ramenes a une mesure de N pas, mesure m (0 ou 1). */
inline uint32_t masque (int modele, int N, int mesure) noexcept
{
    if (modele <= 0 || modele >= nbModeles)
        return 0;
    const auto& M = modeles[modele];
    const char* t = (mesure % 2 == 1 && M.m2 != nullptr) ? M.m2 : M.m1;
    const int L = static_cast<int> (std::strlen (t));
    uint32_t r = 0;
    for (int s = 0; s < N && s < 32; ++s)
    {
        // pas s de la mesure de N pas -> position dans le modele (sur L cases)
        const int num = s * L;
        if (num % N != 0)
            continue; // ce pas ne tombe pas sur une case du modele (mesures impaires : on garde ce qui tombe juste)
        if (t[num / N] == 'x')
            r |= 1u << s;
    }
    return r;
}

inline bool estSon (const char* son, std::initializer_list<const char*> l) noexcept
{
    if (son == nullptr)
        return false;
    for (const char* x : l)
        if (std::strcmp (son, x) == 0)
            return true;
    return false;
}

/** Roles de toutes les pistes : choix a la main, sinon celui du style. sons : sons du kit (kit.son). */
inline void resoudre (const donnees::Style& st, const char* const* sons, const uint8_t* choix, Role* out) noexcept
{
    int porteur = -1;
    for (int v = 8; v < nbPistes && porteur < 0; ++v)
        if (st.timeline[v])
            porteur = v;
    // familles ou la clave vit dans le kick et la snare (composite) : pas de percussion porteuse
    bool composite = false;
    for (const char* f : { "Trap / Drill", "Hip-hop", "Bass music", "Rock / Métal", "Funk / Soul" })
        composite = composite || std::strcmp (st.famille, f) == 0;
    for (int v = 8; v < nbPistes && porteur < 0 && ! composite; ++v)
        if (estSon (sons[v], { "clave", "rim", "wood", "bell", "cab", "log", "conga" }))
            porteur = v;
    int repond = -1;
    for (int v = 8; v < nbPistes && repond < 0; ++v)
        if (v != porteur && ! estSon (sons[v], { "clap", "crash", "shk" }))
            repond = v;
    for (int v = 0; v < maxPistes; ++v)
    {
        // 0.22 : le ghost kick suit le pouls, le clap pose sur le backbeat (ce que dit l'interface depuis la 0.21)
        Role r = (v == 0 || v == 1) ? pouls : v == 2 ? backbeat : v >= nbPistes ? libre
               : (v == porteur ? clave : (v == repond ? reponse : (v >= 8 && estSon (sons[v], { "clap" }) ? backbeat : accompagnement)));
        if (choix != nullptr && choix[v] > 0 && choix[v] < nbRoles)
            r = static_cast<Role> (choix[v]);
        out[v] = r;
    }
}
} // namespace dds::roles
