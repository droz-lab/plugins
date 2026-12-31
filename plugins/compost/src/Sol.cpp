// Interface de Compost : le sol, les spores et les graines (etape EA). Images et sources : images/LISEZMOI.md.
#include "Sol.h"

#include "EditeurCommun.h"

#include <CompostImages.h>

#include <cmath>

namespace
{
// La planche de la gaine fait 240 x 880 points ; elle est posee a l'echelle ou l'ecart moyen de ses spores vaut une rangee
// de la partition, onze points plus haut que la page.
constexpr float echelleGaine = 54.0f / 56.5f, yGaine = -11.0f, largeurGaine = 240.0f, hauteurGaine = 880.0f;
// Chaque spore dans la gaine : sa boite (l'image de images/spores.png) puis son centre.
struct Boite { float x, y, l, h, cx, cy; };
constexpr Boite spores[Spores::nb] = {
    { 10.1f, 214.1f, 107.6f, 107.6f, 64.0f, 268.0f }, { 1.0f, 290.7f, 107.6f, 107.6f, 55.0f, 345.0f },
    { 0.0f, 342.0f, 102.0f, 107.6f, 49.0f, 396.0f },  { 0.0f, 391.2f, 98.9f, 107.6f, 46.0f, 445.0f },
    { 0.0f, 441.9f, 102.0f, 107.6f, 49.0f, 496.0f },  { 11.2f, 491.2f, 107.6f, 107.6f, 65.0f, 545.0f },
    { 26.4f, 541.9f, 107.6f, 107.6f, 80.0f, 596.0f }, { 55.8f, 608.9f, 107.6f, 107.6f, 110.0f, 663.0f },
};
constexpr int coteSpore = 215, largeurGraine = 44, hauteurGraine = 36; // une image des planches, en pixels

/** Une planche en gris et transparence, teintee : gris 0 donne "sombre", 255 "clair". */
juce::Image teinter (const juce::Image& gris, juce::Colour sombre, juce::Colour clair)
{
    juce::Image image (juce::Image::ARGB, gris.getWidth(), gris.getHeight(), true);
    const juce::Image::BitmapData de (gris, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData vers (image, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < image.getHeight(); ++y)
        for (int x = 0; x < image.getWidth(); ++x)
        {
            const auto p = de.getPixelColour (x, y);
            if (p.getAlpha() != 0)
                vers.setPixelColour (x, y, sombre.interpolatedWith (clair, p.getFloatRed()).withAlpha (p.getAlpha()));
        }
    return image;
}

juce::Image planche (const void* donnees, int taille) { return juce::ImageCache::getFromMemory (donnees, taille); }

juce::Colour couleurDeRangee (int rangee) { return Cycle::couleurVoix (Cycle::ordre[juce::jlimit (0, Spores::nb - 1, rangee)]); }

juce::AffineTransform poseGaine (bool droite, float largeurPage)
{
    const auto t = juce::AffineTransform::scale (echelleGaine).translated (0.0f, yGaine);
    return droite ? t.followedBy (juce::AffineTransform::scale (-1.0f, 1.0f).translated (largeurPage, 0.0f)) : t;
}
} // namespace

Teintes::Teintes()
{
    const auto s = planche (CompostImages::spores_png, CompostImages::spores_pngSize);
    const auto g = planche (CompostImages::graines_png, CompostImages::graines_pngSize);
    for (int i = 0; i < nb; ++i)
    {
        const auto couleur = couleurDeRangee (i);
        spore[static_cast<size_t> (i)] = teinter (s.getClippedImage ({ i * coteSpore, 0, coteSpore, coteSpore }), couleur.withMultipliedBrightness (0.55f), couleur);
        graine[static_cast<size_t> (i)] = teinter (g.getClippedImage ({ i * largeurGraine, 0, largeurGraine, hauteurGraine }), couleur.withMultipliedBrightness (0.4f), couleur);
    }
    gaine = teinter (planche (CompostImages::asque_png, CompostImages::asque_pngSize), c::line.interpolatedWith (c::valeur, 0.6f), c::text);
    const auto sol = planche (CompostImages::sol_jpg, CompostImages::sol_jpgSize);
    coupe = juce::Image (juce::Image::ARGB, sol.getWidth(), sol.getHeight(), true);
    {
        juce::Graphics dessin (coupe);
        dessin.drawImageAt (sol, 0, 0);
    }
    {
        juce::Image::BitmapData b (coupe, juce::Image::BitmapData::readWrite);
        for (int x = 0; x < b.width; ++x)
        {
            const float reste = juce::jlimit (0.0f, 1.0f, (262.0f - static_cast<float> (x)) / 152.0f); // plein jusqu'a 110, rien a 262
            for (int y = 0; y < b.height; ++y)
                b.setPixelColour (x, y, b.getPixelColour (x, y).withAlpha (0.36f * reste));
        }
    }
}

void Sol::dessiner (juce::Graphics& g, juce::Rectangle<int> page)
{
    const float echelle = juce::jlimit (0.25f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int l = juce::jmax (1, juce::roundToInt (static_cast<float> (page.getWidth()) * echelle));
    const int h = juce::jmax (1, juce::roundToInt (static_cast<float> (page.getHeight()) * echelle));
    if (cache.getWidth() != l || cache.getHeight() != h)
    {
        cache = juce::Image (juce::Image::RGB, l, h, false);
        juce::Graphics f (cache);
        f.fillAll (c::background);
        f.addTransform (juce::AffineTransform::scale (static_cast<float> (l) / static_cast<float> (page.getWidth()),
                                                      static_cast<float> (h) / static_cast<float> (page.getHeight())));
        f.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        const float lp = static_cast<float> (page.getWidth()), hp = static_cast<float> (page.getHeight());
        const auto miroir = juce::AffineTransform::scale (-1.0f, 1.0f).translated (lp, 0.0f);

        // Le sol : seulement derriere les gaines et le nom des voix, jamais derriere les portees.
        const auto poseSol = juce::AffineTransform::scale (1.0f, 860.0f / 900.0f).translated (0.0f, yGaine);
        f.drawImageTransformed (teintes->coupe, poseSol);
        f.drawImageTransformed (teintes->coupe, poseSol.followedBy (miroir));

        // En bas, la terre remonte un peu.
        const auto terre = c::panel.interpolatedWith (c::line, 0.22f);
        f.setGradientFill (juce::ColourGradient::vertical (terre.withAlpha (0.0f), 650.0f, terre, hp));
        f.fillRect (juce::Rectangle<float> (0.0f, 650.0f, lp, hp - 650.0f));

        const auto pose = juce::AffineTransform::scale (largeurGaine / static_cast<float> (teintes->gaine.getWidth()), hauteurGaine / static_cast<float> (teintes->gaine.getHeight()));
        for (const bool droite : { false, true })
            f.drawImageTransformed (teintes->gaine, pose.followedBy (poseGaine (droite, lp)));
    }
    g.fillAll (c::background); // a une echelle fractionnaire, l'image peut s'arreter un pixel avant le bord
    g.drawImage (cache, page.toFloat());
}

//==============================================================================
Spores::Spores (bool aDroite) : droite (aDroite)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

juce::Rectangle<int> Spores::zone (int rangee, bool aDroite, int largeurPage)
{
    const auto& b = spores[juce::jlimit (0, nb - 1, rangee)];
    auto centre = juce::Point<float> (b.cx, b.cy).transformedBy (poseGaine (aDroite, static_cast<float> (largeurPage)));
    return juce::Rectangle<float> (68.0f, 48.0f).withCentre (centre).toNearestInt();
}

int Spores::rangeeSous (juce::Point<int> p) const
{
    const int largeurPage = getParentWidth();
    int proche = -1;
    float ecart = 1.0e9f;
    for (int i = 0; i < nb; ++i)
        if (const auto z = zone (i, droite, largeurPage) - getPosition(); z.contains (p))
            if (const float d = z.getCentre().toFloat().getDistanceFrom (p.toFloat()); d < ecart)
            {
                ecart = d;
                proche = i;
            }
    return proche;
}

void Spores::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality);
    const auto pose = poseGaine (droite, static_cast<float> (getParentWidth())).translated (-getPosition().toFloat());
    if (! relevees) // avant le premier battement (fenetre qui s'ouvre, capture)
        relever();
    for (int i = 0; i < nb; ++i)
    {
        const float e = juce::jlimit (0.0f, 1.0f, vues[static_cast<size_t> (i)]);
        const auto& b = spores[i];
        g.setOpacity (e);
        g.drawImageTransformed (teintes->spore[static_cast<size_t> (i)],
                                juce::AffineTransform::scale (107.6f / static_cast<float> (coteSpore)).translated (b.x, b.y).followedBy (pose));
    }
}

void Spores::mouseUp (const juce::MouseEvent& e)
{
    if (const int i = rangeeSous (e.getPosition()); i >= 0 && clic && ! e.mouseWasDraggedSinceMouseDown())
        clic (i);
}

juce::String Spores::getTooltip()
{
    const int i = rangeeSous (getMouseXYRelative());
    return i >= 0 && aide ? aide (i) : juce::String();
}

void Spores::suivre()
{
    if (isShowing())
        startTimerHz (30);
    else
        stopTimer();
}

bool Spores::relever()
{
    // Etape EC (retour de Fx sur la 0.12.0) : le dessin ne releve plus la lumiere lui-meme. La page ne redessine souvent qu'un
    // morceau de la colonne (un bouton pose devant) : le reste passait pour a jour et gardait son ancien etat.
    if (! lumiere)
        return false;
    bool change = ! relevees;
    std::array<float, nb> neuves {};
    for (int i = 0; i < nb; ++i)
    {
        neuves[static_cast<size_t> (i)] = lumiere (i);
        change = change || std::abs (neuves[static_cast<size_t> (i)] - vues[static_cast<size_t> (i)]) > 0.02f;
    }
    if (! change)
        return false;
    vues = neuves;
    relevees = true;
    repaint();
    return true;
}
