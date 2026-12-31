#include "Roseaux.h"

#include <RoseauPlanche.h>

namespace
{
struct Teinte { float r, v, b; };
constexpr Teinte de (juce::uint32 c) { return { (float) ((c >> 16) & 255), (float) ((c >> 8) & 255), (float) (c & 255) }; }
struct Matiere { Teinte sombre, vive, claire; }; // au repos, eclairee, son plus clair
// La feuille a les teintes des plantes de Humus et de Canopee ; le plumet garde le blond du roseau.
constexpr Matiere feuille { de (0x1e2a1e), de (0x688e52), de (0xdae2b4) }, epi { de (0x3a3122), de (0xb58c58), de (0xf2e2bc) };
constexpr float repos = 0.24f;      // l'eclairage dans le silence
constexpr float balancement = 12.0f; // de combien la pointe s'ecarte, a la taille de base
}

Roseaux::Roseaux()
{
    setInterceptsMouseClicks (false, false);
    planche = juce::ImageCache::getFromMemory (RoseauPlanche::roseau_png, RoseauPlanche::roseau_pngSize).convertedToFormat (juce::Image::RGB);
}

juce::Rectangle<int> Roseaux::cote (bool droite) const
{
    return droite ? getLocalBounds().removeFromRight (largeur) : getLocalBounds().removeFromLeft (largeur);
}

void Roseaux::rafraichir (float souffle, float tangage)
{
    souffle = std::isfinite (souffle) ? juce::jlimit (0.0f, 1.0f, souffle) : 0.0f;
    tangage = std::isfinite (tangage) ? juce::jlimit (-1.0f, 1.0f, tangage) : 0.0f;
    // Rien a refaire tant que la colonne entiere garde sa valeur.
    for (size_t i = montee.size() - 1; i > 0; --i)
    {
        bouge = bouge || std::abs (montee[i] - montee[i - 1]) > 0.002f;
        montee[i] = montee[i - 1];
    }
    bouge = bouge || std::abs (montee[0] - souffle) > 0.002f;
    montee[0] = souffle;
    penche += (tangage - penche) * 0.25f;
    bouge = bouge || std::abs (penche - pencheFait) > 0.01f;
    if (bouge && largeurFaite > 0)
    {
        repaint (cote (false));
        repaint (cote (true));
    }
}

void Roseaux::preparer (int large, int haut)
{
    largeurFaite = large;
    couleur = juce::Image (juce::Image::ARGB, large, haut, true, juce::SoftwareImageType());
    // La planche garde ses proportions, posee en bas, au milieu de sa place.
    juce::Image petite (juce::Image::RGB, large, haut, true, juce::SoftwareImageType());
    {
        const float marge = 2.0f * balancement * (float) large / (float) largeur;
        const float k = juce::jmin (((float) large - marge) / (float) planche.getWidth(), (float) haut / (float) planche.getHeight());
        const auto reduite = planche.rescaled (juce::jmax (1, juce::roundToInt (k * (float) planche.getWidth())), juce::jmax (1, juce::roundToInt (k * (float) planche.getHeight())),
                                               juce::Graphics::highResamplingQuality);
        juce::Graphics g (petite);
        g.drawImageAt (reduite, (large - reduite.getWidth()) / 2, haut - reduite.getHeight());
    }
    const auto taille = (size_t) large * (size_t) haut;
    clarte.assign (taille, 0);
    plumet.assign (taille, 0);
    opacite.assign (taille, 0);
    const juce::Image::BitmapData lu (petite, juce::Image::BitmapData::readOnly);
    for (int y = 0; y < haut; ++y)
        for (int x = 0; x < large; ++x)
        {
            const auto c = lu.getPixelColour (x, y);
            const auto i = (size_t) y * (size_t) large + (size_t) x;
            clarte[i] = c.getRed();
            plumet[i] = c.getGreen();
            opacite[i] = c.getBlue();
        }
}

void Roseaux::colorer()
{
    juce::Image::BitmapData ecrit (couleur, juce::Image::BitmapData::writeOnly);
    const int large = couleur.getWidth(), haut = couleur.getHeight();
    constexpr int clartes = 64;
    std::array<std::array<Teinte, clartes>, 2> table;
    pencheFait = penche;
    for (int y = 0; y < haut; ++y)
    {
        const float hauteur = 1.0f - ((float) y + 0.5f) / (float) haut; // 0 a la base, 1 en haut
        const float place = hauteur * (float) retard;
        const auto i = juce::jmin (retard - 1, (size_t) place);
        const float e = repos + (1.0f - repos) * (montee[i] + (montee[i + 1] - montee[i]) * (place - (float) i));
        for (size_t quoi = 0; quoi < 2; ++quoi)
        {
            const auto& t = quoi == 0 ? feuille : epi;
            for (int c = 0; c < clartes; ++c)
            {
                const float l = (float) c / (float) (clartes - 1), force = 0.45f + 0.95f * l, clair = juce::jmax (0.0f, e - 0.45f) * 1.5f * l;
                const auto ton = [&] (float a, float b, float h) { return juce::jlimit (0.0f, 255.0f, (a + (b - a) * e) * force + (h - b) * clair); };
                table[quoi][(size_t) c] = { ton (t.sombre.r, t.vive.r, t.claire.r), ton (t.sombre.v, t.vive.v, t.claire.v), ton (t.sombre.b, t.vive.b, t.claire.b) };
            }
        }
        // La tige plie comme une canne : la base ne bouge pas, la pointe va le plus loin.
        const float decalage = penche * balancement * hauteur * hauteur * (float) large / (float) largeur;
        const int entier = (int) std::floor (decalage);
        const float reste = decalage - (float) entier;
        const auto rangee = (size_t) y * (size_t) large;
        for (int x = 0; x < large; ++x)
        {
            Teinte somme { 0.0f, 0.0f, 0.0f };
            float a = 0.0f;
            const auto ajouter = [&] (int depuis, float part)
            {
                if (! juce::isPositiveAndBelow (depuis, large) || part <= 0.0f)
                    return;
                const auto j = rangee + (size_t) depuis;
                if (opacite[j] == 0)
                    return;
                const auto c = (size_t) (clarte[j] >> 2);
                const float p = (float) plumet[j] / 255.0f, o = part * (float) opacite[j] / 255.0f;
                const auto &f = table[0][c], &h = table[1][c];
                somme.r += o * (f.r + (h.r - f.r) * p);
                somme.v += o * (f.v + (h.v - f.v) * p);
                somme.b += o * (f.b + (h.b - f.b) * p);
                a += o;
            };
            ajouter (x - entier, 1.0f - reste);
            ajouter (x - entier - 1, reste);
            // Couleurs deja multipliees par l'opacite, comme le veut JUCE.
            const auto octet = [] (float v) { return (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (v)); };
            *reinterpret_cast<juce::PixelARGB*> (ecrit.getPixelPointer (x, y)) = juce::PixelARGB (octet (255.0f * a), octet (somme.r), octet (somme.v), octet (somme.b));
        }
    }
}

void Roseaux::paint (juce::Graphics& g)
{
    if (! planche.isValid() || ! (g.clipRegionIntersects (cote (true)) || g.clipRegionIntersects (cote (false))))
        return;
    // Dessine a la taille reelle des points de l'ecran, bornee : au-dela, le redessin prendrait trop du fil de l'interface.
    const float echelle = juce::jlimit (0.5f, 1.5f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int large = juce::jmax (1, juce::roundToInt ((float) largeur * echelle));
    const bool neuf = large != largeurFaite;
    if (neuf)
        preparer (large, juce::jmax (1, juce::roundToInt ((float) getHeight() * echelle)));
    if (neuf || bouge)
        colorer();
    bouge = false;
    const float k = (float) largeur / (float) large;
    // La colonne d'air se redessine seule : ne pas recopier les roseaux pour elle.
    if (g.clipRegionIntersects (cote (true)))
        g.drawImageTransformed (couleur, juce::AffineTransform::scale (k).translated ((float) cote (true).getX(), 0.0f));
    if (g.clipRegionIntersects (cote (false)))
        g.drawImageTransformed (couleur, juce::AffineTransform::scale (-k, k).translated ((float) cote (false).getRight(), 0.0f));
}
