// Ce que partagent les deux roles a frappes de Humus, Batterie et FX : une note = un son a part. Huit pieces, les memes
// quatre reglages pour chacune, et les macros communes a tous les roles. C++ pur, sans JUCE.
// Ce dossier est a part de src/moteur/, que d'autres plugins utilisent (Roseau) sans avoir besoin des frappes.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace humus
{
constexpr int nombreDePieces = 8;

/** Une piece, reglee par rapport au son d'usine : au depart elle ne change rien. */
struct ReglagesPiece
{
    float hauteur = 0.0f;   // demi-tons, -12..12
    float longueur = 0.5f;  // 0..1 : de quatre fois plus court a quatre fois plus long
    float couleur = 0.5f;   // 0..1 : plus sombre a gauche, plus claire a droite
    float niveau = 0.0f;    // dB ; a niveauMuet et dessous, la piece se tait
};
constexpr float niveauMuet = -40.0f;

/** Les reglages d'un role a frappes. Les macros ont le sens et le repos qu'elles ont dans les autres roles. */
struct ReglagesFrappes
{
    std::array<ReglagesPiece, nombreDePieces> pieces {};
    float energie = 1.0f, souffle = 1.0f, eclat = 0.5f, timbre = 0.5f, epaisseur = 0.0f, espace = 0.5f; // macros
    float duree = 0.5f, saturation = 0.0f, accent = 0.5f; // neutres : 0,5, 0 et 0,5
    float hauteur = 0.0f;                                 // demi-tons
};

/** Les messages de Compost, 1 au repos (127). Dans le role FX, `eclat` n'est pas la : c'est la courbe des montees. */
struct MessagesFrappes
{
    float energie = 1.0f, souffle = 1.0f, eclat = 1.0f, timbre = 1.0f, volume = 1.0f;
};

namespace frappes
{
inline float borner (float x, float bas, float haut, float defaut) noexcept
{
    return std::isfinite (x) ? std::clamp (x, bas, haut) : defaut;
}

/** Un reglage non fini (hote ou etat abime) reprend sa valeur neutre. */
inline ReglagesFrappes assainir (ReglagesFrappes r) noexcept
{
    for (auto& p : r.pieces)
    {
        p.hauteur = borner (p.hauteur, -12.0f, 12.0f, 0.0f);
        p.longueur = borner (p.longueur, 0.0f, 1.0f, 0.5f);
        p.couleur = borner (p.couleur, 0.0f, 1.0f, 0.5f);
        p.niveau = borner (p.niveau, niveauMuet, 12.0f, 0.0f);
    }
    r.energie = borner (r.energie, 0.0f, 1.0f, 1.0f);
    r.souffle = borner (r.souffle, 0.0f, 1.0f, 1.0f);
    r.eclat = borner (r.eclat, 0.0f, 1.0f, 0.5f);
    r.timbre = borner (r.timbre, 0.0f, 1.0f, 0.5f);
    r.epaisseur = borner (r.epaisseur, 0.0f, 1.0f, 0.0f);
    r.espace = borner (r.espace, 0.0f, 1.0f, 0.5f);
    r.duree = borner (r.duree, 0.0f, 1.0f, 0.5f);
    r.saturation = borner (r.saturation, 0.0f, 1.0f, 0.0f);
    r.accent = borner (r.accent, 0.0f, 1.0f, 0.5f);
    r.hauteur = borner (r.hauteur, -12.0f, 12.0f, 0.0f);
    return r;
}

inline float gainDe (float dB) noexcept { return dB <= niveauMuet ? 0.0f : std::pow (10.0f, dB * 0.05f); }

/** La force d'une frappe : Accent creuse (a droite) ou efface (a gauche) l'ecart entre coups doux et coups forts,
    Energie et son message font jouer plus doucement. */
inline float forceDe (float velocite, const ReglagesFrappes& r, const MessagesFrappes& m) noexcept
{
    const float contraste = std::exp2 (2.0f * (r.accent - 0.5f));
    return std::pow (std::clamp (velocite, 0.0f, 1.0f), contraste) * (0.3f + 0.7f * r.energie * m.energie);
}

/** Timbre : tout s'accorde plus grave ou plus aigu, d'une quinte de chaque cote. Son message recule d'une demi-course. */
inline float accordDe (const ReglagesFrappes& r, const MessagesFrappes& m) noexcept
{
    return r.hauteur + 14.0f * (std::clamp (r.timbre - 0.5f * (1.0f - m.timbre), 0.0f, 1.0f) - 0.5f);
}

/** Souffle et volume de Compost : le niveau de sortie, comme dans les autres roles. */
inline float sortieDe (const ReglagesFrappes& r, const MessagesFrappes& m) noexcept
{
    const float s = r.souffle * m.souffle;
    return s * s * m.volume * m.volume;
}

/** Duree et Longueur : le facteur de temps d'une piece. */
inline float tempsDe (const ReglagesFrappes& r, int piece) noexcept
{
    return std::exp2 (4.0f * (r.duree - 0.5f) + 4.0f * (r.pieces[static_cast<size_t> (piece)].longueur - 0.5f));
}
} // namespace frappes
} // namespace humus
