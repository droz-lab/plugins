// La basse et la batterie de chaque preset, rapprochees des morceaux de reference de leur style (NOTES.md, « Le top 200 »).
// Ces valeurs remplacent celles de Sons.h et SonsVoix.h. Ecrit par outils/poser_accords.py : ne pas modifier a la main.
#pragma once

namespace humus::detail
{
struct AccordBasse { const char* preset; float coupure, resonance, balayage, duree, saturation, grave; };
constexpr AccordBasse accordsBasse[] = {
    { "full-on", 100.0f, 0.28f, 0.6f, 0.4f, 0.4f, 0.0f } };

// Le kit : saturation, puis couleur et niveau (dB) du kick et de la caisse, niveau du clap, couleur et niveau des charleys.
struct AccordBatterie { const char* preset; float saturation, kickCouleur, kick, caisseCouleur, caisse, clap, charleysCouleur, charleys; };
constexpr AccordBatterie accordsBatterie[] = {
    { "full-on", 0.05f, 0.4f, 0.0f, 0.5f, -4.0f, 0.0f, 0.5f, 2.0f } };
} // namespace humus::detail
