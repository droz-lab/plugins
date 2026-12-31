// Les saveurs du kick de teuf. Chacune est un seul reglage de KickTek qui tient a la fois pour quatre morceaux d'une meme
// famille, trouvee en mesurant la bibliotheque de Fx (NOTES.md, « Les kicks de teuf »). Ecrites par outils/tailler_kick.py :
// le caractere d'une famille, jamais le kick d'un morceau. L'ordre est enregistre dans les projets : ajouter a la fin.
#pragma once

#include "KickTek.h"

#include <array>

namespace humus
{
struct SaveurKick
{
    const char* nom;   // UTF-8
    const char* bulle; // ce qu'on entend
    ReglagesKick reglages;
};

inline constexpr int nombreDeSaveurs = 13;
inline constexpr std::array<SaveurKick, nombreDeSaveurs> saveursKick = { {
    { "Du kit", "Le kick du kit, tel quel.", {} },
    { "Rond", "Sub rond et propre, tenu jusqu'au kick suivant.", {} },
    { "Sourd", "Mur de grave, plat et sombre.", {} },
    { "Bloc", "Un seul bloc saturé, à plat du début à la fin.", {} },
    { "Descente", "Longue descente, puis un sub propre.", {} },
    { "Râpe", "Longue chute, basse sale.", {} },
    { "Rebond", "Kick, puis basse nette à contretemps.", {} },
    { "Roule", "La basse enfle à contretemps.", {} },
    { "Rebond sale", "Kick, puis basse saturée à contretemps.", {} },
    { "Plongeon", "Grand plongeon, creux au milieu, basse à contretemps.", {} },
    { "Plongeon riche", "Long plongeon, contretemps plein d'harmoniques.", {} },
    { "Acide", "Bloc saturé et claquant, l'acidcore.", {} },
    { "Mental", "Le plus saturé et le plus brillant.", {} },
} };
} // namespace humus
