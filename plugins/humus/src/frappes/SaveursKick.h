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
    { "Rond", "Sub rond et propre, tenu jusqu'au kick suivant.", { 52.7f, 69.7f, 0.0135f, 14.8f, 0.0288f, 0.25f, 0.516f, 0.139f, 0.98f, 0.217f, 0.328f, 0.598f, 638.0f, 0.159f, 0.41f, 8.78f, 0.941f, 158.0f, -4.79f, 464.0f, 431.0f, 0.0129f, 16.8f, 0.289f, 2940.0f, 0.244f, 0.35f, -8.8f } },
    { "Sourd", "Mur de grave, plat et sombre.", { 45.3f, 68.6f, 0.00918f, 26.9f, 0.0303f, 0.18f, 0.827f, 0.535f, 0.98f, 0.716f, 0.549f, -1.6f, 263.0f, 0.0841f, 0.601f, 13.9f, 0.978f, 161.0f, -2.23f, 526.0f, 4380.0f, 0.0258f, 19.6f, 0.503f, 2540.0f, 0.321f, 0.101f, -8.1f } },
    { "Bloc", "Un seul bloc saturé, à plat du début à la fin.", { 47.5f, 4.49f, 0.0267f, 29.7f, 0.0605f, 0.241f, 0.797f, 0.0314f, 0.537f, 0.412f, 0.341f, 0.818f, 1600.0f, 0.0205f, 0.339f, 26.8f, 1.0f, 335.0f, -4.57f, 5110.0f, 4290.0f, 0.071f, 7.38f, 0.607f, 8670.0f, 0.35f, 0.144f, -1.5f } },
    { "Descente", "Longue descente, puis un sub propre.", { 46.3f, 70.7f, 0.00552f, 28.4f, 0.0749f, 0.0749f, 0.459f, 0.256f, 0.935f, 0.503f, 0.568f, 0.796f, 417.0f, 0.0784f, 0.182f, 1.98f, 0.779f, 192.0f, -5.82f, 1190.0f, 8360.0f, 0.0108f, 15.1f, 0.35f, 2640.0f, 0.35f, 0.518f, -8.8f } },
    { "Râpe", "Longue chute, basse sale.", { 51.2f, 11.6f, 0.0442f, 27.9f, 0.0792f, 0.051f, 0.354f, 0.068f, 0.75f, 0.876f, 0.588f, -1.4f, 1070.0f, 0.0845f, 0.659f, 23.2f, 1.0f, 342.0f, -11.9f, 5640.0f, 4040.0f, 0.211f, 18.8f, 0.312f, 3320.0f, 0.35f, 0.612f, -7.7f } },
    { "Rebond", "Kick, puis basse nette à contretemps.", { 43.9f, 43.5f, 0.0135f, 14.8f, 0.0579f, 0.0294f, 0.633f, 0.544f, 0.67f, 0.142f, 0.828f, -4.98f, 2140.0f, 0.22f, 0.516f, 24.3f, 0.547f, 826.0f, -12.1f, 14600.0f, 90.0f, 0.0115f, 20.1f, 0.441f, 4260.0f, 0.35f, 0.284f, -8.4f } },
    { "Roule", "La basse enfle à contretemps.", { 45.4f, 20.1f, 0.041f, 22.2f, 0.064f, 0.152f, 0.343f, 0.0278f, 0.98f, 0.731f, 0.508f, -3.22f, 634.0f, 0.451f, 0.659f, 32.8f, 0.998f, 411.0f, -11.6f, 14300.0f, 95.7f, 0.0271f, 16.6f, 0.126f, 1780.0f, 0.35f, 0.258f, -5.4f } },
    { "Rebond sale", "Kick, puis basse saturée à contretemps.", { 41.1f, 71.4f, 0.011f, 28.0f, 0.0791f, 0.045f, 0.324f, 0.0971f, 0.98f, 0.99f, 0.466f, 2.5f, 265.0f, 0.217f, 0.567f, 15.3f, 0.974f, 322.0f, -3.09f, 2200.0f, 1210.0f, 0.0696f, 20.3f, 0.458f, 4260.0f, 0.35f, 0.675f, -9.6f } },
    { "Plongeon", "Grand plongeon, creux au milieu, basse à contretemps.", { 56.6f, 21.5f, 0.0477f, 14.0f, 0.0607f, 0.16f, 0.724f, 0.424f, 0.713f, 0.445f, 0.0454f, 2.56f, 747.0f, 0.44f, 0.608f, 18.6f, 0.754f, 545.0f, -4.16f, 2840.0f, 91.6f, 0.0408f, 12.8f, 0.681f, 9640.0f, 0.35f, 0.467f, -7.6f } },
    { "Plongeon riche", "Long plongeon, contretemps plein d'harmoniques.", { 65.4f, 16.2f, 0.023f, 29.6f, 0.0555f, 0.186f, 0.278f, 0.0939f, 0.968f, 0.834f, 0.102f, 0.013f, 4740.0f, 0.0826f, 0.591f, 21.0f, 0.969f, 3410.0f, 7.03f, 7310.0f, 104.0f, 0.0637f, 16.2f, 0.391f, 3640.0f, 0.35f, 0.481f, -9.0f } },
    { "Acide", "Bloc saturé et claquant, l'acidcore.", { 48.5f, 17.9f, 0.033f, 13.7f, 0.0566f, 0.19f, 0.53f, 0.265f, 0.98f, 0.913f, 0.503f, 0.858f, 3940.0f, 0.0306f, 0.355f, 29.6f, 0.591f, 276.0f, -10.8f, 4540.0f, 333.0f, 0.205f, 23.5f, 0.902f, 1820.0f, 0.0754f, 0.246f, -10.5f } },
    { "Mental", "Le plus saturé et le plus brillant.", { 45.4f, 18.5f, 0.00868f, 29.7f, 0.0611f, 0.215f, 0.581f, 0.273f, 0.63f, 0.272f, 0.132f, 1.38f, 1430.0f, 0.108f, 0.655f, 35.9f, 0.82f, 336.0f, -1.84f, 9530.0f, 7060.0f, 0.0272f, 13.1f, 0.571f, 4580.0f, 0.192f, 0.237f, -3.0f } },
} };
} // namespace humus
